package main

import (
	"bytes"
	"os"
	"path/filepath"
	"strings"
	"testing"

	"github.com/QuanuX/Symphony/tools/qxctl/internal/commandregistry"
	"github.com/QuanuX/Symphony/tools/qxctl/internal/modules"
)

const commandManifestTestDigest = "sha256:aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"

func TestCommandRegistryCobraParityAndStableIdentity(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.Build(root, commandregistry.Identity{
		ClientVersion: "test", ExecutableDigest: commandManifestTestDigest,
	})
	if err != nil {
		t.Fatal(err)
	}
	if len(manifest.Commands) != 537 {
		t.Fatalf("registered command count = %d, want 537", len(manifest.Commands))
	}
	seen := make(map[string]*string, len(manifest.Commands))
	for _, command := range manifest.Commands {
		if prior, exists := seen[command.CommandID]; exists {
			t.Fatalf("duplicate command ID %s for %v and %v", command.CommandID, prior, command.Grammar)
		}
		seen[command.CommandID] = command.Grammar
		if !command.Noninteractive {
			t.Fatalf("command is not noninteractive = %#v", command)
		}
		if command.CommandID != "qxcmd:symphony:stav.append" && command.Visibility != "public" {
			t.Fatalf("unexpected hidden command posture = %#v", command)
		}
	}
	for _, required := range []string{
		"qxcmd:symphony:version",
		"qxcmd:symphony:sdv.hive.record",
		"qxcmd:symphony:sdv.hive.scan",
		"qxcmd:symphony:sov.remote.ssh-endpoint",
		"qxcmd:symphony:sov.remote.ssh-invoke",
		"qxcmd:symphony:commands.manifest",
		"qxcmd:symphony:sbv.account.simulate",
		"qxcmd:symphony:sbv.bundle.import",
		"qxcmd:symphony:sbv.bundle.inspect",
		"qxcmd:symphony:sbv.bundle.query",
		"qxcmd:symphony:sbv.bundle.verify",
		"qxcmd:symphony:sbv.bundle.export",

		"qxcmd:symphony:shv.profile.inspect",
		"qxcmd:symphony:shv.profile.compile",
		"qxcmd:symphony:shv.profile.schema",
		"qxcmd:symphony:shv.profile.template",
		"qxcmd:symphony:shv.mapping.diagnose",
		"qxcmd:symphony:shv.mapping.diagnose-source",
		"qxcmd:symphony:shv.references.analyze",
		"qxcmd:symphony:shv.universe.build",
		"qxcmd:symphony:shv.universe.bind",
		"qxcmd:symphony:inventory",
		"qxcmd:symphony:modules",
		"qxcmd:symphony:ssfv.check",
		"qxcmd:symphony:ssfv.administration-check",
		"qxcmd:symphony:knowledge.lifecycle.apply",
		"qxcmd:symphony:knowledge.invariant.status",
		"qxcmd:symphony:knowledge.invariant.list",
		"qxcmd:symphony:knowledge.invariant.show",
		"qxcmd:symphony:knowledge.invariant.check",
		"qxcmd:symphony:ssiag.enrollment.apply",
		"qxcmd:symphony:ssiag.provider.show",
		"qxcmd:symphony:ssiag.provider.verify",
		"qxcmd:symphony:ssiag.provider.installations",
		"qxcmd:symphony:ssiag.provider.binding.status",
		"qxcmd:symphony:ssiag.provider.binding.plan",
		"qxcmd:symphony:ssiag.provider.binding.apply",
		"qxcmd:symphony:ssiag.provider.binding.apply-status",
		"qxcmd:symphony:ssiag.provider.binding.recover",
		"qxcmd:symphony:ssiag.supervisor.recover",
		"qxcmd:symphony:stav.enrollment.plan",
		"qxcmd:symphony:stav.accordare-grant.install",
		"qxcmd:symphony:stav.accordare-grant.remove",
		"qxcmd:symphony:stav.accordare.status",
		"qxcmd:symphony:stav.accordare.reconcile",
		"qxcmd:symphony:stav.supervisor.status",
		"qxcmd:symphony:validate.warning.sync",
		"qxcmd:symphony:validate.warning.accept",
		"qxcmd:symphony:validate.warning.show",
		"qxcmd:symphony:validate.root-summary",
		"qxcmd:symphony:sav.current",
		"qxcmd:symphony:sav.evaluate",
		"qxcmd:symphony:sav.named-version.propose",
		"qxcmd:symphony:sav.named-version.seal",
		"qxcmd:symphony:sav.named-version.alias",
		"qxcmd:symphony:sav.named-version.lookup",
		"qxcmd:symphony:sav.named-version.status",
		"qxcmd:symphony:sav.named-version.recover",
		"qxcmd:symphony:sev.command-surface",
		"qxcmd:symphony:sev.verify",
	} {
		if _, ok := seen[required]; !ok {
			t.Errorf("required stable command ID %q is absent", required)
		}
	}
	if grammar, ok := seen["qxcmd:symphony:stav.append"]; !ok || grammar == nil || *grammar != "qxctl stav append" {
		t.Fatalf("prohibited STAV append identity/grammar = %v, present=%v", grammar, ok)
	}
}

