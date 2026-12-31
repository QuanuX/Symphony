#include "artifacts.hpp"
#include <filesystem>
#include <iostream>
#include <array>
#include <algorithm>

namespace fs = std::filesystem;

#include "evidence.hpp"

bool is_authorized_canonical_json(const std::string& relative_path) {
    // Exact, Architect-ratified STAV v1, common SKV, SKVI, SCLV, SACV, SODV, SSFV, SAV, and SEV protocol artifacts. Directory-prefix
    // allowlisting would silently admit unreviewed JSON and is prohibited.
    static const auto authorized_paths = std::to_array<std::string>({
        "knowledge/stav/schemas/v1/common.schema.json",
        "knowledge/stav/schemas/v1/candidate.schema.json",
        "knowledge/stav/schemas/v1/event.schema.json",
        "knowledge/stav/schemas/v1/receipt.schema.json",
        "knowledge/stav/schemas/v1/query.schema.json",
        "knowledge/stav/schemas/v1/query-page.schema.json",
        "knowledge/stav/schemas/v1/verification.schema.json",
        "knowledge/stav/schemas/v1/append-authority-config.schema.json",
        "knowledge/stav/schemas/v1/append-authority-status.schema.json",
        "knowledge/stav/schemas/v1/local-request.schema.json",
        "knowledge/stav/schemas/v1/local-response.schema.json",
        "knowledge/stav/schemas/v1/producer-vocabulary.schema.json",
        "knowledge/stav/schemas/v1/accordare-producer-config.schema.json",
        "knowledge/stav/schemas/v1/accordare-producer-submission.schema.json",
        "knowledge/stav/schemas/v1/accordare-producer-local-request.schema.json",
        "knowledge/stav/schemas/v1/accordare-producer-local-response.schema.json",
        "knowledge/stav/registries/v1/accordare.json",
        "knowledge/stav/fixtures/v1/valid/candidate.json",
        "knowledge/stav/fixtures/v1/valid/event.json",
        "knowledge/stav/fixtures/v1/valid/receipt-rejected.json",
        "knowledge/stav/fixtures/v1/valid/query.json",
        "knowledge/stav/fixtures/v1/valid/query-page.json",
        "knowledge/stav/fixtures/v1/valid/verification.json",
        "knowledge/stav/fixtures/v1/valid/append-authority-config.json",
        "knowledge/stav/fixtures/v1/valid/append-authority-status.json",
        "knowledge/stav/fixtures/v1/valid/local-request-status.json",
        "knowledge/stav/fixtures/v1/valid/local-response-status.json",
        "knowledge/stav/fixtures/v1/invalid/candidate-duplicate-key.json",
        "knowledge/stav/fixtures/v1/invalid/candidate-null.json",
        "knowledge/stav/fixtures/v1/invalid/query-float.json",
        "knowledge/stav/fixtures/v1/invalid/query-unsafe-integer.json",
        "knowledge/stav/fixtures/v1/invalid/query-unknown-field.json",
        "knowledge/stav/fixtures/v1/invalid/local-request-multiple-payloads.json",
        "knowledge/stav/fixtures/v1/invalid/local-response-wrong-payload.json",
        "knowledge/schemas/v1/engine-process-request.schema.json",
        "knowledge/schemas/v1/engine-process-response.schema.json",
        "knowledge/schemas/v1/engine-descriptor.schema.json",
        "knowledge/schemas/v1/qxctl-command-registry.schema.json",
        "knowledge/schemas/v1/qxctl-build-info.schema.json",
        "knowledge/schemas/v1/artifact-build-identity.schema.json",
        "knowledge/schemas/v1/feature-administration-profile.schema.json",
        "knowledge/schemas/v1/administration-coverage-input.schema.json",
        "knowledge/schemas/v1/administration-coverage-result.schema.json",
        "knowledge/schemas/v1/install-receipt.schema.json",
        "knowledge/schemas/v1/engine-binding-registry.schema.json",
        "knowledge/schemas/v1/proposal.schema.json",
        "knowledge/schemas/v1/provider-evidence.schema.json",
        "knowledge/schemas/v1/reconciliation-command.schema.json",
        "knowledge/schemas/v1/reconciliation-head.schema.json",
        "knowledge/schemas/v1/reconciliation-journal.schema.json",
        "knowledge/schemas/v1/reconciliation-result.schema.json",
        "knowledge/schemas/v1/session-command.schema.json",
        "knowledge/schemas/v1/session-head.schema.json",
        "knowledge/schemas/v1/session-journal.schema.json",
        "knowledge/schemas/v1/session-result.schema.json",
        "knowledge/schemas/v1/session-transition-result.schema.json",
        "knowledge/schemas/v1/named-version-command.schema.json",
        "knowledge/schemas/v1/named-version-head.schema.json",
        "knowledge/schemas/v1/named-version-proposal.schema.json",
        "knowledge/schemas/v1/named-version-registry.schema.json",
        "knowledge/schemas/v1/named-version-result.schema.json",
        "knowledge/schemas/v1/ssfv-maintenance-command.schema.json",
        "knowledge/schemas/v1/ssfv-maintenance-head.schema.json",
        "knowledge/schemas/v1/ssfv-maintenance-journal.schema.json",
        "knowledge/schemas/v1/ssfv-maintenance-result.schema.json",
        "knowledge/schemas/v1/lifecycle-profile-input.schema.json",
        "knowledge/schemas/v1/lifecycle-profile.schema.json",
        "knowledge/schemas/v1/lifecycle-execution-scope.schema.json",
        "knowledge/schemas/v1/lifecycle-desired-state.schema.json",
        "knowledge/schemas/v1/lifecycle-observation.schema.json",
        "knowledge/schemas/v1/lifecycle-plan-command.schema.json",
        "knowledge/schemas/v1/lifecycle-plan.schema.json",
        "knowledge/schemas/v1/lifecycle-applied-state.schema.json",
        "knowledge/schemas/v1/lifecycle-runtime-state.schema.json",
        "knowledge/schemas/v1/lifecycle-root-ownership-fence.schema.json",
        "knowledge/schemas/v1/lifecycle-root-ownership.schema.json",
        "knowledge/schemas/v1/lifecycle-root-ownership-result.schema.json",
        "knowledge/schemas/v1/lifecycle-root-ownership-reconciliation.schema.json",
        "knowledge/schemas/v1/lifecycle-boot-journal.schema.json",
        "knowledge/schemas/v1/lifecycle-boot-head.schema.json",
        "knowledge/schemas/v1/lifecycle-boot-command.schema.json",
        "knowledge/schemas/v1/lifecycle-boot-result.schema.json",
        "knowledge/schemas/v1/lifecycle-apply-command.schema.json",
        "knowledge/schemas/v1/lifecycle-apply-result.schema.json",
        "knowledge/schemas/v2/lifecycle-apply-command.schema.json",
        "knowledge/schemas/v2/lifecycle-apply-result.schema.json",
        "knowledge/schemas/v1/lifecycle-host-integration.schema.json",
        "knowledge/schemas/v1/lifecycle-host-integration-result.schema.json",
        "knowledge/schemas/v1/lifecycle-host-boot-result.schema.json",
        "knowledge/schemas/v1/foundation-lifecycle-adapter.schema.json",
        "knowledge/schemas/v1/foundation-lifecycle-command.schema.json",
        "knowledge/schemas/v1/foundation-lifecycle-observation.schema.json",
        "knowledge/schemas/v1/foundation-lifecycle-plan.schema.json",
        "knowledge/schemas/v1/foundation-lifecycle-attempt.schema.json",
        "knowledge/schemas/v1/foundation-lifecycle-result.schema.json",
        "knowledge/schemas/v1/temporal.schema.json",
        "knowledge/schemas/v1/maestro-receptor-descriptor.schema.json",
        "knowledge/schemas/v1/maestro-docking-command.schema.json",
        "knowledge/schemas/v1/maestro-docking-presence.schema.json",
        "knowledge/schemas/v1/maestro-docking-presence-registry.schema.json",
        "knowledge/schemas/v1/maestro-docking-presence-head.schema.json",
        "knowledge/schemas/v1/maestro-docking-result.schema.json",
        "knowledge/schemas/v1/maestro-receptor-inventory-command.schema.json",
        "knowledge/schemas/v1/maestro-receptor-inventory-result.schema.json",
        "knowledge/schemas/v1/validation-result.schema.json",
        "knowledge/schemas/v1/validation-policy.schema.json",
        "knowledge/schemas/v1/validation-baseline.schema.json",
        "knowledge/schemas/v1/validation-warning-state.schema.json",
        "knowledge/schemas/v1/invariant-ownership-registry.schema.json",
        "knowledge/schemas/v1/invariant-query-result.schema.json",
        "knowledge/schemas/v2/install-receipt.schema.json",
        "knowledge/schemas/v2/engine-descriptor.schema.json",
        "knowledge/schemas/v2/engine-binding-registry.schema.json",
        "knowledge/schemas/v2/lifecycle-boot-journal.schema.json",
        "knowledge/schemas/v2/lifecycle-boot-head.schema.json",
        "knowledge/schemas/v2/invariant-ownership-registry.schema.json",
        "knowledge/schemas/v3/invariant-ownership-registry.schema.json",
        "knowledge/schemas/v4/invariant-ownership-registry.schema.json",
        "knowledge/schemas/v5/invariant-ownership-registry.schema.json",
        "knowledge/sov/transport-profiles/schemas.json",
        "knowledge/ssiag/schemas/v1/transport-profile-audit-request.schema.json",
        "knowledge/ssiag/schemas/v1/transport-profile-audit-response.schema.json",
        "knowledge/scv/schemas/v1/source.schema.json",
        "knowledge/scv/schemas/v1/capture.schema.json",
        "knowledge/scv/schemas/v1/capture-index.schema.json",
        "knowledge/scv/schemas/v1/corpus.schema.json",
        "knowledge/scv/schemas/v1/corpus-operation.schema.json",
        "knowledge/scv/schemas/v1/interpretation-profile.schema.json",
        "knowledge/scv/schemas/v1/administration.schema.json",
        "knowledge/scv/schemas/v1/engine-descriptor-v2.schema.json",
        "knowledge/scv/schemas/v1/profile-preparation.schema.json",
        "knowledge/scv/schemas/v1/qxctl-error.schema.json",
        "knowledge/scv/schemas/v1/schema-catalog.json",
        "knowledge/scv/schemas/v1/schema-discovery.schema.json",
        "knowledge/scv/schemas/v1/provider-coverage.schema.json",
        "knowledge/scv/OWNER-INTERFACE.json",
        "knowledge/scv/schemas/v1/owner-interface.schema.json",
        "knowledge/scv/schemas/v1/provider-pack.schema.json",
        "knowledge/scv/schemas/v1/composition.schema.json",
        "knowledge/scv/schemas/v1/scv-artifact.schema.json",
        "knowledge/scv/schemas/v1/scv-workflow.schema.json",
        "knowledge/scv/schemas/v1/scv-composition-workflow.schema.json",
        "knowledge/scv/schemas/v1/obligation.schema.json",
        "knowledge/scv/schemas/v1/bundle.schema.json",
        "knowledge/scv/schemas/v1/scv-bundle-workflow.schema.json",
        "knowledge/scv/schemas/v1/scv-bundle-obligation-link.schema.json",
        "knowledge/scv/schemas/v1/scv-obligation-link.schema.json",
        "knowledge/scv/schemas/v1/provider-interpretation.schema.json",
        "knowledge/scv/schemas/v1/connection-operation.schema.json",
        "knowledge/scv/schemas/v1/source-operation.schema.json",
        "knowledge/scv/schemas/v1/interpretation-input.schema.json",
        "knowledge/scv/schemas/v1/knowledge-graph.schema.json",
        "knowledge/scv/schemas/v1/graph-operation.schema.json",
        "knowledge/scv/fixtures/v1/source-knowledge.json",
        "knowledge/ssiag/schemas/v1/authorization-request.schema.json",
        "knowledge/ssiag/schemas/v1/authorization-decision.schema.json",
        "knowledge/ssiag/schemas/v1/capability.schema.json",
        "knowledge/ssiag/schemas/v1/lifecycle-grant-plan.schema.json",
        "knowledge/ssiag/schemas/v1/authorization-policy.schema.json",
        "knowledge/ssiag/schemas/v1/policy-proposal-request.schema.json",
        "knowledge/ssiag/schemas/v1/policy-proposal.schema.json",
        "knowledge/ssiag/schemas/v1/foundation-audit-request.schema.json",
        "knowledge/ssiag/schemas/v1/foundation-audit-response.schema.json",
        "knowledge/ssiag/schemas/v1/policy-apply-request.schema.json",
        "knowledge/ssiag/schemas/v1/policy-recovery-request.schema.json",
        "knowledge/ssiag/schemas/v1/policy-result.schema.json",
        "knowledge/ssiag/schemas/v1/policy-state.schema.json",
        "knowledge/ssiag/schemas/v1/policy-attempt.schema.json",
        "knowledge/ssiag/schemas/v1/provider-control-request.schema.json",
        "knowledge/ssiag/schemas/v1/provider-control-response.schema.json",
        "knowledge/ssiag/schemas/v1/provider-executable-trust.schema.json",
        "knowledge/ssiag/schemas/v1/provider-handshake.schema.json",
        "knowledge/ssiag/schemas/v1/provider-one-shot-channel.schema.json",
        "knowledge/ssiag/schemas/v1/provider-trust-result.schema.json",
        "knowledge/ssiag/schemas/v1/provider-trust-verification-request.schema.json",
        "knowledge/ssiag/schemas/v1/provider-installation-inventory.schema.json",
        "knowledge/ssiag/schemas/v1/provider-binding-status.schema.json",
        "knowledge/ssiag/schemas/v1/provider-binding-plan-request.schema.json",
        "knowledge/ssiag/schemas/v1/provider-binding-plan.schema.json",
        "knowledge/ssiag/schemas/v1/provider-binding-apply-request.schema.json",
        "knowledge/ssiag/schemas/v1/provider-binding-recovery-request.schema.json",
        "knowledge/ssiag/schemas/v1/provider-binding-result.schema.json",
        "knowledge/ssiag/schemas/v1/provider-binding-state.schema.json",
        "knowledge/ssiag/schemas/v1/provider-binding-attempt.schema.json",
        "knowledge/ssiag/schemas/v1/macos-signing-policy.schema.json",
        "knowledge/ssiag/schemas/v1/provider-readiness-observation-request.schema.json",
        "knowledge/ssiag/schemas/v1/provider-readiness-observation.schema.json",
        "knowledge/ssiag/schemas/v1/provider-readiness-result.schema.json",
        "knowledge/skvi/schemas/v1/entry.schema.json",
        "knowledge/skvi/schemas/v1/operation-payload.schema.json",
        "knowledge/skvi/schemas/v1/check-result.schema.json",
        "knowledge/skvi/schemas/v1/projection.schema.json",
        "knowledge/skvi/schemas/v2/check-result.schema.json",
        "knowledge/skvi/schemas/v2/projection.schema.json",
        "knowledge/sclv/schemas/v3/record.schema.json",
        "knowledge/sclv/schemas/v3/proposal-input.schema.json",
        "knowledge/sclv/schemas/v3/recovery-input.schema.json",
        "knowledge/sclv/schemas/v3/check-result.schema.json",
        "knowledge/sclv/schemas/v3/projection.schema.json",
        "knowledge/sacv/schemas/v1/registry-entry.schema.json",
        "knowledge/sacv/schemas/v1/check-result.schema.json",
        "knowledge/sacv/schemas/v1/diff-input.schema.json",
        "knowledge/sacv/schemas/v1/diff-result.schema.json",
        "knowledge/sacv/schemas/v1/proposal-input.schema.json",
        "knowledge/sacv/schemas/v1/projection.schema.json",
        "knowledge/sodv/ARTIFACT-RELEASES.json",
        "knowledge/sodv/schemas/v1/artifact-release-ledger.schema.json",
        "knowledge/sodv/schemas/v1/release-record-v2.schema.json",
        "knowledge/sodv/schemas/v1/observed-state.schema.json",
        "knowledge/sodv/schemas/v1/check-result.schema.json",
        "knowledge/sodv/schemas/v1/verify-result.schema.json",
        "knowledge/sodv/schemas/v1/proposal-input.schema.json",
        "knowledge/sodv/schemas/v1/recovery-input.schema.json",
        "knowledge/sodv/schemas/v1/recovery-result.schema.json",
        "knowledge/sodv/schemas/v1/projection.schema.json",
        "knowledge/ssfv/schemas/v1/feature-record.schema.json",
        "knowledge/ssfv/schemas/v1/namespace-entry.schema.json",
        "knowledge/ssfv/schemas/v1/registry-entry.schema.json",
        "knowledge/ssfv/schemas/v1/check-result.schema.json",
        "knowledge/ssfv/schemas/v1/diff-input.schema.json",
        "knowledge/ssfv/schemas/v1/diff-result.schema.json",
        "knowledge/ssfv/schemas/v1/proposal-input.schema.json",
        "knowledge/ssfv/schemas/v1/graph-projection.schema.json",
        "knowledge/ssfv/schemas/v1/feature-file.schema.json",
        "knowledge/ssfv/schemas/v1/semantic-snapshot.schema.json",
        "knowledge/ssfv/schemas/v1/graph-input.schema.json",
        "knowledge/ssfv/schemas/v2/feature-record.schema.json",
        "knowledge/ssfv/schemas/v2/registry-entry.schema.json",
        "knowledge/ssfv/schemas/v2/check-input.schema.json",
        "knowledge/ssfv/schemas/v2/check-result.schema.json",
        "knowledge/ssfv/schemas/v2/diff-input.schema.json",
        "knowledge/ssfv/schemas/v2/diff-result.schema.json",
        "knowledge/ssfv/schemas/v2/proposal-input.schema.json",
        "knowledge/sav/schemas/v1/accord-reference.schema.json",
        "knowledge/sav/schemas/v1/source-projection.schema.json",
        "knowledge/sav/schemas/v1/current-resolution-input.schema.json",
        "knowledge/sav/schemas/v1/current-snapshot.schema.json",
        "knowledge/sav/schemas/v1/evaluation-input.schema.json",
        "knowledge/sav/schemas/v1/evaluation-result.schema.json",
        "knowledge/sav/schemas/v1/graph-projection.schema.json",
        "knowledge/sav/schemas/v1/named-version.schema.json",
        "knowledge/sav/schemas/v1/named-version-validation-input.schema.json",
        "knowledge/sav/schemas/v1/named-version-validation-result.schema.json",
        "knowledge/sav/schemas/v1/named-version-diff-input.schema.json",
        "knowledge/sav/schemas/v1/named-version-diff-result.schema.json",
        "knowledge/sav/schemas/v1/extension-capsule.schema.json",
        "knowledge/sav/schemas/v1/extension-capsule-check-input.schema.json",
        "knowledge/sav/schemas/v1/extension-capsule-check-result.schema.json",
        "knowledge/sav/schemas/v1/installation-blueprint.schema.json",
        "knowledge/sav/schemas/v1/installation-blueprint-plan-input.schema.json",
        "knowledge/sav/schemas/v1/installation-blueprint-plan-result.schema.json",
        "knowledge/sev/schemas/v1/case-open-input.schema.json",
        "knowledge/sev/schemas/v1/evolution-case.schema.json",
        "knowledge/sev/schemas/v1/impact-result.schema.json",
        "knowledge/sev/schemas/v1/disposition-plan.schema.json",
        "knowledge/sev/schemas/v1/transition-verification-input.schema.json",
        "knowledge/sev/schemas/v1/transition-verification-result.schema.json",
        "knowledge/sev/schemas/v1/case-recalculation-input.schema.json",
        "knowledge/sev/schemas/v1/evolution-session-binding.schema.json",
        "knowledge/sev/schemas/v1/evolution-session-binding-input.schema.json",
        "knowledge/sev/schemas/v1/command-surface-assessment.schema.json",
        "knowledge/sev/schemas/v1/graph-projection.schema.json",
        "knowledge/sev/schemas/v1/novelty-bundle.schema.json",
        "knowledge/sev/schemas/v1/novelty-bundle-check-input.schema.json",
        "knowledge/sev/schemas/v1/novelty-bundle-check-result.schema.json",
        "knowledge/sev/schemas/v1/watch-policy.schema.json",
        "knowledge/sev/schemas/v1/watch-policy-check-input.schema.json",
        "knowledge/sev/schemas/v1/watch-policy-check-result.schema.json",
        "knowledge/sev/schemas/v1/trigger-coalescing-input.schema.json",
        "knowledge/sev/schemas/v1/trigger-coalescing-result.schema.json",
        "knowledge/FEATURE-ADMINISTRATION-PROFILE.json",
        "knowledge/INVARIANT-OWNERSHIP.json",
        "knowledge/sov/cloudflare/c0/cf-package.json",
        "knowledge/sov/cloudflare/c0/cli-captures.json",
        "knowledge/sov/cloudflare/c0/dependency-licenses.json",
        "knowledge/sov/cloudflare/c0/manifest.json",
        "knowledge/sov/cloudflare/c0/package-lock.json",
        "knowledge/sov/cloudflare/c0/package.json",
        "knowledge/sov/cloudflare/c0/retry-auth-delegation.json",
        "knowledge/sov/cloudflare/owner.json",
        "knowledge/sov/cloudflare/access-sessions.json",


        "knowledge/sov/cloudflare/schemas/connector.installation.apply.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.apply.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.apply.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.apply.template.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.inspect.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.inspect.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.inspect.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.inspect.template.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.list.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.list.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.list.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.list.template.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.plan.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.plan.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.plan.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.plan.template.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.reconcile.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.reconcile.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.reconcile.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.reconcile.template.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.status.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.status.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.status.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.installation.status.template.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.apply.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.apply.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.apply.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.apply.template.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.inspect.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.inspect.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.inspect.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.inspect.template.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.list.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.list.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.list.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.list.template.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.plan.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.plan.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.plan.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.plan.template.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.reconcile.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.reconcile.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.reconcile.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.reconcile.template.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.status.input_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.status.request_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.status.result_schema.json",
        "knowledge/sov/cloudflare/schemas/connector.instance.status.template.json",
        "knowledge/sov/cloudflare/schemas/context.reconcile.input_schema.json",
        "knowledge/sov/cloudflare/schemas/context.reconcile.request_schema.json",
        "knowledge/sov/cloudflare/schemas/context.reconcile.result_schema.json",
        "knowledge/sov/cloudflare/schemas/context.reconcile.template.json",
        "knowledge/sov/cloudflare/schemas/context.status.input_schema.json",
        "knowledge/sov/cloudflare/schemas/context.status.request_schema.json",
        "knowledge/sov/cloudflare/schemas/context.status.result_schema.json",
        "knowledge/sov/cloudflare/schemas/context.status.template.json",
        "knowledge/sov/cloudflare/schemas/resource.reconcile.input_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.reconcile.request_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.reconcile.result_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.reconcile.template.json",
        "knowledge/sov/cloudflare/schemas/resource.status.input_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.status.request_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.status.result_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.status.template.json",
        "knowledge/sov/cloudflare/schemas/capability.describe.input_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.describe.template.json",
        "knowledge/sov/cloudflare/schemas/capability.list.input_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.list.template.json",
        "knowledge/sov/cloudflare/schemas/capability.schema.input_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.schema.template.json",
        "knowledge/sov/cloudflare/schemas/capability.template.input_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.template.template.json",
        "knowledge/sov/cloudflare/schemas/context.apply.input_schema.json",
        "knowledge/sov/cloudflare/schemas/context.apply.template.json",
        "knowledge/sov/cloudflare/schemas/context.inspect.input_schema.json",
        "knowledge/sov/cloudflare/schemas/context.inspect.template.json",
        "knowledge/sov/cloudflare/schemas/context.plan.input_schema.json",
        "knowledge/sov/cloudflare/schemas/context.plan.template.json",
        "knowledge/sov/cloudflare/schemas/installation.apply.input_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.apply.template.json",
        "knowledge/sov/cloudflare/schemas/installation.inspect.input_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.inspect.template.json",
        "knowledge/sov/cloudflare/schemas/installation.list.input_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.list.template.json",
        "knowledge/sov/cloudflare/schemas/installation.plan.input_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.plan.template.json",
        "knowledge/sov/cloudflare/schemas/installation.reconcile.input_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.reconcile.template.json",
        "knowledge/sov/cloudflare/schemas/installation.status.input_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.status.template.json",
        "knowledge/sov/cloudflare/schemas/project.build.input_schema.json",
        "knowledge/sov/cloudflare/schemas/project.build.request_schema.json",
        "knowledge/sov/cloudflare/schemas/project.build.result_schema.json",
        "knowledge/sov/cloudflare/schemas/project.build.template.json",
        "knowledge/sov/cloudflare/schemas/project.inspect.input_schema.json",
        "knowledge/sov/cloudflare/schemas/project.inspect.request_schema.json",
        "knowledge/sov/cloudflare/schemas/project.inspect.result_schema.json",
        "knowledge/sov/cloudflare/schemas/project.inspect.template.json",
        "knowledge/sov/cloudflare/schemas/project.migrate.input_schema.json",
        "knowledge/sov/cloudflare/schemas/project.migrate.request_schema.json",
        "knowledge/sov/cloudflare/schemas/project.migrate.result_schema.json",
        "knowledge/sov/cloudflare/schemas/project.migrate.template.json",
        "knowledge/sov/cloudflare/schemas/project.plan.input_schema.json",
        "knowledge/sov/cloudflare/schemas/project.plan.request_schema.json",
        "knowledge/sov/cloudflare/schemas/project.plan.result_schema.json",
        "knowledge/sov/cloudflare/schemas/project.plan.template.json",
        "knowledge/sov/cloudflare/schemas/project.prepare.input_schema.json",
        "knowledge/sov/cloudflare/schemas/project.prepare.request_schema.json",
        "knowledge/sov/cloudflare/schemas/project.prepare.result_schema.json",
        "knowledge/sov/cloudflare/schemas/project.prepare.template.json",
        "knowledge/sov/cloudflare/schemas/project.reconcile.input_schema.json",
        "knowledge/sov/cloudflare/schemas/project.reconcile.request_schema.json",
        "knowledge/sov/cloudflare/schemas/project.reconcile.result_schema.json",
        "knowledge/sov/cloudflare/schemas/project.reconcile.template.json",
        "knowledge/sov/cloudflare/schemas/project.status.input_schema.json",
        "knowledge/sov/cloudflare/schemas/project.status.request_schema.json",
        "knowledge/sov/cloudflare/schemas/project.status.result_schema.json",
        "knowledge/sov/cloudflare/schemas/project.status.template.json",
        "knowledge/sov/cloudflare/schemas/project.deploy.input_schema.json",
        "knowledge/sov/cloudflare/schemas/project.deploy.template.json",
        "knowledge/sov/cloudflare/schemas/resource.apply.input_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.apply.template.json",
        "knowledge/sov/cloudflare/schemas/resource.inspect.input_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.inspect.template.json",
        "knowledge/sov/cloudflare/schemas/resource.plan.input_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.plan.request_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.plan.result_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.plan.template.json",
        "knowledge/sov/cloudflare/schemas/resource.list.input_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.list.template.json",
        "knowledge/sov/cloudflare/schemas/capability.describe.request_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.describe.result_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.list.request_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.list.result_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.schema.request_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.schema.result_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.template.request_schema.json",
        "knowledge/sov/cloudflare/schemas/capability.template.result_schema.json",
        "knowledge/sov/cloudflare/schemas/context.apply.request_schema.json",
        "knowledge/sov/cloudflare/schemas/context.apply.result_schema.json",
        "knowledge/sov/cloudflare/schemas/context.inspect.request_schema.json",
        "knowledge/sov/cloudflare/schemas/context.inspect.result_schema.json",
        "knowledge/sov/cloudflare/schemas/context.plan.request_schema.json",
        "knowledge/sov/cloudflare/schemas/context.plan.result_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.apply.request_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.apply.result_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.inspect.request_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.inspect.result_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.list.request_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.list.result_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.plan.request_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.plan.result_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.reconcile.request_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.reconcile.result_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.status.request_schema.json",
        "knowledge/sov/cloudflare/schemas/installation.status.result_schema.json",
        "knowledge/sov/cloudflare/schemas/project.deploy.request_schema.json",
        "knowledge/sov/cloudflare/schemas/project.deploy.result_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.apply.request_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.apply.result_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.inspect.request_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.inspect.result_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.list.request_schema.json",
        "knowledge/sov/cloudflare/schemas/resource.list.result_schema.json",
        "knowledge/sov/cloudflare/c0/schema-catalogue.json"
    });
    return std::find(authorized_paths.begin(), authorized_paths.end(), relative_path) != authorized_paths.end();
}

