# HiveDB read provider 0.2.0-dev

The module implements the SDV read contract through two independently pinned process protocols. HiveDB owns the native format. A host must authorize every binding, ensure executable, library and input stability and provide private closed stores. The CLI acts for its local operator. An upstream service cannot take provider paths, manifests, descriptors or pins from a remote query.

| Protocol | Provider | qxctl sdv hive operations |
| --- | --- | --- |
| sdv.hivedb.snapshot/1 | sdv-hivedb | inspect, verify, receipt, as-of, scan, session, follow |
| hivedb.query/1 | hive-query | capabilities, plugins, record, vector-search, lake-scan |

The exact command registry lives in tools/qxctl/COMMANDS.json. Wire contracts ship with [the snapshot provider](providers/snapshot/SPEC.md) and [the query companion](providers/query/PROTOCOL.md). Each operation binds to one executable, independent pins and the requested arguments. The process must exit successfully with an admissible response. Streaming commands validate frames independently and stop on an error.

Ticks use signed integer values. Scans page at most 128 arrivals. Record lookups use a one-based sequence and field position, or zero for an authorized raw FIX payload. Preserve valueHex, state and the original batch receipt, including when its root predates the selected manifest. Exact text is an optional UTF-8 view. Search is bounded to 32 hits. Lake scans read at most 128 contiguous global arrivals from the specified version and digest. Neither the list of installed components nor a passing receipt constitutes authorization, completeness or a claim about execution quality.

## Persisted GraphQL

The optional [Node.js adapter](graphql/README.md) exposes five persisted tick documents and five companion documents through two host-selected bindings. The host controls the principal, immutable provider and dependency bytes, grants, directory descriptor, authenticated manifest and reader identity. Authorize each operation, including warm lookups and snapshot advances. Clients cannot supply a native path, executable, ad hoc document or authorization. No listener or automatic activation is included. An operation must be supported by the selected build and bound manifest.

## Release boundary

The [provider SDK](../../libraries/sdv-cpp/SPEC.md) has a separate linked C++ authorization model. The process adapters in this module cannot write, reconcile a mutation, install code, grant credentials, alter a live writer or elect a replica.