func TestCommandRegistryBindsVectorCapabilitiesNotBindingSelection(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	want := map[string]string{
		"qxcmd:symphony:skvi.inspect":              featureSKVI,
		"qxcmd:symphony:skvi.check":                featureSKVIAssurance,
		"qxcmd:symphony:skvi.propose":              featureSKVIProposal,
		"qxcmd:symphony:skvi.project":              featureSKVIProjection,
		"qxcmd:symphony:sclv.inspect":              featureSCLV,
		"qxcmd:symphony:sclv.check":                featureSCLVAssurance,
		"qxcmd:symphony:sclv.propose":              featureSCLVProposal,
		"qxcmd:symphony:sclv.recover":              featureSCLVRecovery,
		"qxcmd:symphony:sclv.project":              featureSCLVProjection,
		"qxcmd:symphony:sacv.inspect":              featureSACV,
		"qxcmd:symphony:sacv.check":                featureSACVConformance,
		"qxcmd:symphony:sacv.diff":                 featureSACVCompatibility,
		"qxcmd:symphony:sacv.propose":              featureSACVProposal,
		"qxcmd:symphony:sacv.project":              featureSACVProjection,
		"qxcmd:symphony:sodv.inspect":              featureSODV,
		"qxcmd:symphony:sodv.check":                featureSODVLedger,
		"qxcmd:symphony:sodv.verify":               featureSODVVerification,
		"qxcmd:symphony:sodv.propose":              featureSODVProposal,
		"qxcmd:symphony:sodv.recover":              featureSODVRecovery,
		"qxcmd:symphony:sodv.project":              featureSODVProjection,
		"qxcmd:symphony:sav.inspect":               featureSAV,
		"qxcmd:symphony:sav.reference-check":       featureSAVCurrent,
		"qxcmd:symphony:sav.current":               featureSAVCurrent,
		"qxcmd:symphony:sav.evaluate":              featureSAVCurrent,
		"qxcmd:symphony:sav.diff":                  featureSAVCurrent,
		"qxcmd:symphony:sav.explain":               featureSAVCurrent,
		"qxcmd:symphony:sav.graph":                 featureSAVCurrent,
		"qxcmd:symphony:sav.version-validate":      featureSAVNamedVersion,
		"qxcmd:symphony:sav.version-diff":          featureSAVNamedVersion,
		"qxcmd:symphony:sav.capsule-check":         featureSAVCapsule,
		"qxcmd:symphony:sav.blueprint-plan":        featureSAVBlueprint,
		"qxcmd:symphony:sav.compatibility":         featureSAV,
		"qxcmd:symphony:sev.inspect":               featureSEV,
		"qxcmd:symphony:sev.case-open":             featureSEVEvolution,
		"qxcmd:symphony:sev.impact":                featureSEVEvolution,
		"qxcmd:symphony:sev.plan":                  featureSEVEvolution,
		"qxcmd:symphony:sev.verify":                featureSEVEvolution,
		"qxcmd:symphony:sev.recalculate":           featureSEVEvolution,
		"qxcmd:symphony:sev.status":                featureSEVEvolution,
		"qxcmd:symphony:sev.recover":               featureSEVEvolution,
		"qxcmd:symphony:sev.close":                 featureSEVEvolution,
		"qxcmd:symphony:sev.command-surface":       featureSEVSCSEV,
		"qxcmd:symphony:sev.novelty-check":         featureSEVNoveltyWatch,
		"qxcmd:symphony:sev.watch-check":           featureSEVNoveltyWatch,
		"qxcmd:symphony:sev.trigger-coalesce":      featureSEVNoveltyWatch,
		"qxcmd:symphony:sev.session-bind":          featureSEVLifecycleBinding,
		"qxcmd:symphony:sev.graph":                 featureSEVEvolution,
		"qxcmd:symphony:sev.compatibility":         featureSEV,
		"qxcmd:symphony:ssfv.inspect":              featureSSFV,
		"qxcmd:symphony:ssfv.check":                featureSSFVSnapshot,
		"qxcmd:symphony:ssfv.diff":                 featureSSFVComparison,
		"qxcmd:symphony:ssfv.propose":              featureSSFVProposal,
		"qxcmd:symphony:ssfv.graph":                featureSSFVProjection,
		"qxcmd:symphony:ssfv.administration-check": featureAdministrationAssurance,
	}
	for _, command := range manifest.Commands {
		featureID, exists := want[command.CommandID]
		if !exists {
			continue
		}
		if len(command.FeatureBindings) != 1 || command.FeatureBindings[0].FeatureID != featureID {
			t.Errorf("%s bindings = %#v, want feature %s", command.CommandID, command.FeatureBindings, featureID)
		}
		delete(want, command.CommandID)
	}
	for commandID := range want {
		t.Errorf("expected vector command %s is absent", commandID)
	}
}

