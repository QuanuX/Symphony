#!/usr/bin/env bash
# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
# Run after verify.sh. All CTest suites and installed process checks run serially.
set -euo pipefail
umask 077
export CTEST_PARALLEL_LEVEL=1 GOTOOLCHAIN=local
cd "$(dirname "$0")/../../.."
root=$(pwd -P)
if [[ $# != 3 || $1 != /* || $2 != /* || $3 != /* || -e "$3" ]]; then
  echo 'usage: qualify-sbv.sh ABSOLUTE_FULL_HIVEDB_INSTALL ABSOLUTE_DEPENDENCY_PREFIX NEW_ABSOLUTE_WORK' >&2
  exit 2
fi
hive=$1
deps=$2
work=$3
# Match qxctl's existing result-export trust boundary before any build.
# Resolve aliases once and pass only the canonical path to the installed tools.
work=$(node - "$work" <<'JS'
const fs = require('node:fs'), path = require('node:path')
const requested = path.resolve(process.argv[2])
const parent = fs.realpathSync(path.dirname(requested))
for (let dir = parent; ; dir = path.dirname(dir)) {
  const info = fs.lstatSync(dir)
  if (!info.isDirectory() || ![0,process.geteuid()].includes(info.uid) || (info.mode & 0o022))
    throw Error('SBV export requires a trusted directory chain. Select a private work location under your home directory.')
  if (dir === path.dirname(dir)) break
}
console.log(path.join(parent, path.basename(requested)))
JS
)
case "$work/" in "$root"/*) echo "work must be outside the checkout" >&2; exit 2 ;; esac
mkdir "$work"
prefix=$work/prefix
build() {
  local name=$1 source=$2
  shift 2
  cmake -S "$source" -B "$work/$name" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_CXX_SCAN_FOR_MODULES=OFF \
    -DCMAKE_INSTALL_PREFIX="$prefix" "$@"
  cmake --build "$work/$name" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
}
build foundation libraries/knowledge-vector-engine-cpp -DBUILD_TESTING=OFF -DSYMPHONY_KVE_BUILD_TESTING=OFF
cmake --install "$work/foundation"
# Match the installed-dependency driver so the native executable can still
# resolve its selected shared libraries after the install step.
build native modules/sbv-engine -DBUILD_TESTING=ON -DCMAKE_INSTALL_RPATH_USE_LINK_PATH=ON \
  "-DCMAKE_PREFIX_PATH=$deps"
cmake --install "$work/native"
ctest --test-dir "$work/native" --show-only=json-v1 > "$work/discovered.json"
jq -er '.native_suites[] | select(.path=="modules/sbv-engine") | .ctests[]' \
  tests/release-qualification/manifest.json | LC_ALL=C sort > "$work/required"
jq -er '.tests[].name' "$work/discovered.json" | LC_ALL=C sort > "$work/registered"
diff -u "$work/required" "$work/registered"
ctest --test-dir "$work/native" -j1 --no-tests=error --output-on-failure \
  --output-junit "$work/native.xml"
# A skipped or disabled case cannot satisfy the selected suite list.
node - "$work/native.xml" "$work/required" <<'JS'
const fs = require('node:fs')
const xml = fs.readFileSync(process.argv[2], 'utf8')
const required = fs.readFileSync(process.argv[3], 'utf8').trim().split('\n')
if (required.length !== 55 || (xml.match(/<testcase\s/g) || []).length !== required.length ||
    /<(?:skipped|error|failure)\b|status="(?:disabled|notrun)"/i.test(xml))
  throw Error('SBV requires all 55 native tests to execute successfully')
JS
build bridge libraries/sdv-cpp/replay/tests/launch "-DSYMPHONY_SOURCE=$root" "-DHiveDB_DIR=$hive/lib/cmake/HiveDB"
bridge=$work/bridge/sdv-sbv-bridge
digest=$(shasum -a 256 "$bridge" | cut -d' ' -f1)
sh tests/sbv-launch-boundary/run.sh "$prefix" "$work/process" "$bridge" "$digest"
jq -e 'select(.status=="passed" and .sdv_bridge.delivered_events==15 and
  .sdv_bridge.source_sha256==.data.source_sha256) |
  {status,check_count,data,sdv_bridge,checks}' "$work/process/evidence.json"
