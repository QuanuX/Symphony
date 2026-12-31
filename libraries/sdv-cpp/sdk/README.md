# Symphony Data Vector provider SDK

This C++26 preview lets a host bind one dataset, authorize each operation and inspect the exact bytes behind a committed request. The SDK is header-only. It starts no service, loads no plugins and adds no write privileges to qxctl, GraphQL or the read-only SDV process protocols.

| Interface | Responsibility |
| --- | --- |
| [Provider and Session](include/sdv/provider.hpp) | Describe provider capabilities, apply host policy and keep uncertain writes blocked |
| [Reference](include/sdv/reference.hpp) | Bounded in-memory provider for examples and compatibility checks |
| [HiveDBRecords](include/sdv/hivedb.hpp) | Local HiveDB D02 record persistence with receipt verification |
| [HiveDBReadPair](include/sdv/hivedb.hpp) | Optional read failover between verified closed copies at one exact receipt |
| [Conformance](include/sdv/conformance.hpp) | Reusable read fixture and disposable-store write checks |

## Build and install

From this directory, use CMake 3.31 or newer, a C++26 compiler and an empty installation prefix. These commands build the independent reference provider and run its checks.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/sdk-install"
cmake --build build --parallel 1
ctest --test-dir build --no-tests=error --output-on-failure -j1
cmake --install build
```

Set `CMAKE_PREFIX_PATH` to the installation prefix in your consuming project. For a target called `research`, use

```cmake
find_package(SymphonySDV 0.1.0 EXACT CONFIG REQUIRED)
target_link_libraries(research PRIVATE SDV::sdk)
```

The SDK package version and the native contract version (`sdv::v1`) evolve independently. This is a source interface for compatible C++ toolchains. No stable cross-compiler binary ABI is implied.

## Read an exact value

This self-contained example grants a local principal access to a single in-memory dataset. Production hosts should obtain principal identity, dataset bindings and policy from their authenticated environment.

```cpp
#include <sdv/reference.hpp>
int main() {
  namespace v = sdv::v1;
  v::Reference feed("feed-A");
  v::Session session(feed, "local-demo", [](const v::Access &a) {
    return a.principal == "local-demo" && a.descriptor.provider == "reference" &&
           a.descriptor.dataset == "feed-A" &&
           (a.operation == v::Operation::append || a.operation == v::Operation::read);
  });
  auto result = session.append({21, "", {100, 80, std::string("+001.00500")}});
  auto row = session.read(21, result.root);
  return row && row->payload.value == "+001.00500" ? 0 : 1;
}
```

Ingress and exchange times are separate signed nanosecond values. The value is an optional byte string. A missing value, an empty string, a string containing NUL and a decimal with explicit signs or trailing zeros remain distinguishable. A missing *request* returns an empty observation. A stale head or a verification failure raises an error.

## Bind a local HiveDB store

For the optional POSIX checks, select an authenticated full [HiveDB installation](https://github.com/QuanuX/HiveDB) exporting `HiveDB::hivedb` at version `0.1.0`. Verify the package and its provenance before CMake evaluates it. Set `HiveDB_DIR` to the absolute directory containing `HiveDBConfig.cmake`. A reader-only build cannot persist records.

```sh
cmake -S . -B build-records -DCMAKE_BUILD_TYPE=Release \
  -DSDV_WITH_HIVEDB=ON -DHiveDB_DIR="${HiveDB_DIR:?select the full HiveDB CMake directory}"
