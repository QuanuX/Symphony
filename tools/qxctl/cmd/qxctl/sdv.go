// SPDX-License-Identifier: AGPL-3.0-only
// Read-only Symphony Data Vector commands. No writer is linked.
package main

import (
	"bytes"
	"context"
	"crypto/sha256"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"runtime"
	"strconv"
	"time"

	"github.com/QuanuX/Symphony/tools/qxctl/internal/commandregistry"
	"github.com/spf13/cobra"
	"golang.org/x/sys/unix"
)

const sdvProtocol = "sdv.hivedb.snapshot/1"

var (
	sdvDigest    = regexp.MustCompile("^[0-9a-f]{64}$")
	sdvReference = regexp.MustCompile("^[a-z0-9_-]{1,64}$")
)

// A second spelling of a selection flag must not silently replace a pin.
type sdvFlag struct {
	value string
	set   bool
}

func (f *sdvFlag) String() string { return f.value }
func (f *sdvFlag) Type() string   { return "string" }
func (f *sdvFlag) Set(v string) error {
	if f.set || v == "" {
		return errUsageOnly
	}
	f.value, f.set = v, true
	return nil
}

func newSDVCommand() *cobra.Command {
	sdv := structural("sdv", errUsageOnly)
	hive := structural("hive", errUsageOnly)
	sdv.AddCommand(hive)
	hive.AddCommand(
		newSDVLeaf("inspect", "inspect", "Inspect a fully verified D02 snapshot"),
		newSDVLeaf("verify", "validate", "Verify a snapshot and both publication slots"),
		newSDVLeaf("receipt", "query", "Find a historical receipt in this snapshot only"),
		newSDVLeaf("as-of", "query", "Read at most one tick at a declared arrival frontier"),
		newSDVLeaf("scan", "query", "Read up to 128 consecutive ticks at a declared arrival frontier"),
		newSDVLeaf("session", "query", "Query one verified capture using bounded as-of lines on stdin"),
		newSDVLeaf("follow", "query", "Query verified captures and advance only with host authorization"),
		newSDVLeaf("capabilities", "inspect", "List read operations available to this binding"),
		newSDVLeaf("plugins", "inspect", "List pinned HiveDB components for this binding"),
		newSDVLeaf("record", "query", "Read one exact wide field or original FIX payload with its receipt"),
		newSDVLeaf("vector-search", "query", "Find up to 32 neighbours on a pinned vector index"),
		newSDVLeaf("lake-scan", "query", "Read a bounded arrival range from a pinned lake snapshot"),
	)
	return sdv
}

