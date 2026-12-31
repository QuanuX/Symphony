# Symphony Semantic Feature Vector Registry

## Status

Canonical SSFV feature-routing registry. The partial catalog routes 156 experimental records across 72 owner scopes enumerated by `COVERAGE.md`.

## Purpose

Map each stable SSFV feature identity to one canonical distributed owner record without centralizing or duplicating feature semantics.

## Entry Model

Each entry MUST provide, in this exact order:

- `feature_id`: stable SSFV identity;
- `feature_file`: repository-relative canonical `FEATURES.md`;
- `owner_contract`: repository-relative owning Contract Quad file;
- `source_scope`: explicit repository-relative source scope;
- `status`: `experimental`, `implemented`, `deprecated`, or `retired`;
- `parent_feature_id`: stable SSFV identity or `none`;
- `record_digest`: lowercase `sha256:` digest of the normalized feature record;
- `notes`: safe routing context.

## Canonical Markdown Grammar

Each entry is one contiguous ordered block using Markdown list items in `- field: value` form. Outer backticks are presentation delimiters only. Duplicate, unknown, missing, empty, or reordered fields fail validation.

`feature_id` MUST be globally unique. One source scope maps to exactly one `feature_file` plus `owner_contract` routing tuple, and several feature IDs MAY share that tuple. A feature identity appears in exactly one owner file. Paths MUST be normalized, repository-relative, and no-follow. The exact literal `.` represents repository-root source scope and owns root `FEATURES.md`; every other source scope owns `<source_scope>/FEATURES.md`. Every registered file MUST also be indexed by SKVI.

The literal `None.` beneath `## Canonical Entries` is the only valid empty-registry representation. It is removed atomically with the first ratified entry and MUST NOT coexist with entry blocks.

## Canonical Entries

- feature_id: `ssfv:symphony:accordare-stav-producer`
- feature_file: `modules/accordare-stav-producer/FEATURES.md`
- owner_contract: `modules/accordare-stav-producer/SPEC.md`
- source_scope: `modules/accordare-stav-producer`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:c34d30d9c743a6faaf853a2b26850f103ea5f179c391ad4e14f3f8afc12b1e42`
- notes: Architect-ratified runtime boundary for authenticated, closed-vocabulary, crash-durable SAV Named Version audit production without arbitrary qxctl append authority.

- feature_id: `ssfv:symphony:accordare-stav-producer.grant-administration`
- feature_file: `modules/accordare-stav-producer/FEATURES.md`
- owner_contract: `modules/accordare-stav-producer/SPEC.md`
- source_scope: `modules/accordare-stav-producer`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:accordare-stav-producer`
- record_digest: `sha256:167bf70841baf6f361618e6c8a743d465ac48a4a7b8078116eda5c03fcd165ed`
- notes: Architect-ratified qxctl circuit for exact SSIAG-authorized Accordare grant install/remove with stopped-authority CAS and two-sided recovery.

- feature_id: `ssfv:symphony:accordare-stav-producer.intent-durability`
- feature_file: `modules/accordare-stav-producer/FEATURES.md`
- owner_contract: `modules/accordare-stav-producer/SPEC.md`
- source_scope: `modules/accordare-stav-producer`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:accordare-stav-producer`
- record_digest: `sha256:5c3b23317c3718afdfcd773f418bb3442b946d4d4063a4f7f626029426422145`
- notes: Architect-ratified two-phase audit intent durability with exact command retry, typed terminal outcomes, and separate intent/append recovery state.

- feature_id: `ssfv:symphony:accordare-stav-producer.native-supervision`
- feature_file: `modules/accordare-stav-producer/FEATURES.md`
- owner_contract: `modules/accordare-stav-producer/SPEC.md`
- source_scope: `modules/accordare-stav-producer`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:accordare-stav-producer`
- record_digest: `sha256:3c0f644c2ca3be8a1a511ecc8d9268be254f6b40e217a728a7bf44cda082b5b1`
- notes: Architect-ratified independent macOS/Linux producer liveness descriptors and exact receipt-bound qxctl administration.

- feature_id: `ssfv:symphony:knowledge-session-coordinator`
- feature_file: `modules/knowledge-session-coordinator/FEATURES.md`
- owner_contract: `modules/knowledge-session-coordinator/SPEC.md`
- source_scope: `modules/knowledge-session-coordinator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:1daaf8ad5bbdd6f736422dceaa90b58b1eeeea40b1ff844a6ea94db549eb7d29`
- notes: Partial-catalog record for durable reconciliation, SSIAG-authorized authenticated sessions, persistent SSFV baseline maintenance, explicit idempotent qxctl host-event convergence, protected desired-profile and observation administration, dependency planning, report/apply journal recovery, and serialized externally executed lifecycle actions including authenticated Maestro presence.

- feature_id: `ssfv:symphony:knowledge-session-coordinator.authority-epochs`
- feature_file: `modules/knowledge-session-coordinator/FEATURES.md`
- owner_contract: `modules/knowledge-session-coordinator/SPEC.md`
- source_scope: `modules/knowledge-session-coordinator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:knowledge-session-coordinator`
- record_digest: `sha256:ee5c2ccf2726c0ddd8244bc2649583b6cb1c33b5e4874bc9fcd294dc37a95c93`
- notes: Architect-ratified F1 nested record for Durable authenticated authority epochs; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:knowledge-session-coordinator.lifecycle-apply-coordination`
- feature_file: `modules/knowledge-session-coordinator/FEATURES.md`
- owner_contract: `modules/knowledge-session-coordinator/SPEC.md`
- source_scope: `modules/knowledge-session-coordinator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:knowledge-session-coordinator`
- record_digest: `sha256:d3e7e843ce548ff616e6e3949d32b2f5c9e708013450cb4db27f38765466e10e`
- notes: Architect-ratified F1 nested record for Durable lifecycle apply coordination; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:knowledge-session-coordinator.lifecycle-planning`
- feature_file: `modules/knowledge-session-coordinator/FEATURES.md`
- owner_contract: `modules/knowledge-session-coordinator/SPEC.md`
- source_scope: `modules/knowledge-session-coordinator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:knowledge-session-coordinator`
- record_digest: `sha256:8cdbd404474d2347a6707dd7646a99da7e036d5b498158e61883cb3092376192`
- notes: Architect-ratified F1 nested record for Deterministic two-way lifecycle planning; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:knowledge-session-coordinator.named-version-durability`
- feature_file: `modules/knowledge-session-coordinator/FEATURES.md`
- owner_contract: `modules/knowledge-session-coordinator/SPEC.md`
- source_scope: `modules/knowledge-session-coordinator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:knowledge-session-coordinator`
- record_digest: `sha256:b7663827f3c5da9d5d6ff529cd847416b039585c05c8cc265ec1009ac872eeaa`
- notes: Architect-ratified F1 nested record for protected immutable SAV Named Version durability; coverage remains partial and canonical apply and STAV append remain disabled.

- feature_id: `ssfv:symphony:knowledge-session-coordinator.reconciliation`
- feature_file: `modules/knowledge-session-coordinator/FEATURES.md`
- owner_contract: `modules/knowledge-session-coordinator/SPEC.md`
- source_scope: `modules/knowledge-session-coordinator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:knowledge-session-coordinator`
- record_digest: `sha256:e9fdbabf69f87094cf927d43de8a3e4842597ea4735280d254b69640ac29a2df`
- notes: Architect-ratified F1 nested record for Durable worktree reconciliation contexts; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:knowledge-session-coordinator.semantic-maintenance`
- feature_file: `modules/knowledge-session-coordinator/FEATURES.md`
- owner_contract: `modules/knowledge-session-coordinator/SPEC.md`
- source_scope: `modules/knowledge-session-coordinator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:knowledge-session-coordinator`
- record_digest: `sha256:023e39ed455bb77d8584094004fff11b1eb9f1b4aeddc101224bcb4502d42a45`
- notes: Architect-ratified F1 nested record for Persistent SSFV semantic-maintenance lineage; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:knowledge-vector-engine-foundation`
- feature_file: `libraries/knowledge-vector-engine-cpp/FEATURES.md`
- owner_contract: `libraries/knowledge-vector-engine-cpp/SPEC.md`
- source_scope: `libraries/knowledge-vector-engine-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:9d5669b210fc3be63d1eae2ccf7bad377df79a9579d2377b18f4e5daf3b4c409`
- notes: First partial bootstrap record for the implemented authority-free shared C++ mechanics, including canonical STSC Gregorian and UTC representation validation.

- feature_id: `ssfv:symphony:knowledge-vector-engine-foundation.bounded-process-protocol`
- feature_file: `libraries/knowledge-vector-engine-cpp/FEATURES.md`
- owner_contract: `libraries/knowledge-vector-engine-cpp/SPEC.md`
- source_scope: `libraries/knowledge-vector-engine-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:knowledge-vector-engine-foundation`
- record_digest: `sha256:08cc7ed6934aa426fea21eb91a102f31f950c7534587843e351bacf628fb49a6`
- notes: Architect-ratified F3 nested record for bounded deterministic engine-process protocol behavior; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:knowledge-vector-engine-foundation.content-addressed-evidence-snapshots`
- feature_file: `libraries/knowledge-vector-engine-cpp/FEATURES.md`
- owner_contract: `libraries/knowledge-vector-engine-cpp/SPEC.md`
- source_scope: `libraries/knowledge-vector-engine-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:knowledge-vector-engine-foundation`
- record_digest: `sha256:f8f78501ea292af6cc8f98819c072015920f19b71701e8d79865eecb23650e69`
- notes: Architect-ratified F3 nested record for no-follow content-addressed evidence snapshots; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:knowledge-vector-engine-foundation.temporal-representation-conformance`
- feature_file: `libraries/knowledge-vector-engine-cpp/FEATURES.md`
- owner_contract: `libraries/knowledge-vector-engine-cpp/SPEC.md`
- source_scope: `libraries/knowledge-vector-engine-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:knowledge-vector-engine-foundation`
- record_digest: `sha256:dd17771aaf383b03a26c60b5b9de7f3488bccbe6d6dca644ad9cb1fc988fc1eb`
- notes: Architect-ratified F3 nested record for canonical temporal representation conformance; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:maestro-presence-authority`
- feature_file: `modules/maestro/FEATURES.md`
- owner_contract: `modules/maestro/SPEC.md`
- source_scope: `modules/maestro`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:89076bde7da3ddc19c185e1c05025e5d822c5e31ab6e299d6c4c6df5e86c5084`
- notes: Partial-catalog record for exact authenticated per-TOPS/per-receptor docking presence, complete read-only derived inventory, lifecycle integration, semantic retry, and evidence-preserving recovery without engine execution.

- feature_id: `ssfv:symphony:maestro-presence-authority.complete-inventory`
- feature_file: `modules/maestro/FEATURES.md`
- owner_contract: `modules/maestro/SPEC.md`
- source_scope: `modules/maestro`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:maestro-presence-authority`
- record_digest: `sha256:3b2d52f891adfd29b8908cae7304d3ed20114c03b52432ece8dc4a26445311f2`
- notes: Architect-ratified F1 nested record for Complete derived Maestro receptor inventory; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:platform`
- feature_file: `knowledge/platform/FEATURES.md`
- owner_contract: `knowledge/platform/INTENT.md`
- source_scope: `knowledge/platform`
- status: `experimental`
- parent_feature_id: `none`
- record_digest: `sha256:f870ce3880080728d779dd2892ef799d3e3294b30ea610358957bda665a1312c`
- notes: Repository-root capability record; bootstrap coverage is explicitly partial and does not imply production readiness or complete catalog coverage.

- feature_id: `ssfv:symphony:qxctl`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:7f066bec765e90b523f722f87807e5eff2255ff7eebada5296eef30318deffb1`
- notes: Partial-catalog record for the Go Cobra/Viper administrative and query surface, including the explicit Linux report-only lifecycle receptor, across independently installed Symphony modules.

