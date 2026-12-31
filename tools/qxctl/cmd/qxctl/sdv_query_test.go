// SPDX-License-Identifier: AGPL-3.0-only
package main

import (
	"bytes"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"strings"
	"testing"
)

func TestSDVQueryArguments(t *testing.T) {
	var q sdvRequest
	q.metric.value, q.exchange.value, q.through.value, q.limit.value = "euclidean", "-123", "8", "32"
	for _, tc := range []struct {
		point string
		valid bool
	}{
		{"1=101,2=102", true}, {"1=-9223372036854775808", true}, {"1=1,1=1", false}, {"2=2,1=2", false}, {"0=1", false}, {"01=1", false}, {"1=0.1", false},
		{"1=1,", false}, {"1=9223372036854775808", false}, {"1=+10", false}, {"../../file", false}, {"", false},
	} {
		q.point.value = tc.point
		if _, ok := q.queryArgs("vector-search"); ok != tc.valid {
			t.Fatalf("unexpected point acceptance for %q", tc.point)
		}
	}
	for _, tc := range []struct {
		first, last string
		valid       bool
	}{
		{"1", "128", true}, {"1", "129", false}, {"2", "1", false}, {"0", "1", false}, {"18446744073709551615", "18446744073709551615", true},
	} {
		q.first.value, q.last.value = tc.first, tc.last
		if _, ok := q.queryArgs("lake-scan"); ok != tc.valid {
			t.Fatal(tc)
		}
	}
	if _, ok := q.queryArgs("append"); ok {
		t.Fatal("accepted write")
	}
}

func TestSDVQueryGrants(t *testing.T) {
	pin := strings.Repeat("f", 64)
	header := "protocol=hivedb.query/1\nreference=example\n"
	record := "records=1:2:" + pin + "\n"
	vectors := "vectors=" + pin + "\n"
	for _, extra := range []string{"", record + record, vectors + record, "records=01:2:" + pin + "\n", "unknown=1\n", "vectors=../file\n", "lake=2:" + pin + ":other\n", strings.TrimSuffix(record, "\n")} {
		if _, ok := parseSDVGrants([]byte(header+extra), "example"); ok {
			t.Errorf("admitted malformed grants %q", extra)
		}
	}
	g, ok := parseSDVGrants([]byte(header+record), "example")
	if !ok || !g.allowed("record") || !g.allowed("capabilities") || g.allowed("plugins") || g.allowed("vector-search") || g.allowed("lake-scan") {
		t.Fatal("role confusion")
	}
	if _, ok := parseSDVGrants([]byte(header+record), "different"); ok {
		t.Fatal("reference confusion")
	}
}

