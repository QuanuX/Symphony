# Install an SDV provider pair

Build the HiveDB provider with a verified reader-only SDK. Build the optional query companion separately with the selected SDK and query plugins. Authenticate the binaries and their dynamic dependencies before staging. Use a new trusted prefix and independent SHA-256 expectations.

    cmake -S modules/sdv-hivedb -B "$work/build" \
      -DSDV_SNAPSHOT="$reader" -DSDV_SNAPSHOT_SHA256="$expected_reader_binary" \
      -DSDV_QUERY="$query" -DSDV_QUERY_SHA256="$expected_query_binary" \
      -DCMAKE_INSTALL_PREFIX="$work/prefix"
    cmake --install "$work/build"
    qxctl sdv hive --help

Omit both query variables for a tick-only install. Select the staged executable explicitly under libexec/symphony/sdv-hivedb/0.2.0-dev and keep its original expected digest. No PATH change or system installation is required. The selected qxctl build must include the SDV family.

Example with an authorized, independently pinned query manifest

    qxctl sdv hive record --json --provider "$query" --provider-sha256 "$expected_query_binary" \
      --store-fd 3 --reference "$reference" --manifest-sha256 "$expected_manifest" \
      --sequence 1 --position 1 3< "$store" < "$manifest"

See the [provider builds](providers/README.md) for reproducible source selection. The [persisted query adapter](graphql/README.md) is installed separately into a host application. The source repository includes the npm lockfile. The package's private flag prevents an accidental npm publication.