func newSDVLeaf(leaf, interaction, short string) *cobra.Command {
	streaming := leaf == "session" || leaf == "follow"
	query := sdvQueryLeaf(leaf)
	var q sdvRequest
	var jsonMode bool
	c := &cobra.Command{Use: leaf, Short: short, Args: usageOnlyArgs, RunE: func(cmd *cobra.Command, _ []string) error {
		args, ok := q.args(leaf)
		if !ok || (streaming && !jsonMode) {
			return errUsageOnly
		}
		result, reason := q.invoke(cmd.Context(), cmd.InOrStdin(), cmd.OutOrStdout(), args)
		if reason != "" {
			if !jsonMode {
				return fmt.Errorf("SDV request refused (%s)", reason)
			}
			id := "qxcmd:symphony:sdv.hive." + leaf
			failure := cliErrorEnvelope{Protocol: cliErrorProtocol, Outcome: "error", CommandID: &id, ExitCode: 1,
				Error: cliErrorDetail{Code: "operation_refused", Message: "No verified SDV result is available.", EngineCode: &reason},
			}
			if streaming {
				// Never queue a diagnostic behind an already stalled write.
				if reason != "output_failed" {
					ctx, cancel := context.WithTimeout(cmd.Context(), time.Second)
					defer cancel()
					raw, _ := json.Marshal(failure)
					sdvWriteFrame(ctx, cmd.OutOrStdout(), append(raw, '\n'))
				}
			} else if err := printIndentedJSON(failure); err != nil {
				return err
			}
			return &exactEvidenceExitError{code: 1}
		}
		if streaming {
			return nil // The validated frames have already been emitted.
		}
		return printIndentedJSON(result)
	}}
	require := func(f *sdvFlag, name, desc string) {
		c.Flags().Var(f, name, desc)
		_ = c.MarkFlagRequired(name)
	}
	if query {
		require(&q.provider, "provider", "absolute path to the trusted hive-query executable")
	} else {
		require(&q.provider, "provider", "absolute path to the trusted sdv-hivedb 0.2.0 executable")
		require(&q.reader, "reader-sha256", "selected reader 0.1.0 SHA-256")
	}
	require(&q.providerHash, "provider-sha256", "independent provider binary SHA-256")
	require(&q.fd, "store-fd", "inherited snapshot directory descriptor")
	require(&q.reference, "reference", "logical snapshot ID")
	if query {
		require(&q.manifest, "manifest-sha256", "SHA-256 of the grants on stdin (8192 bytes maximum)")
	} else if streaming {
		require(&q.manifestFD, "manifest-fd", "inherited descriptor for a regular manifest file")
		require(&q.manifest, "manifest-sha256", "SHA-256 of the manifest (2048 bytes maximum)")
	} else {
		require(&q.manifest, "manifest-sha256", "SHA-256 of the manifest on stdin (2048 bytes maximum)")
	}
	switch leaf {
	case "scan":
		require(&q.after, "after", "exclusive arrival cursor, zero for the beginning")
		require(&q.through, "known-through", "inclusive arrival frontier")
		require(&q.first, "first", "page size, 1 to 128")
	case "record":
		require(&q.sequence, "sequence", "one-based record sequence")
		require(&q.position, "position", "one-based field position, or zero for the original FIX payload")
	case "vector-search":
		require(&q.metric, "metric", "manhattan, euclidean, cosine or normalized")
		require(&q.exchange, "exchange-ns", "signed exchange timestamp in nanoseconds")
		require(&q.through, "known-through", "inclusive arrival frontier")
		require(&q.limit, "limit", "result count, 1 to 32")
		require(&q.point, "point", "up to 64 increasing position=value pairs, separated by commas")
	case "lake-scan":
		require(&q.first, "first", "one-based first dataset arrival")
		require(&q.last, "last", "inclusive last dataset arrival, maximum 128 rows")
	case "follow":
		require(&q.updatesFD, "updates-fd", "separate host-controlled manifest grants on a read-only file or pipe")
	case "receipt":
		require(&q.request, "request-id", "nonzero historical request ID")
	case "as-of":
		require(&q.exchange, "exchange-ns", "signed exchange timestamp in nanoseconds")
		require(&q.through, "known-through", "inclusive arrival frontier")
		c.Flags().Var(&q.age, "max-age-ns", "maximum age, including zero")
	}
	c.Flags().BoolVar(&jsonMode, "json", false, "emit machine-readable diagnostics")
	if streaming {
		_ = c.MarkFlagRequired("json")
	}
	c.SetFlagErrorFunc(func(*cobra.Command, error) error { return errUsageOnly })
	s := commandSpec("sdv.hive."+leaf, "ssfv:symphony:sdv-hivedb", interaction)
	s.BackendOperationIDs = []string{"engop:symphony:sdv-hivedb.snapshot." + leaf}
	// Registry tokens exclude '/', so this denotes the exact sdvProtocol wire version.
	s.InputProtocols = []string{"sdv.hivedb.snapshot.v1"}
	if query {
		s.BackendOperationIDs = []string{"engop:symphony:sdv-hivedb.query." + leaf}
		s.InputProtocols = []string{"hivedb.query.v1"}
	}
	s.OutputProtocols = s.InputProtocols
	s.ResultValidationProtocols = s.OutputProtocols
	return commandregistry.Attach(c, s)
}

type sdvRequest struct {
	provider, providerHash, reader, fd, reference, manifest      sdvFlag
	request, exchange, through, age, manifestFD, updatesFD       sdvFlag
	after, first, last, sequence, position, metric, limit, point sdvFlag
}

