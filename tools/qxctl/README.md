# qxctl

Symphony's Go-based administrative spine.

This tool is seeded with `Go 1.26.5` as the deterministic scripted baseline. Its administrative command grammar uses Cobra and its explicitly bound command configuration uses private Viper instances. SSIAG/STAV trust loading remains outside Viper in dedicated cgo-free clients.

**Future Posture:** `qxctl` will migrate to Go 1.27 after general availability and the differential conformance/cross-build gate passes. It does not currently require or use unreleased features, and the migration cannot alter STAV wire bytes or CLI grammar.

## Usage

### Symphony Data Vector

Use `qxctl sdv hive --help` to inspect the twelve experimental read commands.
The trusted host selects the provider, immutable directory and independently
authenticated pins after authorizing access. Neither provider is auto-installed.
Only use paths under the host's control. Keep the provider, dependencies and
store immutable while the command runs.

| Provider | Commands | Contract |
| --- | --- | --- |
| `sdv-hivedb` | inspect, verify, receipt, as-of, scan, session, follow | `sdv.hivedb.snapshot/1` verifies a D02 tick image and reader pin. Scan returns at most 128 consecutive arrivals. Session and follow use authenticated startup descriptors. |
| `hive-query` | capabilities, plugins, record, vector-search, lake-scan | `hivedb.query/1` binds the authorized store roles and their identities. A listed component revision alone grants no operation. |

For example, an authorized launcher can read a wide field using the immutable
directory inherited at descriptor 3. Use `capabilities` with the same flags and
no sequence or position to discover the enabled routes first.

```sh
qxctl sdv hive record --json --provider "$query_provider" \
  --provider-sha256 "$provider_pin" --manifest-sha256 "$grant_pin" \
  --reference "$reference" --store-fd 3 --sequence 1 --position 1 <"$grant_manifest"
```

Inspect the record receipt, sequence and root. Keep `valueHex` for exact original
bytes and `valueText` for a strict UTF-8 view. Preserve the text as received,
including sub-cent digits, signs and trailing zeroes. A missing field is null,
an empty field is present. Position zero selects a raw FIX payload. The integer
tick interface remains independent. No SDV command authorizes writes or invokes
arbitrary plugin commands.

### Executable identity

`qxctl --version` and `qxctl version` report the explicit development identity
`0.1.0-dev`. `qxctl version --json` emits `symphony.qxctl.build-info.v1` with the
actual executable SHA256, Go runtime version, OS, architecture, and linked source
commit, tree, source-date epoch, dependency-map SHA256, and build-recipe identity.
The exact executable digest distinguishes builds that share a semantic version.

Ordinary `go build` remains supported and reports `source_state: unavailable`
with null source fields. The reproducible build recipe supplies the complete
stamp; partially populated or malformed stamps fail the JSON command. `stamped`
describes supplied metadata, not release approval, reproducibility evidence, or
installation trust. Source dates come from the selected commit rather than the
build clock. Source stamps and executable digests are independent of native
package, SDK, owner-interface, and protocol versions.

SOV continues to admit retained `qxctl dev` selections and exact historical
labels. Its target compares both the selected version and executable digest;
neither a new tool version nor build metadata upgrades a retained selection.

### Linux report-only boot receptor

`knowledge lifecycle host install|update|status|reconcile|enable|disable|uninstall|run` administers or dispatches one explicit system-scoped systemd receptor per TOPS/profile. Install and update require `--expected-host-digest`; the default system state base is `/var/lib`, and `--integration-root` may select a different protected executor root at installation. Relocation uses explicit uninstall followed by install so no old root becomes untracked. qxctl copies its administrator-owned protected executable into a content-addressed slot and retains up to eight explicitly ordered digest-valid fallbacks, so a module/qxctl update in either order remains fail-closed and recoverable without selecting a newest version.

The unit calls the internal `host run` operation once per Linux kernel boot UUID. It checks the protected descriptor and executing qxctl digest, obtains fresh exact SSIAG decisions, optionally performs only uniquely linked discovery recovery, reads applied-state evidence, and invokes report-only lifecycle boot. It never invokes `lifecycle apply`. `host reconcile` repairs unit or enablement drift, promotes an accepted fallback if the active slot is unavailable, and completes interrupted `retiring` cleanup. Native Windows and launchd receptors, login/session hooks, and hidden watchers are not implemented.


