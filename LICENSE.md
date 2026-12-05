# Licensing

The STA SDK is open source. It is made of several components, each under its own license.
Every source file states its copyright and license in its header, and every file that
Searching Thin Air changed carries a dated note saying so. A file without a license header
is under the license of the component it belongs to. The authors of the third-party
components are credited in [NOTICE](NOTICE).

| Path | Component | License | License text |
|---|---|---|---|
| `sdk/host/libraries/libstasdr/`, `sdk/host/cmake/`, `sdk/host/misc/` | libstasdr, the C library | LGPL-2.1-or-later | [LICENSE.LGPLv2.1](sdk/legal/licenses/LICENSE.LGPLv2.1) |
| `sdk/host/libraries/libstasdr_bindings/` | Python and MATLAB bindings | MIT | [LICENSE.MIT](sdk/legal/licenses/LICENSE.MIT) |
| `sdk/firmware_common/`, `sdk/fpga_common/` | Definitions shared with the module firmware | MIT, a few files LGPL-2.1-or-later (see each header) | [LICENSE.MIT](sdk/legal/licenses/LICENSE.MIT), [LICENSE.LGPLv2.1](sdk/legal/licenses/LICENSE.LGPLv2.1) |
| `sdk/thirdparty/analogdevicesinc/` | AD9361 transceiver driver | Analog Devices BSD-style license (for use with Analog Devices parts) | in each file's header |
| `sdk/thirdparty/lzma/` | LZMA decoder | Public domain | - |
| `sdk/host/common/` | Helpers shared by the library | Mostly MIT; some BSD and LGPL-2.1-or-later (see each header) | [sdk/legal/licenses/](sdk/legal/licenses/) |
| `soapy/` | SoapySDR module | LGPL-2.1-or-later | [soapy/LICENSE.LGPLv2.1](soapy/LICENSE.LGPLv2.1) |
| `images/` | Module firmware and FPGA image (binary) | MIT, with vendor components | see [images/README.md](images/README.md) |
| `cli/`, `packaging/`, `tests/`, `.github/`, `build.sh` and the repository documents | sta-cli and the build, packaging and release scripts, by Searching Thin Air | MIT | below |

No GPL or AGPL code is part of the SDK; `tests/check-licenses.sh` checks this on every change.

## What this means for you

- **Applications.** Programs that use libstasdr as a shared library, or through the Python,
  MATLAB or SoapySDR interfaces, can use any license, including a proprietary one.
- **Changing libstasdr or the SoapySDR module.** Your changed version stays under the
  LGPL-2.1-or-later. If you distribute it, make its source available and keep the notices.
- **Distributing the SDK** (for example, the release packages with your product): include
  `NOTICE` and the license texts, which every package installs under `share/sta-sdk/`, and
  point to the matching source: this repository at the same tag, or the source archive
  attached to each release.
- The release packages for macOS and Windows also contain libusb (LGPL-2.1-or-later),
  unmodified. Its source archive is attached to every release.

## Trademarks

STA, STA-SDR, STA SDK, Searching Thin Air and the STA logo (the boy looking up) are
trademarks of Searching Thin Air Ltd. All rights in them are reserved. The licenses in this
repository cover the software only; they give no right to use these trademarks. Other names
are trademarks of their respective owners.

## MIT License (Searching Thin Air's code)

Copyright (c) 2026 Searching Thin Air Ltd.

Permission is hereby granted, free of charge, to any person obtaining a copy of this
software and associated documentation files (the "Software"), to deal in the Software
without restriction, including without limitation the rights to use, copy, modify, merge,
publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons
to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or
substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE
FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