func sdvUint(s string) (uint64, bool) {
	v, err := strconv.ParseUint(s, 10, 64)
	return v, err == nil && strconv.FormatUint(v, 10) == s
}
func sdvInt(s string) (int64, bool) {
	v, err := strconv.ParseInt(s, 10, 64)
	return v, err == nil && strconv.FormatInt(v, 10) == s
}

func (q sdvRequest) args(leaf string) ([]string, bool) {
	fd, ok := sdvUint(q.fd.value)
	if !ok || fd < 3 || fd > 2147483647 || !sdvReference.MatchString(q.reference.value) ||
		!filepath.IsAbs(q.provider.value) || !sdvDigest.MatchString(q.providerHash.value) ||
		!sdvDigest.MatchString(q.manifest.value) {
		return nil, false
	}
	if sdvQueryLeaf(leaf) {
		return q.queryArgs(leaf)
	}
	if !sdvDigest.MatchString(q.reader.value) {
		return nil, false
	}
	args := []string{"snapshot." + leaf, "--store-fd", "3", "--reference", q.reference.value,
		"--manifest-sha256", q.manifest.value, "--reader-sha256", q.reader.value}
	switch leaf {
	case "scan":
		after, aok := sdvUint(q.after.value)
		through, tok := sdvUint(q.through.value)
		first, fok := sdvUint(q.first.value)
		if !aok || !tok || !fok || after > through || first == 0 || first > 128 {
			return nil, false
		}
		args = append(args, "--after", q.after.value, "--known-through", q.through.value, "--first", q.first.value)
	case "session", "follow":
		manifest, ok := sdvUint(q.manifestFD.value)
		if !ok || manifest < 3 || manifest > 2147483647 || manifest == fd {
			return nil, false
		}
		if leaf == "follow" {
			if v, ok := sdvUint(q.updatesFD.value); !ok || v < 3 || v > 2147483647 || v == fd || v == manifest {
				return nil, false
			}
		}
	case "receipt":
		if v, ok := sdvUint(q.request.value); !ok || v == 0 {
			return nil, false
		}
		args = append(args, "--request-id", q.request.value)
	case "as-of":
		if _, ok := sdvInt(q.exchange.value); !ok {
			return nil, false
		}
		if _, ok := sdvUint(q.through.value); !ok {
			return nil, false
		}
		args = append(args, "--exchange-ns", q.exchange.value, "--known-through", q.through.value)
		if q.age.set {
			if _, ok := sdvUint(q.age.value); !ok {
				return nil, false
			}
			args = append(args, "--max-age-ns", q.age.value)
		}
	case "inspect", "verify":
	default:
		return nil, false
	}
	return args, true
}

type sdvOutput struct {
	data  []byte
	limit int
}

func (b *sdvOutput) Write(p []byte) (int, error) {
	limit := b.limit
	if limit == 0 {
		limit = 4096
	}
	if len(b.data)+len(p) > limit {
		return 0, io.ErrShortBuffer
	}
	b.data = append(b.data, p...)
	return len(p), nil
}