```bash
# Print help
go run ./cmd/qxctl --help

# Perform local repository checks
go run ./cmd/qxctl doctor

# Emit or verify the stable expected command registry
go run ./cmd/qxctl commands expected --json
go run ./cmd/qxctl commands verify --input COMMANDS.json --json

# Bind the same registry to the exact running qxctl executable
go run ./cmd/qxctl commands manifest --json

# Verify the first runtime-set module contract surfaces
go run ./cmd/qxctl contracts

# List canonical runtime modules
go run ./cmd/qxctl modules

# Verify contract shape for all modules
go run ./cmd/qxctl modules check

# Inspect a specific runtime module
go run ./cmd/qxctl module inspect <module-name>

# Verify contract shape for a specific module
go run ./cmd/qxctl module check <module-name>

# Extract contract metadata for all modules
go run ./cmd/qxctl modules metadata [--json]

# Extract contract metadata for a specific module
go run ./cmd/qxctl module metadata <module-name> [--json]

# Emit deterministic runtime inventory snapshot
go run ./cmd/qxctl inventory [--json]

# Emit deterministic runtime inventory SHA-256 digest
go run ./cmd/qxctl inventory digest [--json]

# Report consolidated administrative status
go run ./cmd/qxctl status [--json]

# Read safe local SSIAG status
go run ./cmd/qxctl ssiag status --tops-id UUID [--json] [--scope user|system]

# List safe provider metadata
go run ./cmd/qxctl ssiag providers --tops-id UUID [--json] [--scope user|system]

# Read one SSIAG-owned provider trust snapshot
go run ./cmd/qxctl ssiag provider show PROVIDER --tops-id UUID [--json] [--scope user|system]

# Request fresh SSIAG-owned provider trust verification
go run ./cmd/qxctl ssiag provider verify PROVIDER --tops-id UUID [--authority-basis host_owner|granted_permission] [--json] [--scope user|system]

# Inventory exact SSIAG-owned provider installations
go run ./cmd/qxctl ssiag provider installations PROVIDER --tops-id UUID [--json] [--scope user|system]

# Inspect, plan, apply, observe, or recover an exact provider binding
go run ./cmd/qxctl ssiag provider binding status PROVIDER --tops-id UUID [--json] [--scope user|system]
go run ./cmd/qxctl ssiag provider binding plan PROVIDER --tops-id UUID --installation-id sha256:... --expected-state-digest absent --reason "activate exact installation" --json
go run ./cmd/qxctl ssiag provider binding apply PROVIDER --tops-id UUID --plan-digest sha256:... --expected-state-digest absent --json
go run ./cmd/qxctl ssiag provider binding apply-status PROVIDER --tops-id UUID --operation-id UUID --json
go run ./cmd/qxctl ssiag provider binding recover PROVIDER --tops-id UUID --expected-state-digest sha256:... --reason "resume exact attempt" --json

# Verify local SSIAG availability
go run ./cmd/qxctl ssiag doctor --tops-id UUID [--scope user|system]

# Administer the exact installed SSIAG enrollment and native supervisor adapters
go run ./cmd/qxctl ssiag enrollment status --prefix /chosen/prefix --tops-id UUID [--version VERSION] --json
go run ./cmd/qxctl ssiag enrollment plan --prefix /chosen/prefix --tops-id UUID --operation-id ID --expected-state-digest sha256:... --desired-state enrolled --tops-name NAME [--audit-mode ordinary|audit_deferred] --json
go run ./cmd/qxctl ssiag enrollment apply --prefix /chosen/prefix --tops-id UUID --plan plan-result.json --expected-attempt-digest absent --json
go run ./cmd/qxctl ssiag enrollment apply-status --prefix /chosen/prefix --tops-id UUID [--operation-id ID] --json
go run ./cmd/qxctl ssiag enrollment recover --prefix /chosen/prefix --tops-id UUID --operation-id ID (--expected-attempt-digest sha256:...|--discover) --json
go run ./cmd/qxctl ssiag supervisor status|plan|apply|apply-status|recover --prefix /chosen/prefix --tops-id UUID [operation flags] --json

# Generate deterministic proposal-only lifecycle grants for one configured subject
go run ./cmd/qxctl ssiag grants lifecycle --tops-id UUID --subject-id ID [--profile-id ID] [--authority-basis host_owner|granted_permission] --json

go run ./cmd/qxctl ssiag policy status --tops-id UUID [--scope user|system] [--json]

go run ./cmd/qxctl ssiag policy propose --tops-id UUID --operation-id ID --expected-policy-digest sha256:... (--input policy.json|--reset) [--authority-basis host_owner|granted_permission] [--ttl 5m] --json

go run ./cmd/qxctl ssiag policy apply --tops-id UUID --input proposal.json [--scope user|system] [--json]

go run ./cmd/qxctl ssiag policy recover --tops-id UUID --operation-id ID (--expected-attempt-digest sha256:...|--discover) [--scope user|system] [--json]

# Query the authenticated local STAV append authority
go run ./cmd/qxctl stav status --tops-id UUID [--scope user|system] [--json]
go run ./cmd/qxctl stav verify --tops-id UUID [--scope user|system] [--json]
go run ./cmd/qxctl stav query --tops-id UUID [--scope user|system] [--after-sequence N] [--through-sequence N] [--from-time UTC] [--through-time UTC] [--event-class ID]... [--outcome VALUE]... [--correlation-id UUID] [--request-id UUID] [--limit 1..1000] [--json]
go run ./cmd/qxctl stav doctor --tops-id UUID [--scope user|system]

# Administer the exact installed STAV enrollment and native supervisor adapters
go run ./cmd/qxctl stav enrollment status|plan|apply|apply-status|recover --prefix /chosen/prefix --tops-id UUID [--version VERSION] [operation flags] --json
go run ./cmd/qxctl stav supervisor status|plan|apply|apply-status|recover --prefix /chosen/prefix --tops-id UUID [--version VERSION] [operation flags] --json

# Manage the protected user-default exact engine bindings
go run ./cmd/qxctl knowledge engines list [--state-root /chosen/state/root] [--json]
go run ./cmd/qxctl knowledge engines inspect skvi [--json]
go run ./cmd/qxctl knowledge engines bind skvi --prefix /chosen/prefix --version 0.2.0-dev --expected-registry-digest absent [--json]
go run ./cmd/qxctl knowledge engines doctor [--json]
go run ./cmd/qxctl knowledge engines unbind skvi --expected-registry-digest sha256:... [--json]
go run ./cmd/qxctl knowledge engines migrate --expected-registry-digest sha256:... [--json]

# Inspect the canonical common invariant registry without claiming semantic validity
go run ./cmd/qxctl knowledge invariant status [--repo /repository] [--json]
go run ./cmd/qxctl knowledge invariant list [--repo /repository] [--json]
go run ./cmd/qxctl knowledge invariant show --invariant-id invariant:symphony:foundation.audit-closure [--repo /repository] [--json]

# Run complete invariant assurance through one exact independently installed validator
go run ./cmd/qxctl knowledge invariant check --prefix /chosen/prefix [--version 0.2.0-dev] [--repo /repository] [--json]

# Administer durable worktree reconciliation through the exact bound coordinator
go run ./cmd/qxctl knowledge reconcile compatibility [--repo /repository] [--json]
go run ./cmd/qxctl knowledge reconcile begin --operation-id ID --expected-journal-digest absent --path INTENT.md --path knowledge/INTENT.md [--json]
go run ./cmd/qxctl knowledge reconcile status [--repo /repository] [--json]
go run ./cmd/qxctl knowledge reconcile checkpoint --operation-id ID --expected-journal-digest sha256:... [--json]
go run ./cmd/qxctl knowledge reconcile close --operation-id ID --expected-journal-digest sha256:... [--json]
go run ./cmd/qxctl knowledge reconcile recover --operation-id ID --expected-journal-digest sha256:... [--json]
go run ./cmd/qxctl knowledge reconcile recover --operation-id ID --discover [--json]

# Invoke an exact independently installed SKVI engine
go run ./cmd/qxctl skvi inspect --prefix /chosen/prefix [--version 0.2.0-dev] [--json]
go run ./cmd/qxctl skvi check --prefix /chosen/prefix [--expected-index-digest sha256:...] [--json]
go run ./cmd/qxctl skvi propose --prefix /chosen/prefix --input proposal-input.json [--json]
go run ./cmd/qxctl skvi project --prefix /chosen/prefix [--json]

# Invoke an exact independently installed SCLV engine
go run ./cmd/qxctl sclv inspect --prefix /chosen/prefix [--version 0.1.0-dev] [--json]
go run ./cmd/qxctl sclv check --prefix /chosen/prefix [--expected-ledger-digest sha256:...] [--json]
go run ./cmd/qxctl sclv propose --prefix /chosen/prefix --input proposal-input.json [--json]
go run ./cmd/qxctl sclv recover --prefix /chosen/prefix --input recovery-input.json [--json]
go run ./cmd/qxctl sclv project --prefix /chosen/prefix [--json]
go run ./cmd/qxctl sclv evidence local-git --prefix /chosen/prefix --input local-git-evidence.json [--json]
go run ./cmd/qxctl sclv evidence airgap --prefix /chosen/prefix --input airgap-evidence.json [--json]

# Invoke an exact independently installed SACV engine
go run ./cmd/qxctl sacv inspect --prefix /chosen/prefix [--version 0.1.0-dev] [--json]
go run ./cmd/qxctl sacv check --prefix /chosen/prefix [--expected-registry-digest sha256:...] [--json]
go run ./cmd/qxctl sacv diff --prefix /chosen/prefix --input diff-input.json [--json]
go run ./cmd/qxctl sacv propose --prefix /chosen/prefix --input proposal-input.json [--json]
go run ./cmd/qxctl sacv project --prefix /chosen/prefix [--json]

# Invoke an exact independently installed SODV engine
go run ./cmd/qxctl sodv inspect --prefix /chosen/prefix [--version 0.1.0-dev] [--json]
go run ./cmd/qxctl sodv check --prefix /chosen/prefix [--expected-ledger-digest sha256:...] [--json]
go run ./cmd/qxctl sodv verify --prefix /chosen/prefix --input observed-state.json [--json]
go run ./cmd/qxctl sodv propose --prefix /chosen/prefix --input proposal-input.json [--json]
go run ./cmd/qxctl sodv recover --prefix /chosen/prefix --input recovery-input.json [--json]
go run ./cmd/qxctl sodv project --prefix /chosen/prefix [--json]

# Invoke exact independently installed SAV and SEV engines
go run ./cmd/qxctl sav current --prefix /chosen/prefix --host --tops-id UUID [--state-root PATH] [--maestro-prefix PATH] --json
go run ./cmd/qxctl sav version-validate --prefix /chosen/prefix --input named-version-input.json --json
go run ./cmd/qxctl sav capsule-check --prefix /chosen/prefix --input capsule-input.json --json
go run ./cmd/qxctl sav blueprint-plan --prefix /chosen/prefix --input blueprint-input.json --json
go run ./cmd/qxctl sav named-version propose --tops-id UUID --input named-version-input.json --operation-id ID --expected-registry-digest absent --json
go run ./cmd/qxctl sav named-version seal --tops-id UUID --prepared-operation-id ID --proposal-digest sha256:... --operation-id ID --expected-registry-digest absent --json
go run ./cmd/qxctl sav named-version alias --tops-id UUID --alias stable --digest sha256:... --operation-id ID --expected-registry-digest sha256:... --json
go run ./cmd/qxctl sav named-version lookup --tops-id UUID --alias stable --json
go run ./cmd/qxctl sav named-version status --tops-id UUID --json
go run ./cmd/qxctl sav named-version recover --tops-id UUID --operation-id ID --discover --json
go run ./cmd/qxctl sev command-surface --prefix /chosen/prefix --input scsev-input.json --json
go run ./cmd/qxctl sev recalculate --prefix /chosen/prefix --input recalculation-input.json --json
go run ./cmd/qxctl sev session-bind --prefix /chosen/prefix --input session-binding-input.json --json

# Invoke an exact independently installed SSFV engine
go run ./cmd/qxctl ssfv inspect --prefix /chosen/prefix [--version 0.1.0-dev] [--json]
go run ./cmd/qxctl ssfv check --prefix /chosen/prefix [--expected-namespace-digest sha256:...] [--expected-registry-digest sha256:...] [--baseline semantic-snapshot.json] [--freshness disabled|report|require] [--json]
go run ./cmd/qxctl ssfv diff --prefix /chosen/prefix --input diff-input.json [--json]
go run ./cmd/qxctl ssfv propose --prefix /chosen/prefix --input proposal-input.json [--json]
go run ./cmd/qxctl ssfv graph --prefix /chosen/prefix [--json]
go run ./cmd/qxctl ssfv administration-check --prefix /chosen/prefix --input administration-input.json --json

# SAV/SEV semantic operations remain non-mutating. Named Version commands persist
# protected noncanonical immutable-object and selector evidence; they cannot write
# canonical knowledge or STAV. session-bind feeds the established knowledge lifecycle
# circuit; it does not create a parallel journal or grant apply.

# Validate through one exact independently installed validator
go run ./cmd/qxctl validate profile set --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --profile-id default --warning record --historical summary --new full --expected-policy-digest absent
go run ./cmd/qxctl validate baseline create --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --prefix /chosen/prefix --baseline-id default --expected-baseline-digest absent --repo /absolute/path/to/Symphony
go run ./cmd/qxctl validate scan --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --prefix /chosen/prefix --profile-id default --baseline-id default --repo /absolute/path/to/Symphony [--json]
go run ./cmd/qxctl validate warning sync --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --prefix /chosen/prefix --warning-state-id default --expected-state-digest absent --repo /absolute/path/to/Symphony
go run ./cmd/qxctl validate warning accept --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --warning-state-id default --subject-id sha256:... --expected-state-digest sha256:... --rationale "reviewed owner evidence" [--valid-until 2026-09-01T00:00:00Z]
go run ./cmd/qxctl validate debug --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --prefix /chosen/prefix --warning-state-id default --classification resolved --subject sha256:...
go run ./cmd/qxctl validate root-summary --prefix /chosen/prefix --repo /absolute/path/to/Symphony [--json]
```