- feature_id: `ssfv:symphony:qxctl.authenticated-sessions`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:1849a565bec4f523feef072dd22afdeec3a46934cec827adc852e250427200ae`
- notes: Architect-ratified F1 nested record for Authenticated knowledge-session administration; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:qxctl.command-registry`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:3bc82d569b3020164cb42dee284138b84d2c53201d0c4c6bd67e88cfcb3537f9`
- notes: Architect-ratified command identity and coverage registry for deterministic headless administration evidence; coverage remains partial and no dynamic command or authority claim is implied.

- feature_id: `ssfv:symphony:qxctl.engine-bindings`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:0a44e8d17d8914cc468a957d59e34bb1d77d1873964b60cf56d50445b5070b40`
- notes: Architect-ratified F1 nested record for Exact installed knowledge-engine bindings; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:qxctl.governed-validation`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:8c3a507137de4a9bf1e9af1d289c0eea8a110a7127581b7b09f980b1809913b7`
- notes: Architect-ratified F1 nested record for Governed repository validation evidence; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:qxctl.invariant-assurance`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:c42aa96434fd1ae140a1515aadbbed21094429a1331cc82550e9364bc0ebf39b`
- notes: Architect-ratified headless invariant status, list, show, and exact-validator check administration; coverage remains partial and qxctl does not own invariant semantics.

