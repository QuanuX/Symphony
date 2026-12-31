# HiveDB read providers for Symphony Data Vector

Which price could a strategy have seen when it acted? Ask the snapshot reader for a market timestamp and the last arrival sequence the strategy knew. Two queries at the same exchange time can return different answers as the arrival cutoff advances. Use the query companion to recover a recorded field byte for byte and link it to the receipt that committed it.

| Executable | Operations | Source contract |
| --- | --- | --- |
| `sdv-hivedb` | Inspect, verify, receipt, as-of, scan, session and follow | [Snapshot protocol 1](snapshot/SPEC.md) |
| `hive-query` | Capabilities, installed component inventory, original records, optional vector and lake reads | [Query protocol 1](query/PROTOCOL.md) |

Each process reads a closed dataset through a directory descriptor selected by its host. Neither process listens on a network port or writes to the dataset. The full HiveDB CLI used below only creates synthetic test inputs.

## Build on a POSIX host

Start in this directory. Use a C++26 compiler, CMake 3.31 or newer, Ninja, OpenSSL 3 development files and nlohmann_json 3.10 or newer. The probes use a POSIX shell, jq and shasum. Choose a trusted [QuanuX HiveDB source tree at revision 66db726](https://github.com/QuanuX/HiveDB/tree/66db72650dbe1782bf58026189e5ab5529540763). This revision exports the 0.1.0 CMake package and includes the read-only exact decoder. HiveDB verifies its pinned BLAKE3 archive during configuration. For an offline build, pass `-DHIVEDB_BLAKE3_ARCHIVE=/path/to/verified-archive` to both core configurations.

Set `core` to the absolute path of that source tree. Use a fresh, stable build location outside the checkout. Keep these variables in the same shell across the following steps.

```sh
set -eu
: "${core:?Set core to the verified HiveDB source directory}"
work=$(mktemp -d)
echo "Build and install directory: $work"

cmake -S "$core" -B "$work/build-reader" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_LIBDIR=lib \
  -DCMAKE_INSTALL_PREFIX="$work/reader" -DBUILD_TESTING=OFF -DHIVEDB_READER_ONLY=ON
cmake --build "$work/build-reader" --target install --parallel 1
reader="$work/reader/lib/cmake/HiveDB"
pin=$(cmake -DHiveDB_DIR="$reader" -P snapshot/cmake/fingerprint.cmake)
cmake -S snapshot -B "$work/build-snapshot" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$work/install" \
  -DHiveDB_DIR="$reader" -DSDV_READER_SHA256="$pin"
cmake --build "$work/build-snapshot" --target install --parallel 1
```

The fingerprint covers the dedicated reader installation, including headers, library, CLI and CMake files. Generate it at the trusted build source. For a received installation, authenticate the expected fingerprint independently before configuring or running anything. Keep the reader prefix separate from the provider install. The reader pin in `share/sdv-hivedb/reader.sha256` describes the build input. Authenticate the provider executable and its runtime dependencies separately.

For the companion and the fixture writer, build the full SDK in a second prefix. The basic companion reads records and inventory without optional plugins.

```sh
cmake -S "$core" -B "$work/build-full" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_LIBDIR=lib \
  -DCMAKE_INSTALL_PREFIX="$work/full" -DBUILD_TESTING=OFF -DHIVEDB_READER_ONLY=OFF
cmake --build "$work/build-full" --target install --parallel 1
cmake -S query -B "$work/build-query" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$work/install" \
  -DHiveDB_DIR="$work/full/lib/cmake/HiveDB"
cmake --build "$work/build-query" --target install --parallel 1

sh snapshot/tests/closed.sh "$work/full/bin/hive" "$work/install/bin/sdv-hivedb" \
  "$work/install/share/sdv-hivedb/reader.sha256"
sh query/tests/record.sh "$work/full/bin/hive" "$work/install/bin/hive-query"
```

The snapshot probe constructs [five arrivals](snapshot/examples/ticks.manifest) and tests the inclusive knowledge boundary, a tied exchange timestamp and historical receipts. It also checks rejection of damaged, aliased and writable files. The record probe checks an exact signed decimal, negative zero, an empty field, an omitted field and two different receipt generations. Each probe uses its own temporary directory.

## Optional vectors and local lake reads

Use a separate build directory with the published QuanuX HiveDB 0.2.0rc4 SDK. Set `sdk` to its absolute installation prefix and install the compatible Arrow and Parquet C++ development libraries. Run the plugin install step once on a fresh, writable SDK. A managed SDK with these modules already installed can start at the CMake command.

```sh
: "${sdk:?Set sdk to a trusted RC4 SDK installation}"
m="$sdk/opt/hivedb/0.2.0rc4"
"$sdk/bin/hive-plugins" install --plugin vectors --plugin lake
cmake -S query -B "$work/build-extended" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$work/extended" \
  -DCMAKE_PREFIX_PATH="$sdk;$m/plugin_api;$m/vectors;$m/arrow;$m/parquet;$m/lake" \
  -DHIVEDB_QUERY_VECTORS=ON -DHIVEDB_QUERY_LAKE=ON
cmake --build "$work/build-extended" --target install --parallel 1
sh query/tests/extensions.sh "$sdk/bin/hive" "$work/extended/bin/hive-query" \
  "$m/vectors/bin/hive-vectors" "$m/lake/bin/hive-lake"
```

Use a single compatible SDK and toolchain for all linked components in each build. For nonstandard installations, supply the dependency prefixes to CMake and the runtime library paths for your platform. The optional probe checks a pinned vector result, exact lake payload and out-of-bounds requests.

## Host responsibilities

- Authorize the caller, reference, operation, dataset and limits independently of the supplied bytes. Authenticate the manifest before passing it to a provider. Close every writable handle and keep the staged tree immutable throughout the request.
- Preserve the original field bytes in `valueHex`. Empty, absent and binary values have separate meanings. A vector distance is a derived value. Never substitute it for an original quote.
- Keep the exchange timestamp and inclusive arrival cutoff together with the snapshot identity. Verification confirms the selected data. The owner supplies source provenance, coverage and entitlement evidence separately.
- When using `hive-query-inventory`, provide the trusted SDK prefix and its managed module prefix. Authenticate its successful output as `plugins/catalog.tsv` under the dataset grant. This reports selected source revisions. Authenticate compiled libraries separately.
- Bound process lifetime and resources. Reject a failed process, partial response, invalid envelope or wrong pin. Close a session when the authorization changes.

## Provenance and license

Copyright © 2026 QuanuX. The two native provider implementations are QuanuX software distributed under AGPL-3.0-only with the Symphony source tree. HiveDB, its optional plugins and their third-party dependencies are built separately. Preserve the applicable license notices when distributing binaries.