SSIAG commands require an immutable TOPS UUID through `--tops-id` or `SYMPHONY_SSIAG_TOPS_ID`. They use `SYMPHONY_SSIAG_SOCKET` only as an explicit override; otherwise the selected scope and TOPS ID determine the isolated socket. `providers` remains the configured metadata list and does not claim a live adapter exchange. Singular `provider show` reads a digest-bound SSIAG trust snapshot; `provider verify` requests a fresh, permission-backed trust evaluation through SSIAG and records both the Go trust-verification identity and its nested Swift metadata-handshake identity. `provider installations` lists SSIAG-issued safe metadata and opaque installation digests. The five `provider binding` leaves read state, create a non-mutating plan, apply it through SSIAG's STAV-before-commit compare-and-swap transaction, inspect one exact attempt, or resume its unique evidence-linked recovery. Multiple versions may coexist; installation order, timestamps, and semantic recency never select one. qxctl does not open provider receipts, accept adapter paths or raw versions, launch an adapter, edit STAV, contact a keyring, or transport provider payloads, operational enablement, or credential values. It validates exact response shape, TOPS/scope binding, whole-second UTC timestamps, lowercase digests, attempt stages, false operational flags, and omit-self evidence digests before presentation.

The ratified administrative model separates non-mutating proposal from permission-backed local apply. Implemented knowledge-session and lifecycle authorization uses exact target-host ownership or granted-permission grants and never requests or evaluates caller type. Protected validator warning-profile and baseline administration is implemented; broader safeguards and canonical knowledge apply remain future gates. Canonical knowledge and STAV remain read-only through qxctl, and qxctl never writes STAV ledger files directly.