func TestReviewedBackendFeatureBindingsReachExpectedRegistry(t *testing.T) {
	if len(reviewedBackendFeatureBindings) != 92 {
		t.Fatalf("reviewed backend command count = %d, want 92", len(reviewedBackendFeatureBindings))
	}
	secondaryBindingCount := 0
	for key, bindings := range reviewedBackendFeatureBindings {
		if key == "" || len(bindings) == 0 {
			t.Fatalf("empty reviewed backend binding entry for %q", key)
		}
		secondaryBindingCount += len(bindings)
	}
	if secondaryBindingCount != 107 {
		t.Fatalf("reviewed backend binding count = %d, want 107", secondaryBindingCount)
	}

	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	found := 0
	for _, command := range manifest.Commands {
		key := strings.TrimPrefix(command.CommandID, "qxcmd:symphony:")
		bindings, expected := reviewedBackendFeatureBindings[key]
		if !expected {
			continue
		}
		found++
		wantCount := len(bindings) + 1
		// Generic source discovery enumerates the admitted package contracts
		// in addition to the independently reviewed backend interaction.
		switch key {
		case "modules", "modules.check", "modules.metadata", "module.inspect", "module.check", "module.metadata", "inventory", "inventory.digest":
			wantCount += len(modules.SQVModules) + len(modules.SNVModules) + len(modules.SBVModules)
			for _, mod := range modules.SBVModules {
				binding := commandregistry.FeatureBinding{FeatureID: "ssfv:symphony:" + mod, Interaction: "discover"}
				if !containsFeatureBinding(command.FeatureBindings, binding) {
					t.Errorf("%s missing admitted SBV owner %s", command.CommandID, mod)
				}
			}
		}
		if len(command.FeatureBindings) != wantCount {
			t.Errorf("%s binding count = %d, want %d with reviewed backend and exact source discovery", command.CommandID, len(command.FeatureBindings), wantCount)
			continue
		}
		for _, binding := range bindings {
			if !containsFeatureBinding(command.FeatureBindings, binding) {
				t.Errorf("%s is missing reviewed backend binding %#v", command.CommandID, binding)
			}
		}
	}
	if found != len(reviewedBackendFeatureBindings) {
		t.Fatalf("registered reviewed backend command count = %d, want %d", found, len(reviewedBackendFeatureBindings))
	}
}

