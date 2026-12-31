# Read-only HiveDB query protocol v1

Host authenticates the absolute executable by SHA256, independently pins an ASCII authorisation manifest (at most 8192 bytes) and hands in one immutable private directory descriptor and manifest. No requests contain paths. A separate provider from snapshot/1. Run

    hive-query OP --store-fd 3 --manifest-sha256 HEX [POSITIONAL_ARGUMENTS...] <manifest 3<store

Manifest is LF terminated, exact order, no whitespace. First two lines required. Then optional role lines in this order. Each line grants read access to a fixed subdirectory of the same name. At least one role. Decimal coordinates are canonical u64 strings unless noted. HEX is lowercase 64-hex. Reference matches [a-z0-9_-]{1,64}. Record file ID and generation nonzero. Lake version nonzero.

    protocol=hivedb.query/1
    reference=example
    records=901:1:ROOT_HEX
    vectors=PIN_HEX
    lake=2:PIN_HEX:ticks
    plugins=CATALOG_SHA256_HEX

Lake kind ticks or records. Plugins digest binds plugins/catalog.tsv. Only enabled and bound operations returned. Success emits a single JSON line <=262144 bytes (including LF), no stderr, exit zero. Failure exits nonzero without a usable result. Exact envelope (camelCase, all integers strings, array args are exact positional strings)

    {"protocol":"hivedb.query/1","reference":"example","manifestSha256":"...","operation":"record","args":["1","2"],"result":{...}}

Operations, positional arguments and exact result fields below. All keys required. Treat responses as untrusted. Verify envelope, args, returned pins, types and bounds. Do not pass through arbitrary output. No dynamic exec, no writes.

* capabilities (zero args) -> {"operations":["capabilities","record","vector-search","lake-scan","plugins"]} subset of this order. "capabilities" always first. Includes only bound and compiled operations.
* plugins (zero args) -> {"catalogSha256":"HEX","components":[{"name":"flatfile","revision":"40lowerhex"}]} 0..128 unique name [a-z][a-z0-9_]{0,63}, lowercase git SHA1. Host-selected source components distinct from compiled query routes.
* record SEQUENCE POSITION -> {"fileId":"901","generation":"1","rootBlake3":"HEX","sequence":"1","position":"2","width":"3","state":"value","valueHex":"3132","requestId":"55","receiptGeneration":"1","firstSeq":"1","lastSeq":"5","receiptRootBlake3":"HEX"} one-based. For wide, position 1..width (max int64), omitted means state "null" and valueHex JSON null, present empty means "empty" and "", present nonempty "value" and lowercase hex. For original FIX payload use position "0", width "0", state "fix", nonempty hex. Limit 65536 bytes per value. Missing sequence or out of range is an error. Expose exact text to users where safe via strict UTF8 decode of hex, keep hex authoritative.
* vector-search METRIC EXCHANGE_NS KNOWN_THROUGH LIMIT POINT -> {"pin":"HEX","hits":[{"first":"1","last":"2","distance":"0"}]} metric manhattan|euclidean|cosine|normalized, signed int64 exchange, positive through, limit 1..32, point comma-separated 1..64 strictly increasing positive u64 positions paired with signed int64 values e.g. 1=101,2=102. Distance is nonnegative finite general decimal string (scientific notation possible), derived only. Hits <=limit, 1<=first<=last<=through.
* lake-scan FIRST LAST -> {"version":"2","pin":"HEX","kind":"ticks","rows":[{"arrival":"1","dataHex":"..."}]} positive inclusive global range <=128 rows, contiguous exactly through LAST. dataHex is lowercase nonempty hex of the original record payload for kind records OR ASCII TSV bytes localArrival,ingressNs,exchangeNs,value (without LF) for ticks. Limit 65536 bytes per row, total result limit applies.

Use typed commands qxctl sdv hive {capabilities,plugins,record,vector-search,lake-scan} with --provider, --provider-sha256, --manifest-sha256, --store-fd, --reference, stdin manifest, operation-specific flags. The snapshot provider has a separate protocol.
