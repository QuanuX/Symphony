#!/bin/sh
# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
# This optional check needs the matching HiveDB vectors and lake tools.
set -eu
umask 077
export GLOG_minloglevel=2
test "$#" -eq 4 || { echo 'usage: extensions.sh /path/to/hive /path/to/hive-query /path/to/hive-vectors /path/to/hive-lake' >&2; exit 2; }
writer=$1
provider=$2
vectors=$3
lake=$4
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir -p store/lake store/vectors
"$writer" create ticks.hive 7 5 23 >/dev/null
printf '1,10,10,101\n2,11,11,102\n3,12,12,103\n4,13,13,101\n5,15,14,102\n' >ticks.csv
tick=$("$writer" append ticks.hive 23 empty 31 ticks.csv)
index=$("$vectors" extend store/vectors empty ticks 2 2 ticks.hive 23 "${tick##*root=}")
partition=$("$lake" publish ticks store/lake ticks.hive 1 23 "${tick##*root=}")
cat >manifest <<END
protocol=hivedb.query/1
reference=example
vectors=$index
lake=1:${partition##*pin=}:ticks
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
call capabilities
jq -e '.result.operations==["capabilities","vector-search","lake-scan"]' response >/dev/null
call vector-search euclidean 14 5 2 1=101,2=102
jq -e --arg pin "$index" '.result.pin==$pin and .result.hits==[
    {"first":"1","last":"2","distance":"0"},
    {"first":"4","last":"5","distance":"0"}]' response >/dev/null
call lake-scan 1 5
jq -e --arg pin "${partition##*pin=}" '.result.pin==$pin and .result.kind=="ticks" and
    (.result.rows|length)==5 and .result.rows[0].dataHex=="3109313009313009313031"' response >/dev/null
reject record 1 1
reject lake-scan 1 129
reject lake-scan 1 6
reject vector-search cosine 14 5 33 1=1,2=2
reject vector-search euclidean 14 5 2 1=1,1=2
reject vector-search euclidean 14 5 2 1=1.2,2=1
echo 'Pinned vector and lake reads, capability selection and refusal checks passed.'
