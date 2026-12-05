STA SDK @VERSION@ for Windows 10 / 11 (x64)
==========================================

Contents
  bin\                         sta-cli.exe, stasdr.dll, libusb-1.0.dll
  include\                     libstasdr.h and the other C headers
  lib\                         stasdr.lib (import library for C and C++ programs)
  lib\SoapySDR\@MODULES@\     stasdrSupport.dll, the SoapySDR module (GNU Radio, SDR++ ...)
  share\sta-sdk\               images, Python wheel, MATLAB toolbox, NOTICE, LICENSES\

1. USB driver (once per computer)
   STA-SDR uses Microsoft's WinUSB driver. Plug in the module, run Zadig
   (https://zadig.akeo.ie), choose Options > List All Devices, select "STA-SDR",
   select WinUSB as the driver and click Install Driver.

2. Put the SDK on your PATH
   Unzip this folder somewhere permanent, for example C:\STA-SDK, and add its bin folder
   to PATH (Settings > System > About > Advanced system settings > Environment Variables).
   Open a new terminal and check:
       sta-cli version
       sta-cli probe
   Run sta-cli on its own for a menu, or try a live spectrum: sta-cli fft -f 100M
   (Windows Terminal shows the colours and block characters best.)

3. Python
       py -m pip install numpy "C:\STA-SDK\share\sta-sdk\python\stasdr-@VERSION@-py3-none-any.whl"

4. GNU Radio and other SoapySDR applications (radioconda: SoapySDR 0.9)
   Set SOAPY_SDR_PLUGIN_PATH to C:\STA-SDK\lib\SoapySDR\@MODULES@ and keep C:\STA-SDK\bin on
   PATH. Then "SoapySDRUtil --find=driver=stasdr" lists the module.

5. MATLAB
       addpath('C:\STA-SDK\share\sta-sdk\matlab')

Developer guide: https://searchingthinair.web.app/sdr/docs
Source code:     https://github.com/searchingThinAir/STASDR
Licenses:        share\sta-sdk\NOTICE and share\sta-sdk\LICENSES\
