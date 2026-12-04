#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
#
# Build sta-sdk_<version>_<arch>.deb from the SDK source archive. Runs inside an Ubuntu or
# Debian container (CI starts it in ubuntu:22.04: the oldest supported base reaches the most systems).
#
#   build-deb.sh <sta-sdk-<version>-src.tar.gz> <output dir>
set -euo pipefail
ARCHIVE=$1 OUT=$2
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends build-essential cmake pkg-config libusb-1.0-0-dev \
    libsoapysdr-dev python3-pip python3-setuptools python3-wheel dpkg-dev file >/dev/null

W=/tmp/sta-deb && rm -rf "$W" && mkdir -p "$W"
tar -C "$W" -xzf "$ARCHIVE"
SRC=$(echo "$W"/sta-sdk-*)
VERSION=$(cat "$SRC/VERSION")
ARCH=$(dpkg --print-architecture)
MULTIARCH=$(dpkg-architecture -qDEB_HOST_MULTIARCH)
PKG=$W/pkg

# The standard build, staged into the package tree. udev rules go where packages put them.
PREFIX=/usr STAGE=$PKG BUILD=$W/build \
CMAKE_ARGS="-DUDEV_RULES_PATH=/lib/udev/rules.d -DSTASDR_GROUP=plugdev" "$SRC/build.sh"

LIBDIR=$PKG/usr/lib/$MULTIARCH
test -f "$LIBDIR/libstasdr.so.2" -a -f "$PKG/usr/bin/sta-cli" -a -f "$PKG/lib/udev/rules.d/88-sta-sdr.rules"
MODULE=$(find "$LIBDIR/SoapySDR" -name libstasdrSupport.so)
grep -q 'GROUP="plugdev"' "$PKG/lib/udev/rules.d/88-sta-sdr.rules"
find "$PKG" -type f \( -name "*.so*" -o -path "*/bin/*" \) -exec sh -c 'file "$1" | grep -q ELF && strip --strip-unneeded "$1"' _ {} \;

# Debian layout: copyright file, shared-library metadata, maintainer scripts.
DOC=$PKG/usr/share/doc/sta-sdk && mkdir -p "$DOC"
{ cat "$SRC/NOTICE"; printf '\nLicense texts: /usr/share/sta-sdk/LICENSES/\n'; } >"$DOC/copyright"
mkdir -p "$PKG/DEBIAN"
echo "libstasdr 2 sta-sdk (>= $VERSION)" >"$PKG/DEBIAN/shlibs"
echo "activate-noawait ldconfig" >"$PKG/DEBIAN/triggers"
cat >"$PKG/DEBIAN/postinst" <<'SH'
#!/bin/sh
set -e
if [ "$1" = configure ] && command -v udevadm >/dev/null 2>&1; then
  udevadm control --reload-rules 2>/dev/null || true
  udevadm trigger --subsystem-match=usb --action=change 2>/dev/null || true
fi
SH
chmod 0755 "$PKG/DEBIAN/postinst"

# Dependencies from the binaries themselves (libstasdr is in this package).
mkdir -p "$W/shlibs/debian" && echo "Source: sta-sdk" >"$W/shlibs/debian/control"
DEPENDS=$(cd "$W/shlibs" && dpkg-shlibdeps -O -l"$LIBDIR" --ignore-missing-info \
    -e"$LIBDIR/libstasdr.so.2" -e"$PKG/usr/bin/sta-cli" -e"$MODULE" 2>/dev/null \
    | sed -n 's/^shlibs:Depends=//p' | tr ',' '\n' | sed 's/^ *//' | grep -v '^sta-sdk' | paste -sd, - | sed 's/,/, /g')
[ -n "$DEPENDS" ]

cat >"$PKG/DEBIAN/control" <<EOF
Package: sta-sdk
Version: $VERSION
Architecture: $ARCH
Maintainer: Searching Thin Air Ltd. <hello@searchingthinair.com>
Installed-Size: $(du -sk --exclude=DEBIAN "$PKG" | cut -f1)
Depends: $DEPENDS
Recommends: python3-venv
Suggests: soapysdr-tools, gnuradio
Section: comm
Priority: optional
Homepage: https://github.com/searchingThinAir/STASDR
Description: STA SDK for the STA-SDR software-defined radio module
 The C library libstasdr and its headers, the sta-cli command-line tool, the
 SoapySDR module for GNU Radio and other SoapySDR applications, Python and
 MATLAB bindings, and the module's FX3 firmware and FPGA image.
EOF

mkdir -p "$OUT"
DEB=$OUT/sta-sdk_${VERSION}_${ARCH}.deb
dpkg-deb --root-owner-group -Zxz --build "$PKG" "$DEB" >/dev/null
echo "✓ $(basename "$DEB") ($(du -h "$DEB" | cut -f1)); Depends: $DEPENDS"
