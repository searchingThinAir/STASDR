# Module images

Prebuilt images for the STA-SDR module. The SDK installs them under `share/sta-sdk/images/`,
and `sta-cli flash-firmware` and `sta-cli flash-fpga` write them to the module.

| File | What | License |
|---|---|---|
| `sta-sdr-fx3-2.6.0.img` | USB controller (FX3) firmware 2.6.0 | MIT; includes the Cypress (Infineon) FX3 SDK runtime, licensed for use with FX3 devices |
| `sta-sdr-fpga.rbf` | FPGA image 0.16.0 | MIT; includes Intel FPGA IP (licensed for use in Intel FPGAs), the Analog Devices AD9361 interface core (ADI BSD license) and the OpenCores I2C master core (BSD-style) |

Copyright holders and license texts: [NOTICE](../NOTICE), [LICENSE.MIT](../sdk/legal/licenses/LICENSE.MIT).
