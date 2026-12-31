# Symphony Data Vector · HiveDB

**What could the strategy have known when it acted?**

A venue timestamps a quote at 80. A strategy makes a decision at 85. The quote arrives at 91. Sorting on the venue timestamp alone places the quote before the decision. SDV keeps a separate arrival limit for each input, so the recorded decision and a later reconstruction can be compared without silently introducing future information.

[Run the replay](../../libraries/sdv-cpp/replay/) · [Build a provider](../../libraries/sdv-cpp/sdk/) · [Use qxctl](../../tools/qxctl/README.md#symphony-data-vector) · [Use GraphQL](graphql/) · [Review admission](../../knowledge/sdv/ADMISSION.md)

## Try it with two sources

From the root of this branch, use CMake 3.31 or later, a C++26 compiler and OpenSSL 3 development files. This example uses a synthetic quote and a separate risk input. It needs no credentials or database installation.

```sh
work=$(mktemp -d)
cmake -S libraries/sdv-cpp/replay -B "$work/replay" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/replay" --parallel 2
"$work/replay/sdv-replay-example"
ctest --test-dir "$work/replay" --output-on-failure -j1
```

The first view preserves `+00100.00012300`. The later view sees `100.000122999999999999999`. The example identifies the second quote as the first difference and prints a digest binding the historical decision to its inputs.

## Select a boundary

| I want to… | Start here |
| --- | --- |
| Inspect a closed capture or follow authorized successors | [Snapshot provider](providers/snapshot/SPEC.md) |
| Retrieve the exact quote, original FIX message or historical receipt | [Record and query provider](providers/query/PROTOCOL.md) |
| Query an installed geometric index or local lake version | [Optional plugin builds](providers/README.md) |
| Embed a provider and recover a local record acknowledgement | [C++ SDK](../../libraries/sdv-cpp/sdk/) |
| Examine an order-book strategy at its original arrival frontier | [SBV bridge](../../libraries/sdv-cpp/replay/README.md#native-handoff) |

The [twelve qxctl commands](../../tools/qxctl/README.md#symphony-data-vector) and [ten GraphQL documents](graphql/) are read-only. The local C++ SDK requires independent host authority for its opt-in record operations. No service starts at installation. Ordinary native capture remains independent of replay, command-line and GraphQL clients.

## Reproduce the source checks

Use a clean Linux or macOS build environment with Git, Bash, Ninja, CMake 3.31+, a C++26 compiler, OpenSSL 3 development files, nlohmann_json 3.10+, jq, shasum, Go 1.26.5 or a compatible newer toolchain, Node 20+ and npm. The first build needs network access for the pinned HiveDB source, BLAKE3 archive and language dependencies unless already cached. A local BLAKE3 archive can be supplied through `HIVEDB_BLAKE3_ARCHIVE`.

```sh
work=$(mktemp -d)
git init -q "$work/core"
git -C "$work/core" fetch --depth=1 --no-tags https://github.com/QuanuX/HiveDB.git 66db72650dbe1782bf58026189e5ab5529540763
git -C "$work/core" checkout --detach FETCH_HEAD
bash modules/sdv-hivedb/tests/verify.sh "$work/core" "$work/proof"
"$work/proof/qxctl" sdv hive --help
```

The [check script](tests/verify.sh) builds distinct full and reader-only HiveDB packages, verifies staged executable identities and exercises the SDK, replay, SBV prefix reader, qxctl and persisted queries serially. It uses synthetic data. The executable and manifest hashes computed in the tests establish fixture consistency. In deployment the host must obtain trustworthy expectations independently. The [installation guide](INSTALL.md) covers explicit selection.

The optional [extended queries](graphql/README.md#focused-qualification) use additional vector, lake and flat-file tools. A host without a requested capability must reject the request. An unavailable source, gap, verification failure and valid lookup miss have different meanings.

## Backtest the historical view

The [installed SBV qualification](../../libraries/sdv-cpp/replay/tests/launch/) checks a real backtest after the primary capture path disappears. The read-only standby must reproduce the original 15-event dataset exactly, even though it also contains a sixteenth event with an earlier exchange timestamp. Check the evidence for the selected cut, delivered bytes, census, export and durable jobs together.

## Release scope

This is an experimental source beta on the `sdv` branch. The default Symphony binaries do not include this integration. The examples qualify local evidence handling and the native strategy interface. A record receipt does not establish feed completeness, exchange execution, retention compliance or replica durability.

Copyright © 2026 QuanuX. [AGPL-3.0-only](../../LICENSE).
