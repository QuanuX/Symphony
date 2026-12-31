// SPDX-License-Identifier: AGPL-3.0-only
package main

import (
	"bytes"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"math"
	"regexp"
	"slices"
	"strconv"
	"strings"
	"unicode/utf8"
)

const sdvQueryProtocol = "hivedb.query/1"

var (
	sdvQueryOps      = []string{"capabilities", "record", "vector-search", "lake-scan", "plugins"}
	sdvComponentName = regexp.MustCompile("^[a-z][a-z0-9_]{0,63}$")
	sdvRevision      = regexp.MustCompile("^[0-9a-f]{40}$")
	sdvDistance      = regexp.MustCompile(`^[0-9]+(\.[0-9]+)?([eE][+-]?[0-9]+)?$`)
)

func sdvQueryLeaf(op string) bool { return slices.Contains(sdvQueryOps, op) }

func sdvPositive(s string) bool {
	v, ok := sdvUint(s)
	return ok && v != 0
}

func sdvVectorPoint(s string) bool {
	if len(s) > 64*42 {
		return false
	}
	pairs := strings.Split(s, ",")
	if len(pairs) > 64 {
		return false
	}
	var previous uint64
	for _, pair := range pairs {
		key, value, ok := strings.Cut(pair, "=")
		pos, pok := sdvUint(key)
		_, vok := sdvInt(value)
		if !ok || !pok || !vok || pos <= previous {
			return false
		}
		previous = pos
	}
	return true
}

func (q sdvRequest) queryArgs(op string) ([]string, bool) {
	args := []string{op, "--store-fd", "3", "--manifest-sha256", q.manifest.value}
	switch op {
	case "capabilities", "plugins":
	case "record":
		p, ok := sdvUint(q.position.value)
		if !sdvPositive(q.sequence.value) || !ok || p > math.MaxInt64 {
			return nil, false
		}
		args = append(args, q.sequence.value, q.position.value)
	case "vector-search":
		switch q.metric.value {
		case "manhattan", "euclidean", "cosine", "normalized":
		default:
			return nil, false
		}
		limit, lok := sdvUint(q.limit.value)
		_, eok := sdvInt(q.exchange.value)
		if !eok || !sdvPositive(q.through.value) || !lok || limit == 0 || limit > 32 || !sdvVectorPoint(q.point.value) {
			return nil, false
		}
		args = append(args, q.metric.value, q.exchange.value, q.through.value, q.limit.value, q.point.value)
	case "lake-scan":
		first, fok := sdvUint(q.first.value)
		last, lok := sdvUint(q.last.value)
		if !fok || first == 0 || !lok || last < first || last-first >= 128 {
			return nil, false
		}
		args = append(args, q.first.value, q.last.value)
	default:
		return nil, false
	}
	return args, true
}

// One canonical, pinned grant. These are host-supplied expectations, never
// taken from a provider response. No role grants access to another role.
type sdvGrants struct {
	fileID, generation, root, vectors, version, lake, kind, plugins string
}

func parseSDVGrants(raw []byte, reference string) (sdvGrants, bool) {
	var g sdvGrants
	if len(raw) > 8192 || !sdvReference.MatchString(reference) || !bytes.HasSuffix(raw, []byte{'\n'}) {
		return g, false
	}
	lines := strings.Split(string(raw[:len(raw)-1]), "\n")
	if len(lines) < 3 || len(lines) > 6 || lines[0] != "protocol="+sdvQueryProtocol || lines[1] != "reference="+reference {
		return g, false
	}
	roles := []string{"records", "vectors", "lake", "plugins"}
	last := -1
	for _, line := range lines[2:] {
		name, value, ok := strings.Cut(line, "=")
		idx := slices.Index(roles, name)
		if !ok || idx <= last {
			return g, false
		}
		last = idx
		parts := strings.Split(value, ":")
		switch name {
		case "records":
			if len(parts) != 3 || !sdvPositive(parts[0]) || !sdvPositive(parts[1]) || !sdvDigest.MatchString(parts[2]) {
				return g, false
			}
			g.fileID, g.generation, g.root = parts[0], parts[1], parts[2]
		case "vectors":
			if !sdvDigest.MatchString(value) {
				return g, false
			}
			g.vectors = value
		case "lake":
			if len(parts) != 3 || !sdvPositive(parts[0]) || !sdvDigest.MatchString(parts[1]) || (parts[2] != "ticks" && parts[2] != "records") {
				return g, false
			}
			g.version, g.lake, g.kind = parts[0], parts[1], parts[2]
		case "plugins":
			if !sdvDigest.MatchString(value) {
				return g, false
			}
			g.plugins = value
		}
	}
	return g, true
}

