// SPDX-License-Identifier: AGPL-3.0-only
package main

import (
	"crypto/sha256"
	"fmt"
	"os"
	"strconv"
	"strings"
	"testing"
)

func TestSDVGrantFraming(t *testing.T) {
	body := "protocol=" + sdvProtocol + "\nreference=live1\n"
	pin := fmt.Sprintf("%x", sha256.Sum256([]byte(body)))
	frame := fmt.Sprintf("advance live1 %s %d\n%s", pin, len(body), body)
	reader := strings.NewReader(frame + frame)
	var q sdvRequest
	next, wire, reason := q.readGrant(reader)
	if reason != "" || string(wire) != frame || next.reference.value != "live1" || next.manifest.value != pin || reader.Len() != len(frame) || q.reference.value != "" {
		t.Fatal("grant changed, prefetched or misbound")
	}
	for _, bad := range []string{"", "advance\n", strings.Repeat("a", 144), frame[:len(frame)-1],
		strings.Replace(frame, "live1", "../unsafe", 1), strings.Replace(frame, "advance ", "advance  ", 1),
		strings.Replace(frame, pin, strings.Repeat("0", 64), 1),
		"advance live1 " + pin + " 2049\n", "advance live1 " + pin + " 00\n"} {
		if _, _, reason := q.readGrant(strings.NewReader(bad)); reason == "" {
			t.Fatalf("accepted bad frame %q", bad)
		}
	}
}

func TestSDVFollowAuthority(t *testing.T) {
	var q sdvRequest
	q.provider.value = "/sdv-hivedb"
	pin := strings.Repeat("0", 64)
	q.providerHash.value, q.reader.value, q.manifest.value = pin, pin, pin
	q.reference.value = "live0"
	q.fd.value, q.manifestFD.value = "3", "4"
	for _, f := range []string{"", "0", "1", "2", "3", "4", "05", "2147483648"} {
		q.updatesFD.value = f
		if _, ok := q.args("follow"); ok {
			t.Fatal("invalid authorization descriptor", f)
		}
	}
	manifest, err := os.CreateTemp(t.TempDir(), "manifest")
	if err != nil {
		t.Fatal(err)
	}
	defer manifest.Close()
	read, write, err := os.Pipe()
	if err != nil {
		t.Fatal(err)
	}
	defer read.Close()
	defer write.Close()
	q.updatesFD.value = strconv.Itoa(int(read.Fd()))
	if other, reason := q.openUpdates(manifest, read); reason != "denied" {
		other.Close()
		t.Fatal("accepted query stream as grants")
	}
	shadow, err := os.Open(manifest.Name())
	if err != nil {
		t.Fatal(err)
	}
	defer shadow.Close()
	q.updatesFD.value = strconv.Itoa(int(shadow.Fd()))
	if other, reason := q.openUpdates(manifest, read); reason != "denied" {
		other.Close()
		t.Fatal("accepted manifest as grants")
	}
	q.updatesFD.value = strconv.Itoa(int(write.Fd()))
	if other, reason := q.openUpdates(manifest, read); reason != "denied" {
		other.Close()
		t.Fatal("accepted writable updates")
	}
}

func TestSDVFollowContinuity(t *testing.T) {
	initial := sdvHeader{Reference: "live0", Stream: "7", Epoch: "1", FileID: "42", Generation: "9", Rows: "5"}
	next := initial
	next.Reference, next.Generation, next.Rows = "live1", "10", "6"
	if !sdvExtends(&initial, &next) {
		t.Fatal("valid successor refused")
	}
	for _, change := range []func(*sdvHeader){
		func(h *sdvHeader) { h.Reference = "live0" }, func(h *sdvHeader) { h.Stream = "1" },
		func(h *sdvHeader) { h.Epoch = "2" }, func(h *sdvHeader) { h.FileID = "1" },
		func(h *sdvHeader) { h.Generation = "8" }, func(h *sdvHeader) { h.Generation = "9" }, func(h *sdvHeader) { h.Rows = "4" },
		func(h *sdvHeader) { h.Rows = "5" },
	} {
		bad := next
		change(&bad)
		if sdvExtends(&initial, &bad) {
			t.Fatal("invalid lineage accepted", bad)
		}
	}
}