`COMMANDS.json` is the checked-in client-independent registry for engine-first administration coverage when qxctl is absent. It is generated from the same attached `CommandSpec` and Cobra tree as runtime help and the executable-bound observed manifest; `commands verify` rejects drift, malformed or trailing JSON, and unsafe input paths. Each command preserves its qxctl wrapper binding and may carry reviewed backend feature/interaction bindings from one explicit table. The registry now contains 198 commands, including explicit engine-binding registry migration, exact SAV and SEV report/proposal leaves, provider lifecycle/trust/readiness routes, foundational lifecycle routes, protected warning administration, root-summary, and invariant assurance. The SSFV `administration-check` route accepts only bounded no-follow JSON, works from an installed host without a repository checkout, invokes the exact installed engine operation, and validates its read-only noncanonical digest-bound result. qxctl records stable identities and exact evidence; it does not suggest names, inject commands, or decide coverage policy.

`knowledge invariant status|list|show` reads the fixed canonical registry path through a bounded, no-follow consumer, verifies the registry identity, closed shape, ordering, references, and self-digest, and emits `symphony.knowledge.invariant-query-result.v1` with an omit-self result digest. Those direct projections explicitly report `semantic_validity=not_asserted`: they make registered ownership inspectable for a headless caller without claiming that the referenced implementation or tests pass. `knowledge invariant check` instead invokes the exact receipt-validated Symphony Validator, returns its complete `symphony.validation.result.v1` without narrowing the repository scan, and preserves invariant-assurance exit `26`. All four commands are local, noninteractive, read-only freezing-path administration under `ssfv:symphony:qxctl.invariant-assurance`; only `check` also binds the validator's `ssfv:symphony:symphony-validator.invariant-ownership-assurance` feature. None writes the registry, canonical knowledge, test files, or validation state.

Validator warning sensitivity is administered without changing the detector: `record` retains a warning, `review` signals new matching warnings, and `require` fails on new matching warnings. Baselines retain the exact v1 occurrence delta. The side-by-side warning-state protocol groups occurrences by stable subject and classifies subjects as `open`, `accepted`, `resolved`, or `superseded`; acceptance requires rationale and may expire at a future STSC whole second. Presentation-only mute never changes actionability, raw evidence, policy outcome, or debug visibility. Ordinary prose shows actionable open warnings, while exact list/show/debug queries retain occurrence bodies, evidence digests, classifications, and linked transition history. Violations, parser bounds, path safety, atomic writes, expected-state validation, ledger framing, and secret exclusion are never optional. Broader safeguard management, canonical apply, and audit-deferred recovery remain unavailable.

Validation state is protected beneath `<state-root>/symphony/<tops-id>/qxctl/validation/`. Mutations require `absent` or the exact current digest and use caller-neutral owner-only, no-follow, synchronized atomic replacement. A baseline acknowledges observed evidence; it does not ratify, delete, or resolve a warning. Warning resolution is derived only from a later complete detector result. A repository-identity or validator-version mismatch fails closed. `validate root-summary` separately invokes the exact receipt-owned validator with an empty environment and deadline, validates the strict `symphony.repository.root-summary.v1` digest, and returns validator projection failure as exit 25 without inventing partial evidence or writing README.

The four STAV commands use mutually authenticated, TOPS-scoped Unix-socket IPC to the local append authority. `status`, `verify`, and bounded `query` return only classification-authorized read projections; `doctor` composes client-side availability and verification checks. qxctl verifies the configured authority identity before sending application bytes and never opens the ledger file. `qxctl stav append` is intentionally absent.

`stav accordare status|reconcile` uses the separately authenticated producer socket to inspect or replay its private durable outbox; it never reads outbox files or accepts candidate content. `stav accordare-grant install|remove` is the only qxctl STAV-configuration mutation in this slice. It requires fresh SSIAG authority, exact expected configuration state, a stopped append authority, and the enrolled producer identity, and it can install only the four closed SAV Named Version permissions.

Exact SKVI `0.2.0-dev` requests retain a 15-second deadline without a separate index-entry ceiling. The client independently enforces the 65,536-event and 4 MiB response bounds, so a valid check does not guarantee that its complete projection fits one response. Exact SKVI `0.1.0-dev` retains its 1,024-entry result limit; it and other engines retain the five-second client deadline.

The SKVI, SCLV, SACV, SODV, and SSFV commands are cold/freezing-path local process operations. qxctl validates the exact inactive-undocked receipt and all package-owned files, requiring the prefix and installed files to be owned by the effective user or root and not writable by group or other. It invokes only the versioned engine path with an empty environment, enforces a hard deadline, and verifies response identity, digest, and safety assertions. Secure local receipt traversal is implemented on Linux and the macOS development path; other native operating systems fail closed rather than substituting a weaker file-open routine. Proposal, diff, verification, recovery, provider-evidence, and SSFV baseline input comes from bounded no-follow JSON files. The SCLV `evidence local-git|airgap` leaves require exact receipt-v2 typed adapter entry points and revalidate the complete installed SCLV package. qxctl validates the returned adapter identity, exact fields, nested presence semantics, whole-second UTC timestamp, and evidence digest before presenting normalized provider evidence. It does not turn a successful result—including an air-gap ratification assertion—into truth, permission, ratification, or canonical apply authority. SKVI cannot decide membership. SCLV cannot grant permission, ratify, append, commit, mutate or delete journals, or treat a projection as canonical. SACV cannot decide semantic ownership, create endpoints, publish, generate bindings, or treat compatibility evidence or a projection as canonical. SODV cannot create or move tags, query external providers, declare publication complete, append records, mutate recovery journals, or treat a projection as canonical. SSFV cannot decide feature-worthiness or semantic truth, ratify or apply proposals, persist graphs, or create a feature record.

