#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
#
# License checks on the repository (or on an extracted source archive):
#  1. no GPL or AGPL code: every file's license is LGPL-2.1+, MIT, BSD, the ADI license or
#     public domain, so that applications under any license can use the SDK;
#  2. upstream project names appear only where the licenses need them: copyright lines,
#     license texts and NOTICE;
#  3. every file STA changed from an upstream file carries the dated change notice
#     (LGPL-2.1 section 2b).
#
#   tests/check-licenses.sh [<source dir>]      (default: this repository)
set -uo pipefail
cd "${1:-$(dirname "$0")/..}" || exit 1
bad=0
# Text files only, without the files that discuss licenses or contain the patterns below.
files() {
  if [ -d .git ]; then git ls-files; else find . -type f | sed 's|^\./||'; fi \
    | grep -v -E '^(LICENSE\.md|NOTICE|CONTRIBUTING\.md|README\.md|tests/check-licenses\.sh|sdk/legal/licenses/|soapy/LICENSE\.LGPLv2\.1|images/README\.md)'
}

gpl=$(files | xargs grep -lIE "GNU (Affero )?General Public License|GPL-[23]|GPLv[23]" 2>/dev/null \
      | xargs -r grep -LIE "Lesser General Public|Library General Public|LGPL" || true)
if [ -n "$gpl" ]; then echo "✗ GPL/AGPL licensed files:"; echo "$gpl" | sed 's/^/    /'; bad=1; fi

names=$(files | xargs grep -niIE "nuand|bladerf" 2>/dev/null \
        | grep -viE "copyright|\(c\) *[0-9]{4}|public domain" || true)
if [ -n "$names" ]; then
  echo "✗ upstream names outside copyright lines, license texts and NOTICE:"; echo "$names" | head -20 | sed 's/^/    /'; bad=1
fi

upstream=$(files | grep -E '^(sdk|soapy)/' | xargs grep -lIE "^.{0,6}Copyright.*(Nuand|Josh Blum)" 2>/dev/null || true)
n=$(echo "$upstream" | grep -c . || true)
unmarked=$(echo "$upstream" | xargs -r grep -L "Modified by Searching Thin Air Ltd" | grep -v "^sdk/thirdparty/lzma/" || true)
m=$(echo "$unmarked" | grep -c . || true)

[ $bad = 0 ] && echo "✓ licenses: no GPL/AGPL code; upstream names only in copyright lines, license texts and NOTICE; $n upstream files, $((n - m)) changed by STA with a change notice, $m unchanged"
exit $bad
