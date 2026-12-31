# SDV replay and the SBV strategy interface

Which quote could a decision have used? A quote stamped at 80 arrives at 91. At 85, only the earlier arrival was available. The [example](examples/late.cpp) compares two views of the same closed capture, advances just the quotes feed, keeps the risk feed fixed and identifies arrival 2 as their first difference. The original decimal spelling survives both views.

## Try the example

Use a C++26 compiler, CMake 3.31 or later, and OpenSSL 3 development files. From the Symphony checkout root, run

```sh
cmake -S libraries/sdv-cpp/replay -B build/sdv-replay -DBUILD_TESTING=ON
cmake --build build/sdv-replay
./build/sdv-replay/sdv-replay-example
ctest --test-dir build/sdv-replay --output-on-failure -j1
```

For the [provider SDK](../sdk/) and native [SBV](../../../modules/sbv-engine/SPEC.md) strategy checks, add the following options. CMake checks the SBV provider header and test strategy against their SHA-256 digests from [Symphony 5095416f](https://github.com/QuanuX/Symphony/tree/5095416f8c2f8ca915a87b2168093f4e33c3484b/modules/sbv-engine).

```sh
cmake -S libraries/sdv-cpp/replay -B build/sdv-replay \
  -DSDV_REPLAY_SDK=ON -DSDV_SYMPHONY_SOURCE_DIR="$PWD"
cmake --build build/sdv-replay
ctest --test-dir build/sdv-replay --output-on-failure -j1
```

On POSIX, keep these options and add `-DSDV_REPLAY_HIVEDB=ON -DHiveDB_DIR="$prefix/lib/cmake/HiveDB"` to the configure command to test a full HiveDB 0.1.0 SDK installation. Set `prefix` to the trusted full SDK prefix. The extra test writes synthetic MBO records to a temporary directory, reopens the capture with read-only session authority, checks the original bytes and sends the replayed records through SBV's own test strategy. The shell fixture removes its temporary directory.

## Install the replay library

The base package exports `SDV::replay` and `<sdv/replay/cut.hpp>`. The SDK and SBV adapters are optional source targets. With the build above and an empty destination, run

```sh
replay_prefix="$PWD/build/replay-install"
cmake --install build/sdv-replay --prefix "$replay_prefix"
cmake -S libraries/sdv-cpp/replay/tests/consumer -B build/replay-consumer \
  -DCMAKE_PREFIX_PATH="$replay_prefix"
cmake --build build/replay-consumer
ctest --test-dir build/replay-consumer --output-on-failure -j1
```

In your own CMake project, use `find_package(SymphonySDVReplay 0.1.0 EXACT CONFIG REQUIRED)` and link `SDV::replay`. The package resolves its OpenSSL 3 Crypto dependency when consumed.

## What the cut means

A cut fixes the event-time limit and one inclusive arrival limit per source. The host chooses the order of sources and supplies their authorized, immutable prefixes. There is no global ordering assumption across clocks. Ingress time is evidence. The recorded arrival frontier determines what was known, even across equal timestamps or out-of-order updates.

1. Supply a provider identity, dataset, pinned snapshot, explicit coverage and one record for each arrival from 1 through the frontier. This profile uses one request per generation. The optional `SDV::replay_sdk` adapter reads an explicit ordered list of request IDs through the host's session and selected head. A request ID may differ from its arrival. An unconfirmed prefix, missing position, repeated request or stale SDK head stops admission.
2. At capture, retain `Cut::seal` with protected independent evidence of the decision. At replay, pass that retained digest to `Cut::verify`. The verifier checks the entire admitted prefix, then exposes only rows at or before the event-time limit, preserving arrival order. Recomputing both values from one input, as the synthetic example does, exercises consistency only.
3. Bind the cut to a decision ID, strategy, configuration and starting-state digests, optional parent decision digest and exact output bytes using `bind_decision`. Compare the returned digest with the original independent decision evidence. Retain the original data and binaries separately.
4. `first_divergence` compares the two event-time limits, then source identities, exposed rows, arrival limits and snapshot identities in caller order. It reports hidden-prefix differences without returning hidden bytes. A decision difference can reflect code, state or output. A difference alone establishes no causal explanation.

The caller verifies source authenticity, receipt validity, coverage, rights and state before making a cut. A matching digest proves byte agreement with the selected reference. It cannot establish those facts or reproduce nondeterministic external effects. A cut admits up to 64 sources, 65,536 total records and 64 MiB of aggregate value bytes. Identities are 1–256 printable ASCII bytes. Decision output is bounded at 1 MiB. Null, empty, binary and literal decimal values remain distinct. No decimal conversion occurs.

## Native handoff

Use `SDV::replay` for [cuts](include/sdv/replay/cut.hpp). Select `SDV::replay_sbv` for the [strategy visitor](include/sdv/replay/sbv.hpp). The host selects one authorized source containing original 56-byte or 64-byte DBN MBO records. It supplies SQAV metadata and source admission separately. This adapter validates record type, size, uniform width and exchange time before the first callback. It preserves integer price units, provider receive time, time delta and optional output timestamp. Any event-time filtering that removes a row from the requested ordinal prefix rejects the handoff. Explicitly choose a shorter complete prefix if appropriate.

The callback receives `sbv_strategy_event_v1` in original source order. Its borrowed reader serves ordinals from zero through the current event, inclusive, only on the calling thread during the synchronous callback. User code must release provider outputs according to SBV's ABI. The [integration test](tests/sbv.cpp) links the native SBV strategy fixture directly. It covers the strategy boundary, including attempted future reads and wrong-thread reads. Full SBV dataset admission, result publication, multi-feed scheduling and execution simulation remain host responsibilities.

## Digest encoding

SHA-256 covers length-prefixed binary strings and unsigned 64-bit little-endian integers. String lengths use that integer format. Signed clocks use their two's-complement bit patterns. Presence indicators are integers 0 and 1. A missing value has no following string.

- `symphony.sdv.cut.v1`, event-time limit, source count. Each source contributes provider, dataset, snapshot and frontier. Each arrival contributes request ID, arrival, generation, receipt root, ingress time, event time, value presence and optional original bytes.
- `symphony.sdv.decision.v1`, cut digest, decision ID, strategy digest, configuration digest, starting-state digest, parent presence, optional parent digest and output bytes. Digest references here are 64 lowercase hexadecimal ASCII characters.

The [fixed digest test](tests/replay.cpp) covers a negative timestamp and an embedded zero byte.