`knowledge engines` manages one protected user-scope `default` profile. A binding records the exact receipt and executable digests for an inactive-undocked coordinator or vector engine. Registry mutations require the exact prior digest, serialize through a persistent no-follow lock, and commit atomically. Multiple versions may remain installed, but one exact version may be bound per role.

`knowledge reconcile` snapshots and revalidates every binding, invokes only the exact bound coordinator, and records the registry digest plus role-sorted module/engine/version/receipt/executable evidence in each checkpoint. Its capability negotiation supports compatible newer or older executables without inferring safety from version recency: supported formats remain writable, missing write capabilities become read-only, noncritical extensions survive writes, and unknown critical or newer state is preserved without downgrade. Mutations use stable operation IDs and exact prior journal digests. Explicit discovery recovery may repair a corrupt/missing atomic head, adopt one uniquely linked successor left by an interrupted commit, and remove only safe stale head temporaries. Ambiguity remains visible and unmodified. This surface does not itself authenticate a session, invoke vector semantics, write canonical knowledge, or dock with Maestro.

`knowledge session begin|status|checkpoint|close|recover` establishes and maintains a separate protected noncanonical authority-epoch journal. Every call requires `--tops-id`, reads one protected binding snapshot to resolve and revalidate the exact coordinator installation, authenticates the TOPS-scoped SSIAG endpoint, and requests an exact audited authorization decision for that operation and canonical repository resource. qxctl rejects denial, expiry, target/configuration drift, caller-class use, transferability, canonical-apply claims, and malformed capability bindings. The coordinator uses stable operation IDs, exact prior digests, dual-slot durability, linked epochs, and unambiguous forward recovery; `--context-ref` attaches reconciliation contexts without turning them into identity or engine-inventory evidence. This surface does not invoke vector semantics, write canonical knowledge, administer safeguards, activate receipts, or dock with Maestro. Canonical `knowledge apply` remains unavailable.

`knowledge session transition` provides an explicit idempotent adapter for a host lifecycle integration. A stable event ID composes freshly authorized status, optional bounded discovery recovery, close, begin, and checkpoint operations for `login`, `refresh`, or `logout`. Retry with the same event ID observes journal operation evidence and does not repeat a completed transition. qxctl installs no PAM module, login-manager hook, watcher, service, or boot unit.

`knowledge session features begin|status|checkpoint|close|recover` administers a separate persistent SSFV maintenance stream during an open authenticated session. Begin captures the exact bound SSFV engine and a content-addressed semantic baseline. Checkpoint and close re-run the exact installation, compute an SSFV v2 diff against that immutable baseline, and record `current` or `review_required` without deciding semantic truth. `--maestro-prefix` adds a complete authenticated derived receptor inventory; omitting it records explicit `not_configured` evidence. Every mutation uses a stable operation ID, exact journal compare-and-swap, fresh SSIAG authorization, dual-slot durability, and evidence-preserving recovery. This circuit never creates or edits `FEATURES.md` and never applies an SSFV proposal.

`maestro inventory` returns the sorted derived inventory for every receptor in one TOPS. Its stable inventory digest excludes the outer observation timestamp. If any receptor stream is busy, unsafe, damaged, or ambiguous, the complete request fails rather than presenting a partial deployment as complete.

```bash
go run ./cmd/qxctl knowledge session begin \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 \
  --operation-id session-start-001 \
  --expected-journal-digest absent \
  --repo /absolute/path/to/Symphony

go run ./cmd/qxctl knowledge session status \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 \
  --repo /absolute/path/to/Symphony --json

go run ./cmd/qxctl knowledge session transition \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 \
  --event login \
  --event-id host-login-0001 \
  --repo /absolute/path/to/Symphony --json

go run ./cmd/qxctl knowledge session features begin \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 \
  --operation-id features-begin-0001 \
  --expected-journal-digest absent \
  --repo /absolute/path/to/Symphony --json

go run ./cmd/qxctl knowledge session features checkpoint \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 \
  --operation-id features-checkpoint-0001 \
  --expected-journal-digest sha256:... \
  --maestro-prefix /absolute/maestro/prefix \
  --repo /absolute/path/to/Symphony --json

go run ./cmd/qxctl maestro inventory \
  --prefix /absolute/maestro/prefix \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --json
```

The selected SSIAG configuration must map the invoking effective UID/GID and contain an exact grant for each requested `symphony.knowledge.session.*`, `symphony.knowledge.ssfv_maintenance_*`, or `symphony.maestro.receptor-inventory.read` operation and its exact opaque resource, audience `qxctl`, and scope `tops:<tops-id>`. With no exact grant—or if STAV is unavailable—the operation fails closed without coordinator mutation.

Generic module and vector additions, removals, upgrades, rollbacks, and first-boot convergence are contractually specified in `knowledge/LIFECYCLE.md` and the common lifecycle schemas. Binding registry v1 remains fixed to its six existing roles. qxctl persists protected per-TOPS desired profiles, collects fixed-layout configured-root observations, and invokes the exact bound C++ coordinator for disposable reports, protected durable boot journals, or the separate apply-capable v2 journal. It preserves unmanaged and unsupported packages, isolates localized blockers, binds exact receptor targets, and requires fresh exact SSIAG permission at every apply phase. The stable inventory key excludes observation time, so a later timestamp-only scan does not advance the journal; real content or compatibility changes create a linked plan revision.

