package main

import (
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func TestLocalEvidenceCannotCloseLiveGate(t *testing.T) {
	dir := t.TempDir()
	raw := []byte(`{"Action":"start","Package":"p"}
{"Action":"run","Package":"p","Test":"TestOne"}
{"Action":"pass","Package":"p","Test":"TestOne"}
{"Action":"pass","Package":"p"}`)
	os.WriteFile(filepath.Join(dir, "go.jsonl"), raw, 0600)
	h := sha256.Sum256(raw)
	m := manifest{Version: 1, Suites: []suite{{ID: "go", Format: "go-json", Required: []string{"TestOne"}}}, Open: []string{"LIVE-01"}}
	in := selection{Revision: strings.Repeat("a", 40), Platform: "darwin-amd64", Artifacts: []artifact{{Suite: "go", Path: "go.jsonl", SHA256: hex.EncodeToString(h[:])}}}
	r, e := evaluate(m, in, dir)
	if e != nil || r.Local != "passed" || r.Milestone != "open" || r.Live != "not_evaluated" {
		t.Fatal(r, e)
	}
	in.Artifacts[0].SHA256 = strings.Repeat("0", 64)
	if _, e = evaluate(m, in, dir); e == nil {
		t.Fatal("tampered evidence accepted")
	}
	in.Artifacts = nil
	r, e = evaluate(m, in, dir)
	if e != nil || r.Local != "incomplete" {
		t.Fatal(r, e)
	}
}
func TestMissingSkippedFailedAndTruncatedCoverage(t *testing.T) {
	s := suite{ID: "native", Format: "ctest-junit", Required: []string{"one", "two"}}
	for _, tc := range []struct{ body, want string }{{`<testsuite><testcase name="one" status="run"/></testsuite>`, "incomplete"}, {`<testsuite><testcase name="one" status="run"/><testcase name="two" status="notrun"><skipped/></testcase></testsuite>`, "incomplete"}, {`<testsuite><testcase name="one" status="run"><failure/></testcase><testcase name="two" status="run"/></testsuite>`, "failed"}} {
		r, e := parseSuite(s, []byte(tc.body))
		if e != nil || r.Status != tc.want {
			t.Fatal(r, e)
		}
	}
	for _, raw := range []string{``, `{"Action":"start","Package":"p"}`, `{"Action":"pass","Package":"p"}`, `{"Action":"start","Package":"p"}` + "\n" + `garbage`} {
		if _, e := parseSuite(suite{Format: "go-json"}, []byte(raw)); e == nil {
			t.Fatal("invalid Go stream accepted", raw)
		}
	}
}
func TestEvidenceEscapeAndSymlinkRefused(t *testing.T) {
	dir := t.TempDir()
	os.WriteFile(filepath.Join(dir, "real"), []byte("x"), 0600)
	os.Symlink(filepath.Join(dir, "real"), filepath.Join(dir, "link"))
	for _, p := range []string{"../outside", filepath.Join(dir, "real"), "link"} {
		if _, e := evidence(dir, p); e == nil {
			t.Fatal("unsafe path accepted", p)
		}
	}
}
func TestDuplicateAndUnknownSuiteRefused(t *testing.T) {
	m := manifest{Version: 1, Suites: []suite{{ID: "one", Format: "go-json", Required: []string{"TestOne"}}}, Open: []string{"LIVE-01"}}
	in := selection{Revision: strings.Repeat("a", 40), Platform: "linux-amd64", Artifacts: []artifact{{Suite: "unknown"}}}
	if _, e := evaluate(m, in, t.TempDir()); e == nil {
		t.Fatal("unknown suite accepted")
	}
	in.Artifacts = []artifact{{Suite: "one"}, {Suite: "one"}}
	if _, e := evaluate(m, in, t.TempDir()); e == nil {
		t.Fatal("duplicate suite accepted")
	}
}

func TestInventoryAndSupportMatrixMatchOwner(t *testing.T) {
	var m manifest
	raw, err := os.ReadFile("manifest.json")
	if err != nil {
		t.Fatal(err)
	}
	if err = strict(raw, &m); err != nil || len(m.Suites) != 7 {
		t.Fatal(m, err)
	}
	raw, err = os.ReadFile("../../knowledge/sov/cloudflare/owner.json")
	if err != nil {
		t.Fatal(err)
	}
	digest := sha256.Sum256(raw)
	var owner struct {
		Profiles []struct {
			Operation string `json:"operation"`
		} `json:"resource_profiles"`
	}
	if err = json.Unmarshal(raw, &owner); err != nil {
		t.Fatal(err)
	}
	raw, err = os.ReadFile("support-matrix.json")
	if err != nil {
		t.Fatal(err)
	}
	var matrix struct {
		Owner    string `json:"owner_sha256"`
		Profiles []struct {
			Operation string `json:"operation"`
			Live      string `json:"live"`
		} `json:"resource_operations"`
		Mandatory []struct {
			ID string `json:"id"`
		} `json:"mandatory_requirements"`
	}
	if err = json.Unmarshal(raw, &matrix); err != nil {
		t.Fatal(err)
	}
	if matrix.Owner != hex.EncodeToString(digest[:]) || len(matrix.Profiles) != len(owner.Profiles) || len(matrix.Mandatory) != 7 {
		t.Fatal("support matrix drift")
	}
	seen := map[string]bool{}
	for _, p := range matrix.Profiles {
		if seen[p.Operation] || p.Live != "unqualified" {
			t.Fatal("invalid qualification", p)
		}
		seen[p.Operation] = true
	}
	for _, p := range owner.Profiles {
		if !seen[p.Operation] {
			t.Fatal("omitted operation", p.Operation)
		}
	}
	for i, p := range matrix.Mandatory {
		if p.ID != fmt.Sprintf("M1-%02d", i+1) {
			t.Fatal("mandatory requirement omitted")
		}
	}
}

// The upstream miniflare descriptor retains its original dependency. Check the
// package that npm actually resolves, including any nested copies.
func TestCloudflareBundleWebSocketClosure(t *testing.T) {
	root := filepath.Join("..", "..", "knowledge", "sov", "cloudflare")
	load := func(name string, out any) string {
		t.Helper()
		b, err := os.ReadFile(filepath.Join(root, name))
		if err != nil {
			t.Fatal(err)
		}
		if err = json.Unmarshal(b, out); err != nil {
			t.Fatal(err)
		}
		return fmt.Sprintf("%x", sha256.Sum256(b))
	}
	var pkg struct {
		Dependencies map[string]string
		Overrides    map[string]map[string]string
	}
	var lock struct {
		Packages map[string]struct{ Version, Integrity string }
	}
	var manifest struct {
		CF struct {
			Version, Integrity string
			Lock               string `json:"lock_digest"`
		}
		Update struct {
			Package string `json:"package_sha256"`
		} `json:"security_update"`
		Bundle string `json:"toolchain_bundle_digest"`
	}
	var owner struct {
		Offline  []string `json:"qualified_offline_toolchains"`
		Resource []string `json:"qualified_resource_toolchains"`
	}
	load("c0/manifest.json", &manifest)
	load("owner.json", &owner)
	if load("c0/package.json", &pkg) != manifest.Update.Package ||
		"sha256:"+load("c0/package-lock.json", &lock) != manifest.CF.Lock {
		t.Fatal("dependency files do not match C0 manifest")
	}
	cf := lock.Packages["node_modules/cf"]
	if cf.Version != "1.0.0-beta.28" || pkg.Dependencies["cf"] != cf.Version || cf.Version != manifest.CF.Version || cf.Integrity != manifest.CF.Integrity {
		t.Fatal("selected cf package changed")
	}
	const patched = "8.23.4"
	if pkg.Overrides["miniflare"]["ws"] != patched {
		t.Fatal("missing exact ws override")
	}
	copies := 0
	for p, info := range lock.Packages {
		if strings.HasSuffix("/"+p, "/node_modules/ws") {
			copies++
			if info.Version != patched || !strings.HasPrefix(info.Integrity, "sha512-") {
				t.Fatalf("unreviewed ws package at %s", p)
			}
		}
	}
	if copies == 0 {
		t.Fatal("no resolved ws dependency")
	}
	for _, ids := range [][]string{owner.Offline, owner.Resource} {
		if len(ids) != 1 || len(manifest.Bundle) != 71 || ids[0] != manifest.Bundle {
			t.Fatal("requalify the selected C0 bundle for both adapter paths")
		}
	}
}
