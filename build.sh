#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
#
# Build the STA SDK from this source tree.
#
#   ./build.sh                    build everything, stage it in ./stage
#   sudo ./build.sh --install     ... and install it into $PREFIX (default /usr/local)
#
# Needs: CMake 3.16+, a C/C++ compiler, pkg-config, libusb-1.0, Python 3 with pip.
# Optional: SoapySDR development files (for the GNU Radio / SoapySDR module).
# Environment: PREFIX (install location, default /usr/local), JOBS, BUILD, STAGE,
#   CMAKE_ARGS (extra CMake options for every component), SOAPY=0 (skip the SoapySDR module).
set -euo pipefail
SRC=$(cd "$(dirname "$0")" && pwd)
PREFIX=${PREFIX:-/usr/local}
BUILD=${BUILD:-$SRC/build}
STAGE=${STAGE:-$SRC/stage}
JOBS=${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}
VERSION=$(cat "$SRC/VERSION")
ROOT=$STAGE$PREFIX                       # where the staged files land
INSTALL=0; [ "${1:-}" = "--install" ] && INSTALL=1
LOG=$BUILD/logs; mkdir -p "$LOG"
case "$(uname -s)" in Darwin) LIBFILE=libstasdr.dylib ;; *) LIBFILE=libstasdr.so ;; esac
read -ra EXTRA <<<"${CMAKE_ARGS:-}"

step() { echo "→ $*"; }
run() {  # run <log name> <command...>: quiet unless it fails
  local log=$LOG/$1; shift
  if ! "$@" >"$log" 2>&1; then echo "✗ failed: $*" >&2; tail -30 "$log" >&2; exit 1; fi
}

rm -rf "$STAGE"

step "libstasdr"
run sdk-cmake cmake -S "$SRC/sdk/host" -B "$BUILD/sdk" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" -DBUILD_DOCUMENTATION=OFF -DTEST_LIBSTASDR=OFF -DENABLE_BACKEND_LIBUSB=ON ${EXTRA[@]+"${EXTRA[@]}"}
run sdk-build cmake --build "$BUILD/sdk" -j "$JOBS"
DESTDIR=$STAGE run sdk-install cmake --install "$BUILD/sdk"
# Debian and Ubuntu install into lib/<multiarch>/; find the library wherever it went.
LIB=$(find "$ROOT" -name "$LIBFILE" \( -type f -o -type l \) | head -1)
[ -n "$LIB" ] || { echo "✗ $LIBFILE not found under $ROOT" >&2; exit 1; }

step "SoapySDR module (GNU Radio, SDR++, any SoapySDR application)"
if [ "${SOAPY:-1}" = 0 ]; then
  echo "  skipped (SOAPY=0)"
elif pkg-config --exists SoapySDR 2>/dev/null || [ -n "${SoapySDR_DIR:-}" ]; then
  run soapy-cmake cmake -S "$SRC/soapy" -B "$BUILD/soapy" -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX="$PREFIX" \
      -DLibSTASDR_INCLUDE_DIR="$ROOT/include" -DLibSTASDR_LIBRARY="$LIB" ${EXTRA[@]+"${EXTRA[@]}"}
  run soapy-build cmake --build "$BUILD/soapy" -j "$JOBS"
  DESTDIR=$STAGE run soapy-install cmake --install "$BUILD/soapy"
else
  echo "  SoapySDR development files not found: skipped"
fi

step "sta-cli"
run cli-cmake cmake -S "$SRC/cli" -B "$BUILD/cli" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DSTA_SDK_VERSION="$VERSION" -DSTASDR_INCLUDE_DIR="$ROOT/include" -DSTASDR_LIBRARY="$LIB" ${EXTRA[@]+"${EXTRA[@]}"}
run cli-build cmake --build "$BUILD/cli" -j "$JOBS"
DESTDIR=$STAGE run cli-install cmake --install "$BUILD/cli"

SHARE=$ROOT/share/sta-sdk
mkdir -p "$SHARE/python" "$SHARE/images" "$SHARE/LICENSES"

step "Python package"
PYSRC=$BUILD/python
rm -rf "$PYSRC" && cp -R "$SRC/sdk/host/libraries/libstasdr_bindings/python" "$PYSRC"
run python-wheel python3 -m pip wheel --no-deps -w "$SHARE/python" "$PYSRC"

step "MATLAB toolbox"
cp -R "$SRC/sdk/host/libraries/libstasdr_bindings/matlab" "$SHARE/matlab"
cp "$ROOT/include/"libstasdr*.h "$SHARE/matlab/"

step "images, licenses"
[ -d "$SRC/images" ] && cp "$SRC/images/"* "$SHARE/images/"
cp "$SRC/NOTICE" "$SHARE/NOTICE"
cp "$SRC/sdk/legal/licenses/"* "$SHARE/LICENSES/"
cp "$SRC/soapy/LICENSE.LGPLv2.1" "$SHARE/LICENSES/LICENSE.LGPLv2.1.SoapySTASDR"
# The AD9361 driver carries its license in each file header (BSD-style, Analog Devices).
sed -n '5,36p' "$SRC/sdk/thirdparty/analogdevicesinc/no-OS/ad9361/sw/ad9361.c" \
  | sed 's/^ \* \{0,1\}//; s/^\*\{5,\}\/$//' >"$SHARE/LICENSES/LICENSE.ad9361-no-OS"

if [ $INSTALL = 1 ]; then
  step "installing into $PREFIX"
  for d in sdk soapy cli; do [ -d "$BUILD/$d" ] && run "$d-install-final" cmake --install "$BUILD/$d"; done
  mkdir -p "$PREFIX/share/sta-sdk" && cp -R "$SHARE/." "$PREFIX/share/sta-sdk/"
  [ "$(uname -s)" = Linux ] && command -v ldconfig >/dev/null && ldconfig || true
  [ "$(uname -s)" = Linux ] && command -v udevadm >/dev/null && udevadm control --reload-rules || true
fi
echo "✓ STA SDK $VERSION built${INSTALL:+}; staged in $ROOT"