```bash
# First profile generation; profile.json uses lifecycle-profile-input.v1.
go run ./cmd/qxctl knowledge lifecycle profile set \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 \
  --input profile.json --expected-profile-digest absent --json

# Disposable evidence and a fresh non-mutating dependency plan.
go run ./cmd/qxctl knowledge lifecycle observe \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --profile-id default --json
go run ./cmd/qxctl knowledge lifecycle report \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --profile-id default --json

# Durable report-only first-boot evidence. Reuse the returned digest for the next mutation.
go run ./cmd/qxctl knowledge lifecycle boot \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --profile-id default \
  --operation-id node-boot-0001 --expected-journal-digest absent --json
go run ./cmd/qxctl knowledge lifecycle status \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --profile-id default --json
go run ./cmd/qxctl knowledge lifecycle recover \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --profile-id default \
  --operation-id node-boot-recover-0001 --discover --json

# Explicit apply-compatible convergence. The profile must select apply-compatible mode.
# The source digest is the exact report journal returned by boot; both other values
# are compare-and-swap anchors returned by apply-status (or absent initially).
go run ./cmd/qxctl knowledge lifecycle apply \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --profile-id default \
  --operation-id node-apply-0001 --source-journal-digest sha256:... \
  --expected-apply-journal-digest absent --expected-applied-state-digest absent \
  --source-root /absolute/trusted/staged/package/root \
  --maestro-prefix /opt/symphony --maestro-receptor-id maestro-primary \
  --maestro-receptor-id maestro-previous --json
go run ./cmd/qxctl knowledge lifecycle apply-status \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --profile-id default --json
go run ./cmd/qxctl knowledge lifecycle apply-recover \
  --tops-id 018f0c3a-7b2d-7e11-8c12-0242ac120002 --profile-id default \
  --operation-id node-apply-recover-0001 --discover --json
```

Each operation requires a matching exact `symphony.knowledge.lifecycle.*` SSIAG grant and committed STAV decision. The grant resource is stable for the exact TOPS/profile pair; operation names remain exact, while artifact and state digests remain mandatory independently verified lifecycle evidence. `qxctl ssiag grants lifecycle --tops-id UUID --subject-id ID [--profile-id ID] --json` emits the deterministic 26-grant input for a configured caller-neutral subject. The grant plan itself remains proposal-only. The separate `qxctl ssiag policy propose|apply|recover` circuit can now install those or other exact grants into SSIAG's operational overlay when authorized by target-host ownership or exact current policy; it never edits canonical knowledge or enrolled config. Profile updates use the digest returned by `show` or `list` as the next expected state. `boot` persists report-only plan/checkpoint identity through an exact expected journal digest; `status` is read-only and `recover` repairs only uniquely linked v1 evidence. `apply` uses that exact report journal as immutable source authority, prepares each action durably before execution, reconciles root-local ownership claims, re-observes after it, and commits content-addressed applied evidence only after full convergence. A trusted staged receipt resolves only the isolated package-absence blocker for an install with no graph prerequisite or additional blocker; staged availability cannot bypass dependency order. `apply-status` is read-only and `apply-recover` repairs only uniquely linked v2 evidence while preserving an active action. Generic package mutation is restricted to exact receipt-v2 packages in explicit trusted staged roots. All eight established coordinator/vector-engine binding roles—coordinator, SKVI, SCLV, SACV, SODV, SSFV, SAV, and SEV—use binding-registry v2 for current exact selection. The original six-role v1 protocol remains unchanged and readable; any v1 selection change first requires explicit digest-bound migration, and a reader that encounters an unknown valid v2 role preserves it but stops operational use. A coordinator replacement must be installed side by side and must reproduce the exact prepared journal through its own validated process before the binding changes. The old coordinator finalizes the no-crash path; durable active-action replay lets the selected coordinator self-heal a crash after the switch. Old versions remain installed by default for rollback or bespoke multi-version topology. Exact Maestro docking presence requires `--maestro-prefix` plus one or more repeatable `--maestro-receptor-id` values, a compatible v2 vector-engine receipt, and fresh `symphony.maestro.docking.*` SSIAG capability evidence. The supplied receptor list is exhaustive for that lifecycle invocation: it must include every receptor that could currently hold a component plus every desired target receptor. This permits safe old-receptor discovery, inverse undock, and forward docking when upgrades or receptor changes occur out of order; ambiguity fails closed instead of fabricating an undocked observation. Direct Maestro administration exposes inspect, status, bounded recovery, and complete read-only derived inventory; lifecycle apply owns dock/undock. Package download, receipt-v1 mutation, arbitrary receipt entry-point execution, live service or Maestro engine activation, in-place coordinator replacement, unconstrained rebinding, canonical knowledge apply, login/session hooks, hidden watchers, and native Windows host integration remain unavailable.

Generic lifecycle `uninstall` currently returns `compatibility_blocked` until exact native process-retirement dispatch is qualified. Scoped authorization, released profile claims and staged rollback proof do not establish process quiescence. There is no generic deletion fallback for SSIAG, STAV, Accordare or unknown SDK consumers. Install and read-only planning remain available; S05 owns the native adapter/version closure.

Package mutation and ownership mutation share one persistent lock at the exact target root. Profile mutation holds the exclusive profile lock while checking claims, while ownership reconciliation and action execution hold a shared profile lease before acquiring the root lock. A new empty root is enforced immediately; a pre-existing root is conservatively adopted with legacy-preserve claims. Before the registry commit, qxctl publishes a static receipt-layout compatibility fence: ownership-aware clients consume it, while older lifecycle clients preserve it as unsupported evidence and produce their existing global critical blocker. `knowledge lifecycle ownership status|reconcile|adopt|release` provides explicit administration. Before `adopt`, the administrator drains any old mutation already prepared from a pre-fence observation; no file marker can retroactively cancel such an action. A late completion is exposed by the next observation as missing retained state or new legacy evidence. Profile updates cannot abandon a claimed component/root mapping: keep it mapped with desired absence, converge, and only then remove or relocate it. Profile removal is likewise refused while that profile retains or retires a receipt, and uninstall is refused while any retained or legacy claim remains.

## Inspect a current SCV installation

The current source package for each of the eight SCV domains is `0.10.0-dev`. After installing the selected domain into a fresh prefix, pass its exact version explicitly:

```sh
qxctl scv inspect --domain scv --prefix /chosen/prefix --version 0.10.0-dev --json
qxctl scv interface show --domain scv --prefix /chosen/prefix --version 0.10.0-dev --json
qxctl scv schema list --domain scv --prefix /chosen/prefix --version 0.10.0-dev --json
```

Use the domain actually installed: `scv`, `schv`, `scev`, `schv-aws`, `schv-azure`, `schv-do`, `schv-gcp`, or `scev-cf`. Existing commands retain their original exact-version defaults, including `0.1.0-dev` for `inspect`, `0.4.0-dev` for schema discovery and `0.6.0-dev` for interface discovery. Those defaults require the corresponding retained installation; they do not resolve to the current package. Original-owner artifact replay continues to require its recorded exact installation.