- feature_id: `ssfv:symphony:qxctl.lifecycle-convergence`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:d61cfc990fd6c67ac9536b611897faabe8bc7bdcaacbc33bfc3b299e09cdb32c`
- notes: Architect-ratified F1 nested record for Two-way module lifecycle convergence; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:qxctl.linux-host-receptor`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:53b41299a29bf0260f87c93ab183f3e5b36dca3576ca5474a7ebb264ba57ec2f`
- notes: Architect-ratified F1 nested record for Explicit Linux report-only boot receptor; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:qxctl.maestro-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:68202bfea27e4bdf2dd578624ef4bfa1e7fec8549a055ef8e9b3facb1109794a`
- notes: Architect-ratified F1 nested record for Authenticated Maestro receptor administration; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:qxctl.scv-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:d5f564d236ed37302c661f356c5ccf431260506a2185da3b230a2911ec394fb2`
- notes: Architect-ratified bounded SCV source-knowledge increment; private source/graph evidence remains separate from provider or canonical authority.

- feature_id: `ssfv:symphony:qxctl.ssiag-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:18cf05505e688f4725b045fb2aae1aec85d85e8ec627d3798cbc9a800c875053`
- notes: Architect-ratified F1 nested record for SSIAG policy, decision, enrollment, and native-supervision administration; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:qxctl.stav-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:2d76950f2763e2f1d9cb08162f0986fa44d590a979113df100cd401347a1259f`
- notes: Architect-ratified F1 nested record for STAV audit, enrollment, and native-supervision administration; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sacv-engine`
- feature_file: `modules/sacv-engine/FEATURES.md`
- owner_contract: `modules/sacv-engine/SPEC.md`
- source_scope: `modules/sacv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:c9e2817a941b4c6e36943ea78d510141d64fb2c13df6c8125b8c4337d2fdf94c`
- notes: Partial-catalog record for bounded read-only SACV API-contract governance behavior.

- feature_id: `ssfv:symphony:sacv-engine.api-contract-conformance`
- feature_file: `modules/sacv-engine/FEATURES.md`
- owner_contract: `modules/sacv-engine/SPEC.md`
- source_scope: `modules/sacv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sacv-engine`
- record_digest: `sha256:8d425abfcf727a291f71e2c4bee05db30f1cd89fa1409324bdeeb60c3f220a42`
- notes: Architect-ratified F3 nested record for registered OpenAPI contract conformance; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sacv-engine.contract-inventory-projection`
- feature_file: `modules/sacv-engine/FEATURES.md`
- owner_contract: `modules/sacv-engine/SPEC.md`
- source_scope: `modules/sacv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sacv-engine`
- record_digest: `sha256:ea0c7675b59fb152538cc476f0a467187570ac4dbbdd4147eb99a184fdc72e57`
- notes: Architect-ratified F3 nested record for a rebuildable API contract inventory; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sacv-engine.contract-registration-proposal`
- feature_file: `modules/sacv-engine/FEATURES.md`
- owner_contract: `modules/sacv-engine/SPEC.md`
- source_scope: `modules/sacv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sacv-engine`
- record_digest: `sha256:042c13f44a424ce8197db9208c7fd49bac7f2b875be44c92dbd33b6ccbd4ea46`
- notes: Architect-ratified F3 nested record for content-addressed API registration proposals; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sacv-engine.openapi-compatibility-evidence`
- feature_file: `modules/sacv-engine/FEATURES.md`
- owner_contract: `modules/sacv-engine/SPEC.md`
- source_scope: `modules/sacv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sacv-engine`
- record_digest: `sha256:7e50a78ac6d732c6b2fbfae9402c97eea487e1a59c7c377aa2aa736aebe65b6c`
- notes: Architect-ratified F3 nested record for bounded OpenAPI compatibility evidence; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sav-engine`
- feature_file: `modules/sav-engine/FEATURES.md`
- owner_contract: `modules/sav-engine/SPEC.md`
- source_scope: `modules/sav-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:91989b034cc058220d8a747b0889f318f6ac7e4261c75e7ef4f276bc1bef6f6c`
- notes: Architect-ratified Accordare feature for independently installed CURRENT resolution and relationship evaluation; the catalog remains partial and the engine remains read-only.

- feature_id: `ssfv:symphony:sav-engine.current-accord`
- feature_file: `modules/sav-engine/FEATURES.md`
- owner_contract: `modules/sav-engine/SPEC.md`
- source_scope: `modules/sav-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sav-engine`
- record_digest: `sha256:02574216293a6ab3f104c19b9b30ba8a5682622380cf5e257d8205f9cc2237c9`
- notes: Nested SAV record for coverage-qualified CURRENT and deterministic accord evaluation, explanation, diff, and graph operations.

- feature_id: `ssfv:symphony:sav-engine.extension-capsule`
- feature_file: `modules/sav-engine/FEATURES.md`
- owner_contract: `modules/sav-engine/SPEC.md`
- source_scope: `modules/sav-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sav-engine`
- record_digest: `sha256:080b8b547d269c13336b9c779f54a7ae14b0af18800dba9fc2230db2baa30ada`
- notes: Nested SAV record for independently developed module admission evidence without installation or invented identities.

- feature_id: `ssfv:symphony:sav-engine.installation-blueprint`
- feature_file: `modules/sav-engine/FEATURES.md`
- owner_contract: `modules/sav-engine/SPEC.md`
- source_scope: `modules/sav-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sav-engine`
- record_digest: `sha256:a65126586438f58b832a24350028887064e627cf26204dce6f4a3bbf99cd6207`
- notes: Nested SAV record for acyclic, direction-aware, dynamically replanned Installation Blueprint readiness.

- feature_id: `ssfv:symphony:sav-engine.named-version`
- feature_file: `modules/sav-engine/FEATURES.md`
- owner_contract: `modules/sav-engine/SPEC.md`
- source_scope: `modules/sav-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sav-engine`
- record_digest: `sha256:60423331d8b23df470f6883a7cba8faf461a82083d7a59ee7075a7b54bf930bf`
- notes: Nested SAV record for immutable Named Version validation and deterministic lineage diffing without storage or sealing authority.

- feature_id: `ssfv:symphony:scev-cf-engine`
- feature_file: `modules/scev-cf-engine/FEATURES.md`
- owner_contract: `modules/scev-cf-engine/SPEC.md`
- source_scope: `modules/scev-cf-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:2f7ccb48eda77db046855a44dc531d12e37986424bc2066828d7d6dc55c83d37`
- notes: Architect-ratified bounded SCV source-knowledge increment; private source/graph evidence remains separate from provider or canonical authority.

- feature_id: `ssfv:symphony:scev-engine`
- feature_file: `modules/scev-engine/FEATURES.md`
- owner_contract: `modules/scev-engine/SPEC.md`
- source_scope: `modules/scev-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:d2babf89fbac7ede1cbe1ab4bc0f4cc11f8f0195db7fdad513643b71fbdb723c`
- notes: Architect-ratified bounded SCV source-knowledge increment; private source/graph evidence remains separate from provider or canonical authority.

- feature_id: `ssfv:symphony:schv-aws-engine`
- feature_file: `modules/schv-aws-engine/FEATURES.md`
- owner_contract: `modules/schv-aws-engine/SPEC.md`
- source_scope: `modules/schv-aws-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:ac1a52890bd5e477f8e6ce5b004f2c898d3ea6c986d684103386a71b6e6cfddb`
- notes: Architect-ratified bounded SCV source-knowledge increment; private source/graph evidence remains separate from provider or canonical authority.

- feature_id: `ssfv:symphony:schv-azure-engine`
- feature_file: `modules/schv-azure-engine/FEATURES.md`
- owner_contract: `modules/schv-azure-engine/SPEC.md`
- source_scope: `modules/schv-azure-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:48edcd356aa286345cf6df4816e8a42fa1a6b85f95d307ffa83ff4bb16ea3b0f`
- notes: Architect-ratified bounded SCV source-knowledge increment; private source/graph evidence remains separate from provider or canonical authority.

- feature_id: `ssfv:symphony:schv-do-engine`
- feature_file: `modules/schv-do-engine/FEATURES.md`
- owner_contract: `modules/schv-do-engine/SPEC.md`
- source_scope: `modules/schv-do-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:3f5957208008eaacf1160d044e2cb8115c7ba2cadac071a0442735d33d682aa3`
- notes: Architect-ratified bounded SCV source-knowledge increment; private source/graph evidence remains separate from provider or canonical authority.

- feature_id: `ssfv:symphony:schv-engine`
- feature_file: `modules/schv-engine/FEATURES.md`
- owner_contract: `modules/schv-engine/SPEC.md`
- source_scope: `modules/schv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:e1f2ab92b25f5854e698039eb950e765846059236621b5e4002e9dd6a46e6e3b`
- notes: Architect-ratified bounded SCV source-knowledge increment; private source/graph evidence remains separate from provider or canonical authority.

- feature_id: `ssfv:symphony:schv-gcp-engine`
- feature_file: `modules/schv-gcp-engine/FEATURES.md`
- owner_contract: `modules/schv-gcp-engine/SPEC.md`
- source_scope: `modules/schv-gcp-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:c9feb7d1328d22bbd0e943492584a99415f17cbd45a44a630fe11b0644d06a8e`
- notes: Architect-ratified bounded SCV source-knowledge increment; private source/graph evidence remains separate from provider or canonical authority.

- feature_id: `ssfv:symphony:sclv-engine`
- feature_file: `modules/sclv-engine/FEATURES.md`
- owner_contract: `modules/sclv-engine/SPEC.md`
- source_scope: `modules/sclv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:a176d14b53adab08034965e2a3cbe5f279cefc31bcf988a30ef0d8058080e5a1`
- notes: Partial-catalog record for bounded read-only SCLV change-truth governance behavior.

- feature_id: `ssfv:symphony:sclv-engine.append-only-ledger-assurance`
- feature_file: `modules/sclv-engine/FEATURES.md`
- owner_contract: `modules/sclv-engine/SPEC.md`
- source_scope: `modules/sclv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sclv-engine`
- record_digest: `sha256:52e3c1cf4c3145a72bb17b375842369262fc907a8a2a78116be0ff9e2192b35b`
- notes: Architect-ratified F3 nested record for append-only change-ledger assurance; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sclv-engine.disposable-provider-neutral-history`
- feature_file: `modules/sclv-engine/FEATURES.md`
- owner_contract: `modules/sclv-engine/SPEC.md`
- source_scope: `modules/sclv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sclv-engine`
- record_digest: `sha256:9b25a1a1cdf8865fb9ee9e0ee2e750206fcea35d75a730a07685049d4ac74fff`
- notes: Architect-ratified F3 nested record for a disposable provider-neutral change-history projection; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sclv-engine.evidence-bound-append-proposals`
- feature_file: `modules/sclv-engine/FEATURES.md`
- owner_contract: `modules/sclv-engine/SPEC.md`
- source_scope: `modules/sclv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sclv-engine`
- record_digest: `sha256:595f2ccf0bb49d624931a559f3440e022066a3b67c7ead9b52fa55bda5981496`
- notes: Architect-ratified F3 nested record for evidence-bound SCLV append proposals; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sclv-engine.forward-only-closure-recovery`
- feature_file: `modules/sclv-engine/FEATURES.md`
- owner_contract: `modules/sclv-engine/SPEC.md`
- source_scope: `modules/sclv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sclv-engine`
- record_digest: `sha256:64a6aa753c4ae9bee4f103566f83938b6de197ed846c1e470e2adec0272bfb00`
- notes: Architect-ratified F3 nested record for forward-only interrupted-closure recovery; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sclv-engine.provider-neutral-evidence-normalization`
- feature_file: `modules/sclv-engine/FEATURES.md`
- owner_contract: `modules/sclv-engine/SPEC.md`
- source_scope: `modules/sclv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sclv-engine`
- record_digest: `sha256:fa19e3b49c6c34cd552da01b1b163dce6e46d24cb3c4bf90cf0f78dc71dffe5d`
- notes: Architect-ratified F3 nested record for provider-neutral local-Git and air-gap evidence normalization; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:scv-engine`
- feature_file: `modules/scv-engine/FEATURES.md`
- owner_contract: `modules/scv-engine/SPEC.md`
- source_scope: `modules/scv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:054bc349b5ce0c78ef2b4422306933d9c33db449be0237013e9868c6f309a694`
- notes: Architect-ratified bounded SCV source-knowledge increment; private source/graph evidence remains separate from provider or canonical authority.

- feature_id: `ssfv:symphony:scv-graph-duckdb-connector`
- feature_file: `modules/scv-graph-duckdb-connector/FEATURES.md`
- owner_contract: `modules/scv-graph-duckdb-connector/SPEC.md`
- source_scope: `modules/scv-graph-duckdb-connector`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:7265404863b867e94e951a44b571e596c01ffc248949c3a4180c59c9b757f8b9`
- notes: Optional C++ DuckDB relational graph index with exact native semantic owner, immutable snapshots and qxctl recovery.

- feature_id: `ssfv:symphony:qxctl.shv-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:258c130a5e11673348d5ab2fd3604eee276bf6a8a376e9778a08fe33663a775e`
- notes: Bounded SHV source replay and generic graph exchange; caller choices and exact owners preserved.

- feature_id: `ssfv:symphony:shv-engine`
- feature_file: `modules/shv-engine/FEATURES.md`
- owner_contract: `modules/shv-engine/SPEC.md`
- source_scope: `modules/shv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:7b8c236f700a6e3e3a1def7e1a6c1e4eb217fd7383b3d68285f1693e0e86272a`
- notes: Bounded SHV source replay and generic graph exchange; caller choices and exact owners preserved.

- feature_id: `ssfv:symphony:shv-graph-adapter`
- feature_file: `modules/shv-graph-adapter/FEATURES.md`
- owner_contract: `modules/shv-graph-adapter/SPEC.md`
- source_scope: `modules/shv-graph-adapter`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:74ce622db099c740d385a6127dacca6e13979fe315da49116451292e92d55bf2`
- notes: Bounded SHV source replay and generic graph exchange; caller choices and exact owners preserved.

