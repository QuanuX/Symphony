#!/usr/bin/env bash
# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
# Exercise local synthetic stores only. Use a freshly selected HiveDB source tree.
set -euo pipefail
umask 077
export CTEST_PARALLEL_LEVEL=1 GOTOOLCHAIN=local
root=$(cd -P "$(dirname "$0")/../../.." && pwd)
cd "$root"
module="$root/modules/sdv-hivedb"
lib="$root/libraries/sdv-cpp"
if [[ $# -ne 2 || $1 != /* || $2 != /* ]]; then
  echo 'usage: bash modules/sdv-hivedb/tests/verify.sh ABSOLUTE_HIVEDB_SOURCE NEW_ABSOLUTE_BUILD_DIR' >&2
  exit 2
fi
core=$1
work=$2
[[ "$(git -C "$core" rev-parse HEAD)" == 66db72650dbe1782bf58026189e5ab5529540763 ]]
[[ -z $(git -C "$core" status --porcelain --untracked-files=all) ]]
mkdir "$work"
build() {
  local target="$1" src="$2"
  shift 2
  cmake -S "$src" -B "$work/build-$target" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$work/$target" "$@"
  cmake --build "$work/build-$target" --parallel 2
}
check() { ctest --test-dir "$work/build-$1" --no-tests=error --output-on-failure -j1; }
digest() { shasum -a 256 "$1" | cut -d' ' -f1; }
for variant in reader full; do
  mode=OFF
  if [[ $variant == reader ]]; then mode=ON; fi
  build "$variant" "$core" -DCMAKE_INSTALL_LIBDIR=lib "-DHIVEDB_READER_ONLY=$mode" -DBUILD_TESTING=OFF \
    "-DHIVEDB_BLAKE3_ARCHIVE=${HIVEDB_BLAKE3_ARCHIVE:-}"
  cmake --install "$work/build-$variant"
done
readerDir="$work/reader/lib/cmake/HiveDB"
dir="$work/full/lib/cmake/HiveDB"
writer="$work/full/bin/hive"
pin=$(cmake "-DHiveDB_DIR=$readerDir" -P "$module/providers/snapshot/cmake/fingerprint.cmake")
build snapshot "$module/providers/snapshot" "-DHiveDB_DIR=$readerDir" "-DSDV_READER_SHA256=$pin"
build query "$module/providers/query" "-DHiveDB_DIR=$dir"
for pkg in snapshot query; do cmake --install "$work/build-$pkg"; done
binary="$work/snapshot/bin/sdv-hivedb"
companion="$work/query/bin/hive-query"
build pair "$module" "-DSDV_SNAPSHOT=$binary" "-DSDV_SNAPSHOT_SHA256=$(digest "$binary")" \
  "-DSDV_QUERY=$companion" "-DSDV_QUERY_SHA256=$(digest "$companion")"
cmake --install "$work/build-pair"
pair="$work/pair/libexec/symphony/sdv-hivedb/0.2.0-dev"
(cd "$pair" && shasum -a 256 -c SHA256SUMS)
if cmake -S "$module" -B "$work/refuse" "-DSDV_SNAPSHOT=$binary" \
  "-DSDV_SNAPSHOT_SHA256=$(printf '%064d' 0)" >"$work/refusal.log" 2>&1; then
  echo 'Mismatched binary identity accepted' >&2
  exit 1
fi
grep -q 'digest mismatch' "$work/refusal.log"
readerPin="$work/snapshot/share/sdv-hivedb/reader.sha256"
test "$(cat "$readerPin")" = "$pin"
sh "$module/providers/snapshot/tests/closed.sh" "$writer" "$pair/sdv-hivedb" "$readerPin"
sh "$module/providers/query/tests/record.sh" "$writer" "$pair/hive-query"

build sdk "$lib/sdk" -DBUILD_TESTING=ON -DSDV_WITH_HIVEDB=ON "-DHiveDB_DIR=$dir"
check sdk
cmake --install "$work/build-sdk"
build replay "$lib/replay" -DBUILD_TESTING=ON -DSDV_REPLAY_SDK=ON -DSDV_REPLAY_HIVEDB=ON \
  "-DHiveDB_DIR=$dir" "-DSDV_SYMPHONY_SOURCE_DIR=$root"
check replay
cmake --install "$work/build-replay"
build client-replay "$lib/replay/tests/consumer" "-DCMAKE_PREFIX_PATH=$work/replay"
check client-replay
"$work/build-replay/sdv-replay-example"
pkg=./tools/qxctl/cmd/qxctl
go test -p 1 -parallel 1 -count=1 -run '^(TestSDV|TestCommandRegistry|TestReviewedBackendFeatureBindings|TestCheckedInExpectedRegistry|TestObservedRegistry)' "$pkg"
go test -p 1 -parallel 1 -count=1 ./tools/qxctl/internal/commandregistry
go build -p 1 -trimpath -o "$work/qxctl" "$pkg"
"$work/qxctl" commands expected --json > "$work/expected.json"
cmp "$work/expected.json" tools/qxctl/COMMANDS.json
"$work/qxctl" commands verify --input tools/qxctl/COMMANDS.json --json
node "$module/tests/snapshot.mjs" "$work/qxctl" "$pair/sdv-hivedb" "$readerPin" "$writer"
mkdir -p "$work/client/providers/snapshot"
cp -R "$module/providers/snapshot/examples" "$work/client/providers/snapshot/"
cp -R "$module/graphql" "$work/client/graphql"
(
  cd "$work/client/graphql"
  npm ci --ignore-scripts --no-audit --no-fund
  node test.js "$pair/sdv-hivedb" "$pin" "$writer"
  node record.mjs "$pair/hive-query" "$writer" "$work/qxctl"
)
echo 'SDV native contracts, SBV strategy bridge, qxctl and GraphQL checks passed.'
