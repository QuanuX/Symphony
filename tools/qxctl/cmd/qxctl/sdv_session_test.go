// SPDX-License-Identifier: AGPL-3.0-only
package main

import (
	"bytes"
	"context"
	"io"
	"os/exec"
	"strings"
	"testing"
	"time"
)

func TestSDVSessionLine(t *testing.T) {
	var q sdvRequest
	q, ok := q.asOfLine([]byte("-9223372036854775808 18446744073709551615 18446744073709551615\n"))
	if !ok || !q.age.set || q.exchange.value != "-9223372036854775808" || q.through.value != "18446744073709551615" || q.age.value != "18446744073709551615" {
		t.Fatal("lost a 64-bit coordinate")
	}
	if unbounded, ok := q.asOfLine([]byte("0 0 -\n")); !ok || unbounded.age.set || unbounded.age.value != "" {
		t.Fatal("previous age leaked")
	}
	for _, bad := range []string{"", "0 0 -", "0 0 -\r\n", "0  0 -\n", "0 0 +1\n", "0 0 00\n", "0 0 - extra\n", "0 -1 -\n", "1 18446744073709551616 -\n", "-0 4 -\n", "-9223372036854775809 5 0\n", "0 0 -\n0 0 -\n", "snapshot.verify\n"} {
		if _, ok := q.asOfLine([]byte(bad)); ok {
			t.Fatalf("accepted %q", bad)
		}
	}
}

func TestSDVSessionFrames(t *testing.T) {
	for _, tail := range []string{"", "partial", strings.Repeat("x", 65) + "\n"} {
		lines := sdvLines(t.Context(), strings.NewReader("1 2 -\n"+tail), 64)
		if line := <-lines; string(line) != "1 2 -\n" {
			t.Fatal("first line changed")
		}
		if line, ok := <-lines; line != nil || ok != (tail != "") {
			t.Fatal("did not distinguish clean EOF and truncation")
		}
	}
}

func TestSDVSessionSlowConsumer(t *testing.T) {
	read, write := io.Pipe()
	defer read.Close()
	defer write.Close()
	ctx, cancel := context.WithTimeout(t.Context(), 10*time.Millisecond)
	defer cancel()
	if sdvWriteFrame(ctx, write, []byte("response\n")) || ctx.Err() == nil {
		t.Fatal("blocked stdout escaped the response deadline")
	}
}

func TestSDVSessionFailureReapsChild(t *testing.T) {
	for _, tc := range []struct{ script, reason string }{
		{`read header; echo '{"verified":false,"error":"corrupt"}'; exit 1`, "corrupt"},
		{`read header; echo '{"verified":false,"error":"secret"}'; exit 1`, "provider_failed"},
		{`read header; printf partial`, "provider_failed"},
		{`read header; echo '{"secret":true}'`, "invalid_provider_result"},
	} {
		ctx, cancel := context.WithTimeout(t.Context(), time.Second)
		child := exec.CommandContext(ctx, "/bin/sh", "-c", tc.script)
		var output bytes.Buffer
		got := (sdvRequest{}).serveSession(ctx, cancel, child, []byte("manifest\n"), strings.NewReader(""), &output, func() bool { return true }, nil)
		cancel()
		if got != tc.reason || output.Len() != 0 || child.ProcessState == nil {
			t.Fatalf("expected %s, got %s, reaped=%v", tc.reason, got, child.ProcessState != nil)
		}
	}
}