SCV agent-operated schemas, profile preparation, artifact retention and run recovery are governed by `knowledge/scv/AGENT-WORKFLOWS.md`. Read the selected installation's exact schemas/templates, supply caller-owned requirements, and use retained operation identities for status/recovery. SCV `--json` failures use `tools/qxctl/ERRORS.md`; successful owner result protocols are preserved.

The SCV `.5` provider coverage interface in `knowledge/scv/COVERAGE.md` preserves declared inventory, exact corpus query and native interpretation replay. Artifact import/show/list additionally retain candidate provider definitions and coverage results through their original validating installation.

## SCV provider authoring and composition (`0.6.0-dev`)

`scv provider pack prepare` seals a caller-authored provider pack and any explicitly supplied detached fixture inputs. `scv provider pack evaluate` interprets the selected captured bytes, compares selected fixtures with their authored expectations and returns replayable qualified knowledge. Fixture agreement is evidence about the selected cases. Provider IDs and source locators remain caller declarations within the invoked engine's published domain boundary.

`scv composition explore` evaluates the finite combinations of caller-supplied recipes against explicit requirements and selected evidence at one query time. Required and optional checks, prerequisites, declared interface compatibility, guarantee changes and authored resolution pointers remain visible. Explicit counterfactual requirements are evaluated separately. `scv composition reassess` replays exact before/after results and reports the changed inputs. Neither command chooses a user's preferred provider, invents a recipe or provisions a system.

The four operations accept bounded no-follow JSON through `--input FILE`; use `--prefix PATH`, `--domain DOMAIN` and exact `--version 0.6.0-dev` to select a separately installed owner. Normal SCV structured failures remain documented in `ERRORS.md`. The metadata reader `scv interface show --prefix PATH --domain DOMAIN --version 0.6.0-dev --json` verifies the receipt-owned owner declaration and reports both its retained file digest and canonical definition digest. It uses no checkout and does not execute the declaration. Receipt-owned schemas and authoring templates are available through `scv schema list|show|template` with the same explicit `.6` selection.

`scv artifact import` admits `provider_pack`, `provider_pack_evaluation`, `composition` and `composition_reassessment` records in `.6`. Supply the exact operation and input with `result:null` to invoke and retain the result, or supply an exact result for native replay comparison. `show` and later use validate the recorded original owner installation; metadata listing explicitly reports that native replay has not been performed. Retained evidence remains outside immutable package files. Existing source/corpus/workflow commands and earlier exact version defaults continue to follow their published scopes.

`knowledge/scv/OWNER-INTERFACE.json` generates operation/release admission and installation metadata; C++ handlers and independent Go semantic checks retain ownership of behavioral validation. C++ authoring executables generate and check the source metadata; no Python implementation or dependency is used. `knowledge/scv/PROVIDER-PACKS.md`, `COMPOSITION.md` and `OWNER-INTERFACE.md` document the owner contract and limits. This remains a bounded development increment, not general Composer search or a deployment engine.

## Maintained SCV composition workflow (`0.7.0-dev`)

`qxctl scv composition workflow run|status|recover` coordinates retained provider-package evaluation, finite composition and optional reassessment. The exact request and result contract is `knowledge/scv/COMPOSITION-WORKFLOWS.md`, discoverable in the selected `.7` installation. Run/recovery selects an exact `.7` composition owner; each package stage retains and invokes the original pack owner, including preserved `.6` installations. Status requires only the explicit workflow root, TOPS and operation ID and reports sealed-checkpoint inspection without native replay.

The new journal pins exact caller requirements, policies, query time, record references, root/TOPS and installation. Completed stages retain immutable owner-validated records; retries and recovery reconstruct their exact inputs before replay. This adds no native C++ operation, implicit source refresh, provider choice, graph selection or obligation execution. Completed workflow progress is separate from failed fixtures, unresolved findings and unimplemented recipes. Earlier command defaults and workflow protocols remain unchanged.

## Precise Obligation Follow-up

Exact `0.8.0-dev` exposes 28 native operations, including replayed obligation inventory and subsequent-evidence comparison under `knowledge/scv/OBLIGATIONS.md`. qxctl exposes direct operations and immutable original-owner relationship retention/show. Native check state remains separate from supplied reference provenance, causal attribution and runtime verification. Ten owner companions and 26 schemas expose 97 catalog protocols. Earlier exact packages, protocols and command defaults remain preserved.

## Exact Evidence Bundles

Exact `0.9.0-dev` exposes 30 native operations. `knowledge/scv/BUNDLES.md` owns complete bounded evidence-reference transport, transport-only inspection and evaluation through the unchanged composition owner. qxctl exposes pack, inspect, evaluate and expanded-result routes, plus existing exact-owner artifact retention/show. Repeated evidence is stored once inside a complete bundle; reconstruction counts all logical occurrences before allocation. Caller requirements, provider selections and semantics remain unchanged. Eleven owner companions and 27 schemas expose 103 catalog protocols. Earlier exact packages and command defaults remain preserved.

## Explicit Bundle Workflows

Exact `0.10.0-dev` retains thirty native operations and adds qxctl bundle workflow run/status/recover and immutable bundled obligation retain/show. `knowledge/scv/BUNDLE-WORKFLOWS.md` owns the versioned coordination and logical-reference contracts. Separate v2 journals pin explicit transport, caller input and exact installation before work; original records preserve both native and transport identities. Status reports sealed checkpoint validation, while run/recovery and relationship inspection replay original owners. Twenty-nine schemas expose112 catalog protocols with twelve owner companions. Prior routes, defaults, records and packages remain preserved.

### Acknowledge intentional historical SCLV references

Use an external local state root and the target host's TOPS UUID. First synchronize complete evidence, then list the exact warnings:

```sh
qxctl validate warning sync --prefix /chosen/validator-prefix --repo /source/Symphony --tops-id UUID --state-root /local/validation-state --expected-state-digest absent
qxctl sclv warning list --tops-id UUID --state-root /local/validation-state
qxctl sclv warning acknowledge --tops-id UUID --state-root /local/validation-state --subject-id sha256:SUBJECT --expected-state-digest sha256:STATE --rationale "Intentional manual retirement"
qxctl sclv warning show --tops-id UUID --state-root /local/validation-state --subject-id sha256:SUBJECT --json
qxctl sclv warning reopen --tops-id UUID --state-root /local/validation-state --subject-id sha256:SUBJECT --expected-state-digest sha256:CURRENT_STATE --rationale "Review this reference again"
```