func TestSOVAdapterInheritedInvokeBindingsPreserveAuthority(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	want := map[string]struct{ wrapper, adapter, scope, recovery string }{
		"sov.remote.ssh-invoke": {featureSOVSSH, "ssfv:symphony:sov-ssh-adapter", "target_host", "sov.remote.ssh-invoke"},
		"sov.remote.invoke":     {featureSOVExecution, "ssfv:symphony:sov-stdio-adapter", "local", "sov.remote.invoke"},
		"sov.target.configure":  {featureSOVExecution, "ssfv:symphony:sov-stdio-adapter", "local", "sov.target.inspect"},
		"sov.target.invoke":     {featureSOVExecution, "ssfv:symphony:sov-stdio-adapter", "local", "sov.target.inspect"},
		"sov.target.remove":     {featureSOVExecution, "ssfv:symphony:sov-stdio-adapter", "local", "sov.target.inspect"},
	}
	for _, command := range manifest.Commands {
		key := strings.TrimPrefix(command.CommandID, "qxcmd:symphony:")
		contract, required := want[key]
		if !required {
			for _, feature := range []string{"ssfv:symphony:sov-ssh-adapter", "ssfv:symphony:sov-stdio-adapter"} {
				if containsFeatureBinding(command.FeatureBindings, commandregistry.FeatureBinding{FeatureID: feature, Interaction: "invoke"}) {
					t.Fatalf("unreviewed adapter invocation binding on %s", command.CommandID)
				}
			}
			continue
		}
		for _, feature := range []string{contract.wrapper, contract.adapter} {
			if !containsFeatureBinding(command.FeatureBindings, commandregistry.FeatureBinding{FeatureID: feature, Interaction: "invoke"}) {
				t.Errorf("%s lacks exact inherited invoke binding for %s", command.CommandID, feature)
			}
		}
		if len(command.FeatureBindings) != 2 || command.Mutability != "permission_backed_mutation" ||
			command.AuthorityMode != "target_host_permission" || command.TargetScope != contract.scope ||
			command.RecoveryCommandID == nil || *command.RecoveryCommandID != "qxcmd:symphony:"+contract.recovery {
			t.Errorf("%s changed the existing authority or recovery contract: %#v", command.CommandID, command)
		}
		delete(want, key)
	}
	if len(want) != 0 {
		t.Fatalf("missing adapter administration commands: %v", want)
	}
}

func TestAccordareSTAVRegistryContracts(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	records := make(map[string]commandregistry.CommandRecord)
	for _, record := range manifest.Commands {
		records[record.CommandID] = record
	}

	const protocol = "symphony.accordare.stav-producer.administration-result.v1"
	status := records["qxcmd:symphony:stav.accordare.status"]
	if status.Mutability != "read_only" || status.AuthorityMode != "none" ||
		!containsFeatureBinding(status.FeatureBindings, commandregistry.FeatureBinding{FeatureID: backendFeatureAccordareProducer, Interaction: "query"}) ||
		len(status.OutputProtocols) != 1 || status.OutputProtocols[0] != protocol ||
		len(status.ResultValidationProtocols) != 1 || status.ResultValidationProtocols[0] != protocol {
		t.Fatalf("Accordare status contract drifted: %#v", status)
	}
	reconcile := records["qxcmd:symphony:stav.accordare.reconcile"]
	if reconcile.Mutability != "permission_backed_mutation" || reconcile.AuthorityMode != "target_host_permission" ||
		reconcile.RecoveryCommandID == nil || *reconcile.RecoveryCommandID != reconcile.CommandID ||
		!containsFeatureBinding(reconcile.FeatureBindings, commandregistry.FeatureBinding{FeatureID: backendFeatureAccordareProducer, Interaction: "recover"}) ||
		len(reconcile.OutputProtocols) != 1 || reconcile.OutputProtocols[0] != protocol ||
		len(reconcile.ResultValidationProtocols) != 1 || reconcile.ResultValidationProtocols[0] != protocol {
		t.Fatalf("Accordare reconcile contract drifted: %#v", reconcile)
	}

	for _, operation := range []string{"install", "remove"} {
		id := "qxcmd:symphony:stav.accordare-grant." + operation
		record := records[id]
		if record.Mutability != "permission_backed_mutation" || record.AuthorityMode != "ssiag" ||
			record.RecoveryCommandID == nil || *record.RecoveryCommandID != id ||
			!containsFeatureBinding(record.FeatureBindings, commandregistry.FeatureBinding{FeatureID: backendFeatureAccordareGrant, Interaction: "apply"}) ||
			len(record.OutputProtocols) != 1 || record.OutputProtocols[0] != "symphony.stav.grant-result.v1" ||
			len(record.ResultValidationProtocols) != 1 || record.ResultValidationProtocols[0] != "symphony.stav.grant-result.v1" {
			t.Fatalf("Accordare grant %s contract drifted: %#v", operation, record)
		}
	}
}

