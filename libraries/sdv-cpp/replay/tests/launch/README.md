# SDV source for the installed SBV launch qualification

The fixture answers a concrete question. Can a stored capture supply exactly the original decision-time data to the installed backtester when another trade with an older exchange timestamp has since arrived?

Start with the attributed synthetic DBN v3 dataset from `tests/sbv-launch-boundary/fixture.cpp`. The expected file has the SHA-256 digest `5713e6d063a7c899cd2cf8a0d3b1da3ea9186e91cda9da33e96d667ddc709f12`, derived from the public seed, its record layout and the launch event table. Keep the existing attribution and license alongside the dataset. The bridge accepts only this fixture.

1. Store the original 360-byte envelope and the 15 original 56-byte MBO records through separate full HiveDB D02 stores via the SDV provider SDK. The envelope's synthetic availability clock is the timestamp of the first event.
2. Append a sixteenth synthetic trade. Its exchange timestamp matches trade ordinal 3. Its arrival is 100 ns after the original horizon. Keep this record in the database.
3. Reopen the stores with read-only sessions. Verify the two-source replay cut against original input bytes and writer receipts. The event store identity refers to the complete 16-record capture. The independently selected observation frontier is 15. The later view admits all 16 at the same exchange horizon.
4. Request the current and next ordinal at each strategy callback. Require all 15 current reads to succeed and all 15 future reads to fail. The output concatenates the verified original envelope and visible wire bytes. No projected prices or reconstructed events are written.
5. Submit the identical 1,200-byte output to the installed SBV process workflow. Compare the bridge's `source_sha256` with `data.source_sha256` from the launch evidence. The native process owns format admission, census, evaluation, export and job recovery.

The bridge also rejects an unauthorized sixteenth read, reordered request IDs, a later frontier passed with the historical seal, modified envelope bytes, modified price bytes and an event-time filter that leaves a partial ordinal prefix. Any unexpected acceptance fails the run. The output file and evidence directory must be fresh.

## Build

Use an isolated private directory, CMake 3.31+, C++26, OpenSSL 3 and an installed full HiveDB 0.1.0 SDK. Use the Symphony checkout containing the selected SDV library and SBV provider ABI. From this directory run

```sh
umask 077
work=$(mktemp -d)
cmake -S . -B "$work/bridge" -DCMAKE_BUILD_TYPE=Release \
  -DSYMPHONY_SOURCE="$repo" -DHiveDB_DIR="$full/lib/cmake/HiveDB"
cmake --build "$work/bridge" --target sdv-sbv-bridge --parallel 2
```

To inspect an existing original dataset, select the original generated DBN file and run

```sh
"$work/bridge/sdv-sbv-bridge" "$original" "$work/fixture.dbn" "$work/store" > "$work/bridge.json"
cmp "$original" "$work/fixture.dbn"
```

A successful standalone bridge run qualifies only the capture and projection. Require a separate successful installed process run consuming this exact output before reporting end-to-end SBV execution. These tests use synthetic data, native local storage and an explicit host-provided arrival frontier. The fixture provides no live market or distributed availability evidence.

## Installed execution

The event stream is written independently to two directories. The test reads the first request, renames the primary out of service and replays the selected prefix through the pinned read-only standby. The metadata stream remains available. Both event stores share a machine and a filesystem. Loss of the primary path tests the read selection rule, with no claim about host loss or power loss.

From the repository root, first run the [SDV source checks](../../../../../modules/sdv-hivedb/README.md#reproduce-the-source-checks) to obtain the full provider installation. On the selected CPU profile use the exact Go version in `tools/qxctl/go.mod` and the same work directory for the input packages. Choose an output directory under your home with a trusted parent chain. qxctl verifies each path component and rejects group-writable and world-writable directories, including shared temporary roots.

```sh
sh .github/scripts/prepare-mvp-dependencies.sh "$work/ext"
private=$(mktemp -d "$HOME/sbv.XXXXXX")
bash modules/sdv-hivedb/tests/qualify-sbv.sh "$work/proof/full" "$work/ext/prefix" "$private/run"
```

The script compares every native test name with the SBV release inventory and requires all 55 to execute. It installs SBV, builds the bridge and runs the [installed process checks](../../../../../tests/sbv-launch-boundary/). Inspect `$private/run/process/evidence.json`. Require a passing status, `sdv_bridge.read_route` equal to `standby`, matching source digests and distinct historical and expanded cuts. The installed qxctl and SOV processes exercise signal selection, census reuse, typed export and recovery. The two-signal limit deliberately returns a partial census. Remote authority, venue fills and restart of indeterminate work require separate qualification.