- feature_id: `ssfv:symphony:shv-source-engine`
- feature_file: `modules/shv-source-engine/FEATURES.md`
- owner_contract: `modules/shv-source-engine/SPEC.md`
- source_scope: `modules/shv-source-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:358c085929fc3c5ace288595c5ad04590a7ac9e583eb162dcef7e8ad0c4c8365`
- notes: Bounded SHV source replay and generic graph exchange; caller choices and exact owners preserved.

- feature_id: `ssfv:symphony:shv-partition-engine`
- feature_file: `modules/shv-partition-engine/FEATURES.md`
- owner_contract: `modules/shv-partition-engine/SPEC.md`
- source_scope: `modules/shv-partition-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:1e5f3fed714736f20292072ea055f0f855f8585b919d5a994493fd67b9238a39`
- notes: Bounded SHV source replay and generic graph exchange; caller choices and exact owners preserved.

- feature_id: `ssfv:symphony:shv-pdf-adapter`
- feature_file: `modules/shv-pdf-adapter/FEATURES.md`
- owner_contract: `modules/shv-pdf-adapter/SPEC.md`
- source_scope: `modules/shv-pdf-adapter`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:3f840024eeaea50cef7c5def87eb900f59a34fbcbd82752cdf85a6d09d6c1ee7`
- notes: Bounded SHV source replay and generic graph exchange; caller choices and exact owners preserved.

- feature_id: `ssfv:symphony:shv-graph-duckdb-connector`
- feature_file: `modules/shv-graph-duckdb-connector/FEATURES.md`
- owner_contract: `modules/shv-graph-duckdb-connector/SPEC.md`
- source_scope: `modules/shv-graph-duckdb-connector`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:1d4e97b6a72c57d0b6fe21932a22433ffa600213c43ded21ae1e3a6ba6879180`
- notes: Bounded SHV source replay and generic graph exchange; caller choices and exact owners preserved.

- feature_id: `ssfv:symphony:shv-publication-engine`
- feature_file: `modules/shv-publication-engine/FEATURES.md`
- owner_contract: `modules/shv-publication-engine/SPEC.md`
- source_scope: `modules/shv-publication-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:a7ee142d25a4cfaf1bb4fc9a422910352a54054a3e26f8c954b9279badfb3dd2`
- notes: Bounded SHV source replay and generic graph exchange; caller choices and exact owners preserved.

- feature_id: `ssfv:symphony:shv-profile-engine`
- feature_file: `modules/shv-profile-engine/FEATURES.md`
- owner_contract: `modules/shv-profile-engine/SPEC.md`
- source_scope: `modules/shv-profile-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:22a770aca5659df1cb42060204a359600c3ace12fc92c4673ddf1123b9246261`
- notes: Bounded SHV source replay and generic graph exchange; caller choices and exact owners preserved.

- feature_id: `ssfv:symphony:sev-engine`
- feature_file: `modules/sev-engine/FEATURES.md`
- owner_contract: `modules/sev-engine/SPEC.md`
- source_scope: `modules/sev-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:a00d9ffdb87ad805c8431c686340119dc871649ac76392255e4f60c839f2ed01`
- notes: Architect-ratified Accordare feature for report/proposal-only evolution and SCSEV consequence assessment; the catalog remains partial and apply remains external.

- feature_id: `ssfv:symphony:sev-engine.dynamic-evolution`
- feature_file: `modules/sev-engine/FEATURES.md`
- owner_contract: `modules/sev-engine/SPEC.md`
- source_scope: `modules/sev-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sev-engine`
- record_digest: `sha256:36d3e41c4c7b7ac5c4b5c0244b00f7583e4882f395925c06c3d01e00c1a79aeb`
- notes: Nested SEV record for evidence-bound cases, dependency-safe planning, reobservation, and forward-only recovery advice.

- feature_id: `ssfv:symphony:sev-engine.lifecycle-binding`
- feature_file: `modules/sev-engine/FEATURES.md`
- owner_contract: `modules/sev-engine/SPEC.md`
- source_scope: `modules/sev-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sev-engine`
- record_digest: `sha256:ff0ead9d595954898c7e8234e0941e2ad32155892c7d24e4c10c1b40dddf07a2`
- notes: Nested SEV record for immutable binding to the shared lifecycle stream without parallel persistence.

- feature_id: `ssfv:symphony:sev-engine.novelty-watch`
- feature_file: `modules/sev-engine/FEATURES.md`
- owner_contract: `modules/sev-engine/SPEC.md`
- source_scope: `modules/sev-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sev-engine`
- record_digest: `sha256:b3fcd81327d3dc8684f974ff8b0007e08086fb94387cbbfc4c6c9dfaee39d79f`
- notes: Nested SEV record for private offline novelty validation and explicit default-disabled watch-event coalescing.

- feature_id: `ssfv:symphony:sev-engine.scsev`
- feature_file: `modules/sev-engine/FEATURES.md`
- owner_contract: `modules/sev-engine/SPEC.md`
- source_scope: `modules/sev-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sev-engine`
- record_digest: `sha256:9cf6f9070ecac0adce561f18f6de0b49b3aafa3fbe4dc769785cfe3699bcdf3d`
- notes: Nested SEV record for deterministic qxctl and engine-operation consequence assessment without a second registry.

- feature_id: `ssfv:symphony:skvi-engine`
- feature_file: `modules/skvi-engine/FEATURES.md`
- owner_contract: `modules/skvi-engine/SPEC.md`
- source_scope: `modules/skvi-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:cb89dfa3ad4ec4400d2e3ef1b108cbccb102f41c0ee613aac312553d2daf18b2`
- notes: Partial-catalog record for bounded read-only SKVI routing governance behavior.

- feature_id: `ssfv:symphony:skvi-engine.content-addressed-index-change-proposals`
- feature_file: `modules/skvi-engine/FEATURES.md`
- owner_contract: `modules/skvi-engine/SPEC.md`
- source_scope: `modules/skvi-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:skvi-engine`
- record_digest: `sha256:729e7ed87d7945b93be320e45907ca78576318e23f727d73f1ff876c2fb26cbf`
- notes: Architect-ratified F3 nested record for content-addressed SKVI change proposals; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:skvi-engine.disposable-structural-projection`
- feature_file: `modules/skvi-engine/FEATURES.md`
- owner_contract: `modules/skvi-engine/SPEC.md`
- source_scope: `modules/skvi-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:skvi-engine`
- record_digest: `sha256:9cb53a42eae790bb36c1f06fe7588814edf982d5b9480659c6cec66080803b11`
- notes: Architect-ratified F3 nested record for a disposable SKVI structural projection; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:skvi-engine.structural-index-assurance`
- feature_file: `modules/skvi-engine/FEATURES.md`
- owner_contract: `modules/skvi-engine/SPEC.md`
- source_scope: `modules/skvi-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:skvi-engine`
- record_digest: `sha256:09c351ecc7d218aeee76b3f9369c98c65ceee20878a1cb57a752dd3b94bc30c3`
- notes: Architect-ratified F3 nested record for canonical index structural assurance; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sodv-engine`
- feature_file: `modules/sodv-engine/FEATURES.md`
- owner_contract: `modules/sodv-engine/SPEC.md`
- source_scope: `modules/sodv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:441de39e7b84f7315ebc37c0cc67c3736679b867c05bc0510f55a4aedbdefde7`
- notes: Partial-catalog record for bounded read-only SODV release-publication governance behavior.

- feature_id: `ssfv:symphony:sodv-engine.forward-release-record-proposal`
- feature_file: `modules/sodv-engine/FEATURES.md`
- owner_contract: `modules/sodv-engine/SPEC.md`
- source_scope: `modules/sodv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sodv-engine`
- record_digest: `sha256:b797ba4812fba1de31d3469336cc401cd8c9ea807a4353c68c11413817122e66`
- notes: Architect-ratified F3 nested record for forward-only release-record proposals; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sodv-engine.interrupted-publication-reconciliation`
- feature_file: `modules/sodv-engine/FEATURES.md`
- owner_contract: `modules/sodv-engine/SPEC.md`
- source_scope: `modules/sodv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sodv-engine`
- record_digest: `sha256:076668f893a27bee4e2ec9c1022340c4a5413a73189de5ed035b82a9ffb4e90c`
- notes: Architect-ratified F3 nested record for interrupted publication reconciliation; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sodv-engine.observed-publication-verification`
- feature_file: `modules/sodv-engine/FEATURES.md`
- owner_contract: `modules/sodv-engine/SPEC.md`
- source_scope: `modules/sodv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sodv-engine`
- record_digest: `sha256:7f265627e98145308be5f3b7ebef8025f0bffab01a07749b4e1a86fee564e427`
- notes: Architect-ratified F3 nested record for caller-observed publication verification; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sodv-engine.release-ledger-validation`
- feature_file: `modules/sodv-engine/FEATURES.md`
- owner_contract: `modules/sodv-engine/SPEC.md`
- source_scope: `modules/sodv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sodv-engine`
- record_digest: `sha256:3afc15b5952a1e5f3026495180761ac1b7d5846f13adfc3848b146956e330260`
- notes: Architect-ratified F3 nested record for append-only release-ledger validation; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sodv-engine.release-transaction-projection`
- feature_file: `modules/sodv-engine/FEATURES.md`
- owner_contract: `modules/sodv-engine/SPEC.md`
- source_scope: `modules/sodv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:sodv-engine`
- record_digest: `sha256:4b4f58ad687266e33feb00ca7c0a97a9488dd4ac8c0ee5e88dc597e1c2552ea7`
- notes: Architect-ratified F3 nested record for a rebuildable release-transaction projection; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:sqav-capture-cpp`
- feature_file: `modules/sqav-capture-cpp/FEATURES.md`
- owner_contract: `modules/sqav-capture-cpp/SPEC.md`
- source_scope: `modules/sqav-capture-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:2719047344c83c6273cf54e0076eadb24064a1c4aa2a6aa21fd79fc327224ea5`
- notes: Optional bounded C++26 original-byte capture and attributed source evidence; no provider connection or source authority is implied.