func containsFeatureBinding(bindings []commandregistry.FeatureBinding, want commandregistry.FeatureBinding) bool {
	for _, binding := range bindings {
		if binding == want {
			return true
		}
	}
	return false
}

func TestValidationLifecycleRegistryContracts(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	records := make(map[string]commandregistry.CommandRecord)
	for _, record := range manifest.Commands {
		records[record.CommandID] = record
	}
	rootSummary := records["qxcmd:symphony:validate.root-summary"]
	if !containsFeatureBinding(rootSummary.FeatureBindings, commandregistry.FeatureBinding{
		FeatureID: backendFeatureRootSummary, Interaction: "inspect",
	}) || len(rootSummary.OutputProtocols) != 1 || rootSummary.OutputProtocols[0] != "symphony.repository.root-summary.v1" ||
		len(rootSummary.ResultValidationProtocols) != 1 || rootSummary.ResultValidationProtocols[0] != "symphony.repository.root-summary.v1" ||
		rootSummary.Mutability != "read_only" {
		t.Fatalf("root-summary command contract drifted: %#v", rootSummary)
	}
	for _, operation := range []string{"status", "list", "show", "sync", "accept", "reopen", "supersede", "mute", "unmute"} {
		record := records["qxcmd:symphony:validate.warning."+operation]
		exactState := operation != "status" && operation != "list"
		if exactState && (len(record.OutputProtocols) != 1 || record.OutputProtocols[0] != "symphony.validation.warning-state.v1" ||
			len(record.ResultValidationProtocols) != 1 || record.ResultValidationProtocols[0] != "symphony.validation.warning-state.v1") {
			t.Errorf("warning lifecycle protocol contract drifted: %#v", record)
		}
		if !exactState && (len(record.OutputProtocols) != 0 || len(record.ResultValidationProtocols) != 0) {
			t.Errorf("warning lifecycle summary command falsely claimed an exact state protocol: %#v", record)
		}
		mutation := operation != "status" && operation != "list" && operation != "show"
		if mutation && (record.Mutability != "permission_backed_mutation" || record.AuthorityMode != "target_host_permission" || record.RecoveryCommandID == nil) {
			t.Errorf("warning lifecycle mutation posture drifted: %#v", record)
		}
		if !mutation && record.Mutability != "read_only" {
			t.Errorf("warning lifecycle read posture drifted: %#v", record)
		}
	}
}

