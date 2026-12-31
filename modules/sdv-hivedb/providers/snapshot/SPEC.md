# SDV snapshot verification protocol 1

**Implementation** — `sdv-hivedb` 0.2.0, native POSIX process, HiveDB reader-only 0.1.0 with exact-extent verification. No network listener, write operation, implicit installation selection or persisted state.

## Host contract

1. Authenticate the exact provider executable, dependencies and expected reader install hash. The executable carries that reader hash. Record the executable hash and source revision in the host receipt. The snapshot protocol has no Symphony receipt-v2 or SSIAG integration.
2. Independently admit a closed tick image and its immutable manifest. Authorize the caller, target, operation and limits outside the process. Do not accept both expectations and data from an untrusted caller. A D02 record-directory manifest can be structurally indistinguishable from ticks. Require the role from the trusted capture owner. Reject record directories and snapshots of unknown origin at admission.
3. Stage a dedicated stable local directory, close all writable handles, remove write permissions on the copy and prevent changes to the directory during verification. Keep unrelated files out. Grant a read-only directory descriptor to the subprocess. The provider can detect common alias and mutation errors. It cannot isolate a malicious owner, protect competing mount namespaces or revoke existing writable handles.
4. For a single operation send only the manifest bytes to standard input and close the pipe. For a session use the framing below. Bound execution time and memory in the host. An output is evidence of a particular image observed during this invocation. It confers no future file identity, delivery, retention or source-completeness guarantee.

## Request

Arguments in order are `OP --store-fd FD --reference ID --manifest-sha256 HEX --reader-sha256 HEX`, optionally `--limits BYTES ROWS GENERATIONS`, then the operation arguments below. Every new process independently verifies the entire file before answering. Authorize each operation separately, including approval to disclose individual rows.

| OP | Additional arguments in order | Meaning |
|---|---|---|
| `snapshot.inspect`, `snapshot.verify` | None | Metadata with the same full verification guarantee |
| `snapshot.receipt` | `--request-id U64` | A nonzero request ID in this specific image. Absence says nothing about a live writer. |
| `snapshot.as-of` | `--exchange-ns I64 --known-through U64 [--max-age-ns U64]` | Latest exchange time at or before the target among visible arrivals. Later arrival breaks a tie. The optional inclusive age limit is in nanoseconds. |
| `snapshot.scan` | `--after U64 --known-through U64 --first U64` | Up to 1–128 consecutive arrivals after an exclusive cursor. Preserve manifest and frontier across pages. |
| `snapshot.session` | None | Open one immutable snapshot for at most 4,096 sequential as-of requests. |
| `snapshot.follow` | None | Start with one immutable snapshot. Accept up to 32 independently authorized successors and 4,096 as-of requests per capture. |

The arrival frontier is inclusive, from zero through the verified row count. Zero exposes no rows. The cursor may equal the frontier but cannot exceed it. A frontier limits the time-series calculation. It does not hide snapshot metadata. Hosts must authorize the capture itself.

- FD is an inherited directory descriptor of at least 3. ID is one to 64 lowercase ASCII letters, digits, underscores or hyphens. Stage canonical names only. The provider resolves just `ID.hive` relative to FD. It rejects links, writable files, non-regular files, a different device or a conflicting writer lock.
- HEX is exactly 64 lowercase hexadecimal digits. The manifest hash covers **all** input bytes, including the final LF. Numeric inputs are canonical unsigned 64-bit decimal except for the signed 64-bit exchange time. No plus sign, negative zero or leading zeros. Each caller limit can lower the default, never increase it. Defaults are 67,108,864 bytes, 1,000,000 rows and 4,096 generations. The byte ceiling limits input size. Memory also includes decoded rows and metadata.
- The manifest is at most 2,048 bytes. Exactly these fields in this order, one per line, ASCII with LF endings, no comments or blank lines. The first and third values are constants. Stream, epoch and file ID are nonzero. The reference must equal ID.

```text
protocol=sdv.hivedb.snapshot/1
reference=ticks
role=hivedb.d02.ticks
stream=7
epoch=1
file_id=42
generation=2
bytes=147456
rows=5
image_sha256=986db9bd28450d9c867bb8a868fa07a2cacd467d5e7feb718d815e8f62db6e6c
root_blake3=ac518b1a9e19de20fb3f4d0c957bb53068b677c4eec594c0f17fcfb14b5c60ca
logical_blake3=08762e4c3592dc75db5114d5d5342398b4c5f26b3b1f88be9b756404dc17356f
```

## Persistent as-of session