- feature_id: `ssfv:symphony:sqav-databento-dbn-cpp`
- feature_file: `modules/sqav-databento-dbn-cpp/FEATURES.md`
- owner_contract: `modules/sqav-databento-dbn-cpp/SPEC.md`
- source_scope: `modules/sqav-databento-dbn-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:e26c23c2c6c50f8a8652c06f5eb07843d106da98b4e2a943ae81985f84f2f403`
- notes: Bounded DBNv1/v3 single-schema MBO file fidelity and attributed capture; network sessions and entitlements remain separate.

- feature_id: `ssfv:symphony:sqdv-delivery-cpp`
- feature_file: `modules/sqdv-delivery-cpp/FEATURES.md`
- owner_contract: `modules/sqdv-delivery-cpp/SPEC.md`
- source_scope: `modules/sqdv-delivery-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:9fc437a5b7db78d4bb27b94edb3ab4a430a97f5841b165cc500aee72ca0e1953`
- notes: Bounded C++26 same-process delivery and exact resume; retained evidence inherits the selected SQPV guarantee and grants no recipient authority.

- feature_id: `ssfv:symphony:sqfv-batch-cpp`
- feature_file: `modules/sqfv-batch-cpp/FEATURES.md`
- owner_contract: `modules/sqfv-batch-cpp/SPEC.md`
- source_scope: `modules/sqfv-batch-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:9ad4d55a906ce406334e2101ca4b13a11dd55a73aca353e81afc04d7008077e3`
- notes: Trusted same-process SQFV batch, lease, bounded port, and local frame library; no SQV qxctl or process entry point, durable delivery, private access enforcement, provider, or network transport.

- feature_id: `ssfv:symphony:sqmv-metadata-cpp`
- feature_file: `modules/sqmv-metadata-cpp/FEATURES.md`
- owner_contract: `modules/sqmv-metadata-cpp/SPEC.md`
- source_scope: `modules/sqmv-metadata-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:c4b78c7e3abfae65c59e19f7f9ddf1cada29f3a6a69227e9bd3177bc2c1f6024`
- notes: Bounded native C++26 library; exact module contract and focused evidence define its implemented extent.

- feature_id: `ssfv:symphony:sqpv-local-store-cpp`
- feature_file: `modules/sqpv-local-store-cpp/FEATURES.md`
- owner_contract: `modules/sqpv-local-store-cpp/SPEC.md`
- source_scope: `modules/sqpv-local-store-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:696e5b7707700024d598647b06d6b31611b66e354c6767563207c59f4ec77ed6`
- notes: Bounded native C++26 library; exact module contract and focused evidence define its implemented extent.

- feature_id: `ssfv:symphony:sqtv-integer-conversion-cpp`
- feature_file: `modules/sqtv-integer-conversion-cpp/FEATURES.md`
- owner_contract: `modules/sqtv-integer-conversion-cpp/SPEC.md`
- source_scope: `modules/sqtv-integer-conversion-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:92665e589f40abbe230980fa334bdfc3dabac3d9cba3c218537792eb72f8feac`
- notes: Exact bounded integer representation conversion with preserved evidence and explicit input/operation lineage.

- feature_id: `ssfv:symphony:ssfv-engine`
- feature_file: `modules/ssfv-engine/FEATURES.md`
- owner_contract: `modules/ssfv-engine/SPEC.md`
- source_scope: `modules/ssfv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:e7faae1c0008cbd373a0a9786a0ebc8cdf3b47c3460d40b273caff1c58c5c0f5`
- notes: Partial-catalog record for bounded read-only SSFV semantic-feature governance behavior.

- feature_id: `ssfv:symphony:ssfv-engine.administration-assurance`
- feature_file: `modules/ssfv-engine/FEATURES.md`
- owner_contract: `modules/ssfv-engine/SPEC.md`
- source_scope: `modules/ssfv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssfv-engine`
- record_digest: `sha256:2b9314e31e80176a11e7f8e131b62a87a8f10cc236a7b000e45bb2114e59685e`
- notes: Architect-ratified engine-first feature-administration coverage and independent-module integration assessment; coverage remains partial and docking readiness grants no docking authority.

- feature_id: `ssfv:symphony:ssfv-engine.catalog-change-proposal`
- feature_file: `modules/ssfv-engine/FEATURES.md`
- owner_contract: `modules/ssfv-engine/SPEC.md`
- source_scope: `modules/ssfv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssfv-engine`
- record_digest: `sha256:e774c4b836ba10e76e9de72bb09145196be16f91b09b47b0a23e5117c6a87e1e`
- notes: Architect-ratified F3 nested record for content-addressed semantic-catalog proposals; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:ssfv-engine.catalog-integrity-snapshot`
- feature_file: `modules/ssfv-engine/FEATURES.md`
- owner_contract: `modules/ssfv-engine/SPEC.md`
- source_scope: `modules/ssfv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssfv-engine`
- record_digest: `sha256:1305843de665b58d039d0428d935d41871f75d53b3c4caf31b74e74e05bdcb38`
- notes: Architect-ratified F3 nested record for semantic-catalog integrity snapshots; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:ssfv-engine.semantic-freshness-comparison`
- feature_file: `modules/ssfv-engine/FEATURES.md`
- owner_contract: `modules/ssfv-engine/SPEC.md`
- source_scope: `modules/ssfv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssfv-engine`
- record_digest: `sha256:5c72d2434f507fc64de466314b556c636bc9c176ba64a12b3dfb374ddce4ecc5`
- notes: Architect-ratified F3 nested record for bounded semantic-freshness comparison; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:ssfv-engine.semantic-graph-projection`
- feature_file: `modules/ssfv-engine/FEATURES.md`
- owner_contract: `modules/ssfv-engine/SPEC.md`
- source_scope: `modules/ssfv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssfv-engine`
- record_digest: `sha256:390115d0aac23d35d012f268ce5a229238e0d32e964c5facb93436f9716d3a45`
- notes: Architect-ratified F3 nested record for a portable semantic-feature graph projection; coverage remains partial and no broader runtime or canonical authority is implied.

- feature_id: `ssfv:symphony:ssiag-foundation`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:0397e16fb5a15b147ff8cb1da9ce76f66552d6a75bc2149f5aaa949c3b94197f`
- notes: Partial-catalog record for caller-neutral local identity, endpoint trust, authorization decisions, supervision, and safe STAV production.

- feature_id: `ssfv:symphony:ssiag-foundation.authorization-capabilities`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:74ebe85a8c00c0f70742b2b1c39d339016bcd20e34140b3f24d84320a83e10b5`
- notes: Architect-ratified F2 subfeature for exact caller-neutral authorization and bounded capability evidence; coverage remains partial.

- feature_id: `ssfv:symphony:ssiag-foundation.kernel-peer-trust`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:19b98511edda84a906a439155c43730cfddcc8cb1fe8f79a0d2396cfe98d2560`
- notes: Architect-ratified F2 subfeature for kernel-attested local peer and endpoint trust; coverage remains partial.

- feature_id: `ssfv:symphony:ssiag-foundation.native-supervision`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:46eb1a6c93b13cbc43321dc73d8e9af0bb9500855c58ce6e12ea21ea668873ad`
- notes: Architect-ratified F2 subfeature for per-TOPS native SSIAG supervision; coverage remains partial.

- feature_id: `ssfv:symphony:ssiag-foundation.policy-administration`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:5aaa607e1b8959183eaf78b825eaa810c6ce5e06b1e17357a82cd6217f6042a4`
- notes: Architect-ratified F2 subfeature for durable local SSIAG policy administration; coverage remains partial.