func TestFoundationLifecycleRegistryContracts(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	records := make(map[string]commandregistry.CommandRecord)
	for _, record := range manifest.Commands {
		records[record.CommandID] = record
	}
	for _, component := range []string{"ssiag", "stav"} {
		for _, surface := range []string{"enrollment", "supervisor"} {
			backendFeature := map[string]string{
				"ssiag.enrollment": backendFeatureSSIAGEnrollment,
				"ssiag.supervisor": backendFeatureSSIAGSupervisor,
				"stav.enrollment":  backendFeatureSTAVEnrollment,
				"stav.supervisor":  backendFeatureSTAVSupervisor,
			}[component+"."+surface]
			for _, leaf := range []string{"status", "plan", "apply", "apply-status", "recover"} {
				id := "qxcmd:symphony:" + component + "." + surface + "." + leaf
				record, ok := records[id]
				if !ok {
					t.Errorf("foundational lifecycle command %s is absent", id)
					continue
				}
				operation := leaf
				if leaf == "status" {
					operation = "observe"
				}
				wantOperation := "engop:symphony:" + component + "." + surface + "." + operation
				if len(record.BackendOperationIDs) != 1 || record.BackendOperationIDs[0] != wantOperation ||
					!containsFeatureBinding(record.FeatureBindings, commandregistry.FeatureBinding{FeatureID: backendFeature, Interaction: "lifecycle"}) ||
					len(record.InputProtocols) != 1 || record.InputProtocols[0] != "symphony.foundation.lifecycle-command.v1" ||
					len(record.OutputProtocols) != 1 || record.OutputProtocols[0] != "symphony.foundation.lifecycle-result.v1" ||
					len(record.ResultValidationProtocols) != 1 || record.ResultValidationProtocols[0] != "symphony.foundation.lifecycle-result.v1" ||
					record.TargetScope != "local" || !record.JSONOutput {
					t.Errorf("foundational lifecycle command contract drifted: %#v", record)
				}
				if leaf == "apply" || leaf == "recover" {
					wantRecovery := "qxcmd:symphony:" + component + "." + surface + ".recover"
					if record.Mutability != "permission_backed_mutation" || record.AuthorityMode != "target_host_permission" ||
						record.RecoveryCommandID == nil || *record.RecoveryCommandID != wantRecovery {
						t.Errorf("mutation/recovery posture drifted: %#v", record)
					}
				} else if leaf == "plan" && record.Mutability != "proposal_only" {
					t.Errorf("plan is not proposal-only: %#v", record)
				} else if leaf != "plan" && record.Mutability != "read_only" {
					t.Errorf("read leaf is not read-only: %#v", record)
				}
			}
		}
	}
}

func TestSSIAGProviderTrustRegistryContracts(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	records := make(map[string]commandregistry.CommandRecord)
	for _, record := range manifest.Commands {
		records[record.CommandID] = record
	}
	show := records["qxcmd:symphony:ssiag.provider.show"]
	verify := records["qxcmd:symphony:ssiag.provider.verify"]
	if show.Mutability != "read_only" || show.AuthorityMode != "none" ||
		len(show.BackendOperationIDs) != 1 || show.BackendOperationIDs[0] != "engop:symphony:ssiag.provider.trust.show" ||
		len(show.OutputProtocols) != 1 || show.OutputProtocols[0] != "symphony.ssiag.provider-trust-result.v1" ||
		!containsFeatureBinding(show.FeatureBindings, commandregistry.FeatureBinding{FeatureID: backendFeatureSSIAGProviderTrust, Interaction: "inspect"}) {
		t.Fatalf("provider show contract drifted: %#v", show)
	}
	if verify.Mutability != "evidence_only" || verify.AuthorityMode != "ssiag" ||
		len(verify.BackendOperationIDs) != 2 ||
		verify.BackendOperationIDs[0] != "engop:symphony:ssiag.provider.metadata-handshake" ||
		verify.BackendOperationIDs[1] != "engop:symphony:ssiag.provider.trust.verify" ||
		len(verify.InputProtocols) != 1 || verify.InputProtocols[0] != "symphony.ssiag.provider-trust-verification-request.v1" ||
		len(verify.ResultValidationProtocols) != 1 || verify.ResultValidationProtocols[0] != "symphony.ssiag.provider-trust-result.v1" ||
		!containsFeatureBinding(verify.FeatureBindings, commandregistry.FeatureBinding{FeatureID: backendFeatureSSIAGProviderTrust, Interaction: "validate"}) {
		t.Fatalf("provider verify contract drifted: %#v", verify)
	}
	if !containsFeatureBinding(verify.FeatureBindings, commandregistry.FeatureBinding{
		FeatureID: backendFeatureSSIAGMacOSMetadata, Interaction: "validate",
	}) {
		t.Fatalf("provider verify does not administer the verified macOS metadata handshake: %#v", verify)
	}
	providers := records["qxcmd:symphony:ssiag.providers"]
	if containsFeatureBinding(providers.FeatureBindings, commandregistry.FeatureBinding{
		FeatureID: "ssfv:symphony:ssiag.macos-keychain-metadata", Interaction: "discover",
	}) {
		t.Fatalf("provider list still overclaims an adapter handshake: %#v", providers)
	}
}

