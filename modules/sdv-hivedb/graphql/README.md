# Symphony SDV · HiveDB persisted GraphQL queries

This in-process Node.js adapter offers ten persisted reads. Bind five snapshot
queries to the [SDV tick provider](../providers/snapshot/) or five
additional queries to [hive-query](../providers/query/PROTOCOL.md).
GraphQL.js validates the package's fixed documents at startup. Each service
executes only documents for its own binding. The adapter has no HTTP listener,
registration endpoint or automatic activation. It requires explicit host authorization.

## Host contract

Use Node.js 20 or later on a POSIX host. Install the locked dependency with
`npm ci --ignore-scripts --no-audit --no-fund` in this directory. Import
`createQueryService` and `documents` from `./index.js`.

```js
const query = createQueryService({
  provider, providerSha256, readerSha256, storeFd,
  reference: 'ticks', manifest, manifestSha256,
  authorize: (principal, scope) => policy.mayRead(principal, scope)
});
const result = await query({
  id: documents.asOf.id,
  variables: { exchangeNs: '1735000000000000100', knownThrough: '32768' }
}, authenticatedPrincipal);
```

The trusted host supplies all configuration. Choose an absolute provider path,
an authenticated binary SHA-256 and the matching reader installation SHA-256.
Use a read-only open directory descriptor of at least 3. Keep it open and
stable until all calls finish. Keep the provider, its dependencies and parent
directories immutable and trusted. The adapter checks the executable mode and
digest before each spawn and checks file identity again on return. Linux
executes the hashed descriptor through procfs. Other POSIX hosts launch by
path and require a stable installation. Supply the exact manifest Buffer, a detached SHA-256 and
the trusted tick reference. Follow the provider's [admission contract](../providers/snapshot/SPEC.md).
Use a fresh service binding for a different snapshot unless the host
explicitly advances a following session as described below.

Authenticate the principal separately from the request. Authorize each call
against the frozen scope containing the native operation, reference, manifest,
provider and reader digests, schema digest, document ID and variables. Only
literal `true` grants access. A missing principal or an exception denies the
request. The host bounds request decoding, authorization latency, aggregate
concurrency, memory and audit retention. Never pass caller-controlled policy,
credentials, filenames or pins through the query.

## Tick snapshot queries

The [snapshot schema](schema.graphql) and its five original persisted IDs
remain unchanged. The request contains exactly `id` and `variables`. Exported document entries
contain the GraphQL source for review and the ID to use. The ID covers a
version prefix, schema SHA-256 and exact source. Caller-defined source,
aliases, batches, mutations, introspection and extra arguments are rejected.
The default `createQueryService` reuses only fixed plans. Every allowed call
starts a fresh provider process, verifies the entire image and returns the
selected projection.

| Entry in documents | Variables | Result |
| --- | --- | --- |
| `inspect` | `{}` | Verified snapshot identity, row range, extent and digests |
| `verify` | `{}` | The same metadata from an explicit verification |
| `receipt` | `requestId` | Historical receipt or null for an absent request |
| `asOf` | `exchangeNs`, `knownThrough`, optional `maxAgeNs` | Latest eligible exchange time, with arrival order breaking ties, or null |
| `scan` | `after`, `knownThrough`, `first` | Consecutive arrivals after the cursor through the inclusive frontier, plus `hasMore` |

Use canonical decimal strings for 64-bit values. Exchange times are signed.
Request IDs are positive. Other input coordinates are unsigned. Only `first`
uses a GraphQL integer, from 1 to 128. Omit an unused age bound. A successful
response includes `data` and the binding, operation, schema and document
identities under `extensions`. Failures return only a generic GraphQL error
with a reason in `extensions.code`. A null result and a rejected lookup are
distinct.

There is one in-flight request per service. Overlap returns `busy`. Native
execution has a 5-second timeout and 32 KiB output cap. Serialized GraphQL
successes are capped at 32 KiB. Hosts can lower the native defaults via
`maxBytes` (67,108,864), `maxRows` (1,000,000) and `maxGenerations` (4,096).

## Exact records, vectors, the lake and plugin discovery

Create another read-only binding for the [companion schema](query.js). Use the
same trusted host and per-request authorization model with a separate
[operation manifest](../providers/query/PROTOCOL.md), directory
descriptor and executable pin. Never take a descriptor, path, document source
or pin from a GraphQL caller.