- feature_id: `ssfv:symphony:ssiag-foundation.provider-binding-lifecycle`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:684716f63e3d05b35bb00c4b33dbbcc724a0bc0a927a51212caf62e495039fbc`
- notes: Architect-ratified exact provider-installation inventory and protected two-way binding lifecycle with safe STAV-before-commit recovery; operational provider access and secret delivery remain disabled.

- feature_id: `ssfv:symphony:ssiag-foundation.provider-metadata-registry`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:bf6887e2c67df2fc50d0a0c4a02cdec4f33581718823e513daf1b857028d2af5`
- notes: Architect-ratified F2 subfeature for safe configured provider metadata; no operational adapter bridge is claimed.

- feature_id: `ssfv:symphony:ssiag-foundation.provider-readiness-assurance`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:7619926745c9fe2d545898f6c9fa4f1f91b205f1e3c62983034988db9187527f`
- notes: Architect-ratified Phase 10B complete-bundle staging and three-layer provider-readiness assurance; operational eligibility and all provider operations remain disabled.

- feature_id: `ssfv:symphony:ssiag-foundation.provider-trust-assurance`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:ddfccba65c6327f6f6bdafbd3b59ccbbfcebf29d208e3aa254113486f0e89048`
- notes: Architect-ratified mutually verified provider metadata handshake with control/secret noninterference; operational Keychain access remains disabled.

- feature_id: `ssfv:symphony:ssiag-foundation.safe-audit-production`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:0110c00e1098c2e3256aa045d4a1048bb9691481e4df5409518d15ec04651511`
- notes: Architect-ratified F2 subfeature for closed safe SSIAG audit production; coverage remains partial.

- feature_id: `ssfv:symphony:ssiag-foundation.tops-enrollment`
- feature_file: `modules/secure-identity-access-governance/FEATURES.md`
- owner_contract: `modules/secure-identity-access-governance/SPEC.md`
- source_scope: `modules/secure-identity-access-governance`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:ac35b703b5a6ddc065618e0d897b255f1248350e0114410247ac6bd1e61527f7`
- notes: Architect-ratified F2 subfeature for per-TOPS SSIAG enrollment and isolation; coverage remains partial.

- feature_id: `ssfv:symphony:ssiag.macos-keychain-metadata`
- feature_file: `modules/ssiag-provider-macos-keychain/FEATURES.md`
- owner_contract: `modules/ssiag-provider-macos-keychain/SPEC.md`
- source_scope: `modules/ssiag-provider-macos-keychain`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:6e8f1cf1c061e385f27c93f2b74657f80bd0ab8303fbc6c97b30e42a9bca5d2c`
- notes: Partial-catalog subfeature for the independently installed Swift adapter and its verified metadata-only SSIAG handshake; qxctl does not invoke it and operational secret access remains disabled.

- feature_id: `ssfv:symphony:ssiag.macos-signed-bundle-readiness`
- feature_file: `modules/ssiag-provider-macos-keychain/FEATURES.md`
- owner_contract: `modules/ssiag-provider-macos-keychain/SPEC.md`
- source_scope: `modules/ssiag-provider-macos-keychain`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:ssiag-foundation`
- record_digest: `sha256:f655f6402381ebbd41c72dacc01c4abef5b7b18d6c5a3e66f6900882c5342e04`
- notes: Architect-ratified native macOS bundle, code-requirement, and security-session readiness evidence with Keychain item and key operations absent.

- feature_id: `ssfv:symphony:stav-append-authority`
- feature_file: `modules/stav-append-authority/FEATURES.md`
- owner_contract: `modules/stav-append-authority/SPEC.md`
- source_scope: `modules/stav-append-authority`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:f0004091a329f063c799cd10cc89a5ce200e9c1e26698c0ea3f32c9e376a1f69`
- notes: Partial-catalog record for serialized durable tamper-evident STAV append, recovery, and bounded query behavior.

- feature_id: `ssfv:symphony:stav-append-authority.authorized-query`
- feature_file: `modules/stav-append-authority/FEATURES.md`
- owner_contract: `modules/stav-append-authority/SPEC.md`
- source_scope: `modules/stav-append-authority`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:stav-append-authority`
- record_digest: `sha256:a29998983331a6468a0ffe7b716ea99b7afb441aeac28ac7ff32c47f8254ee18`
- notes: Architect-ratified F2 subfeature for event-class-scoped STAV query and verification; coverage remains partial.

- feature_id: `ssfv:symphony:stav-append-authority.ledger-durability`
- feature_file: `modules/stav-append-authority/FEATURES.md`
- owner_contract: `modules/stav-append-authority/SPEC.md`
- source_scope: `modules/stav-append-authority`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:stav-append-authority`
- record_digest: `sha256:d0fc1b99ff45577951f991379661c692a2e55f3ee2672672da071e046eb62dc5`
- notes: Architect-ratified F2 subfeature for checksummed tamper-evident ledger durability and bounded tail recovery; coverage remains partial.

- feature_id: `ssfv:symphony:stav-append-authority.native-supervision`
- feature_file: `modules/stav-append-authority/FEATURES.md`
- owner_contract: `modules/stav-append-authority/SPEC.md`
- source_scope: `modules/stav-append-authority`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:stav-append-authority`
- record_digest: `sha256:d6bed2d6d81651c26ae4e359d2e1f4b1ad95ae1e001533e9a6ef74bd946a592f`
- notes: Architect-ratified F2 subfeature for per-TOPS native append-authority supervision; coverage remains partial.

- feature_id: `ssfv:symphony:stav-append-authority.serialized-append`
- feature_file: `modules/stav-append-authority/FEATURES.md`
- owner_contract: `modules/stav-append-authority/SPEC.md`
- source_scope: `modules/stav-append-authority`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:stav-append-authority`
- record_digest: `sha256:7679344baa9d42d7e5b2c0db3126e8264a054493677eeeeb39738947f3fb4c10`
- notes: Architect-ratified F2 subfeature for authenticated serialized STAV commitment; coverage remains partial.

- feature_id: `ssfv:symphony:stav-append-authority.tops-enrollment`
- feature_file: `modules/stav-append-authority/FEATURES.md`
- owner_contract: `modules/stav-append-authority/SPEC.md`
- source_scope: `modules/stav-append-authority`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:stav-append-authority`
- record_digest: `sha256:5466c0aa08094d4233ce7a76fd581375f29d51444716d6f67cca09826ebb2a31`
- notes: Architect-ratified F2 subfeature for per-TOPS STAV serialization-domain enrollment; coverage remains partial.

- feature_id: `ssfv:symphony:stav-protocol-kernel`
- feature_file: `libraries/stav-protocol-go/FEATURES.md`
- owner_contract: `libraries/stav-protocol-go/MANIFEST.md`
- source_scope: `libraries/stav-protocol-go`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:aa8715b51e5dd82a84d3de0de27101798f298a6cd1597d41a08f50ffeca11515`
- notes: Partial-catalog record for authority-free canonical STAV bytes, digests, typed codecs, semantic validation, and bounded local IPC framing; durable checksummed ledger framing belongs to the append authority.

- feature_id: `ssfv:symphony:stav-protocol-kernel.canonical-wire-representation`
- feature_file: `libraries/stav-protocol-go/FEATURES.md`
- owner_contract: `libraries/stav-protocol-go/MANIFEST.md`
- source_scope: `libraries/stav-protocol-go`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:stav-protocol-kernel`
- record_digest: `sha256:1d077453494e50d6ec211ba4ed52213be3d120916778764471d315833dbba8be`
- notes: Architect-ratified F2 subfeature for canonical STAV bytes, digests, and bounded local frames; coverage remains partial.

- feature_id: `ssfv:symphony:stav-protocol-kernel.semantic-validation`
- feature_file: `libraries/stav-protocol-go/FEATURES.md`
- owner_contract: `libraries/stav-protocol-go/MANIFEST.md`
- source_scope: `libraries/stav-protocol-go`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:stav-protocol-kernel`
- record_digest: `sha256:c2931ce80338d4be722c2f9cf7d7d198dc0be8d3c1e834dfdd12afeda6628609`
- notes: Architect-ratified F2 subfeature for exact STAV content and identifier validation; coverage remains partial.

- feature_id: `ssfv:symphony:symphony-validator`
- feature_file: `tools/symphony-validator/FEATURES.md`
- owner_contract: `tools/symphony-validator/SPEC.md`
- source_scope: `tools/symphony-validator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:76179d193e1d14af2fbfc6f573eb4857cf0d066599360d0721fa5e88323d8e07`
- notes: Partial-catalog record for deterministic read-only repository validation, structured evidence, and bounded root-summary assurance.

- feature_id: `ssfv:symphony:symphony-validator.invariant-ownership-assurance`
- feature_file: `tools/symphony-validator/FEATURES.md`
- owner_contract: `tools/symphony-validator/SPEC.md`
- source_scope: `tools/symphony-validator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:symphony-validator`
- record_digest: `sha256:0ff0b8c1b783453af34b64831408a996383a575390e6e82686082fb1cbd5aa7e`
- notes: Architect-ratified common invariant ownership and implemented-module admission assurance; coverage remains partial and the registry does not claim complete legacy coverage.

- feature_id: `ssfv:symphony:symphony-validator.root-summary-assurance`
- feature_file: `tools/symphony-validator/FEATURES.md`
- owner_contract: `tools/symphony-validator/SPEC.md`
- source_scope: `tools/symphony-validator`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:symphony-validator`
- record_digest: `sha256:99ae4416c59203eeeebff4497de8020de6e23c32b7625e5dd4113f27ff041556`
- notes: Architect-ratified W4 subfeature for deterministic root-summary projection and managed-region freshness assurance; coverage remains partial.

