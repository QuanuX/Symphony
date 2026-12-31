#!/bin/sh
# Copyright (c) 2026 QuanuX
# SPDX-License-Identifier: AGPL-3.0-only
set -eu
umask 077
scratch=$(mktemp -d /tmp/sdv-fixture.XXXXXXXX)
trap 'rm -rf -- "$scratch"' EXIT
(cd "$scratch" && "$1")
