// SPDX-License-Identifier: AGPL-3.0-only
package main

import (
	"bufio"
	"bytes"
	"context"
	"fmt"
	"io"
	"os"
	"os/exec"
	"strconv"
	"strings"
	"time"

	"golang.org/x/sys/unix"
)

func (q sdvRequest) openManifest() (*os.File, string) {
	fd, _ := strconv.Atoi(q.manifestFD.value)
	copyFD, err := unix.FcntlInt(uintptr(fd), unix.F_DUPFD_CLOEXEC, 3)
	if err != nil {
		return nil, "denied"
	}
	f := os.NewFile(uintptr(copyFD), "sdv-manifest")
	info, err := f.Stat()
	if err != nil || !info.Mode().IsRegular() {
		f.Close()
		return nil, "denied"
	}
	unix.CloseOnExec(fd)
	return f, ""
}

// Only EXCHANGE KNOWN AGE LF is admitted. '-' omits the age. Never inherit
// an earlier request's limit and never interpret a line as argv.
func (q sdvRequest) asOfLine(raw []byte) (sdvRequest, bool) {
	if len(raw) == 0 || len(raw) > 64 || raw[len(raw)-1] != '\n' {
		return q, false
	}
	exchange, rest, ok := strings.Cut(string(raw[:len(raw)-1]), " ")
	if !ok {
		return q, false
	}
	through, age, ok := strings.Cut(rest, " ")
	if !ok {
		return q, false
	}
	if _, ok := sdvInt(exchange); !ok {
		return q, false
	}
	if _, ok := sdvUint(through); !ok {
		return q, false
	}
	q.exchange.value, q.through.value = exchange, through
	q.age = sdvFlag{}
	if age != "-" {
		if _, ok := sdvUint(age); !ok {
			return q, false
		}
		q.age = sdvFlag{value: age, set: true}
	}
	return q, true
}

// An unbuffered channel gives the session a cancellation point even while
// waiting on an idle caller. A nil frame means oversize, truncation or I/O
// error. Clean EOF closes the channel without delivering another frame.
func sdvLines(ctx context.Context, input io.Reader, limit int) <-chan []byte {
	lines := make(chan []byte)
	go func() {
		defer close(lines)
		reader := bufio.NewReaderSize(input, limit)
		for {
			line, err := reader.ReadSlice('\n')
			if err == io.EOF && len(line) == 0 {
				return
			}
			if err != nil || len(line) > limit {
				line = nil
			}
			select {
			case lines <- bytes.Clone(line):
			case <-ctx.Done():
				return
			}
			if line == nil {
				return
			}
		}
	}()
	return lines
}

// A caller may stop draining its pipe. Inherited descriptors need not
// support SetWriteDeadline. Let the CLI reap the child and exit on time
// even when the OS has blocked the single outstanding stdout write.
func sdvWriteFrame(ctx context.Context, output io.Writer, line []byte) bool {
	done := make(chan bool, 1)
	go func() {
		n, err := output.Write(line)
		done <- err == nil && n == len(line)
	}()
	select {
	case <-ctx.Done():
		return false
	case ok := <-done:
		return ok
	}
}

func (q sdvRequest) serveSession(ctx context.Context, cancel context.CancelFunc, cmd *exec.Cmd,
	manifest []byte, input io.Reader, output io.Writer, sameInstall func() bool, updates *os.File) (reason string) {
	in, err := cmd.StdinPipe()
	if err != nil {
		return "provider_failed"
	}
	defer in.Close()
	out, err := cmd.StdoutPipe()
	if err != nil {
		return "provider_failed"
	}
	defer out.Close()
	if cmd.Start() != nil {
		return "provider_failed"
	}
	// There is exactly one Wait for every successful Start. Cancellation kills
	// the child on any refusal, including malformed caller input.
	defer func() {
		timer := time.AfterFunc(5*time.Second, cancel)
		defer timer.Stop()
		if reason != "" {
			cancel()
		}
		if err := cmd.Wait(); reason == "" && err != nil {
			reason = "provider_failed"
		}
	}()

	replies := sdvLines(ctx, out, 4096)
	var active *sdvHeader
	exchange := func(request sdvRequest, op string, line []byte) string {
		timer := time.AfterFunc(5*time.Second, cancel)
		defer timer.Stop()
		if _, err := in.Write(line); err != nil {
			return "provider_failed"
		}
		select {
		case <-ctx.Done():
			return "deadline_exceeded"
		case reply, ok := <-replies:
			if !ok || reply == nil {
				return "provider_failed"
			}
			if bytes.HasPrefix(reply, []byte(`{"verified":false,`)) {
				return sdvReason(reply)
			}
			result, reason := request.validate(op, reply)
			if reason != "" {
				return reason
			}
			if next, ok := result.(*sdvHeader); ok {
				if op == "snapshot.advance" && !sdvExtends(active, next) {
					return "lineage_mismatch"
				}
				active = next
			}
			if !sameInstall() {
				return "provider_mismatch"
			}
			// validate checked that these exact bytes are the canonical response.
			if !sdvWriteFrame(ctx, output, reply) {
				return "output_failed"
			}
			return ""
		}
	}
	header := append(fmt.Appendf(nil, "%d\n", len(manifest)), manifest...)
	open := "snapshot.session"
	if updates != nil {
		open = "snapshot.follow"
	}
	if reason := exchange(q, open, header); reason != "" {
		return reason
	}
	requests := sdvLines(ctx, input, 64)
	seen := map[string]bool{q.reference.value: true}
	count := 0
	for {
		select {
		case <-ctx.Done():
			return "deadline_exceeded"
		case <-replies:
			return "provider_failed" // unsolicited reply or premature EOF
		case line, ok := <-requests:
			if !ok {
				timer := time.AfterFunc(5*time.Second, cancel)
				defer timer.Stop()
				if err := in.Close(); err != nil {
					return "provider_failed"
				}
				select {
				case <-ctx.Done():
					return "deadline_exceeded"
				case _, extra := <-replies:
					if extra {
						return "provider_failed"
					}
					return ""
				}
			}
			if updates != nil && bytes.Equal(line, []byte("advance\n")) {
				// One initial capture and at most 32 host-authorized handoffs.
				if len(seen) >= 33 {
					return "capacity"
				}
				next, wire, reason := q.nextGrant(ctx, updates)
				if reason != "" {
					return reason
				}
				if seen[next.reference.value] {
					return "lineage_mismatch"
				}
				if reason := exchange(next, "snapshot.advance", wire); reason != "" {
					return reason
				}
				q, count = next, 0
				seen[q.reference.value] = true
				continue
			}
			if count >= 4096 {
				return "capacity"
			}
			query, ok := q.asOfLine(line)
			if !ok {
				return "invalid_input"
			}
			if reason := exchange(query, "snapshot.as-of", line); reason != "" {
				return reason
			}
			count++
		}
	}
}
