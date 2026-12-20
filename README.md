# AMV3 x64 Bridge

Windows x64 playback support for AVI files encoded with AMV3 (AMV3 FourCC).
The original 32-bit AMV3 codec is used in an isolated worker process.

- `bridge/` — native x64 Video for Windows (VfW) bridge and x86 decoder worker.
- `directshow/` — native x64 DirectShow transform filter. Accepts only AMV3 video, outputs RGB24.
- The original AMV3 DLL is not included. Install AMV2MT/AMV3 v3.00i separately from its distributor.

## Build

Install Visual Studio Build Tools with the Desktop development with C++ workload
(x86 and x64 MSVC, Windows SDK), Git, and PowerShell.

From the repository root, fetch the Microsoft DirectShow base classes:

```powershell
git clone --filter=blob:none --sparse https://github.com/microsoft/Windows-classic-samples.git ds-samples
git -C ds-samples sparse-checkout set Samples/Win7Samples/multimedia/directshow/baseclasses
git -C ds-samples checkout 434f6002bdf9cf9829406c3ff2b33387982d6168
```

Then build:

```cmd
bridge\build.cmd
directshow\build.cmd
```

## Install

After installing the original 32-bit AMV3 codec, run the following in an elevated
64-bit PowerShell. The installation uses a separate directory under Program Files.

```powershell
powershell -ExecutionPolicy Bypass -File .\bridge\install.ps1
powershell -ExecutionPolicy Bypass -File .\directshow\install-filter.ps1
```

The filter is registered with the AMV3 media subtype only, so it is eligible
for AMV3 playback through DirectShow. In MPC-BE x64, keep the built-in AVI
source enabled. If necessary, add **AMV3 x64 Decoder** as a preferred external
filter, with only AMV3 as its input media type.

## Verification

`bridge\test.cmd` generates an AMV3 frame using the installed x86 encoder and
decodes it using the x64 bridge. After installation, run `bridge\Test64.exe`
from the bridge directory to verify the registered codec. `bridge\graph.cmd`
creates a synthetic AVI and renders it in a 64-bit DirectShow graph.
`bridge\ActualTest.exe` (built by `bridge\actual.cmd`) accepts an AVI path
and prints the selected DirectShow filters and graph playback state.

The bridge and DirectShow filter were tested on Windows with an AMV3 640×360
30 fps source. This is an initial decoding-only implementation; Media
Foundation and encoding are outside its supported scope. Long-running
playback and seeking have not been comprehensively tested.

## Uninstall

Close playback applications, remove the AMV3 x64 Decoder external-filter
preference in MPC-BE if configured, and use an elevated 64-bit PowerShell:

```powershell
regsvr32 /u "$env:ProgramFiles\AMV3 Bridge\Amv3Decoder.ax"
```

The VfW bridge is registered in the native 64-bit Drivers32 registry key
under `vidc.amv3`. Remove that value only if it points to Amv3Bridge.dll.
The original 32-bit codec registration is independent.