func TestSSIAGProviderBindingRegistryContracts(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	records := make(map[string]commandregistry.CommandRecord)
	for _, record := range manifest.Commands {
		records[record.CommandID] = record
	}
	tests := []struct {
		key, backend, interaction, mutability, authority, input, output, recovery string
		feature                                                                   string
	}{
		{"ssiag.provider.installations", "engop:symphony:ssiag.provider.installations.list", "discover", "read_only", "none", "", "symphony.ssiag.provider-installation-inventory.v1", "", backendFeatureSSIAGProviderBinding},
		{"ssiag.provider.binding.status", "engop:symphony:ssiag.provider.binding.observe", "inspect", "read_only", "none", "", "symphony.ssiag.provider-binding-status.v1", "", backendFeatureSSIAGProviderBinding},
		{"ssiag.provider.binding.plan", "engop:symphony:ssiag.provider.binding.plan", "propose", "proposal_only", "ssiag", "symphony.ssiag.provider-binding-plan-request.v1", "symphony.ssiag.provider-binding-plan.v1", "", backendFeatureSSIAGProviderBinding},
		{"ssiag.provider.binding.apply", "engop:symphony:ssiag.provider.binding.apply", "apply", "permission_backed_mutation", "ssiag", "symphony.ssiag.provider-binding-apply-request.v1", "symphony.ssiag.provider-binding-result.v1", "qxcmd:symphony:ssiag.provider.binding.recover", backendFeatureSSIAGProviderBinding},
		{"ssiag.provider.binding.apply-status", "engop:symphony:ssiag.provider.binding.apply-status", "query", "read_only", "ssiag", "", "symphony.ssiag.provider-binding-result.v1", "", backendFeatureSSIAGProviderBinding},
		{"ssiag.provider.binding.recover", "engop:symphony:ssiag.provider.binding.recover", "recover", "permission_backed_mutation", "ssiag", "symphony.ssiag.provider-binding-recovery-request.v1", "symphony.ssiag.provider-binding-result.v1", "qxcmd:symphony:ssiag.provider.binding.recover", backendFeatureSSIAGProviderBinding},
	}
	for _, test := range tests {
		record, present := records["qxcmd:symphony:"+test.key]
		if !present {
			t.Errorf("provider binding command %s is absent", test.key)
			continue
		}
		if len(record.BackendOperationIDs) != 1 || record.BackendOperationIDs[0] != test.backend ||
			record.Mutability != test.mutability || record.AuthorityMode != test.authority ||
			len(record.OutputProtocols) != 1 || record.OutputProtocols[0] != test.output ||
			len(record.ResultValidationProtocols) != 1 || record.ResultValidationProtocols[0] != test.output ||
			!containsFeatureBinding(record.FeatureBindings, commandregistry.FeatureBinding{FeatureID: test.feature, Interaction: test.interaction}) {
			t.Errorf("provider binding command contract drifted: %#v", record)
		}
		if test.input == "" && len(record.InputProtocols) != 0 ||
			test.input != "" && (len(record.InputProtocols) != 1 || record.InputProtocols[0] != test.input) {
			t.Errorf("provider binding input protocol drifted: %#v", record)
		}
		if test.recovery == "" && record.RecoveryCommandID != nil ||
			test.recovery != "" && (record.RecoveryCommandID == nil || *record.RecoveryCommandID != test.recovery) {
			t.Errorf("provider binding recovery identity drifted: %#v", record)
		}
	}
}

func TestReadExpectedRegistryRejectsTrailingValueAndSymlink(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	encoded, err := commandregistry.Marshal(manifest)
	if err != nil {
		t.Fatal(err)
	}
	directory := t.TempDir()
	valid := filepath.Join(directory, "valid.json")
	if err := os.WriteFile(valid, encoded, 0o600); err != nil {
		t.Fatal(err)
	}
	if _, err := readExpectedRegistry(valid); err != nil {
		t.Fatalf("valid expected registry rejected: %v", err)
	}
	trailing := filepath.Join(directory, "trailing.json")
	if err := os.WriteFile(trailing, append(encoded, []byte("\n{}")...), 0o600); err != nil {
		t.Fatal(err)
	}
	if _, err := readExpectedRegistry(trailing); err == nil || !strings.Contains(err.Error(), "trailing") {
		t.Fatalf("trailing JSON value accepted: %v", err)
	}
	link := filepath.Join(directory, "link.json")
	if err := os.Symlink(valid, link); err != nil {
		t.Fatal(err)
	}
	if _, err := readExpectedRegistry(link); err == nil {
		t.Fatal("symlink expected registry input was accepted")
	}
}

