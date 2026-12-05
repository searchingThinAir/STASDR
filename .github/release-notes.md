STA SDK @VERSION@ for the STA-SDR module.

| Platform | Download |
|---|---|
| Ubuntu 22.04+, Debian 12+, Raspberry Pi OS 64-bit, x86-64 | `sta-sdk_@VERSION@_amd64.deb` |
| Ubuntu 22.04+, Debian 12+, Raspberry Pi OS 64-bit, ARM64 | `sta-sdk_@VERSION@_arm64.deb` |
| macOS 13+, Apple silicon and Intel | `STA-SDK-@VERSION@.pkg` |
| Windows 10 / 11, x64 | `STA-SDK-@VERSION@-windows-x64.zip` |
| Source code | `sta-sdk-@VERSION@-src.tar.gz` |
| Source of libusb, bundled in the macOS and Windows packages | `libusb-1.0.30.tar.bz2` |

**Install**

- Linux: `sudo apt install ./sta-sdk_@VERSION@_amd64.deb`, then `sudo usermod -aG plugdev "$USER"` and log in again.
- macOS: `sudo installer -pkg STA-SDK-@VERSION@.pkg -target /`. The installer isn't signed yet, so opening it in Finder shows a warning.
- Windows: unzip, then follow `README-windows.txt` (WinUSB driver, PATH, Python, GNU Radio).

GNU Radio and other SoapySDR applications: the macOS and Windows packages include the SoapySDR module for SoapySDR 0.8 (radioconda, conda-forge) and 0.9 (Homebrew). Set `SOAPY_SDR_PLUGIN_PATH` to the `modules0.8` or `modules0.9` folder, matching the ABI version `SoapySDRUtil --info` shows.

Then run `sta-cli probe`, or `sta-cli` on its own for a menu with a live spectrum, waterfall and level meter.
To update later: `sta-cli update` (SDK 1.1.3 and newer) downloads the next release, checks its SHA-256 and installs it.
Developer guide: https://searchingthinair.web.app/sdr/docs

Checksums are in `SHA256SUMS`. Licenses: [LICENSE.md](https://github.com/searchingThinAir/STASDR/blob/v@VERSION@/LICENSE.md) and [NOTICE](https://github.com/searchingThinAir/STASDR/blob/v@VERSION@/NOTICE).