```js
const read = createQueryService({
  protocol: 'hivedb.query/1', provider: hiveQuery, providerSha256, storeFd,
  reference: 'example', manifest, manifestSha256,
  authorize: (principal, scope) => policy.mayRead(principal, scope)
});
const quote = await read({
  id: documents.record.id,
  variables: { sequence: '1', position: '1' }
}, authenticatedPrincipal);
```

The policy receives the protocol, native operation, reference, document ID,
schema, manifest and binary digests plus the exact validated variables. The
policy must approve each query, including discovery. The host chooses a
manifest with only the required role grants. A capability describes what
the provider can execute with those grants. It confers no user permissions.

| Document | Variables | Native operation and response |
| --- | --- | --- |
| `capabilities` | `{}` | `capabilities` returns bound, compiled reads |
| `plugins` | `{}` | `plugins` returns the catalog SHA-256 and up to 128 unique component names and revisions, checked against the manifest |
| `record` | `sequence`, `position` | `record` returns a field or FIX payload with the record store identity and original batch receipt |
| `vectorSearch` | `metric`, `exchangeNs`, `knownThrough`, `limit`, `point` | `vector-search` returns the pinned index and up to 32 matching arrival intervals and derived distances |
| `lakeScan` | `first`, `last` | `lake-scan` returns a pinned version and 1–128 consecutive arrivals, inclusive, with original record bytes or tick TSV bytes in `dataHex` |

Coordinates are canonical decimal strings. For `vectorSearch` pass a GraphQL
integer for `limit` and a metric of `euclidean`, `manhattan`, `cosine` or
`normalized`. A point like `1=101,2=102` supplies up to 64 increasing dimension
positions with signed integer values in the units of the derived vector index.

Read `quote.data.record.valueHex` for authoritative field bytes. Its strict
UTF-8 projection `valueText` preserves a price like `+000.0004000` exactly.
Keep the string intact. An omitted position within the width has state
`null` and both projections are null. A present empty field has state
`empty` and two empty strings. A binary `value` with invalid UTF-8 retains
its hex and has null text. Wide positions start at one. Use position
`"0"` for a whole FIX message with state `fix`. A missing row or an
out-of-range position fails the request.

Each query starts a fresh pinned native process with a five-second timeout.
Only `GLOG_minloglevel=2` is supplied to silence optional Arrow CPU-probe
warnings. Any stderr or malformed frame rejects the result. The native
reply cap is 256 KiB, with at most 64 KiB per payload. The serialized
GraphQL cap is 576 KiB to accommodate both hex and JSON-escaped text.
Sessions and verified advances remain specific to tick snapshots.

## Keeping an as-of session open

For repeated lookups on one approved image, use `openAsOfSession` with the
same host configuration. The session owns one local provider process connected
by pipes. It verifies and decodes the image before returning, holds a shared
file lock, checks file identity around each read and keeps the same generation
until closed. Each request still runs through GraphQL.js and the native
as-of lookup. No answers are cached.

```js
import { documents, openAsOfSession } from './index.js';

const session = await openAsOfSession(config, authenticatedPrincipal);
try {
  for (const variables of lookups) {
    const result = await session.query({ id: documents.asOf.id, variables },
      authenticatedPrincipal);
    if (result.errors) break;
    consume(result.data.asOf, result.extensions.session);
  }
} finally {
  await session.close();
}
```

Opening requires the host to authorize `snapshot.session` for the as-of
document. Each lookup requires that same principal and a fresh grant for
`snapshot.as-of` with its exact variables. Pass the same object if using an
object principal. The immutable `session.identity` exposes the approved
reference, digests and verified snapshot metadata. Each response carries
that metadata under `extensions.session`.

Run one lookup at a time. An overlapping request receives `busy` without
interrupting the current read. Any denied or invalid lookup, provider
failure, malformed frame or 5-second exchange timeout ends the session.
Opening errors reject with a reason code. A closed session returns `closed`
on subsequent queries. Closure is automatic after 4,096 successful lookups.
`await session.close()` is idempotent and returns true on graceful shutdown.
Close idle sessions explicitly to release the file lock. To change the
snapshot, principal or policy binding, open a new session.

## Following newer captures

