# STA SDK

Open-source host software for **STA-SDR**, the 2×2 MIMO software-defined radio module by
Searching Thin Air (70 MHz – 6 GHz, up to 56 MHz bandwidth, USB 3.0).

- **libstasdr**: the C library for streaming, tuning, gain, timestamps and clocking
- **sta-cli**: command-line tool with an interactive menu: find modules, watch a live spectrum,
  waterfall or signal level in the terminal, record and transmit I/Q, send a test tone, and update firmware
- **SoapySDR module**: STA-SDR in GNU Radio, SDR++, CubicSDR, SDRangel and any other SoapySDR application
- **Python** and **MATLAB** bindings
- The module's firmware and FPGA images

Developer guide: https://searchingthinair.web.app/sdr/docs

## Install

Download the package for your platform from the
[latest release](https://github.com/searchingThinAir/STASDR/releases/latest).

| Platform | Package | Install |
|---|---|---|
| Ubuntu 22.04+, Debian 12+, Raspberry Pi OS 64-bit | `sta-sdk_<version>_amd64.deb`, `_arm64.deb` | `sudo apt install ./sta-sdk_<version>_amd64.deb` |
| macOS 13+ (Apple silicon and Intel) | `STA-SDK-<version>.pkg` | `sudo installer -pkg STA-SDK-<version>.pkg -target /` |
| Windows 10 / 11 (x64) | `STA-SDK-<version>-windows-x64.zip` | unzip, then see `README-windows.txt` inside |

On Linux, add yourself to `plugdev` to use the module without root
(`sudo usermod -aG plugdev "$USER"`, then log in again). On Windows, the module needs the
WinUSB driver; the zip's readme explains how to install it.

Check the installation:

```console
$ sta-cli version
$ sta-cli probe
```

Then try the live views (`q` quits), or run `sta-cli` on its own for a menu:

```console
$ sta-cli fft -f 100M            # live spectrum of 95-105 MHz
$ sta-cli waterfall -f 2.437G    # waterfall around Wi-Fi channel 6
$ sta-cli level -f 915M -g 30    # RMS and peak level, to set the gain
$ sta-cli help fft               # every option and key
```

## Build from source

You need CMake 3.16+, a C and C++ compiler, pkg-config, libusb 1.0 and Python 3 with pip.
With SoapySDR's development files installed, the build also makes the SoapySDR module.

```bash
# Debian / Ubuntu
sudo apt install build-essential cmake pkg-config libusb-1.0-0-dev libsoapysdr-dev python3-pip
# macOS (Homebrew)
brew install cmake pkg-config libusb soapysdr

./build.sh                    # builds everything into ./stage
sudo ./build.sh --install     # installs into /usr/local (PREFIX=/usr to change)
```

The release packages are built by [CI](.github/workflows/build.yml) with the scripts in
[`packaging/`](packaging/). The Windows build is in `packaging/windows/build.ps1`.

## Repository layout

| Path | Contents |
|---|---|
| `sdk/` | libstasdr and its bindings, with the AD9361 driver and shared definitions |
| `soapy/` | SoapySDR module |
| `cli/` | sta-cli |
| `images/` | Module firmware and FPGA image |
| `packaging/` | Scripts that build the .deb, .pkg and Windows packages |
| `tests/` | License check and package tests |

## License

Open source, under several licenses: libstasdr and the SoapySDR module are LGPL-2.1-or-later,
the bindings and sta-cli are MIT, and the AD9361 driver uses Analog Devices' BSD-style
license. Applications that use libstasdr as a shared library, or through the Python, MATLAB
or SoapySDR interfaces, can use any license. Details are in [LICENSE.md](LICENSE.md), and
third-party credits are in [NOTICE](NOTICE).

STA, STA-SDR, STA SDK, Searching Thin Air and the STA logo are trademarks of Searching Thin
Air Ltd. The licenses cover the software, not the trademarks.