Use the current state digest for subsequent syncs and mutations. Acknowledge also accepts an optional future UTC `--valid-until`. Ordinary `validate scan` using the same TOPS/state omits accepted warnings from actionable details; raw evidence remains complete. The exact subjects are independent, including two different warnings about one path. New records and other warnings remain visible.

Keep this state, logs and test/build evidence outside the repository and delivered packages. Before delivery, use a clean build for each vector and fresh validation state; local acknowledgement is not release acceptance evidence. See [the validation contract](../../knowledge/VALIDATION.md#sclv-historical-warning-acknowledgement).

## SQV administration

The non-live SQV surface includes native acquisition request validation, metadata validation/inspection, flow and integer-conversion validation, and read-only retained-store/checkpoint/attempt inspection. Use `sqv schema` and `sqv template` with an exact operation and installed release. See `COMMANDS.md` and the selected owner's installed SPEC. Live activation and mutating recovery remain separate work.

The separate `sqv rithmic` namespace exposes SRRAPIV's exact installed C++ owner, SDK description, binding checks, persistent runtime controls and attempt recovery. Its thirteen command leaves preserve native authority and explicit engine versions. See [SRRAPIV administration](SRRAPIV.md).

## SBV historical experiments and results

The experimental `sbv` namespace selects an exact independently installed C++26 SBV release. `sbv capabilities`, `sbv schema --operation run`, and `sbv template --operation run` disclose supported choices. Extract `.template` from the JSON template wrapper and replace every placeholder before using it as `--input`. `sbv run --input request.json` and `sbv compose --input scenario.json` create a new immutable private artifact. All commands require `--prefix` and `--version`.

`sbv result inspect --path /absolute/result.json` discovers its content digest and sections; add `--digest` to verify a known snapshot. `sbv result query --path ... --digest ... --pointer /sections/replay/data/events --limit 20` pages immediate child nodes, and returned pointers descend to any value. Continue using the returned cursor with unchanged snapshot, pointer and limit. `sbv result export --path ... --digest ... --format text|json|ndjson` emits every retained field, including unknown user extensions. Text escapes terminal control sequences. NDJSON consumers require the terminal complete frame. There is no GUI-only result data or private frontend financial calculation. `--json` or machine formats select structured failures.

Only the modes declared by `modules/sbv-engine/SPEC.md` are implemented; price touches are not broker fills and supplied probabilities are not calibrated estimates. No live connector is activated.

SBV 0.2 adds `sbv catalogue`, `sbv evaluate --input request.json`, and `sbv compose-joint --input scenario.json`. Catalogue entries state their supported operation names. Evaluation imports a source-bound external census and preserves producer/causality declarations; model measure domains distinguish probabilities, scenario weights and signed coefficients. Explicit joint paths are never expanded into unlisted combinations. Use `sbv schema --operation evaluate` for installed census/model/outcome/price-excursion definitions, and the existing result query/export commands for every field. The original matching 0.1 qxctl/package may remain separately installed; the new exact wrapper does not silently upgrade it.

SBV 0.3.0-dev adds `qxctl sbv economics` for source-bound, per-signal linear economics and optional exact weighted sums, probability moments and quantiles. `sbv catalogue` exposes transform and study descriptors; `sbv schema --operation economics` exposes typed selections, outcomes and studies. The user chooses costs, position/value, return basis, execution/nonexecution mixture and incompatible-domain handling. All new fields use the existing terminal/query/export surface. This is scenario economics, not a portfolio or account simulator.

SBV 0.4 adds `qxctl sbv book` with the same exact prefix/version/input flags. `sbv schema --operation book` and `sbv template --operation book` discover all reconstruction choices. Book frames, unavailable-state reasons, raw replay windows and full checkpoints are visible through `sbv result inspect|query|export` and portable without a frontend.

SBV 0.5 adds `qxctl sbv liquidity` for caller-selected displayed-depth execution scenarios. Market/limit intents, IOC/FOK, participation caps, optional activation probability and independent/shared-snapshot modes are discoverable through installed schema/template. Typed allocations, quantity mass, exact VWAP and optional studies remain portable and fully accessible through result operations.

SBV 0.6 adds `qxctl sbv allocation-economics --prefix <exact-prefix> --version 0.6.0-dev --input <request.json>`. Installed schema/template/catalogue expose filled-quantity markout, caller marks, units, costs and optional activation mixtures. All conditional economics, exact moments, source allocations and replay are available through result inspect/query/export. Current totals: fifteen SBV leaves and 414 commands.

SBV 0.7 adds `sbv result select`, `sbv backend-plan` and `sbv live-plan`, each with an exact JSON `--input` request and installed schema/template. Selection supports typed exact predicates/order and stable pagination. Planning reports no resource reservation or live activation. Current totals: eighteen SBV leaves and 417 commands.

## Standalone dependency regression

Install the exact Go version declared in `tools/qxctl/go.mod`, make it the `go`
on `PATH`, then run this command from the repository root:

```sh
sh tools/qxctl/tests/standalone_build.sh
```

The check also accepts an explicit path to the qxctl module:

```sh
sh tools/qxctl/tests/standalone_build.sh /absolute/path/to/Symphony/tools/qxctl
```

It copies only the qxctl subtree to a temporary directory outside the checkout,
disables workspace resolution and automatic toolchain downloads, and starts with
empty module and build caches. Dependencies must resolve through
`https://proxy.golang.org` with `sum.golang.org` verification. No selected module
may use a replacement. It builds with `-mod=readonly -trimpath`, verifies downloaded
modules, and runs `qxctl --version` and `qxctl --help` from an empty directory.
SHA-256 checks require the original and copied `go.mod`/`go.sum` to remain unchanged,
including on failure. Temporary sources, binaries, caches, and Go telemetry state
are removed on exit. The script requires a POSIX shell, ordinary Unix utilities,
and either `sha256sum` or `shasum`; no Python or package installation is needed.

Run this after all pinned first-party module versions are publicly available and
the committed sums have been refreshed. A missing release or sum is a failing
regression, not a reason to add a local replacement. This gate proves the native
CLI builds independently; full repository fixture tests and service installation
acceptance remain separate checks. The workflow covers native Linux and macOS
hosts; it does not establish Windows support or publish download binaries.
