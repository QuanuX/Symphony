#!/bin/sh
# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
# A standalone writer creates synthetic data in a fresh, disposable store.
set -eu
umask 077
test "$#" -eq 3 || { echo 'usage: closed.sh /path/to/hive /path/to/sdv-hivedb /path/to/reader.sha256' >&2; exit 2; }
writer=$1
provider=$2
reader=$(cat "$3")
manifest=$(cd -P "$(dirname "$0")/../examples" && pwd)/ticks.manifest
pin=82f68a7f57f44d71476885cb3bce6049676b04d5d48ea8e6a56066e9ba9152b4
first=8d63d2e5b994752811ebd4a19f7cef5d0de357bdbe1d881a2450824de63f0b96
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir store
printf '1,1000,100,12\n2,1000,90,24\n3,999,100,24\n' >a.csv
printf '4,1005,80,-5\n5,1007,130,12\n' >b.csv
"$writer" create ticks.hive 7 1 42 >/dev/null
"$writer" append ticks.hive 42 empty 9 a.csv >/dev/null
"$writer" append ticks.hive 42 "$first" 10 b.csv >/dev/null
mv ticks.hive store/
chmod 400 store/ticks.hive

call() {
    op=$1
    shift
    "$provider" "snapshot.$op" --store-fd 3 --reference ticks --manifest-sha256 "$pin" \
        --reader-sha256 "$reader" "$@" 3<store >response
}
reject() {
    expected=$1
    shift
    if call "$@" <"$manifest"; then echo "unexpected success for $*" >&2; exit 1; fi
    jq -es --arg expected "$expected" '.==[{"verified":false,"error":$expected}]' response >/dev/null
}

call verify <"$manifest"
jq -e --arg pin "$pin" '.verified and .manifest_sha256==$pin and .rows=="5" and .generation=="2"' response >/dev/null
call inspect <"$manifest"
jq -e '.verified and .first_arrival=="1" and .last_arrival=="5"' response >/dev/null
call receipt --request-id 9 <"$manifest"
jq -e --arg first "$first" '.receipt.root_blake3==$first and .receipt.last_seq=="3"' response >/dev/null
call as-of --exchange-ns 85 --known-through 3 <"$manifest"
jq -e 'has("row") and .row==null' response >/dev/null
call scan --after 1 --known-through 5 --first 2 <"$manifest"
jq -e '.has_more and [.items[].arrival_seq]==["2","3"]' response >/dev/null

# An exchange-time correction and a delayed observation become visible only
# after the caller advances its inclusive arrival frontier.
{ wc -c <"$manifest" | tr -d ' '; cat "$manifest"; printf '100 2 0\n100 3 -\n85 3 -\n85 4 5\n'; } >stream
for mode in session follow; do
    call "$mode" <stream
    jq -es --arg op "snapshot.$mode" '.[0].operation==$op and all(.[]; .verified)
        and [.[1:][] | .row.arrival_seq]==["1","3",null,"4"]' response >/dev/null
done
reject unsupported append
reject invalid_input as-of --exchange-ns 100 --known-through 6
reject invalid_input scan --after 0 --known-through 5 --first 129
reject capacity verify --limits 10 5 2
good=$pin
pin=$(printf '%064d' 0)
reject manifest_mismatch verify
pin=$good
chmod 600 store/ticks.hive
reject denied verify
printf x >>store/ticks.hive
chmod 400 store/ticks.hive
reject image_mismatch verify
mv store/ticks.hive store/damaged
ln -s damaged store/ticks.hive
reject denied verify
echo 'Snapshot operations, arrival cutoffs, receipt identity and refusal checks passed.'
