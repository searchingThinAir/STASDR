#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
#
# Build STA-SDK-<version>.pkg (macOS 13+, Apple silicon and Intel) from the SDK source archive.
#
#   build-pkg.sh <sta-sdk-<version>-src.tar.gz> <libusb-<version>.tar.bz2> <output dir>
#
# Installs under /usr/local. libusb is bundled as a private copy in /usr/local/lib/sta-sdk/ so
# that it never replaces a Homebrew libusb. The SoapySDR module binds to whichever SoapySDR
# loads it (Homebrew, MacPorts, radioconda), so it doesn't depend on one install location; it is
# built once per SoapySDR ABI (modules0.8 for radioconda's GNU Radio, modules0.9 for Homebrew's).
set -euo pipefail
ARCHIVE=$1 LIBUSB_TAR=$2 OUT=$3
HERE=$(cd "$(dirname "$0")" && pwd)
MIN=13.0 ARCHS="arm64;x86_64" PREFIX=/usr/local ID=com.searchingthinair.sta-sdk
ARCHFLAGS="-arch arm64 -arch x86_64 -mmacosx-version-min=$MIN"
TMPBASE=${RUNNER_TEMP:-${TMPDIR:-/tmp}}
W=${TMPBASE%/}/sta-pkg-macos && rm -rf "$W" && mkdir -p "$W/logs"
JOBS=$(sysctl -n hw.ncpu)
run() { local log=$W/logs/$1; shift; "$@" >"$log" 2>&1 || { echo "✗ failed: $*" >&2; tail -30 "$log" >&2; exit 1; }; }

tar -C "$W" -xzf "$ARCHIVE"
SRC=$(echo "$W"/sta-sdk-*)
VERSION=$(cat "$SRC/VERSION")
ROOT=$W/root$PREFIX

echo "→ libusb (universal, private copy)"
tar -C "$W" -xjf "$LIBUSB_TAR"
( cd "$W"/libusb-1.*/ &&
  run libusb-configure ./configure --prefix="$W/deps" --disable-static --disable-dependency-tracking \
      CFLAGS="$ARCHFLAGS -O2" LDFLAGS="$ARCHFLAGS" &&
  run libusb-make make -j "$JOBS" && run libusb-install make install )

echo "→ libstasdr, sta-cli, Python, MATLAB, images (universal)"
PKG_CONFIG_PATH=$W/deps/lib/pkgconfig PREFIX=$PREFIX STAGE=$W/root BUILD=$W/build SOAPY=0 \
CMAKE_ARGS="-DCMAKE_OSX_ARCHITECTURES=$ARCHS -DCMAKE_OSX_DEPLOYMENT_TARGET=$MIN -DCMAKE_PREFIX_PATH=$W/deps -DLIBUSB_PATH=$W/deps" \
  run sdk "$SRC/build.sh"

mkdir -p "$ROOT/lib/sta-sdk"
cp "$W/deps/lib/libusb-1.0.0.dylib" "$ROOT/lib/sta-sdk/"
LIBUSB_REF=$(otool -L "$ROOT/lib/libstasdr.dylib" | awk '/libusb-1.0/ {print $1; exit}')
case "$LIBUSB_REF" in "$W/deps/"*) ;; *) echo "✗ libstasdr links $LIBUSB_REF, not the bundled libusb" >&2; exit 1 ;; esac
install_name_tool -id "@rpath/libusb-1.0.0.dylib" "$ROOT/lib/sta-sdk/libusb-1.0.0.dylib"
install_name_tool -change "$LIBUSB_REF" "@loader_path/sta-sdk/libusb-1.0.0.dylib" "$ROOT/lib/libstasdr.2.dylib"
# Record the library's real location, so programs that link it find it without an rpath
# (cc app.c -lstasdr). With CMake's default @rpath name they build, then fail to start.
install_name_tool -id "$PREFIX/lib/libstasdr.2.dylib" "$ROOT/lib/libstasdr.2.dylib"

echo "→ SoapySDR modules for SoapySDR 0.8 and 0.9 (universal)"
# A module loads only in the SoapySDR ABI it was compiled for. It needs only SoapySDR's headers: its
# SoapySDR symbols resolve when SoapySDR loads it. The headers come from the pinned SoapySDR sources,
# not from the SoapySDR installed on the build machine.
for dep in SOAPYSDR08 SOAPYSDR; do
  tar -C "$W" -xzf "$("$HERE/../fetch.sh" "$dep" "$W/dl")"
