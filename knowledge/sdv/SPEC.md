# Symphony Data Vector contract

## Evidence and authority

Bind an authenticated principal to a selected operation, dataset and exact provider identity. The host controls executable and library selection, credentials, immutable input, reference resolution, timeouts and resource limits. Recheck authority at each operation. Advertised capabilities describe availability. Reject unsupported operations and unknown versions. Never fall back to another resource on a failed verification.

Attach each response to its selected evidence. Keep the storage identity, event time, arrival position, provider-qualified revision and relevant receipt distinct. Preserve original bytes including sign, exponent, trailing zeros, NUL bytes and missing versus present-empty fields. Integer tick units, decoded prices, distance scores and charts are separate representations. Preserve the original quote or state it is unavailable.

## Two independently selectable paths

The [read adapter](../../modules/sdv-hivedb/SPEC.md) accepts bounded inspection, integrity verification, receipt lookup, point-in-time selection, paging, verified sessions, original records, installed component inventory, vector search and local lake reads. A host authorizes each snapshot advance separately. The twelve CLI commands and persisted queries remain read-only.

The [C++ SDK](../../libraries/sdv-cpp/SPEC.md) supplies an in-process interface. Its optional singleton record writer requires a separate local capability, exact parent, stable request ID and caller authority. Preserve the request before entry. After an uncertain outcome, reconcile the full request against durable evidence before any continuation. Local recovery never elects a replica, sends a broker order or authorizes an automatic retry.

## Decision replay

Record the inclusive arrival frontier per source independently of the event-time limit. Frontier positions must describe what the consumer could observe. Write completion alone cannot establish that a strategy saw the row. Verify source identities and coverage before computing a replay cut. Reject incomplete or reordered prefixes. Preserve gaps explicitly outside the admitted complete prefix. Timestamps alone cannot impose a global order across independent feeds.

Bind a decision to the verified cut, strategy, configuration, input state, exact output and optional parent decision digest. Keep underlying bytes and versioned dependencies retrievable. A digest identifies selected content. The host separately authenticates its origin and preserves any seeds, scheduler observations and external responses needed for repeatable execution.

A later correction can produce a new cut and a different decision. Compare the two without changing the historical evidence. A structural difference identifies a point to investigate. Causation and hypothetical execution outcomes require separate analysis.