Send the manifest byte count as a canonical decimal line followed by LF and
exactly that many manifest bytes, including the manifest's final LF. Wait for
the verified metadata reply with operation `snapshot.session`. The process
holds the same shared file lock and the decoded snapshot until it exits.
It discards the raw image. No lookup reopens, re-hashes or decodes the
capture. The provider rechecks the descriptor and named file identities
before and after computing each response. Changing or replacing the image
terminates the session even if the replacement has identical bytes.

Send one LF-terminated ASCII line per request with exactly one space between
three fields, `EXCHANGE_NS KNOWN_THROUGH AGE`. The third field is either
`-` to omit the age bound or a canonical unsigned age. Each reply is one
ordinary `snapshot.as-of` response. Wait for it before submitting another
request. An empty stream at a frame boundary closes the session cleanly.
Incomplete frames, invalid requests or the 4,097th lookup are terminal.
Discard pending work on any protocol, identity or authorization failure.

The host must limit session lifetime and control the pipe. Each session
belongs to a single admitted reader and immutable capture. Close it on
revocation or any change of principal, entitlement, binding or generation.
Starting another session requires fresh admission and verification.

## Following verified captures

Use `snapshot.follow` for a changing frontier within one file. It uses the
session opening frame and query grammar above. The first reply identifies
`snapshot.follow`. Only the trusted host controls the native pipe. Keep
query variables separate from host grants, reauthorize each capture and
terminate on revocation. The process never polls a writer or selects a
file by modification time.

After a completed reply the host may send the exact ASCII header
`advance ID HEX LENGTH` with single spaces and one LF, followed by
exactly LENGTH manifest bytes. Use an unused reference in the original
directory, the new independent SHA-256 and a canonical byte count from
1 to 2,048. No lookup may be outstanding. Await a verified metadata reply
with operation `snapshot.advance` and check all its pins before resuming.
This operation is unavailable on the command line and in fixed sessions.

Both images stay locked through full candidate verification. The stream,
epoch and file ID must match, the generation and row count must increase,
and every prior receipt and row must be an exact prefix. Intermediate
captures may be skipped. The original limits apply to every candidate.
Budget for both decoded snapshots and the new raw image during handoff.
On success the old lock is released and the lookup counter resets.
An error terminates the session. A new segment, epoch, principal or store
requires a separately admitted session. The host owns retention of old
files and the decision to stage or retire them.

## Decision and response

The provider acquires a nonblocking shared lock, rechecks the opened and named file identities, bounds the observed size and reads into a private buffer. It checks the full SHA-256 and decodes that same buffer with the installed reader. The committed extent must equal the entire image. Both publication slots must be healthy. All declared metadata, exact generation, BLAKE3 physical root and logical digest must match. It rechecks the open file and name before reporting.

Each successful reply is one LF-terminated JSON object of at most 32 KiB containing `verified: true`, all manifest fields, `operation`, `provider`, `provider_version`, `reader_version`, `reader_sha256` and `manifest_sha256`. Nonempty images include inclusive `first_arrival` and `last_arrival`. All integers are exact decimal strings. No paths or raw diagnostics appear. Require exit 0 for a successful single operation or clean session close.

Query arguments are echoed as fields with underscores in place of hyphens. A receipt adds `receipt` containing request ID, generation, first and last sequence and root (`request_id`, `generation`, `first_seq`, `last_seq`, `root_blake3`). An as-of request adds `row`. An absent match returns JSON null. Scan adds `items` and boolean `has_more`. Every row contains `arrival_seq`, `ingress_ns`, `exchange_ns` and `value`. Failures cannot return partial results.

Failures return a nonzero status. When available the response contains only `{"verified":false,"error":"code"}`. Always treat timeouts, missing output, malformed responses and nonzero exits as failures.

| Code | Meaning |
|---|---|
| `invalid_input`, `unsupported` | Invalid grammar or unsupported operation, profile or format |
| `reader_mismatch`, `manifest_mismatch`, `reference_mismatch` | Wrong installation, manifest bytes or target |
| `denied`, `busy`, `changed` | Unacceptable access, active exclusive lock or unstable identity |
| `capacity` | Limit exceeded or memory exhausted |
| `image_mismatch`, `snapshot_mismatch` | Unexpected image length or hash, or unexpected decoded metadata |
| `lineage_mismatch` | Reused reference, changed file identity, rollback, or divergent history |
| `corrupt`, `degraded`, `uncommitted_tail` | Invalid committed structure, damaged slot or bytes beyond the selected end |
| `io`, `internal` | I/O failure or internal failure |

The first failed check wins. An ordinary byte change will typically fail the full-image check before decoding. A damaged newer slot that exposes an older prefix can fail the extent check before degradation is reported.