func (q sdvRequest) invoke(parent context.Context, input io.Reader, output io.Writer, args []string) (any, string) {
	fd, _ := strconv.Atoi(q.fd.value)
	copyFD, err := unix.FcntlInt(uintptr(fd), unix.F_DUPFD_CLOEXEC, 3)
	if err != nil {
		return nil, "denied"
	}
	dir := os.NewFile(uintptr(copyFD), "snapshot-store")
	defer dir.Close()
	if info, err := dir.Stat(); err != nil || !info.IsDir() {
		return nil, "denied"
	}
	unix.CloseOnExec(fd)
	follow := args[0] == "snapshot.follow"
	session := args[0] == "snapshot.session" || follow
	var updates *os.File
	source := input
	if session {
		f, reason := q.openManifest()
		if reason != "" {
			return nil, reason
		}
		defer f.Close()
		if follow {
			updates, reason = q.openUpdates(f, input)
			if reason != "" {
				return nil, reason
			}
			defer updates.Close()
		}
		source = io.NewSectionReader(f, 0, 2049)
	}
	query := sdvQueryLeaf(args[0])
	maxManifest := 2048
	if query {
		maxManifest = 8192
	}
	manifest, err := io.ReadAll(io.LimitReader(source, int64(maxManifest+1)))
	if err != nil || len(manifest) > maxManifest {
		return nil, "capacity"
	}
	if fmt.Sprintf("%x", sha256.Sum256(manifest)) != q.manifest.value {
		return nil, "manifest_mismatch"
	}
	var grants sdvGrants
	if query {
		var ok bool
		if grants, ok = parseSDVGrants(manifest, q.reference.value); !ok || !grants.allowed(args[0]) {
			return nil, "denied"
		}
	}

	path := q.provider.value
	if resolved, err := filepath.EvalSymlinks(path); err != nil || resolved != path {
		return nil, "provider_mismatch"
	}
	named, err := os.Lstat(path)
	if err != nil || !named.Mode().IsRegular() || named.Mode()&0111 == 0 ||
		named.Mode()&(os.ModeSetuid|os.ModeSetgid|0022) != 0 {
		return nil, "provider_mismatch"
	}
	executable, err := os.OpenFile(path, os.O_RDONLY|unix.O_NOFOLLOW|unix.O_NONBLOCK, 0)
	if err != nil {
		return nil, "provider_mismatch"
	}
	defer executable.Close()
	info, err := executable.Stat()
	const maxProvider = 64 << 20
	if err != nil || !os.SameFile(named, info) || info.Mode() != named.Mode() || info.Size() > maxProvider {
		return nil, "provider_mismatch"
	}
	hash := sha256.New()
	if n, err := io.Copy(hash, io.LimitReader(executable, maxProvider+1)); err != nil || n != info.Size() ||
		fmt.Sprintf("%x", hash.Sum(nil)) != q.providerHash.value {
		return nil, "provider_mismatch"
	}
	sameInstall := func() bool {
		now, err := os.Lstat(q.provider.value)
		return err == nil && os.SameFile(info, now) && now.Mode() == info.Mode() && now.Size() == info.Size() && now.ModTime() == info.ModTime()
	}
	if !sameInstall() {
		return nil, "provider_mismatch"
	}
	files := []*os.File{dir}
	// Linux executes the hashed descriptor. All platforms require a trusted,
	// immutable installation, including its ancestors and dynamic dependencies.
	if runtime.GOOS == "linux" {
		files = append(files, executable)
		path = "/proc/self/fd/4"
	}
	lifetime := 5 * time.Second
	if session {
		lifetime = 60 * time.Second
	}
	ctx, cancel := context.WithTimeout(parent, lifetime)
	defer cancel()
	var out sdvOutput
	if query {
		out.limit = 262144
	} else if args[0] == "snapshot.scan" {
		out.limit = 32768
	}
	cmd := exec.CommandContext(ctx, path, args...)
	cmd.ExtraFiles = files
	cmd.Env = []string{"LC_ALL=C"}
	cmd.Dir = "/"
	cmd.WaitDelay = 250 * time.Millisecond
	if session {
		return nil, q.serveSession(ctx, cancel, cmd, manifest, input, output, sameInstall, updates)
	}
	cmd.Stdin = bytes.NewReader(manifest)
	cmd.Stdout = &out
	var diagnostics sdvOutput
	if query {
		cmd.Stderr = &diagnostics
		// Arrow may probe unavailable CPU metadata before main. Suppress
		// informational startup logs and continue to reject any stderr.
		cmd.Env = append(cmd.Env, "GLOG_minloglevel=2")
	}
	err = cmd.Run()
	if ctx.Err() != nil {
		return nil, "deadline_exceeded"
	}
	if !sameInstall() {
		return nil, "provider_mismatch"
	}
	if err != nil {
		var exit *exec.ExitError
		if errors.As(err, &exit) && exit.ExitCode() == 1 {
			return nil, sdvReason(out.data)
		}
		return nil, "provider_failed"
	}
	if query {
		if len(diagnostics.data) != 0 {
			return nil, "invalid_provider_result"
		}
		return q.validateQuery(grants, args, out.data)
	}
	return q.validate(args[0], out.data)
}

