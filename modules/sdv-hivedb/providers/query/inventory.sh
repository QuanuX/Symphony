#!/bin/sh
# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
# Run as the host against a trusted rolling SDK and managed install root.
set -eu
test "$#" -eq 2 || { echo 'usage: inventory.sh SDK MODULE_PREFIX' >&2; exit 2; }
sdk=$(cd -P "$1" && pwd)
prefix=$(cd -P "$2" && pwd)
verified=$("$sdk/bin/hive-plugins" verify --suite all)
printf '%s\n' "$verified" | while read -r state name revision rest; do
    test "$state" = verified && test -z "$rest" || exit 1
    case "$name" in ''|*[!a-z0-9_]*) exit 1;; esac
    dir=$prefix/$name
    test -e "$dir" || continue
    test -d "$dir" && test ! -L "$dir" && test ! -L "$dir/.release" &&
        test -f "$dir/.release" && test -d "$dir/lib/cmake" || exit 1
    read -r version id origin < "$dir/.release"
    test "$id" = "$name" && test "$origin" = "$sdk" &&
        test -n "$version" && test -n "$(find "$dir/lib/cmake" -type f -name '*Config.cmake' -print -quit)" || exit 1
    printf '%s\t%s\n' "$name" "$revision"
done
