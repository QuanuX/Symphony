#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# Use hive, hive-flatfile (decimal build), hive-vectors and hive-lake on PATH.
set -eu
umask 077
test "$#" -eq 1 && mkdir "$1" || exit 2
cd "$1"
mkdir -p store/plugins store/lake store/vectors
cat > quotes.csv <<'CSV'
ts,px
1,100.005700
2,100.005700031
3,100.0057
4,+000.0004000
5,-0.0000
CSV
hive record-create store/records 7 1 901
rec=$(hive-flatfile records quotes.csv --store store/records --file-id 901 --parent empty --request-id 55 \
    --delimiter comma --null '\N' --column ts=ingress_ns:ns --column px=price:decimal)
printf '1\t\n3\txyz\n' > fields.tsv
rec=$(hive append-wide store/records 901 "${rec##*root=}" 56 6 6 3 fields.tsv)
hive create ticks.hive 7 5 23
printf '1,10,10,101\n2,11,11,102\n3,12,12,103\n4,13,13,101\n5,15,14,102\n' > ticks.csv
tick=$(hive append ticks.hive 23 empty 31 ticks.csv)
vec=$(hive-vectors extend store/vectors empty ticks 2 2 ticks.hive 23 "${tick##*root=}")
lake=$(hive-lake publish ticks store/lake ticks.hive 1 23 "${tick##*root=}")
if ! test -f store/plugins/catalog.tsv; then
    printf 'example\t%040d\n' 1 > store/plugins/catalog.tsv
fi
cat > manifest <<END
protocol=hivedb.query/1
reference=example
records=901:2:${rec##*root=}
vectors=$vec
lake=1:${lake##*pin=}:ticks
plugins=$(shasum -a 256 store/plugins/catalog.tsv | cut -c1-64)
END
cat manifest
