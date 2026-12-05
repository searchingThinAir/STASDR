# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Searching Thin Air Ltd.
#
# Build STA-SDK-<version>-windows-x64.zip (Windows 10 / 11, x64) from the SDK source archive,
# with Visual Studio 2022, and check that it runs.
#
#   pwsh packaging/windows/build.ps1 -Archive dist/sta-sdk-<version>-src.tar.gz -Out dist
#
# Bundles libusb's official Windows build (LGPL-2.1+, unmodified). The SoapySDR module is built
# for SoapySDR 0.8 (radioconda's GNU Radio) and 0.9; SoapySDR itself is not shipped.
param(
    [Parameter(Mandatory = $true)][string]$Archive,
    [Parameter(Mandatory = $true)][string]$Out
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
$Archive = (Resolve-Path $Archive).Path
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$Tmp = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { $env:TEMP }
$W = Join-Path $Tmp 'sta-win'
if (Test-Path $W) { Remove-Item -Recurse -Force $W }
New-Item -ItemType Directory $W | Out-Null
$Gen = @('-G', 'Visual Studio 17 2022', '-A', 'x64')

function Step($msg) { Write-Host "-> $msg" }

# Pinned downloads (packaging/deps.env), verified by SHA-256.
$deps = @{}
Get-Content (Join-Path $Here '..\deps.env') | Where-Object { $_ -match '^([A-Z0-9_]+)=(.+)$' } |
    ForEach-Object { $deps[$Matches[1]] = $Matches[2].Trim() }
function Fetch($name) {
    $url = $deps["${name}_URL"]
    $f = Join-Path $W (Split-Path $url -Leaf)
    Invoke-WebRequest -Uri $url -OutFile $f -UseBasicParsing
    $sum = (Get-FileHash $f -Algorithm SHA256).Hash.ToLower()
    if ($sum -ne $deps["${name}_SHA256"]) { throw "checksum mismatch: $f" }
    return $f
}

Step 'source'
New-Item -ItemType Directory -Force "$W\src" | Out-Null
tar -xzf $Archive -C "$W\src"
$Src = (Get-ChildItem "$W\src" -Directory -Filter 'sta-sdk-*' | Select-Object -First 1).FullName
$Version = (Get-Content (Join-Path $Src 'VERSION') -Raw).Trim()
$Name = "STA-SDK-$Version"
# Its own folder: Windows paths ignore case, so $W\STA-SDK-x would be the source folder sta-sdk-x.
$Stage = Join-Path $W "stage\$Name"   # becomes the top folder of the zip
$Share = Join-Path $Stage 'share\sta-sdk'

Step 'libusb (official Windows build)'
$usb = Join-Path $W 'libusb'
7z x (Fetch 'LIBUSB_WIN') "-o$usb" -y | Out-Null
# Lay it out the way the library's CMake looks for it: <path>\include\..., <path>\MS64\dll\...
$UsbPath = Join-Path $usb 'VS2022'
New-Item -ItemType Directory -Force (Join-Path $UsbPath 'include\libusb-1.0') | Out-Null
Copy-Item (Join-Path $usb 'include\libusb.h') (Join-Path $UsbPath 'include\libusb-1.0\')

# A SoapySDR module loads only in the SoapySDR ABI it was built for: radioconda's GNU Radio uses 0.8
# (conda-forge's gnuradio-soapy pins soapysdr <0.9), other SoapySDR installs may be 0.9.
$SoapyBuilds = [ordered]@{ '0.8' = 'SOAPYSDR08'; '0.9' = 'SOAPYSDR' }
$Soapy = @{}
foreach ($abi in $SoapyBuilds.Keys) {
    Step "SoapySDR $abi (to build the module against)"
    $tarball = Fetch $SoapyBuilds[$abi]
    $SoapySrc = Join-Path $W ('SoapySDR-' + ((Split-Path $tarball -Leaf) -replace '\.tar\.gz$', ''))
    tar -xzf $tarball -C $W
    if (-not (Test-Path $SoapySrc)) { throw "SoapySDR source not at $SoapySrc" }
    $Soapy[$abi] = Join-Path $W "soapysdr-$abi"
    cmake -S $SoapySrc -B "$W\build\soapysdr-$abi" @Gen -DCMAKE_INSTALL_PREFIX="$($Soapy[$abi])" `
        -DENABLE_PYTHON=OFF -DENABLE_PYTHON3=OFF -DENABLE_DOCS=OFF -DENABLE_TESTS=OFF `
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5 | Out-Null   # 0.8.1 declares CMake 3.1, which CMake 4 rejects
    cmake --build "$W\build\soapysdr-$abi" --config Release --parallel | Out-Null
    cmake --install "$W\build\soapysdr-$abi" --config Release | Out-Null
}

Step 'libstasdr'
# Use Git for Windows' GNU patch: the old patch.exe that Strawberry Perl puts on PATH crashes.
$GitRoot = Split-Path -Parent (Split-Path -Parent (Get-Command git).Source)
$PatchExe = Join-Path $GitRoot 'usr\bin\patch.exe'
if (-not (Test-Path $PatchExe)) { throw "GNU patch not found at $PatchExe" }
cmake -S "$Src\sdk\host" -B "$W\build\sdk" @Gen -DCMAKE_INSTALL_PREFIX="$Stage" -DPatch_EXECUTABLE="$PatchExe" `
    -DLIBUSB_PATH="$UsbPath" -DENABLE_BACKEND_LIBUSB=ON -DENABLE_BACKEND_CYAPI=OFF `
    -DBUILD_DOCUMENTATION=OFF -DTEST_LIBSTASDR=OFF
cmake --build "$W\build\sdk" --config Release --parallel
cmake --install "$W\build\sdk" --config Release
$ImportLib = Get-ChildItem $Stage -Recurse -Filter 'stasdr.lib' | Select-Object -First 1
if (-not $ImportLib) { throw 'stasdr.lib was not installed' }

foreach ($abi in $Soapy.Keys) {
    Step "SoapySDR module for SoapySDR $abi"
    cmake -S "$Src\soapy" -B "$W\build\soapy-$abi" @Gen -DCMAKE_INSTALL_PREFIX="$Stage" -DCMAKE_PREFIX_PATH="$($Soapy[$abi])" `
        -DLibSTASDR_INCLUDE_DIR="$Stage\include" -DLibSTASDR_LIBRARY="$($ImportLib.FullName)"
    cmake --build "$W\build\soapy-$abi" --config Release --parallel
    cmake --install "$W\build\soapy-$abi" --config Release
}

Step 'sta-cli'
cmake -S "$Src\cli" -B "$W\build\cli" @Gen -DCMAKE_INSTALL_PREFIX="$Stage" -DSTA_SDK_VERSION="$Version" `
    -DSTASDR_INCLUDE_DIR="$Stage\include" -DSTASDR_LIBRARY="$($ImportLib.FullName)"
cmake --build "$W\build\cli" --config Release --parallel
cmake --install "$W\build\cli" --config Release

Step 'runtime, Python, MATLAB, images, licenses'
$Bin = Join-Path $Stage 'bin'
New-Item -ItemType Directory -Force $Bin, "$Share\python", "$Share\images", "$Share\LICENSES" | Out-Null
Copy-Item (Join-Path $UsbPath 'MS64\dll\libusb-1.0.dll') $Bin
# The library's install step may also place a DLL under lib\; programs find it in bin\.
Get-ChildItem $Stage -Recurse -Filter 'stasdr.dll' | Where-Object { $_.DirectoryName -ne $Bin } |
    ForEach-Object { Move-Item $_.FullName $Bin -Force }
python -m pip wheel --no-deps -q -w "$Share\python" "$Src\sdk\host\libraries\libstasdr_bindings\python"
Copy-Item -Recurse "$Src\sdk\host\libraries\libstasdr_bindings\matlab" "$Share\matlab"
Copy-Item "$Stage\include\libstasdr*.h" "$Share\matlab\"
Copy-Item "$Src\images\*" "$Share\images\"
Copy-Item "$Src\NOTICE" "$Share\NOTICE"
Copy-Item "$Src\sdk\legal\licenses\*" "$Share\LICENSES\"
Copy-Item "$Src\soapy\LICENSE.LGPLv2.1" "$Share\LICENSES\LICENSE.LGPLv2.1.SoapySTASDR"
# The AD9361 driver carries its license in each file header (BSD-style, Analog Devices).
(Get-Content "$Src\sdk\thirdparty\analogdevicesinc\no-OS\ad9361\sw\ad9361.c" | Select-Object -Index (4..35)) `
    -replace '^ \* ?', '' -replace '^\*{5,}/$', '' | Set-Content "$Share\LICENSES\LICENSE.ad9361-no-OS"
(Get-Content (Join-Path $Here 'README-windows.txt') -Raw).Replace('@VERSION@', $Version) |
    Set-Content (Join-Path $Stage 'README-windows.txt')

# The zip unpacks anywhere: make the pkg-config file relative to its own folder.
$Pc = Join-Path $Stage 'lib\pkgconfig\libstasdr.pc'
(Get-Content $Pc) -replace '^prefix=.*$', 'prefix=${pcfiledir}/../..' | Set-Content $Pc

Step 'checks'
$PathBefore = $env:PATH
$env:PATH = "$Bin;$env:PATH"
$ver = & "$Bin\sta-cli.exe" version
if ($ver -notmatch '^sta-cli .*libstasdr') { throw "sta-cli version: $ver" }
$PSNativeCommandUseErrorActionPreference = $false   # probe exits 1 when no module is attached
$probe = & "$Bin\sta-cli.exe" probe 2>&1 | Out-String
$PSNativeCommandUseErrorActionPreference = $true
if ($probe -notmatch 'No STA-SDR module found|^STA-SDR') { throw "sta-cli probe: $probe" }
foreach ($abi in $Soapy.Keys) {
    $moddir = Join-Path $Stage "lib\SoapySDR\modules$abi"
    if (-not (Test-Path (Join-Path $moddir 'stasdrSupport.dll'))) { throw "SoapySDR $abi module missing (expected in $moddir)" }
    $env:PATH = "$Bin;$($Soapy[$abi])\bin;$PathBefore"
    $env:SOAPY_SDR_PLUGIN_PATH = $moddir
    $info = & "$($Soapy[$abi])\bin\SoapySDRUtil.exe" --info 2>&1 | Out-String
    if ($info -notmatch "ABI Version: v$([regex]::Escape($abi))") { throw "SoapySDR $abi reports: $info" }
    if ($info -notmatch 'Available factories\.\.\. .*stasdr') { throw "SoapySDR $abi does not load the module: $info" }
}
$env:PATH = "$Bin;$PathBefore"
python -m venv "$W\venv"
& "$W\venv\Scripts\python.exe" -m pip install -q --disable-pip-version-check (Get-ChildItem "$Share\python\*.whl").FullName
& "$W\venv\Scripts\python.exe" -c "import stasdr; print(stasdr.version())" | Out-Null
& "$W\venv\Scripts\python.exe" (Join-Path $Here '..\test-cli.py') "$Bin\sta-cli.exe"
$built = Get-ChildItem $Stage -Recurse -File -Include '*.pc', '*.cmake', '*.txt' |
    Select-String -SimpleMatch $W, $W.Replace('\', '/')
if ($built) { throw "build paths in the package: $($built | Select-Object -First 3)" }
foreach ($leak in 'sdk', 'soapy', 'cli', 'packaging', '.github') {
    if (Test-Path (Join-Path $Stage $leak)) { throw "source folder $leak in the package" }
}
foreach ($f in 'bin\sta-cli.exe', 'bin\stasdr.dll', 'bin\libusb-1.0.dll', 'include\libstasdr.h',
               'share\sta-sdk\NOTICE', 'share\sta-sdk\images\sta-sdr-fpga.rbf', 'README-windows.txt') {
    if (-not (Test-Path (Join-Path $Stage $f))) { throw "missing $f" }
}
Write-Host "   $ver; live views and menu work; SoapySDR 0.8 and 0.9 modules load; Python imports"

Step 'zip'
$zip = Join-Path $Out "$Name-windows-x64.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path $Stage -DestinationPath $zip
Write-Host "OK $(Split-Path $zip -Leaf) ($([math]::Round((Get-Item $zip).Length / 1MB, 1)) MB)"