- feature_id: `ssfv:symphony:native-source-support-cpp`
- feature_file: `modules/native-source-support-cpp/FEATURES.md`
- owner_contract: `modules/native-source-support-cpp/SPEC.md`
- source_scope: `modules/native-source-support-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:5e1c77680b65891177d448b5eac77d2e54c4738db26d841d5b098d082ae53292`
- notes: Bounded non-live source implementation; exact external activation and deployment requirements remain explicit.

- feature_id: `ssfv:symphony:sqav-fred-cpp`
- feature_file: `modules/sqav-fred-cpp/FEATURES.md`
- owner_contract: `modules/sqav-fred-cpp/SPEC.md`
- source_scope: `modules/sqav-fred-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:3a70dced9522db6d0a91f238f30799f667e607be9eb319d3565718796a3e3ca9`
- notes: Bounded non-live source implementation; exact external activation and deployment requirements remain explicit.

- feature_id: `ssfv:symphony:sqav-news-api-cpp`
- feature_file: `modules/sqav-news-api-cpp/FEATURES.md`
- owner_contract: `modules/sqav-news-api-cpp/SPEC.md`
- source_scope: `modules/sqav-news-api-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:5f550bea9fe08b075000bbe6b652685cfd3ba3b7dee667c8461ff25510e340e8`
- notes: Bounded non-live source implementation; exact external activation and deployment requirements remain explicit.

- feature_id: `ssfv:symphony:scabv-ibkr-client-portal-cpp`
- feature_file: `modules/scabv-ibkr-client-portal-cpp/FEATURES.md`
- owner_contract: `modules/scabv-ibkr-client-portal-cpp/SPEC.md`
- source_scope: `modules/scabv-ibkr-client-portal-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:40150b9f773067baf12dca02e13b763e3b719d785484b8a43272afc056915bce`
- notes: Bounded non-live source implementation; exact external activation and deployment requirements remain explicit.

- feature_id: `ssfv:symphony:scabv-ibkr-tws-cpp`
- feature_file: `modules/scabv-ibkr-tws-cpp/FEATURES.md`
- owner_contract: `modules/scabv-ibkr-tws-cpp/SPEC.md`
- source_scope: `modules/scabv-ibkr-tws-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:3688260d9d5f099a59206d8179edcfd78a477df7aa2715dfe920858e514d08e0`
- notes: Bounded non-live source implementation; exact external activation and deployment requirements remain explicit.

- feature_id: `ssfv:symphony:sqav-databento-reference-cpp`
- feature_file: `modules/sqav-databento-reference-cpp/FEATURES.md`
- owner_contract: `modules/sqav-databento-reference-cpp/SPEC.md`
- source_scope: `modules/sqav-databento-reference-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:ffcb664808c6cb0286bdda1ba764b2e69a426f076ba5bcaa5b1be6be93cc1f1d`
- notes: Bounded non-live source implementation; exact external activation and deployment requirements remain explicit.

- feature_id: `ssfv:symphony:qxctl.sqv-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:89ceb9dbd9a342fea46c2ee955abc378f27f26834afcc14e3fe19e4fbdff439b`
- notes: Bounded SQAV local request validation and shared administration, without provider activation.

- feature_id: `ssfv:symphony:sqav-request-engine`
- feature_file: `modules/sqav-request-engine/FEATURES.md`
- owner_contract: `modules/sqav-request-engine/SPEC.md`
- source_scope: `modules/sqav-request-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:ca5a45c14f6faef90f5b18f892e8e8b7168b91bbbb0de1640e4cb272ce61b800`
- notes: Bounded SQAV local request validation and shared administration, without provider activation.

- feature_id: `ssfv:symphony:sqmv-metadata-engine`
- feature_file: `modules/sqmv-metadata-engine/FEATURES.md`
- owner_contract: `modules/sqmv-metadata-engine/SPEC.md`
- source_scope: `modules/sqmv-metadata-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:581edafab4218fe86817c65d1fae6decfc6d1ce56f5eb5df0e415dbd853a0c0d`
- notes: Explicit non-live administration scoped to SQMV ownership; shared transport does not create a parent runtime.

- feature_id: `ssfv:symphony:sqfv-flow-engine`
- feature_file: `modules/sqfv-flow-engine/FEATURES.md`
- owner_contract: `modules/sqfv-flow-engine/SPEC.md`
- source_scope: `modules/sqfv-flow-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:1effb6d01bf14ba51d681775cbd9bc597710805eed4f4dcaf1d96af624d7dc15`
- notes: Explicit non-live administration scoped to SQFV ownership; shared transport does not create a parent runtime.

- feature_id: `ssfv:symphony:sqtv-conversion-engine`
- feature_file: `modules/sqtv-conversion-engine/FEATURES.md`
- owner_contract: `modules/sqtv-conversion-engine/SPEC.md`
- source_scope: `modules/sqtv-conversion-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:8d8c9b89e2c4f71ce8e55301e1742d14f31adf815ee23b1e211f552e0f6b94ae`
- notes: Explicit non-live administration scoped to SQTV ownership; shared transport does not create a parent runtime.

- feature_id: `ssfv:symphony:sqpv-inspection-engine`
- feature_file: `modules/sqpv-inspection-engine/FEATURES.md`
- owner_contract: `modules/sqpv-inspection-engine/SPEC.md`
- source_scope: `modules/sqpv-inspection-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:6fac9cba0ab6d6664fd2d4423f72f15fbacbf56bf0a407d6de63b1c02f6a6a15`
- notes: Explicit non-live administration scoped to SQPV ownership; shared transport does not create a parent runtime.

- feature_id: `ssfv:symphony:sqdv-checkpoint-engine`
- feature_file: `modules/sqdv-checkpoint-engine/FEATURES.md`
- owner_contract: `modules/sqdv-checkpoint-engine/SPEC.md`
- source_scope: `modules/sqdv-checkpoint-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:601f3e0f522dbda8cc2264f4d6851865256792ea73c11589771ce2e0c39e4cde`
- notes: Explicit non-live administration scoped to SQDV ownership; shared transport does not create a parent runtime.

- feature_id: `ssfv:symphony:sqav-attempt-engine`
- feature_file: `modules/sqav-attempt-engine/FEATURES.md`
- owner_contract: `modules/sqav-attempt-engine/SPEC.md`
- source_scope: `modules/sqav-attempt-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:e8321ab6ddeb1c61a0bd0b9930589fb4ad948b6b89e5fdb5df246b9760af9e23`
- notes: Explicit non-live administration scoped to SQAV ownership; shared transport does not create a parent runtime.


- feature_id: `ssfv:symphony:sniv-engine`
- feature_file: `modules/sniv-engine/FEATURES.md`
- owner_contract: `modules/sniv-engine/SPEC.md`
- source_scope: `modules/sniv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:f541a852f771d7c6893296ad643b357f1256cb0dc2fe260da40e7a4e80954f78`
- notes: Bounded SNV owner or administration contract; independently installed interfaces preserve exact semantic ownership and declared operational gates.


- feature_id: `ssfv:symphony:snrv-engine`
- feature_file: `modules/snrv-engine/FEATURES.md`
- owner_contract: `modules/snrv-engine/SPEC.md`
- source_scope: `modules/snrv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:175e2d1017efdc512bad1e00d47618eb96f5ffa02638f786a5f59cd522927690`
- notes: Bounded SNV owner or administration contract; independently installed interfaces preserve exact semantic ownership and declared operational gates.


- feature_id: `ssfv:symphony:sciv-engine`
- feature_file: `modules/sciv-engine/FEATURES.md`
- owner_contract: `modules/sciv-engine/SPEC.md`
- source_scope: `modules/sciv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:d978e9256f17cc2a66adda00c0e0669e7fac7f5fb2d98abd433b890ea1d04124`
- notes: Bounded SNV owner or administration contract; independently installed interfaces preserve exact semantic ownership and declared operational gates.


- feature_id: `ssfv:symphony:scnv-engine`
- feature_file: `modules/scnv-engine/FEATURES.md`
- owner_contract: `modules/scnv-engine/SPEC.md`
- source_scope: `modules/scnv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:07df51d2db0712e5513065c1390e475c217bccf7e7c9356d6d6b76164107e631`
- notes: Bounded SNV owner or administration contract; independently installed interfaces preserve exact semantic ownership and declared operational gates.


- feature_id: `ssfv:symphony:snv-engine`
- feature_file: `modules/snv-engine/FEATURES.md`
- owner_contract: `modules/snv-engine/SPEC.md`
- source_scope: `modules/snv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:8e3f6091924b28d086594cbf6665d8c1e8a0b06b9fa3bb630bf8f1613b6ebd89`
- notes: Bounded SNV owner or administration contract; independently installed interfaces preserve exact semantic ownership and declared operational gates.