cmake --build build-records --parallel 1
ctest --test-dir build-records --no-tests=error --output-on-failure -j1
```

The switch builds the additional test executable. The SDK always installs its adapter header. Consumers using `<sdv/hivedb.hpp>` must also find the verified HiveDB package and link `HiveDB::hivedb`. [The native example](tests/records.cpp) creates a fresh record directory and supplies independent stream, epoch and file identifiers. CTest confines it to a disposable working directory.

Choose one dedicated record directory per provider. Keep the absolute path, identity and dependencies under host control, serialize use of the binding and exclude foreign writers. A v1 request stores one timestamped wide record with one optional field. Request IDs are positive and can be sparse. Each new singleton commit advances the arrival sequence and generation by one. HiveDB roots use the canonical lowercase digest. The initial parent is an empty string. Read requests must pin a nonempty current root, including when looking up an older request. A historical receipt still identifies the original commit.

The memory provider holds at most 64 requests. A process-wide atomic counter allocates a distinct instance ID before the first write. At exhaustion creation fails instead of reusing an ID. Revision tokens are local to this process, lose meaning across restarts and provide no integrity guarantee. The HiveDB adapter uses local record commits and the engine's own storage limits. The SDK permits up to 1 MiB per value. This example performs independent checks per call, including manifest inspection. It is intended for correctness and interoperability work. Bulk capture can continue to use the native writer directly.

## Recover a lost acknowledgement

1. Before submitting a mutation, the host durably retains the full intent, dataset binding, principal and authorization decision. Assign a stable request ID and record the expected parent, both clocks and original payload.
2. A successful append returns a receipt. Repeating the exact request returns its original receipt. Changing the parent or payload for an existing ID causes a conflict.
3. If publication is uncertain, the binding blocks subsequent appends for every session sharing that provider. Do not submit a replacement request. If the process was lost, pass the outstanding `Request` as the final constructor argument when reopening `HiveDBRecords`. The SDK does not maintain a separate durable intent journal.
4. A principal with `reconcile` permission can look up the exact request. The HiveDB implementation takes the native resolution lock and synchronizes the store. It checks the selected identity, parent, receipt and stored bytes. A confirmed miss requires an unchanged parent. A changed head without a match, an unavailable store or unverifiable evidence leaves the outcome unsettled.
5. `recover` requires explicit recovery **and** reconciliation authority. The session checks both permissions before revealing whether an intent exists or matches. It then verifies the exact outstanding intent and performs a fresh lookup before releasing the write block. It never resubmits a write. The host must record the outcome and explicitly authorize any future submission.

This recovery operation concerns one uncertain request. Election, replica repair, destructive rollback and failover require separate procedures. No test here establishes physical power-loss guarantees.

## Bring a provider

Implement `Provider::describe` and `fetch` for a read-only provider. Expose a fixed descriptor with provider ID, dataset ID, protocol version, operation mask, persistence class and value limit. Identifiers and roots use 1–128 printable ASCII bytes without spaces. Bind reads to the requested head and verify evidence before returning it. Use `conformance::verify_read` on a known fixture.

To support writes, implement `commit` and `lookup`, advertise append, reconcile and recover, and compare the complete request on retry. A provider must reserve invalid, limit, unsupported, denied, stale and conflict errors for definite pre-publication rejections. Other commit failures quarantine the binding. Exercise `conformance::exercise_scratch` only on a **new, empty, disposable** store with room for four requests. [The reference suite](tests/conformance.cpp) also tests policy revocation, invalid descriptors, malformed responses and lost acknowledgements on either side of commit.

An operation mask describes available functionality. The host supplies a separate policy on every session. Keep policy callbacks non-reentrant and access a binding from one serialized owner. The caller authenticates the provider, scopes directory access, enforces isolation and records audit evidence. In-process code shares host privileges.

Copyright © 2026 QuanuX. Licensed under AGPL-3.0-only.

## Fail over a pinned read

Use `HiveDBReadPair` with two independently retained, closed D02 copies of the same singleton record history. The host authenticates the expected final receipt and the stream, epoch, file and dataset identity before selecting either path. Keep the supplied absolute directories distinct and immutable for the lifetime of the binding. Serialize access and retain the pair as long as any borrowed session is in use.

```cpp
// The host supplies both paths, the original receipt and two access policies.
sdv::v1::HiveDBReadPair pair(dataset, primary, standby, stream, epoch, file,
                             verified_head, principal, primary_policy, standby_policy);
auto value = pair.session().read(request_id, verified_head.root);
auto source = pair.route();
```

The primary policy checks every request. Only a missing primary directory before opening the store allows a switch. The standby policy checks every standby read in addition to the primary grant. The first read on each route checks an exact manifest and every referenced batch, with a 64 MiB aggregate encoded payload limit and the native HiveDB per-object and manifest limits. Subsequent reads recheck the pinned head and selected object. A successful lookup miss stays a miss. The const session also works with `sdv::replay::read_prefix`.

A failed storage check, a missing batch, a rejected standby grant or a divergent replica leaves that binding failed. Explicitly select a fresh binding after investigation. A successful switch stays on standby even if the old path returns. The adapter has no write, promotion, network or retry authority. The host controls timeouts and isolation. The [local test](tests/records.cpp) removes the primary path between reads and exercises stale, partial and conflicting copies in a disposable directory.