Use `openFollowingAsOfSession` for a stream of immutable images in the same
delegated directory. It authorizes `snapshot.follow` at open. Like a fixed
session it accepts only the persisted as-of query. The trusted host alone
keeps the `advance` function and selects the next approved capture. Give
query callers access only to the bound query function. Never forward a
GraphQL client's manifest, path, reference or digest to `advance`.

```js
import { openFollowingAsOfSession } from './index.js';

const session = await openFollowingAsOfSession(config, authenticatedPrincipal);
try {
  const before = session.identity;
  const after = await session.advance({
    reference: approved.reference,
    manifest: approved.manifest,
    manifestSha256: approved.manifestSha256
  }, authenticatedPrincipal);
  recordTransition(before, after);
  const result = await session.query(lookup, authenticatedPrincipal);
  if (result.data) consume(result.data.asOf, result.extensions.session);
} finally {
  await session.close();
}
```

The adapter copies the candidate bytes, checks the detached digest and
requires an unused reference, unchanged stream, epoch and file ID, and
strictly increasing generation and row count. The host must approve `snapshot.advance`
for the same principal. Its frozen scope contains the proposed binding,
candidate metadata under `session` and the prior identity under `previous`.
The native provider verifies the whole candidate and checks that every old
receipt and row remains its prefix. The new identity becomes visible only
after the adapter checks the acknowledgment against every new pin. Prior
identities and earlier responses stay immutable. Each lookup still requires
its own grant against the active generation.

Lookups and transitions share one slot through authorization and verification.
An overlap receives `busy` and leaves the active request alone. A rejected
transition ends the session. An advance returns its verified identity or
rejects with a reason code. Up to 32 advances are allowed. After 4,096 reads
of one generation the host must advance or close before another lookup.
Close the session promptly when idle. The adapter limits a following
provider process to 60 seconds from launch, even while awaiting a grant.
The host must separately bound its own policy callbacks and event loop.

## Focused qualification

For companion qualification, prepare a fresh synthetic directory with the
four CLI tools listed in [fixture.sh](../tests/companion-fixture.sh)
on the path. Use absolute paths for the three binaries below. The final two
arguments add native checks for FIX, opaque bytes, a maximum-width field and
record lake retrieval. The test also checks the original document IDs,
restricted grants, five exact prices, null versus empty, vector results,
tick lake contents, catalog identity and rejection of malformed replies.

```sh
work=$(mktemp -d)/case
sh ../tests/companion-fixture.sh "$work"
node query-test.js "$hive_query" "$work/store" "$work/manifest" "$writer" "$hive_lake"
```

Run these commands here with a trusted build of the 0.2.0 provider, its
0.1.0 reader installation digest and a separate writer. Both binaries require
absolute paths. Select a fresh, nonexistent fixture directory.

```sh
node test.js "$provider" "$reader_sha256" "$writer"
node fixture.js "$writer" "$fixture"
node qualification.js "$provider" "$reader_sha256" "$fixture"
node session.js "$provider" "$reader_sha256" "$fixture"
```

The first check covers exact answers, malformed input, revocation, digest
mismatches, image mutation, capacity, overlap, error redaction and 100 timed
requests on the five-row example. The second builds a deterministic 65,536-row
fixture for both GraphQL and qxctl. It writes the image under `store/`, the
trusted fixture manifest, and independent cases in `expected.json` and
`scan.json`. These are synthetic test data. The third compares every returned
value across 100 as-of lookups and 100 full 128-row pages. Each workload must
pass every correctness check and stay within 100 ms nearest-rank p99.

The fourth command opens one session and times 1,000 sequential as-of calls
on the same fixture, repeating all 100 oracle cases ten times. It reports
open time separately and includes the first lookup in the measured series.
All answers must match, with nearest-rank p99 at or below 5 ms. Separate
checks exercise authorization, revocation, overlap, terminal errors,
explicit shutdown and the 4,096-request cap.

The local [parity test](record.mjs) compares qxctl and GraphQL against two synthetic generations. It checks a sub-cent quote with trailing zeros, negative zero, an empty field, a missing field and the original commit receipt, then revokes access. Run it with the [source verification script](../tests/verify.sh). This adapter is distributed as source on the SDV branch. The npm private flag prevents accidental registry publication.
