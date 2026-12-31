# Symphony Feature Administration Profile

## Status

Canonical reviewed policy for `symphony.knowledge.feature-administration-profile.v1`, retaining the `enforce_new_records` gate and explicitly partial catalog.

## Current Baseline

- profile ID: `symphony.registered-features.administration.v1`
- SSFV source: `knowledge/ssfv/REGISTRY.md`
- catalog scope: `registered_partial_catalog`
- catalog complete: `false`
- registered feature count: `156`
- reviewed interaction expectations: `431`
- forward gate: `enforce_new_records`

The 156 registered feature IDs appear exactly once. Their 431 reviewed expectations comprise 420 required, 9 prohibited and 2 not-applicable interactions. Runtime-only and system-orchestrated exceptions retain their owner evidence. The SCV increment adds explicit domain-engine operation mappings and a separately owned qxctl adapter for immutable corpus retention, profile/connection evidence and protected source/graph administration. A source or graph result is not permission, durable selection or a provider action.

## Exact Machine Evidence

The profile digest is `sha256:947497822550814e07486c58c2372e53086402c7ee0664befcb03747ad96385f`. Its bound SSFV registry digest is `sha256:a3fef8f998dfc2decdecbe17aea23ee708c79f358994fd9253fc2d49f80069a3`. The expected qxctl registry has 537 leaves with digest `sha256:41e7fdde654e400d6c62fc2cc60b89d3bcad377e0e45452b31736665104db0ea`. These are source-level mappings; installed acceptance also requires exact owner descriptors, receipts and exercised process/storage boundaries. Catalog completeness remains false.

## Advancement

The gate is now `enforce_new_records`. Every new SSFV record MUST add a reviewed administration expectation, evidence-backed exception, or finite acyclic inherited expectation in the same ratified change. Empty expectation arrays and `delivery: unreviewed` fail both enforcement gates; JSON Schema provides structural closure, while the engine and validator enforce that cross-record policy. `enforce_all_records` remains separately gated because this profile adjudicates only the registered partial catalog and does not prove repository-wide feature completeness. This profile never changes SSFV's partial-catalog status.

Normalized profile JSON is governed by `knowledge/schemas/v1/feature-administration-profile.schema.json`; it is derived from this policy, the exact SSFV registry, and reviewed mappings. It is not an independently editable source of feature semantics.

## Required Checks

- profile feature IDs are unique and equal the exact registered set for the bound registry digest;
- interaction keys are unique within each feature;
- command and engine-operation IDs resolve in their bound expected registries/descriptors;
- inherited feature and interaction references resolve, preserve requirement meaning, and form no cycle;
- prohibited and not-applicable expectations carry no executable mapping;
- unreviewed expectations remain visible debt;
- expected command coverage remains evaluable with no observed qxctl manifest;
- observed qxctl and installed-engine compatibility affect only live state;
- authorization evidence affects only authorization state.

## Non-Authorization

This bootstrap profile does not declare all Symphony features known, grant an exemption by omission, authorize a command or operation, change module installation state, or permit canonical apply.

The four SCLV historical-warning commands extend the existing governed-validation configure, discover and inspect expectations. They select exact historical-reference subjects and reuse local acknowledgement and reopening. They add no independent feature or expectation and do not supply delivery acceptance state.

The SQV increment adds runtime-only invocation expectations for exact C++26 SQAV, SQFV, SQMV, SQTV, SQPV and SQDV library contracts; no SQV command or process is inferred from those records.

The SQAV Databento DBNv1/v3 MBO file library has its own runtime-only invocation expectation; it supplies no network or credential command.

The non-live SQV administration pass adds six exact native owner adapters and seven canonical leaves. Metadata projections, flow resource trials, integer selection and retained-state inspection share schema/template and discovery paths. Read-only observation does not recover storage or activate providers.

The SNV increment adds five independently installed semantic engines and one neutral shared SDK. Fifteen canonical qxctl leaves cover typed validation/proposals, naming, exact replay, receipt-bound resources, immutable evidence retention and SSIAG-backed named-view selection/recovery. The 31 new reviewed expectations distinguish native pure interpretation from Go filesystem administration. The separately selected optional local collector now adds `snv observe` as the sixteenth SNV leaf. Its three reviewed expectations require exact discovery and native inspection, and mark activation/docking/service lifecycle not applicable. Five semantic engines remain distinct from this independent module. Live buses, provider provisioning and data erasure remain outside the admitted scope.

The November 7 C0/I1 increment adds two experimental features and twelve exact qxctl leaves for the independent SOV Cloudflare adapter. Provider/transport operations remain documentary unavailable capabilities. The profile remains a partial registered catalog, not a claim of every Cloudflare API being administered.

SDV adds twelve commands for verified snapshot and companion reads. One provider feature maps to inspect, query and validate interactions. All three require host-selected immutable evidence. The C++ SDK and replay adapter share an additional linked runtime feature. Its host grants do not enable process-client mutations.