func (g sdvGrants) allowed(op string) bool {
	switch op {
	case "capabilities":
		return true
	case "plugins":
		return g.plugins != ""
	case "record":
		return g.root != ""
	case "lake-scan":
		return g.lake != ""
	case "vector-search":
		return g.vectors != ""
	}
	return false
}

type sdvQueryResult struct {
	Protocol  string   `json:"protocol"`
	Reference string   `json:"reference"`
	Manifest  string   `json:"manifestSha256"`
	Operation string   `json:"operation"`
	Args      []string `json:"args"`
	Result    any      `json:"result"`
}
type sdvCapabilities struct {
	Operations []string `json:"operations"`
}
type sdvPlugins struct {
	Catalog    string `json:"catalogSha256"`
	Components []struct {
		Name     string `json:"name"`
		Revision string `json:"revision"`
	} `json:"components"`
}
type sdvRecord struct {
	FileID            string  `json:"fileId"`
	Generation        string  `json:"generation"`
	Root              string  `json:"rootBlake3"`
	Sequence          string  `json:"sequence"`
	Position          string  `json:"position"`
	Width             string  `json:"width"`
	State             string  `json:"state"`
	Value             *string `json:"valueHex"`
	Request           string  `json:"requestId"`
	ReceiptGeneration string  `json:"receiptGeneration"`
	First             string  `json:"firstSeq"`
	Last              string  `json:"lastSeq"`
	ReceiptRoot       string  `json:"receiptRootBlake3"`
}
type sdvVectors struct {
	Pin  string `json:"pin"`
	Hits []struct {
		First    string `json:"first"`
		Last     string `json:"last"`
		Distance string `json:"distance"`
	} `json:"hits"`
}
type sdvLake struct {
	Version string `json:"version"`
	Pin     string `json:"pin"`
	Kind    string `json:"kind"`
	Rows    []struct {
		Arrival string `json:"arrival"`
		Data    string `json:"dataHex"`
	} `json:"rows"`
}

// Never parse a quote numerically. Even the lexical spelling of signed zero
// matters. Bytes remain authoritative when the field cannot be rendered as text.
func sdvField(s string) ([]byte, bool) {
	if len(s) > 2*65536 || strings.ToLower(s) != s {
		return nil, false
	}
	buf, err := hex.DecodeString(s)
	return buf, err == nil
}

func (q sdvRequest) recordOK(g sdvGrants, r *sdvRecord) bool {
	seq, _ := sdvUint(q.sequence.value)
	pos, _ := sdvUint(q.position.value)
	gen, _ := sdvUint(g.generation)
	width, wok := sdvUint(r.Width)
	receipt, rok := sdvUint(r.ReceiptGeneration)
	first, fok := sdvUint(r.First)
	last, lok := sdvUint(r.Last)
	if r.FileID != g.fileID || r.Generation != g.generation || r.Root != g.root ||
		r.Sequence != q.sequence.value || r.Position != q.position.value ||
		!wok || width > math.MaxInt64 || pos > width ||
		!sdvPositive(r.Request) || !rok || receipt == 0 || receipt > gen ||
		!fok || first == 0 || first > seq || !lok || seq > last ||
		!sdvDigest.MatchString(r.ReceiptRoot) || (gen == receipt && r.ReceiptRoot != g.root) {
		return false
	}
	switch r.State {
	case "null":
		return pos > 0 && r.Value == nil
	case "empty":
		return pos > 0 && r.Value != nil && *r.Value == ""
	case "fix":
		return pos == 0 && width == 0 && r.Value != nil && *r.Value != ""
	case "value":
		return pos > 0 && r.Value != nil && *r.Value != ""
	}
	return false
}