- feature_id: `ssfv:symphony:snv-common-cpp`
- feature_file: `libraries/snv-common-cpp/FEATURES.md`
- owner_contract: `libraries/snv-common-cpp/SPEC.md`
- source_scope: `libraries/snv-common-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:63c5c7bc66b5d14d648de06fa1b4587dae803aa34eb3cb118b088a472006b922`
- notes: Bounded SNV owner or administration contract; independently installed interfaces preserve exact semantic ownership and declared operational gates.


- feature_id: `ssfv:symphony:qxctl-snv-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:5158857df2a54ff96f509b58bcad97b140dd1213a841c4a94eff073842a7e71c`
- notes: Bounded SNV owner or administration contract; independently installed interfaces preserve exact semantic ownership and declared operational gates.


- feature_id: `ssfv:symphony:snv-local-observer`
- feature_file: `modules/snv-local-observer/FEATURES.md`
- owner_contract: `modules/snv-local-observer/SPEC.md`
- source_scope: `modules/snv-local-observer`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:c05a3d8b9a78249fd0b475f15215f5dd6ccea6bc3f584f8a5828951401c4d611`
- notes: Optional finite Linux proc/sysfs CPU and memory observation; no semantic engine identity, physical proof, retention, selected head or operational authority.


- feature_id: `ssfv:symphony:sbv-engine`
- feature_file: `modules/sbv-engine/FEATURES.md`
- owner_contract: `modules/sbv-engine/SPEC.md`
- source_scope: `modules/sbv-engine`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:ae029755f8a6bd2743b1a56200e385f67f21fc46a9db243bf42e6b3afa7e5799`
- notes: Experimental SBV first implementation; exact declared operations and portable retained evidence only.

- feature_id: `ssfv:symphony:qxctl-sbv-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:b9b76afd1f26deb4565bd3ad8f2d3e9e82249e52e1acc39e07e3bce8adb30f8d`
- notes: Experimental SBV first implementation; exact declared operations and portable retained evidence only.

- feature_id: `ssfv:symphony:sbv-go-adapter`
- feature_file: `libraries/sbv-go/FEATURES.md`
- owner_contract: `libraries/sbv-go/MANIFEST.md`
- source_scope: `libraries/sbv-go`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:c03257a07372e23088fb404fbf536db43260514ed28619812d1426d850eb4c53`
- notes: Selected R5.2 independent Go adapter; native scientific and qxctl administrative ownership remain unchanged.

- feature_id: `ssfv:symphony:qxctl-sov-remote-planning`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:6953709d0858e65f509a8202d6ea9bfa8213fd3368372269da2c2ab991cec04e`
- notes: Read-only local plan and supplied-observation assessment; remote execution and deployment remain open.

- feature_id: `ssfv:symphony:qxctl-sov-process-execution`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:3122197cfd767e915ec4beaceded3d8aaf46e7096420801ffe3b751e8aa0678b`
- notes: Selected local process profile; real remote deployment unqualified.

- feature_id: `ssfv:symphony:sov-stdio-adapter`
- feature_file: `tools/sov-stdio-adapter/FEATURES.md`
- owner_contract: `tools/sov-stdio-adapter/MANIFEST.md`
- source_scope: `tools/sov-stdio-adapter`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:63e8b6e8675debd37af81f165da498acb9073b89592d8274a415dafec867e507`
- notes: Selected local process profile; real remote deployment unqualified.

- feature_id: `ssfv:symphony:qxctl-sov-ssh-carrier`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:9dcf456713f2763b12e205bbe765f26b5ecfc15b81aba4a05762d8d22b35c5bd`
- notes: Optional scoped SSH implementation; actual two-host deployment remains unqualified.

- feature_id: `ssfv:symphony:sov-ssh-adapter`
- feature_file: `tools/sov-ssh-adapter/FEATURES.md`
- owner_contract: `tools/sov-ssh-adapter/MANIFEST.md`
- source_scope: `tools/sov-ssh-adapter`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:4d87c23e6f0b0707a7c91cd08216ce68769edf9175a1910c8709b2900a0ba516`
- notes: Optional scoped SSH implementation; actual two-host deployment remains unqualified.

- feature_id: `ssfv:symphony:srrapiv-runtime-cpp`
- feature_file: `modules/srrapiv-runtime-cpp/FEATURES.md`
- owner_contract: `modules/srrapiv-runtime-cpp/SPEC.md`
- source_scope: `modules/srrapiv-runtime-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:0b0aa7284220f8dee8043518715458090518106857b72e0eb97e3ad08ff7997f`
- notes: Exact sovereign R API+ native integration; source coverage, installed behavior and provider qualification remain separately evidenced.

- feature_id: `ssfv:symphony:qxctl.srrapiv-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:04dd4aca66a0dad09317987fa401b6c79b0630d246866e5d6f3ecef792b004fa`
- notes: Exact native SRRAPIV discovery, immutable binding checks, explicit resident lifecycle and recovery; no provider qualification or SSIAG readiness claim.


- feature_id: `ssfv:symphony:sov-cloudflare-adapter`
- feature_file: `modules/sov-cloudflare-adapter/FEATURES.md`
- owner_contract: `modules/sov-cloudflare-adapter/SPEC.md`
- source_scope: `modules/sov-cloudflare-adapter`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:46685e6c7c13f0953cda2abed7c3c3396abc7a33a00bea78a0210566ed607992`
- notes: I4 native credential channels and bounded Cloudflare administration; fixture evidence does not establish live provider qualification.

- feature_id: `ssfv:symphony:qxctl.sov-cloudflare-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:fbeda70f806daf7ef6bd8f6cb8ed7a7c34467756d482ceb1f3b61154babc6fc4`
- notes: I4 native credential channels and bounded Cloudflare administration; fixture evidence does not establish live provider qualification.


- feature_id: `ssfv:symphony:sov-transport-profile-admin`
- feature_file: `tools/sov-transport-profile-admin/FEATURES.md`
- owner_contract: `tools/sov-transport-profile-admin/SPEC.md`
- source_scope: `tools/sov-transport-profile-admin`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:085d80af08b99ba129e23d2e7c0975e82a37baa657ebd6314c1c4daa68328fd5`
- notes: I2 protected local administration; live transport and deployed host qualification remain separate.

- feature_id: `ssfv:symphony:qxctl.sov-transport-profile-administration`
- feature_file: `tools/qxctl/FEATURES.md`
- owner_contract: `tools/qxctl/MANIFEST.md`
- source_scope: `tools/qxctl`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:qxctl`
- record_digest: `sha256:b239b1d0ee5bee713f9ab6ac095245edfa5ac86037a4c53b19482357aa3cd209`
- notes: I2 protected local administration; live transport and deployed host qualification remain separate.

- feature_id: `ssfv:symphony:ssiag-provider-private-store`
- feature_file: `modules/ssiag-provider-private-store/FEATURES.md`
- owner_contract: `modules/ssiag-provider-private-store/SPEC.md`
- source_scope: `modules/ssiag-provider-private-store`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:7afbf990eac0231463b61cb1ddb9df79dc95872df9fac199240b97e1b2a2b4ed`
- notes: I4 native credential channels and bounded Cloudflare administration; fixture evidence does not establish live provider qualification.

- feature_id: `ssfv:symphony:sdv-hivedb`
- feature_file: `modules/sdv-hivedb/FEATURES.md`
- owner_contract: `modules/sdv-hivedb/SPEC.md`
- source_scope: `modules/sdv-hivedb`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:8332d14cdd3fe34df0645232f8dedb92b697e7046995e5fd2e5948a0ee69e291`
- notes: Explicitly selected read-only tick and companion providers.

- feature_id: `ssfv:symphony:sdv-cpp`
- feature_file: `libraries/sdv-cpp/FEATURES.md`
- owner_contract: `libraries/sdv-cpp/SPEC.md`
- source_scope: `libraries/sdv-cpp`
- status: `experimental`
- parent_feature_id: `ssfv:symphony:platform`
- record_digest: `sha256:12a623622ba7971fad99624b59a7468b0d584bec43ad38096a9453576f00f6fd`
- notes: Linked runtime provider and replay interfaces.

## Prohibited Entries

Do not register:

- proposals or planned behavior as present application truth;
- generated inventories, graph projections, summaries, documentation, or marketing pages;
- a directory merely because it exists;
- a language, source file, or symbol without the full feature-worthiness gate;
- an owner record using implicit globs or traversal;
- proposal-only modules such as hotpath-runtime before implementation exists, or retired module identities such as node-troll and bus-troll;
- a record not covered by SKVI and an owner contract.

## Non-Authorization Statement

This 156-record registry is an explicitly partial catalog governed by `COVERAGE.md`. It does not authorize an unratified feature record, an unregistered distributed file, repository-wide or installed-host completeness, complete legacy-invariant coverage, engine-decided feature-worthiness, or canonical mutation.