done
for inc in "$W"/SoapySDR-soapy-sdr-*/include; do
  abi=$(sed -n 's/^#define SOAPY_SDR_ABI_VERSION "\(.*\)"$/\1/p' "$inc/SoapySDR/Version.h")
  [ -n "$abi" ] || { echo "✗ no SOAPY_SDR_ABI_VERSION in $inc" >&2; exit 1; }
  MODDIR=$ROOT/lib/SoapySDR/modules$abi && mkdir -p "$MODDIR"
  # shellcheck disable=SC2086
  run "soapy-$abi" xcrun clang++ -std=c++14 -O2 -fPIC -fvisibility-inlines-hidden $ARCHFLAGS -bundle \
      -I"$inc" -I"$ROOT/include" "$SRC"/soapy/stasdr_*.cpp \
      -L"$ROOT/lib" -lstasdr -Wl,-rpath,$PREFIX/lib -undefined dynamic_lookup -Wl,-no_fixup_chains \
      -o "$MODDIR/libstasdrSupport.so"
  echo "  modules$abi/libstasdrSupport.so"
done
for abi in 0.8 0.9; do
  [ -f "$ROOT/lib/SoapySDR/modules$abi/libstasdrSupport.so" ] || { echo "✗ no SoapySDR $abi module" >&2; exit 1; }
done

echo "→ checks"
MACHO=$(find "$ROOT" -type f -exec sh -c 'file "$1" | grep -q Mach-O' _ {} \; -print)
for f in $MACHO; do
  codesign -s - -f "$f" 2>/dev/null
  [ "$(lipo -archs "$f")" = "x86_64 arm64" ] || { echo "✗ not universal: $f ($(lipo -archs "$f"))" >&2; exit 1; }
  [ "$(otool -l -arch arm64 "$f" | awk '/minos/ {print $2; exit}')" = "$MIN" ] || { echo "✗ minimum macOS is not $MIN: $f" >&2; exit 1; }
  if otool -L "$f" | grep -E '^\s' | grep -v -E "^\s+(/usr/lib/|/System/|@rpath/libstasdr|$PREFIX/lib/libstasdr|@rpath/libusb|@loader_path/sta-sdk/)" | grep -q .; then
    echo "✗ $f links outside the package:" >&2; otool -L "$f" >&2; exit 1
  fi
done
echo "  $(echo "$MACHO" | wc -l | tr -d ' ') binaries: universal, macOS $MIN+, self-contained, signed (ad hoc)"

# Uninstaller.
cat >"$ROOT/share/sta-sdk/uninstall.sh" <<EOF
#!/bin/sh
# Remove the STA SDK installed by STA-SDK-<version>.pkg:  sudo $PREFIX/share/sta-sdk/uninstall.sh
set -e
[ "\$(id -u)" = 0 ] || { echo "run with sudo" >&2; exit 1; }
pkgutil --only-files --files $ID | sed 's|^|/|' | while read -r f; do rm -f "\$f"; done
rm -rf $PREFIX/share/sta-sdk $PREFIX/lib/sta-sdk $PREFIX/share/cmake/stasdr
pkgutil --forget $ID >/dev/null
echo "STA SDK removed."
EOF
chmod 0755 "$ROOT/share/sta-sdk/uninstall.sh"

echo "→ installer"
RES=$W/resources && mkdir -p "$RES"
cp "$ROOT/share/sta-sdk/NOTICE" "$RES/NOTICE.txt"
cat >"$RES/welcome.html" <<EOF
<html><body style="font-family:-apple-system,Helvetica;font-size:13px">
<h3>STA SDK $VERSION</h3>
<p>Installs libstasdr, sta-cli, the SoapySDR module and the Python and MATLAB bindings for STA-SDR
under <code>$PREFIX</code>. macOS needs no USB driver.</p>
<p>Developer guide: https://searchingthinair.web.app/sdr/docs</p>
<p>To remove it later: <code>sudo $PREFIX/share/sta-sdk/uninstall.sh</code></p>
</body></html>
EOF
run pkgbuild pkgbuild --root "$W/root" --identifier "$ID" --version "$VERSION" --install-location / \
    --ownership recommended "$W/sta-sdk-component.pkg"
cat >"$W/distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>STA SDK $VERSION</title>
    <organization>com.searchingthinair</organization>
    <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <volume-check><allowed-os-versions><os-version min="$MIN"/></allowed-os-versions></volume-check>
    <domains enable_localSystem="true"/>
    <welcome file="welcome.html" mime-type="text/html"/>
    <license file="NOTICE.txt" mime-type="text/plain"/>
    <choices-outline><line choice="default"><line choice="$ID"/></line></choices-outline>
    <choice id="default"/>
    <choice id="$ID" visible="false"><pkg-ref id="$ID"/></choice>
    <pkg-ref id="$ID" version="$VERSION" onConclusion="none">sta-sdk-component.pkg</pkg-ref>
</installer-gui-script>
EOF
mkdir -p "$OUT"
PKGFILE=$OUT/STA-SDK-$VERSION.pkg
run productbuild productbuild --distribution "$W/distribution.xml" --resources "$RES" --package-path "$W" "$PKGFILE"
echo "✓ $(basename "$PKGFILE") ($(du -h "$PKGFILE" | cut -f1)), unsigned"