bool check_path_absence(const fs::path& repo_root, const std::string& relative_path, const std::string& reason, ArtifactCheckResult& result) {
    fs::path p = repo_root / relative_path;
    if (fs::exists(p)) {
        result.success = false;
        result.messages.push_back(format_evidence(EvidenceCategory::Violation, "artifact.unauthorized", "path=" + relative_path + " reason=" + reason));
        return false;
    } else {
        result.messages.push_back(format_evidence(EvidenceCategory::Pass, "artifact.absent", "path=" + relative_path));
        return true;
    }
}

ArtifactCheckResult check_unauthorized_artifacts(const std::string& repo_root) {
    ArtifactCheckResult result;
    result.success = true;
    fs::path root(repo_root);

    // A. Publication/docs artifacts
    const std::array<std::string, 4> pub_paths = {
        "docs", "mint.json", "mintlify.json", ".mintlify"
    };
    for (const auto& path : pub_paths) {
        check_path_absence(root, path, "publication_not_authorized", result);
    }

    // B. Generated projection directories
    const std::array<std::string, 16> gen_paths = {
        "generated", "projections",
        "knowledge/generated", "knowledge/projections",
        "knowledge/skvi/generated", "knowledge/skvi/projections",
        "knowledge/sclv/generated", "knowledge/sclv/projections",
        "knowledge/sacv/generated", "knowledge/sacv/projections",
        "knowledge/sodv/generated", "knowledge/sodv/projections",
        "knowledge/ssfv/generated", "knowledge/ssfv/projections",
        "tools/symphony-validator/generated", "tools/symphony-validator/projections"
    };
    for (const auto& path : gen_paths) {
        check_path_absence(root, path, "generated_projection_not_authorized", result);
    }

    // C. Projection files under knowledge/
    const std::array<std::string, 10> proj_exts = {
        ".json", ".jsonl", ".duckdb", ".db", ".sqlite", ".h5", ".hdf5", ".graphml", ".gexf", ".dot"
    };
    
    fs::path knowledge_dir = root / "knowledge";
    bool found_projection = false;
    if (fs::exists(knowledge_dir) && fs::is_directory(knowledge_dir)) {
        for (auto const& dir_entry : fs::recursive_directory_iterator(knowledge_dir)) {
            if (dir_entry.is_regular_file()) {
                std::string ext = dir_entry.path().extension().string();
                for (const auto& proj_ext : proj_exts) {
                    if (ext == proj_ext) {
                        std::string rel_path = fs::relative(dir_entry.path(), root).string();
                        if (ext == ".json" && is_authorized_canonical_json(rel_path)) {
                            const std::string authority = rel_path.starts_with("knowledge/schemas/v1/validation-")
                                ? "knowledge/VALIDATION.md"
                                : rel_path.starts_with("knowledge/schemas/v1/foundation-lifecycle-")
                                ? "knowledge/FOUNDATIONAL-LIFECYCLE.md"
                                : rel_path == "knowledge/schemas/v1/temporal.schema.json"
                                ? "knowledge/TIME.md"
                                : rel_path.starts_with("knowledge/stav/")
                                ? "knowledge/stav/SPEC.md"
                                : rel_path == "knowledge/scv/schemas/v1/capture-index.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/corpus.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/corpus-operation.schema.json"
                                ? "knowledge/scv/CORPUS.md"
                                : rel_path == "knowledge/scv/schemas/v1/scv-bundle-workflow.schema.json" || rel_path == "knowledge/scv/schemas/v1/scv-bundle-obligation-link.schema.json"
                                ? "knowledge/scv/BUNDLE-WORKFLOWS.md"
                                : rel_path == "knowledge/scv/schemas/v1/bundle.schema.json"
                                ? "knowledge/scv/BUNDLES.md"
                                : rel_path == "knowledge/scv/schemas/v1/obligation.schema.json" || rel_path == "knowledge/scv/schemas/v1/scv-obligation-link.schema.json"
                                ? "knowledge/scv/OBLIGATIONS.md"
                                : rel_path == "knowledge/scv/schemas/v1/scv-composition-workflow.schema.json"
                                ? "knowledge/scv/COMPOSITION-WORKFLOWS.md"
                                : rel_path == "knowledge/scv/schemas/v1/administration.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/engine-descriptor-v2.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/profile-preparation.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/qxctl-error.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/schema-catalog.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/schema-discovery.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/provider-coverage.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/scv-artifact.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/scv-workflow.schema.json"
                                ? "knowledge/scv/AGENT-WORKFLOWS.md"
                                : rel_path == "knowledge/scv/schemas/v1/interpretation-profile.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/provider-interpretation.schema.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/connection-operation.schema.json"
                                ? "knowledge/scv/INTERPRETATION.md"
                                : rel_path == "knowledge/scv/OWNER-INTERFACE.json" ||
                                  rel_path == "knowledge/scv/schemas/v1/owner-interface.schema.json"
                                ? "knowledge/scv/OWNER-INTERFACE.md"
                                : rel_path == "knowledge/scv/schemas/v1/provider-pack.schema.json"
                                ? "knowledge/scv/PROVIDER-PACKS.md"
                                : rel_path == "knowledge/scv/schemas/v1/composition.schema.json"
                                ? "knowledge/scv/COMPOSITION.md"
                                : rel_path.starts_with("knowledge/scv/")
                                ? "knowledge/scv/SOURCE-KNOWLEDGE.md"
                                : rel_path.starts_with("knowledge/ssiag/")
                                    ? "knowledge/ssiag/SPEC.md"
                                : rel_path.starts_with("knowledge/skvi/")
                                    ? "knowledge/skvi/SPEC.md"
                                    : rel_path.starts_with("knowledge/sclv/")
                                        ? "knowledge/sclv/SPEC.md"
                                    : rel_path.starts_with("knowledge/sacv/")
                                        ? "knowledge/sacv/SPEC.md"
                                    : rel_path.starts_with("knowledge/sodv/")
                                        ? "knowledge/sodv/SPEC.md"
                                    : rel_path.starts_with("knowledge/ssfv/")
                                        ? "knowledge/ssfv/SPEC.md"
                                    : rel_path.starts_with("knowledge/sav/")
                                        ? "knowledge/sav/SPEC.md"
                                    : rel_path.starts_with("knowledge/sev/")
                                        ? "knowledge/sev/SPEC.md"
                                    : "knowledge/SPEC.md";
                            result.messages.push_back(format_evidence(EvidenceCategory::Pass, "artifact.canonical_json_authorized", "path=" + rel_path + " authority=" + authority));
                            break;
                        }
                        found_projection = true;
                        result.success = false;
                        result.messages.push_back(format_evidence(EvidenceCategory::Violation, "artifact.unauthorized", "path=" + rel_path + " reason=projection_file_not_authorized"));
                        break;
                    }
                }
            }
        }
    }
    
    if (!found_projection) {
        result.messages.push_back(format_evidence(EvidenceCategory::Pass, "artifact.projection_files_absent", "root=knowledge"));
    }

    // D. Schema/template artifacts
    const std::array<std::string, 6> schema_paths = {
        "schemas", "schema", "templates",
        "tools/symphony-validator/schemas",
        "tools/symphony-validator/schema",
        "tools/symphony-validator/templates"
    };
    for (const auto& path : schema_paths) {
        check_path_absence(root, path, "schema_template_not_authorized", result);
    }

    return result;
}