func TestObservedRegistryRecordsExistingNonJSONDebt(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.Build(root, commandregistry.Identity{
		ClientVersion: "test", ExecutableDigest: commandManifestTestDigest,
	})
	if err != nil {
		t.Fatal(err)
	}
	nonJSON := make([]string, 0)
	for _, command := range manifest.Commands {
		if !command.JSONOutput {
			nonJSON = append(nonJSON, command.CommandID)
		}
	}
	got := strings.Join(nonJSON, ",")
	want := strings.Join([]string{
		"qxcmd:symphony:contracts",
		"qxcmd:symphony:doctor",
		"qxcmd:symphony:module.check",
		"qxcmd:symphony:module.inspect",
		"qxcmd:symphony:modules",
		"qxcmd:symphony:modules.check",
		"qxcmd:symphony:ssiag.doctor",
		"qxcmd:symphony:stav.append",
		"qxcmd:symphony:stav.doctor",
	}, ",")
	if got != want {
		t.Fatalf("non-JSON observed commands = %s, want %s", got, want)
	}
}

func TestCloudflareProviderReadAuthority(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	seen := 0
	for _, command := range manifest.Commands {
		if command.CommandID == "qxcmd:symphony:sov.cloudflare.cf.resource.list" || command.CommandID == "qxcmd:symphony:sov.cloudflare.cf.resource.inspect" {
			seen++
			if command.AuthorityMode != "target_host_permission" || command.Mutability != "read_only" {
				t.Fatalf("provider read must retain authority without claiming provider mutation: %+v", command)
			}
		}
	}
	if seen != 2 {
		t.Fatalf("provider read commands = %d, want 2", seen)
	}
}

func TestCheckedInExpectedRegistryMatchesCommandTree(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	want, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	got, err := readExpectedRegistry("../../COMMANDS.json")
	if err != nil {
		t.Fatal(err)
	}
	wantBytes, err := commandregistry.Marshal(want)
	if err != nil {
		t.Fatal(err)
	}
	gotBytes, err := commandregistry.Marshal(got)
	if err != nil {
		t.Fatal(err)
	}
	if !bytes.Equal(gotBytes, wantBytes) {
		t.Fatalf("COMMANDS.json is stale; regenerate with commands expected --json")
	}
}

func TestSNVGenericDiscoveryNamesOnlyEnumeratedModules(t *testing.T) {
	root, err := newRootCommand()
	if err != nil {
		t.Fatal(err)
	}
	manifest, err := commandregistry.BuildExpected(root)
	if err != nil {
		t.Fatal(err)
	}
	routes := map[string]bool{"modules": true, "modules.check": true, "modules.metadata": true, "module.inspect": true, "module.check": true, "module.metadata": true, "inventory": true, "inventory.digest": true}
	found := 0
	for _, command := range manifest.Commands {
		key := strings.TrimPrefix(command.CommandID, "qxcmd:symphony:")
		if !routes[key] {
			continue
		}
		found++
		for _, mod := range modules.SNVModules {
			binding := commandregistry.FeatureBinding{FeatureID: "ssfv:symphony:" + mod, Interaction: "discover"}
			if !containsFeatureBinding(command.FeatureBindings, binding) {
				t.Errorf("%s missing enumerated owner %s", command.CommandID, mod)
			}
		}
		for _, binding := range command.FeatureBindings {
			if binding.FeatureID == "ssfv:symphony:snv-common-cpp" {
				t.Errorf("%s fabricated common SDK module discovery", command.CommandID)
			}
		}
	}
	if found != len(routes) {
		t.Fatalf("generic discovery routes = %d, want %d", found, len(routes))
	}
}
