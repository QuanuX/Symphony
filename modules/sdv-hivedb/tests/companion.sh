#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# Exercise a synthetic store made by the adjacent companion-fixture.sh.
set -eu
if [ "$#" -ne 3 ]; then
    echo "usage: sh query-test.sh QXCTL HIVE_QUERY SYNTHETIC_FIXTURE" >&2
    exit 2
fi
qxctl=$1
provider=$2
fixture=$3
manifest=$fixture/manifest
store=$fixture/store
# Only for this locally constructed, disposable test. Use independent
# operator-supplied pins and authenticated, immutable binaries in deployment.
pin=$(shasum -a 256 "$provider" | cut -c1-64)
grant=$(shasum -a 256 "$manifest" | cut -c1-64)
query() {
    op=$1
    shift
    "$qxctl" sdv hive "$op" --json --provider "$provider" --provider-sha256 "$pin" \
        --store-fd 3 --manifest-sha256 "$grant" --reference example "$@" 3<"$store" <"$manifest"
}
deny() {
    if result=$(query "$@"); then echo "accepted invalid $1" >&2; exit 1; fi
    printf '%s\n' "$result" | jq -e '.outcome == "error" and (.result == null)' >/dev/null
}
query capabilities | jq -e '.result.operations == ["capabilities","record","vector-search","lake-scan","plugins"]' >/dev/null
query plugins | jq -r '.result.components[] | [.name,.revision] | @tsv' | cmp "$store/plugins/catalog.tsv" -
n=0
for price in 100.005700 100.005700031 100.0057 +000.0004000 -0.0000; do
    n=$((n+1))
    hex=$(printf '%s' "$price" | od -An -tx1 | tr -d ' \n')
    query record --sequence "$n" --position 1 | jq -e --arg quote "$price" --arg hex "$hex" \
        '.result | .requestId == "55" and .receiptGeneration == "1" and .valueText == $quote and .valueHex == $hex' >/dev/null
done
query record --sequence 6 --position 1 | jq -e '.result | .state == "empty" and .valueHex == "" and .valueText == ""' >/dev/null
query record --sequence 6 --position 2 | jq -e '.result | .state == "null" and .valueHex == null and .valueText == null' >/dev/null
query vector-search --metric euclidean --exchange-ns 14 --known-through 5 --limit 2 --point 1=101,2=102 |
    jq -e '.result.hits == [{"first":"1","last":"2","distance":"0"},{"first":"4","last":"5","distance":"0"}]' >/dev/null
query lake-scan --first 1 --last 5 |
    jq -e '(.result.rows | map(.arrival)) == ["1","2","3","4","5"] and .result.rows[0].dataHex == "3109313009313009313031"' >/dev/null
deny record --sequence 1 --position 2
deny record --sequence 01 --position 1
deny record --sequence 1 --position 1 --position 2
deny vector-search --metric euclidean --exchange-ns 14 --known-through 5 --limit 2 --point 1=101,1=102
deny lake-scan --first 1 --last 129
deny plugins --reference wrong
deny capabilities --file /untrusted
grant=$(printf '%064d' 0)
deny capabilities
echo "All five HiveDB query commands passed. Exact price, empty/null, vector, lake, catalog, grants and rejection checks passed."