func TestSDVQueryResults(t *testing.T) {
	pin := strings.Repeat("f", 64)
	revision := strings.Repeat("0", 40)
	catalog := fmt.Sprintf("%x", sha256.Sum256([]byte("flatfile\t"+revision+"\n")))
	grants := []byte("protocol=hivedb.query/1\nreference=example\nrecords=1:2:" + pin + "\nvectors=" + pin + "\nlake=2:" + pin + ":ticks\nplugins=" + catalog + "\n")
	g, ok := parseSDVGrants(grants, "example")
	if !ok {
		t.Fatal("invalid fixture")
	}
	var q sdvRequest
	q.manifest.value = fmt.Sprintf("%x", sha256.Sum256(grants))
	q.reference.value = "example"
	q.sequence.value, q.position.value = "1", "2"
	q.first.value, q.last.value = "1", "1"
	q.metric.value, q.exchange.value, q.through.value, q.limit.value, q.point.value = "euclidean", "14", "5", "2", "1=101,2=102"

	check := func(op, body string, valid bool) []byte {
		t.Helper()
		args, ok := q.queryArgs(op)
		if !ok {
			t.Fatal("bad fixture", op)
		}
		raw, err := json.Marshal(sdvQueryResult{sdvQueryProtocol, "example", q.manifest.value, op, args[5:], json.RawMessage(body)})
		if err != nil {
			t.Fatal(err)
		}
		v, reason := q.validateQuery(g, args, append(raw, '\n'))
		if (reason == "") != valid {
			t.Fatalf("%s, valid=%t, reason=%q", op, valid, reason)
		}
		if valid {
			for _, malformed := range [][]byte{
				bytes.Replace(raw, []byte("{"), []byte(`{"extra":0,`), 1),
				bytes.Replace(raw, []byte("example"), []byte("other"), 1),
				bytes.Replace(raw, []byte("{"), []byte(`{"reference":"example",`), 1),
				bytes.Replace(raw, []byte(q.manifest.value), []byte(pin), 1),
				bytes.Replace(raw, []byte(`"args":[`), []byte(`"args":["bogus",`), 1),
			} {
				if _, reason := q.validateQuery(g, args, append(malformed, '\n')); reason == "" {
					t.Fatalf("%s accepted bad envelope", op)
				}
			}
		}
		result, _ := json.Marshal(v)
		return result
	}
	check("capabilities", `{"operations":["capabilities","record","vector-search","lake-scan","plugins"]}`, true)
	check("capabilities", `{"operations":["capabilities","plugins","record"]}`, false)
	check("capabilities", `{"operations":["capabilities","append"]}`, false)
	check("record", "null", false)
	plugins := fmt.Sprintf(`{"catalogSha256":"%s","components":[{"name":"flatfile","revision":"%s"}]}`, catalog, revision)
	check("plugins", plugins, true)
	check("plugins", strings.Replace(plugins, "flatfile", "different", 1), false)
	vector := fmt.Sprintf(`{"pin":"%s","hits":[{"first":"1","last":"2","distance":"1.5e-5"}]}`, pin)
	check("vector-search", vector, true)
	check("vector-search", strings.Replace(vector, "1.5e-5", "NaN", 1), false)
	check("vector-search", strings.Replace(vector, `"last":"2"`, `"last":"6"`, 1), false)
	lake := fmt.Sprintf(`{"version":"2","pin":"%s","kind":"ticks","rows":[{"arrival":"1","dataHex":"31093209330934"}]}`, pin)
	check("lake-scan", lake, true)
	check("lake-scan", strings.Replace(lake, "31093209330934", "ff", 1), false)
	check("lake-scan", strings.Replace(lake, `"arrival":"1"`, `"arrival":"2"`, 1), false)

	record := func(width, state, value string) string {
		return fmt.Sprintf(`{"fileId":"1","generation":"2","rootBlake3":"%s","sequence":"1","position":"%s","width":"%s","state":"%s","valueHex":%s,"requestId":"55","receiptGeneration":"2","firstSeq":"1","lastSeq":"5","receiptRootBlake3":"%s"}`, pin, q.position.value, width, state, value, pin)
	}
	for _, s := range []string{"100.005700", "100.005700031", "100.0057", "+000.0004000", "-0.0000"} {
		out := check("record", record("2", "value", `"`+hex.EncodeToString([]byte(s))+`"`), true)
		if !bytes.Contains(out, []byte(`"valueText":"`+s+`"`)) {
			t.Fatalf("changed quote %s", s)
		}
	}
	check("record", record("2", "empty", `""`), true)
	check("record", record("2", "null", "null"), true)
	check("record", record("2", "value", `"ff"`), true)
	check("record", record("2", "null", `""`), false)
	check("record", record("2", "value", `"0F"`), false)
	check("record", record("2", "value", `""`), false)
	check("record", record("1", "value", `"30"`), false)
	check("record", record("2", "fix", `"31"`), false)
	check("record", strings.Replace(record("2", "null", "null"), `"firstSeq":"1"`, `"firstSeq":"2"`, 1), false)
	q.position.value = "0"
	check("record", record("0", "fix", `"3801"`), true)
	check("record", record("0", "empty", `""`), false)
}
