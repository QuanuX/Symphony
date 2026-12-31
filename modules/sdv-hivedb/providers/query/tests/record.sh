#!/bin/sh
# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
# Exercise the record and inventory capabilities without optional plugins.
set -eu
umask 077
export GLOG_minloglevel=2
test "$#" -eq 2 || { echo 'usage: record.sh /path/to/hive /path/to/hive-query' >&2; exit 2; }
writer=$1
provider=$2
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir -p store/plugins
"$writer" record-create store/records 7 1 901 >/dev/null
printf '1\t+00100.005700031000\n2\t\n4\t-0.0000\n' >row.tsv
one=$("$writer" append-wide store/records 901 empty 55 5 5 4 row.tsv)
printf '1\t100.0057\n' >row.tsv
two=$("$writer" append-wide store/records 901 "${one##*root=}" 56 6 6 1 row.tsv)
printf 'example\t%040d\n' 1 >store/plugins/catalog.tsv
cat >manifest <<END
protocol=hivedb.query/1
reference=example
records=901:2:${two##*root=}
plugins=$(shasum -a 256 store/plugins/catalog.tsv | cut -c1-64)
END
pin=$(shasum -a 256 manifest | cut -c1-64)
call() {
    op=$1
    shift
    "$provider" "$op" --store-fd 3 --manifest-sha256 "$pin" "$@" 3<store <manifest >response 2>error
}
reject() {
    if call "$@"; then echo "unexpected success for $*" >&2; exit 1; fi
    test ! -s response
}
field() {
    call record 1 "$1"
    hex=$(printf '%s' "$2" | od -An -tx1 | tr -d ' \n')
    jq -e --arg hex "$hex" --arg root "${one##*root=}" --arg pin "$pin" '
        .manifestSha256==$pin and (.result | .state=="value" and .valueHex==$hex and
        .receiptGeneration=="1" and .generation=="2" and .receiptRootBlake3==$root)' response >/dev/null
}
call capabilities
jq -e '.result.operations==["capabilities","record","plugins"]' response >/dev/null
call plugins
jq -e '.result.components[0].name=="example"' response >/dev/null
field 1 '+00100.005700031000'
field 4 '-0.0000'
call record 1 2
jq -e '.result | .valueHex=="" and .state=="empty"' response >/dev/null
call record 1 3
jq -e '.result | has("valueHex") and .valueHex==null and .state=="null"' response >/dev/null
call record 2 1
jq -e '.result | .receiptRootBlake3==.rootBlake3 and .requestId=="56"' response >/dev/null
reject write
reject record 0 1
reject record 01 1
reject record 1 5
reject record 3 1
reject vector-search euclidean 14 5 2 1=101,2=102
reject lake-scan 1 5
good=$pin
pin=$(printf '%064d' 0)
reject capabilities
pin=$good
printf x >>store/plugins/catalog.tsv
reject plugins
printf x >>store/records/manifest.hive
reject record 1 1
mv store/plugins store/elsewhere
ln -s elsewhere store/plugins
reject capabilities
echo 'Exact bytes, empty and missing fields, historical receipts and refusal checks passed.'
