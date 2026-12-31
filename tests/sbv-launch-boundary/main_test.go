package main

import (
	"reflect"
	"strings"
	"testing"
)

func TestTypedResultComparisonPreservesLargeIntegers(t *testing.T) {
	a := decode([]byte(`{"integer":9007199254740993,"rational":{"numerator":"7","denominator":"13"},"unavailable":null}`))
	b := decode([]byte(`{"integer":9007199254740992,"rational":{"numerator":"7","denominator":"13"},"unavailable":null}`))
	if reflect.DeepEqual(a, b) {
		t.Fatal("rounded authoritative integer")
	}
	if !reflect.DeepEqual(a, copyObject(a)) {
		t.Fatal("copy changed typed result")
	}
}
func TestJobRequestDoesNotMutateAddress(t *testing.T) {
	a := object{"directory": "/private/job", "expected_generation": "0"}
	r := jobRequest("job_reconcile", a)
	if len(a) != 2 || r["protocol"] != "symphony.sbv.job-reconcile-input.v1" {
		t.Fatal("request alias")
	}
}

func TestSDVReportRequiresExactPrefix(t *testing.T) {
	const pinned = "5713e6d063a7c899cd2cf8a0d3b1da3ea9186e91cda9da33e96d667ddc709f12"
	r := decode([]byte(`{"format_version":1,"read_route":"standby","captured_events":16,"known_through":15,"delivered_events":15,"rejected_future_reads":15,"output_bytes":1200}`))
	r["source_sha256"] = pinned
	for i, k := range []string{"metadata_root", "event_root", "cut_sha256", "expanded_cut_sha256"} {
		r[k] = strings.Repeat(string(rune('a'+i)), 64)
	}
	if !validSDVReport(r, pinned) {
		t.Fatal("valid evidence rejected")
	}
	for key, value := range (object{"read_route": "primary", "source_sha256": r["event_root"], "expanded_cut_sha256": r["cut_sha256"], "delivered_events": 16, "known_through": 16, "rejected_future_reads": 0, "metadata_root": r["event_root"], "cut_sha256": "bad"}) {
		bad := copyObject(r)
		bad[key] = value
		if validSDVReport(copyObject(bad), pinned) {
			t.Fatalf("accepted bad %s", key)
		}
	}
}
