#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
#
# Check the macOS package without installing it: expand the payload into a temporary folder
# and run its programs from there (no module needed).
#   test-pkg.sh <STA-SDK-<version>.pkg>
set -euo pipefail
export PIP_DISABLE_PIP_VERSION_CHECK=1
PKG=$1
T=$(mktemp -d) && trap 'rm -rf "$T"' EXIT
fail() { echo "✗ macOS package: $*" >&2; exit 1; }

pkgutil --expand-full "$PKG" "$T/x" >/dev/null
P=$(echo "$T"/x/*.pkg/Payload)
R=$P/usr/local
grep -q 'os-version min="13.0"' "$T/x/Distribution" || fail "minimum macOS not set"
for f in bin/sta-cli lib/libstasdr.2.dylib lib/libstasdr.dylib lib/sta-sdk/libusb-1.0.0.dylib include/libstasdr.h \
         lib/pkgconfig/libstasdr.pc share/sta-sdk/NOTICE \
         share/sta-sdk/uninstall.sh share/sta-sdk/images/sta-sdr-fpga.rbf share/sta-sdk/images/sta-sdr-fx3-2.6.0.img; do
  [ -e "$R/$f" ] || fail "missing $f"
done
ls "$R"/share/sta-sdk/python/stasdr-*.whl >/dev/null || fail "missing Python wheel"
MODDIR=$(dirname "$(ls "$R"/lib/SoapySDR/modules*/libstasdrSupport.so)") || fail "missing SoapySDR module"
grep -q "libusb 1\." "$R/share/sta-sdk/NOTICE" || fail "libusb not in NOTICE"

# Run from the expanded payload: the library search path stands in for /usr/local/lib.
export DYLD_LIBRARY_PATH=$R/lib
ver=$("$R/bin/sta-cli" version 2>&1); echo "$ver" | grep -q "^sta-cli .*libstasdr" || fail "sta-cli version: $ver"
probe=$("$R/bin/sta-cli" probe 2>&1 || true)     # works with or without a module attached
echo "$probe" | grep -q -E "^STA-SDR$|No STA-SDR module found" || fail "sta-cli probe: $probe"
FOUND=$(echo "$probe" | grep -c "^STA-SDR$" || true)
python3 "$(dirname "$0")/../test-cli.py" "$R/bin/sta-cli" --libdir "$R/lib" || fail "sta-cli live views"
# SoapySDR loads only modules built for its own ABI (modules<ABI> folder).
MOD_ABI=${MODDIR##*/modules}
SOAPY_NOTE=" (skipped: no SoapySDR)"
if command -v SoapySDRUtil >/dev/null; then
  info=$(SOAPY_SDR_PLUGIN_PATH=$MODDIR SoapySDRUtil --info 2>&1)
  abi=$(echo "$info" | sed -n 's/^ABI Version: v//p')
  if [ "$abi" = "$MOD_ABI" ]; then
    echo "$info" | grep "Available factories" | grep -q stasdr || fail "SoapySDR does not load the STA module: $info"
    SOAPY_NOTE=""
  else
    SOAPY_NOTE=" (skipped: this SoapySDR is ABI $abi, the module is built for $MOD_ABI)"
  fi
fi
# CI builds against the SoapySDR it tests with, so there the module check must not be skipped.
[ -z "$SOAPY_NOTE" ] || [ "${SOAPY_REQUIRED:-0}" != 1 ] || fail "SoapySDR check required but$SOAPY_NOTE"
python3 -m venv "$T/venv" && "$T/venv/bin/pip" install -q "$R"/share/sta-sdk/python/stasdr-*.whl
"$T/venv/bin/python" -c "import stasdr; print(stasdr.version())" >/dev/null || fail "python import"
echo "✓ macOS package: contents, sta-cli (live views, menu; modules found: $FOUND), SoapySDR module$SOAPY_NOTE, Python"
