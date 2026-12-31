// SPDX-License-Identifier: AGPL-3.0-only
package main

import (
	"bytes"
	"crypto/sha256"
	"encoding/json"
	"fmt"
	"reflect"
	"strings"
	"testing"

	"github.com/QuanuX/Symphony/tools/qxctl/internal/commandregistry"
)

func BenchmarkSDVRoot(b *testing.B) {
	b.ReportAllocs()
	for b.Loop() {
		if _, err := newRootCommand(); err != nil {
			b.Fatal(err)
		}
	}
}

func BenchmarkSDVValidation(b *testing.B) {
	root, err := newRootCommand()
	if err != nil {
		b.Fatal(err)
	}
	b.ReportAllocs()
	for b.Loop() {
		if err := commandregistry.Validate(root); err != nil {
			b.Fatal(err)
		}
	}
}

func TestSDVRegistry(t *testing.T) {
	if !knownTopLevel("sdv") {
		t.Fatal("SDV missing from qxctl dispatch")
	}
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	original, err := readExpectedRegistry("../../COMMANDS.json")
	if err != nil {
		t.Fatal(err)
	}
	observed, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	expected := map[string]string{"inspect": "inspect", "verify": "validate", "receipt": "query", "as-of": "query", "session": "query", "follow": "query", "scan": "query",
		"plugins": "inspect", "capabilities": "inspect", "record": "query", "vector-search": "query", "lake-scan": "query"}
	if len(observed.Commands) != 525+len(expected) {
		t.Fatal("unexpected command count")
	}
	var old []commandregistry.CommandRecord
	for _, c := range observed.Commands {
		leaf, sdv := strings.CutPrefix(c.CommandID, "qxcmd:symphony:sdv.hive.")
		if !sdv {
			old = append(old, c)
			continue
		}
		family := "snapshot"
		if sdvQueryLeaf(leaf) {
			family = "query"
		}
		if !c.JSONOutput || !c.Noninteractive || c.Mutability != "read_only" || c.AuthorityMode != "none" || c.TargetScope != "local" ||
			len(c.FeatureBindings) != 1 || c.FeatureBindings[0].Interaction != expected[leaf] || c.Status != "experimental" ||
			len(c.BackendOperationIDs) != 1 || c.BackendOperationIDs[0] != "engop:symphony:sdv-hivedb."+family+"."+leaf {
			t.Fatalf("unexpected SDV command %#v", c)
		}
		delete(expected, leaf)
	}
	// The pinned export starts with the base table. A registered Symphony
	// checkout already contains the extended table and requires exact parity.
	if len(original.Commands) != 525 {
		old = observed.Commands
	}
	if len(expected) != 0 || !reflect.DeepEqual(original.Commands, old) {
		t.Fatal("original or extended command registry changed")
	}
}

func TestSDVDiagnostics(t *testing.T) {
	var b sdvOutput
	if _, err := b.Write(make([]byte, 4096)); err != nil {
		t.Fatal(err)
	}
	if _, err := b.Write([]byte{0}); err == nil || len(b.data) != 4096 {
		t.Fatal("accepted oversized output")
	}
	failure := "{\"verified\":false,\"error\":\"%s\"}\n"
	if sdvReason([]byte(fmt.Sprintf(failure, "corrupt"))) != "corrupt" ||
		sdvReason([]byte(fmt.Sprintf(failure, "secret"))) != "provider_failed" ||
		sdvReason([]byte(fmt.Sprintf(failure, "busy")+"extra")) != "provider_failed" {
		t.Fatal("untrusted diagnostic escaped")
	}
}

func TestSDVStrictResponse(t *testing.T) {
	digest := strings.Repeat("0", 64)
	manifest := fmt.Sprintf("protocol=%s\nreference=ticks\nrole=hivedb.d02.ticks\nstream=7\nepoch=1\nfile_id=42\ngeneration=1\nbytes=65536\nrows=1\nimage_sha256=%s\nroot_blake3=%s\nlogical_blake3=%s\n", sdvProtocol, digest, digest, digest)
	var q sdvRequest
	q.reference.value = "ticks"
	q.reader.value = digest
	q.manifest.value = fmt.Sprintf("%x", sha256.Sum256([]byte(manifest)))
	q.through.value = "1"
	q.exchange.value = "9223372036854775807"
	q.age = sdvFlag{set: true, value: "18446744073709551615"}
	h := sdvHeader{Verified: true, Operation: "snapshot.as-of", Protocol: sdvProtocol, Provider: "sdv-hivedb", ProviderVersion: "0.2.0",
		ReaderVersion: "0.1.0", ReaderSHA256: digest, Reference: "ticks", ManifestSHA256: q.manifest.value, Role: "hivedb.d02.ticks",
		Stream: "7", Epoch: "1", FileID: "42", Generation: "1", Bytes: "65536", Rows: "1", ImageSHA256: digest, RootBLAKE3: digest, LogicalBLAKE3: digest, First: "1", Last: "1"}
	r := sdvAsOfResult{h, q.exchange.value, q.through.value, q.age.value, &sdvRow{"1", "-1", "-9223372036854775808", "9223372036854775807"}}
	b, err := json.Marshal(r)
	if err != nil {
		t.Fatal(err)
	}
	b = append(b, '\n')
	if _, reason := q.validate(h.Operation, b); reason != "" {
		t.Fatal(reason)
	}
	for _, bad := range [][2]string{
		{"{", "{\"verified\":true,"}, {"{", "{\"extra\":1,"}, {"true", "false"}, {"snapshot.as-of", "snapshot.verify"},
		{"sdv-hivedb", "SDV"}, {"0.2.0", "0.2.1"}, {"ticks", "other"}, {`"42"`, `"43"`},
		{`"arrival_seq":"1"`, `"arrival_seq":"2"`}, {"-9223372036854775808", "-9223372036854775809"},
		{`"ingress_ns":"-1"`, `"ingress_ns":-1`}, {`"ingress_ns":"-1"`, `"ingress_ns":"-0"`}, {"\n", "\n{}\n"},
	} {
		raw := bytes.Replace(b, []byte(bad[0]), []byte(bad[1]), 1)
		if _, reason := q.validate(h.Operation, raw); reason == "" {
			t.Fatalf("accepted %q", bad)
		}
	}
	q.age.value = "18446744073709551614"
	r.Age = q.age.value
	b, _ = json.Marshal(r)
	if _, reason := q.validate(h.Operation, append(b, '\n')); reason == "" {
		t.Fatal("accepted stale signed timestamp")
	}
}
