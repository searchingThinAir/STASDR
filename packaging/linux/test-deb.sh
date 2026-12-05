#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
#
# Install a built .deb in a clean container and check that it works (no module needed):
#   test-deb.sh <deb>    (CI runs it inside fresh Ubuntu and Debian containers, with
#                         packaging/ mounted so that ../test-cli.py is next to it)
set -euo pipefail
export PIP_DISABLE_PIP_VERSION_CHECK=1
DEB=$1
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends "$DEB" soapysdr-tools python3-venv gcc libc6-dev pkg-config >/dev/null
. /etc/os-release
fail() { echo "✗ $PRETTY_NAME: $*" >&2; exit 1; }

# Capture output before matching: with pipefail, grep -q exiting early fails the pipeline.
ver=$(sta-cli version 2>&1); echo "$ver" | grep -q "^sta-cli .*libstasdr" || fail "sta-cli version: $ver"
out=$(sta-cli probe 2>&1 || true)
echo "$out" | grep -qi "no sta-sdr\|not found\|no device" || fail "sta-cli probe without a module: $out"
python3 "$(dirname "$0")/../test-cli.py" sta-cli || fail "sta-cli live views"
info=$(SoapySDRUtil --info 2>&1)
echo "$info" | grep -q "libstasdrSupport.so" || fail "SoapySDR does not load the STA module: $info"
echo "$info" | grep "Available factories" | grep -q stasdr || fail "no stasdr SoapySDR factory: $info"
# No radio in a container: the module must search and answer, not crash (SoapySDRUtil exits 1 when none is found).
find=$(SoapySDRUtil --find="driver=stasdr" 2>&1 || true)
echo "$find" | grep -q -E "No devices found|Found device" || fail "SoapySDRUtil --find: $find"
python3 -m venv /tmp/venv && /tmp/venv/bin/pip install -q /usr/share/sta-sdk/python/stasdr-*.whl
/tmp/venv/bin/python -c "import stasdr; print(stasdr.version())" >/dev/null || fail "python import"
printf '#include <libstasdr.h>\n#include <stdio.h>\nint main(void){struct stasdr_version v; stasdr_version(&v); printf("%%s\\n", v.describe); return 0;}\n' >/tmp/v.c
cc /tmp/v.c $(pkg-config --cflags --libs libstasdr) -o /tmp/v && /tmp/v >/dev/null || fail "compile against pkg-config libstasdr"
test -f /usr/share/sta-sdk/images/sta-sdr-fpga.rbf -a -f /usr/share/sta-sdk/images/sta-sdr-fx3-2.6.0.img || fail "images"
test -f /lib/udev/rules.d/88-sta-sdr.rules || fail "udev rule"
dpkg -r sta-sdk >/dev/null && ! command -v sta-cli >/dev/null || fail "remove"
echo "✓ $PRETTY_NAME ($(dpkg --print-architecture)): installs, sta-cli (live views, menu), SoapySDR module, Python, C build, removes"