func sdvReason(raw []byte) string {
	for _, code := range []string{"invalid_input", "unsupported", "reader_mismatch", "manifest_mismatch", "reference_mismatch", "lineage_mismatch",
		"denied", "busy", "changed", "capacity", "image_mismatch", "snapshot_mismatch", "corrupt", "degraded", "uncommitted_tail", "io", "internal"} {
		if string(raw) == "{\"verified\":false,\"error\":\""+code+"\"}\n" {
			return code
		}
	}
	return "provider_failed"
}

type sdvHeader struct {
	Verified        bool   `json:"verified"`
	Operation       string `json:"operation"`
	Protocol        string `json:"protocol"`
	Provider        string `json:"provider"`
	ProviderVersion string `json:"provider_version"`
	ReaderVersion   string `json:"reader_version"`
	ReaderSHA256    string `json:"reader_sha256"`
	Reference       string `json:"reference"`
	ManifestSHA256  string `json:"manifest_sha256"`
	Role            string `json:"role"`
	Stream          string `json:"stream"`
	Epoch           string `json:"epoch"`
	FileID          string `json:"file_id"`
	Generation      string `json:"generation"`
	Bytes           string `json:"bytes"`
	Rows            string `json:"rows"`
	ImageSHA256     string `json:"image_sha256"`
	RootBLAKE3      string `json:"root_blake3"`
	LogicalBLAKE3   string `json:"logical_blake3"`
	First           string `json:"first_arrival,omitempty"`
	Last            string `json:"last_arrival,omitempty"`
}

type sdvReceipt struct {
	Request    string `json:"request_id"`
	Generation string `json:"generation"`
	First      string `json:"first_seq"`
	Last       string `json:"last_seq"`
	Root       string `json:"root_blake3"`
}
type sdvReceiptResult struct {
	sdvHeader
	Request string      `json:"request_id"`
	Receipt *sdvReceipt `json:"receipt"`
}

type sdvRow struct {
	Arrival  string `json:"arrival_seq"`
	Ingress  string `json:"ingress_ns"`
	Exchange string `json:"exchange_ns"`
	Value    string `json:"value"`
}
type sdvAsOfResult struct {
	sdvHeader
	Exchange string  `json:"exchange_ns"`
	Through  string  `json:"known_through"`
	Age      string  `json:"max_age_ns,omitempty"`
	Row      *sdvRow `json:"row"`
}

type sdvScanResult struct {
	sdvHeader
	After   string   `json:"after"`
	Through string   `json:"known_through"`
	FirstN  string   `json:"first"`
	Items   []sdvRow `json:"items"`
	HasMore bool     `json:"has_more"`
}

