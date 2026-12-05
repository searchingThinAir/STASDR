#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
#
# Download a pinned file from deps.env and verify it:  fetch.sh <NAME> <dir>
# (NAME_URL and NAME_SHA256 in deps.env). Prints the path of the file.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
# Plain KEY=value lines from our own deps.env. (Not "source <(...)": macOS's bash 3.2 reads nothing from it.)
eval "$(grep -E '^[A-Z0-9_]+=' "$HERE/deps.env")"
url_var=${1}_URL sha_var=${1}_SHA256
url=${!url_var} sha=${!sha_var}
mkdir -p "$2"
f=$2/$(basename "$url")
[ -f "$f" ] || curl -fsSL --retry 3 -o "$f" "$url"
sum=$( (sha256sum "$f" 2>/dev/null || shasum -a 256 "$f") | cut -d' ' -f1)
[ "$sum" = "$sha" ] || { rm -f "$f"; echo "✗ checksum mismatch: $(basename "$f")" >&2; exit 1; }
echo "$f"