func (r sdvPlugins) valid(g sdvGrants) bool {
	if r.Catalog != g.plugins || len(r.Components) > 128 || r.Components == nil {
		return false
	}
	seen := map[string]bool{}
	hash := sha256.New()
	for _, c := range r.Components {
		if !sdvComponentName.MatchString(c.Name) || !sdvRevision.MatchString(c.Revision) || seen[c.Name] {
			return false
		}
		seen[c.Name] = true
		fmt.Fprintf(hash, "%s\t%s\n", c.Name, c.Revision)
	}
	return hex.EncodeToString(hash.Sum(nil)) == g.plugins
}

func (q sdvRequest) lakeOK(g sdvGrants, r *sdvLake) bool {
	first, _ := sdvUint(q.first.value)
	last, _ := sdvUint(q.last.value)
	if r.Version != g.version || r.Pin != g.lake || r.Kind != g.kind || uint64(len(r.Rows)) != last-first+1 {
		return false
	}
	for i, v := range r.Rows {
		arrival, ok := sdvUint(v.Arrival)
		data, valid := sdvField(v.Data)
		if !ok || arrival != first+uint64(i) || !valid || len(data) == 0 {
			return false
		}
		if g.kind == "ticks" {
			fields := strings.Split(string(data), "\t")
			if len(fields) != 4 || !sdvPositive(fields[0]) {
				return false
			}
			for _, field := range fields[1:] {
				if _, ok := sdvInt(field); !ok {
					return false
				}
			}
		}
	}
	return true
}

func (q sdvRequest) validateQuery(g sdvGrants, args []string, raw []byte) (any, string) {
	const reject = "invalid_provider_result"
	var v sdvQueryResult
	switch args[0] {
	case "capabilities":
		v.Result = new(sdvCapabilities)
	case "plugins":
		v.Result = new(sdvPlugins)
	case "record":
		v.Result = new(sdvRecord)
	case "vector-search":
		v.Result = new(sdvVectors)
	case "lake-scan":
		v.Result = new(sdvLake)
	default:
		return nil, reject
	}
	if !g.allowed(args[0]) || json.Unmarshal(raw, &v) != nil || v.Protocol != sdvQueryProtocol || v.Reference != q.reference.value ||
		v.Manifest != q.manifest.value || v.Operation != args[0] || v.Args == nil || !slices.Equal(v.Args, args[5:]) {
		return nil, reject
	}
	// Require the native provider's one compact, typed object in field order.
	encoded, err := json.Marshal(v)
	if err != nil || !bytes.Equal(append(encoded, '\n'), raw) {
		return nil, reject
	}
	switch r := v.Result.(type) {
	case *sdvCapabilities:
		if len(r.Operations) == 0 || r.Operations[0] != "capabilities" {
			return nil, reject
		}
		last := -1
		for _, op := range r.Operations {
			idx := slices.Index(sdvQueryOps, op)
			if idx <= last || !g.allowed(op) {
				return nil, reject
			}
			last = idx
		}
	case *sdvPlugins:
		if !r.valid(g) {
			return nil, reject
		}
	case *sdvRecord:
		if !q.recordOK(g, r) {
			return nil, reject
		}
		var text *string
		if r.Value != nil {
			data, ok := sdvField(*r.Value)
			if !ok {
				return nil, reject
			}
			if utf8.Valid(data) {
				s := string(data)
				text = &s
			}
		}
		v.Result = struct {
			*sdvRecord
			Text *string `json:"valueText"`
		}{r, text}
	case *sdvVectors:
		through, _ := sdvUint(q.through.value)
		limit, _ := sdvUint(q.limit.value)
		if r.Pin != g.vectors || r.Hits == nil || uint64(len(r.Hits)) > limit {
			return nil, reject
		}
		for _, h := range r.Hits {
			first, fok := sdvUint(h.First)
			last, lok := sdvUint(h.Last)
			d, err := strconv.ParseFloat(h.Distance, 64)
			if !fok || first == 0 || !lok || first > last || last > through || !sdvDistance.MatchString(h.Distance) ||
				err != nil || math.IsNaN(d) || math.IsInf(d, 0) || d < 0 {
				return nil, reject
			}
		}
	case *sdvLake:
		if !q.lakeOK(g, r) {
			return nil, reject
		}
	default:
		return nil, reject
	}
	return v, ""
}