// The selected provider emits one compact, ordered object and LF. Re-encoding
// the exact response type rejects duplicate, unknown, missing and mistyped fields
// before anything is printed. No JSON numbers are used for coordinates.
func (q sdvRequest) validate(op string, raw []byte) (any, string) {
	const refuse = "invalid_provider_result"
	h := new(sdvHeader)
	var result any = h
	switch op {
	case "snapshot.scan":
		r := new(sdvScanResult)
		result, h = r, &r.sdvHeader
	case "snapshot.receipt":
		r := new(sdvReceiptResult)
		result, h = r, &r.sdvHeader
	case "snapshot.as-of":
		r := new(sdvAsOfResult)
		result, h = r, &r.sdvHeader
	case "snapshot.inspect", "snapshot.verify", "snapshot.session", "snapshot.follow", "snapshot.advance":
	default:
		return nil, refuse
	}
	if json.Unmarshal(raw, result) != nil {
		return nil, refuse
	}
	if b, err := json.Marshal(result); err != nil || !bytes.Equal(append(b, '\n'), raw) {
		return nil, refuse
	}
	if !h.Verified || h.Operation != op || h.Protocol != sdvProtocol || h.Provider != "sdv-hivedb" ||
		h.ProviderVersion != "0.2.0" || h.ReaderVersion != "0.1.0" || h.ReaderSHA256 != q.reader.value ||
		h.ManifestSHA256 != q.manifest.value || h.Reference != q.reference.value || h.Role != "hivedb.d02.ticks" ||
		!sdvDigest.MatchString(h.RootBLAKE3) || !sdvDigest.MatchString(h.LogicalBLAKE3) || !sdvDigest.MatchString(h.ImageSHA256) {
		return nil, refuse
	}
	for _, s := range []string{h.FileID, h.Stream, h.Epoch} {
		if id, ok := sdvUint(s); !ok || id == 0 {
			return nil, refuse
		}
	}
	rows, rok := sdvUint(h.Rows)
	gen, gok := sdvUint(h.Generation)
	size, bok := sdvUint(h.Bytes)
	if !rok || rows > 1000000 || !gok || gen > 4096 || !bok || size > 64<<20 ||
		(rows == 0 && (h.First != "" || h.Last != "")) || (rows != 0 && (h.First != "1" || h.Last != h.Rows)) {
		return nil, refuse
	}
	// Reconstruct the exact canonical manifest. A valid-looking response for
	// another snapshot cannot pass by echoing the caller's manifest pin.
	manifest := fmt.Sprintf("protocol=%s\nreference=%s\nrole=%s\nstream=%s\nepoch=%s\nfile_id=%s\ngeneration=%s\nbytes=%s\nrows=%s\nimage_sha256=%s\nroot_blake3=%s\nlogical_blake3=%s\n",
		h.Protocol, h.Reference, h.Role, h.Stream, h.Epoch, h.FileID, h.Generation, h.Bytes, h.Rows, h.ImageSHA256, h.RootBLAKE3, h.LogicalBLAKE3)
	if fmt.Sprintf("%x", sha256.Sum256([]byte(manifest))) != q.manifest.value {
		return nil, refuse
	}
	switch r := result.(type) {
	case *sdvScanResult:
		after, _ := sdvUint(q.after.value)
		through, _ := sdvUint(q.through.value)
		first, _ := sdvUint(q.first.value)
		if r.After != q.after.value || r.Through != q.through.value || r.FirstN != q.first.value ||
			through > rows || after > through || r.Items == nil || uint64(len(r.Items)) != min(through-after, first) ||
			r.HasMore != (through-after > first) {
			return nil, refuse
		}
		for i, row := range r.Items {
			seq, ok := sdvUint(row.Arrival)
			_, iok := sdvInt(row.Ingress)
			_, eok := sdvInt(row.Exchange)
			_, vok := sdvInt(row.Value)
			if !ok || seq != after+uint64(i)+1 || !iok || !eok || !vok {
				return nil, refuse
			}
		}
	case *sdvReceiptResult:
		if r.Request != q.request.value {
			return nil, refuse
		}
		if v := r.Receipt; v != nil {
			first, fok := sdvUint(v.First)
			last, lok := sdvUint(v.Last)
			g, ok := sdvUint(v.Generation)
			if v.Request != r.Request || !fok || !lok || first == 0 || last < first || last > rows || !ok || g == 0 || g > gen ||
				!sdvDigest.MatchString(v.Root) || (g == gen && v.Root != h.RootBLAKE3) {
				return nil, refuse
			}
		}
	case *sdvAsOfResult:
		through, _ := sdvUint(q.through.value)
		if r.Through != q.through.value || through > rows || r.Exchange != q.exchange.value || r.Age != q.age.value {
			return nil, refuse
		}
		if v := r.Row; v != nil {
			seq, ok := sdvUint(v.Arrival)
			_, iok := sdvInt(v.Ingress)
			_, vok := sdvInt(v.Value)
			exchange, eok := sdvInt(v.Exchange)
			limit, _ := sdvInt(q.exchange.value)
			age, _ := sdvUint(q.age.value)
			if !ok || seq == 0 || seq > through || !iok || !vok || !eok || exchange > limit ||
				(q.age.set && uint64(limit)-uint64(exchange) > age) {
				return nil, refuse
			}
		}
	}
	return result, ""
}
