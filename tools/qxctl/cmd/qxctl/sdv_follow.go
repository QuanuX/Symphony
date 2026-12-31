// SPDX-License-Identifier: AGPL-3.0-only
package main

import (
	"context"
	"crypto/sha256"
	"fmt"
	"io"
	"os"
	"strconv"
	"strings"
	"time"

	"golang.org/x/sys/unix"
)

// The host authenticates grants before placing them on this channel.
// A different descriptor number alone does not separate a duplicated pipe.
func (q sdvRequest) openUpdates(manifest *os.File, input io.Reader) (*os.File, string) {
	fd, _ := strconv.Atoi(q.updatesFD.value)
	flags, err := unix.FcntlInt(uintptr(fd), unix.F_GETFL, 0)
	if err != nil || flags&unix.O_ACCMODE != unix.O_RDONLY {
		return nil, "denied"
	}
	dup, err := unix.FcntlInt(uintptr(fd), unix.F_DUPFD_CLOEXEC, 3)
	if err != nil {
		return nil, "denied"
	}
	updates := os.NewFile(uintptr(dup), "sdv-updates")
	info, err := updates.Stat()
	if err != nil || (!info.Mode().IsRegular() && info.Mode()&os.ModeNamedPipe == 0) {
		updates.Close()
		return nil, "denied"
	}
	stdin, ok := input.(*os.File)
	if !ok {
		updates.Close()
		return nil, "denied"
	}
	for _, other := range []*os.File{manifest, stdin} {
		peer, err := other.Stat()
		if err != nil || os.SameFile(info, peer) {
			updates.Close()
			return nil, "denied"
		}
	}
	// The native process receives only the single grant being applied.
	unix.CloseOnExec(fd)
	return updates, ""
}

// Read exactly one authorization at the barrier. In particular a buffered
// reader must not consume the next grant from a shared open file description.
func (q sdvRequest) readGrant(input io.Reader) (sdvRequest, []byte, string) {
	var header [143]byte // "advance " + 64 + SP + 64 + SP + 4 + LF
	for i := range header {
		if _, err := io.ReadFull(input, header[i:i+1]); err != nil {
			return q, nil, "invalid_input"
		}
		if header[i] != '\n' {
			continue
		}
		fields := strings.Split(string(header[:i]), " ")
		if len(fields) != 4 || fields[0] != "advance" || !sdvReference.MatchString(fields[1]) || !sdvDigest.MatchString(fields[2]) {
			return q, nil, "invalid_input"
		}
		length, ok := sdvUint(fields[3])
		if !ok || length == 0 || length > 2048 {
			return q, nil, "invalid_input"
		}
		body := make([]byte, length)
		if _, err := io.ReadFull(input, body); err != nil {
			return q, nil, "invalid_input"
		}
		if fmt.Sprintf("%x", sha256.Sum256(body)) != fields[2] {
			return q, nil, "manifest_mismatch"
		}
		q.reference.value, q.manifest.value = fields[1], fields[2]
		return q, append(header[:i+1], body...), ""
	}
	return q, nil, "invalid_input"
}

func (q sdvRequest) nextGrant(ctx context.Context, input io.Reader) (sdvRequest, []byte, string) {
	type grant struct {
		request sdvRequest
		wire    []byte
		reason  string
	}
	done := make(chan grant, 1)
	go func() {
		request, wire, reason := q.readGrant(input)
		done <- grant{request, wire, reason}
	}()
	deadline, cancel := context.WithTimeout(ctx, 5*time.Second)
	defer cancel()
	select {
	case <-deadline.Done():
		return q, nil, "deadline_exceeded"
	case result := <-done:
		return result.request, result.wire, result.reason
	}
}

// Each validated response reconstructs the exact host-pinned manifest.
// Check continuity again here. The native provider additionally compares
// every prior row and receipt before reporting a successful transition.
func sdvExtends(prior, next *sdvHeader) bool {
	if prior == nil || next == nil || prior.Reference == next.Reference || prior.Stream != next.Stream ||
		prior.Epoch != next.Epoch || prior.FileID != next.FileID {
		return false
	}
	oldGen, _ := sdvUint(prior.Generation)
	newGen, _ := sdvUint(next.Generation)
	oldRows, _ := sdvUint(prior.Rows)
	newRows, _ := sdvUint(next.Rows)
	return newGen > oldGen && newRows > oldRows
}
