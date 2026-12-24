# Building VocaSynth.exe on Windows

This produces a real, working `VocaSynth.exe` from the scaffold. Run
everything below on a Windows 10/11 x64 machine.

## 1. One-time tool install

Install these first (all free):

1. **Visual Studio 2022** (Community is fine) — workload: "Desktop development with C++"
   https://visualstudio.microsoft.com/downloads/
2. **CMake** 3.21+ — https://cmake.org/download/ (check "Add to PATH" during install)
3. **Git** — https://git-scm.com/download/win
4. **vcpkg** (package manager that gets us Qt6, libsndfile, libsamplerate without manual hunting):
   ```powershell
   cd C:\
   git clone https://github.com/microsoft/vcpkg.git
   cd vcpkg
   .\bootstrap-vcpkg.bat
   ```

## 2. Install dependencies via vcpkg

```powershell
cd C:\vcpkg
.\vcpkg install qt6-base:x64-windows qt6-multimedia:x64-windows libsndfile:x64-windows libsamplerate:x64-windows
.\vcpkg integrate install
```

This step takes a while (Qt6 is large — expect 30-60+ minutes depending on your machine).

## 3. Get ONNX Runtime (prebuilt, no compiling needed)

```powershell
cd C:\
Invoke-WebRequest -Uri "https://github.com/microsoft/onnxruntime/releases/download/v1.20.0/onnxruntime-win-x64-1.20.0.zip" -OutFile onnxruntime.zip
Expand-Archive onnxruntime.zip -DestinationPath C:\onnxruntime-extracted
# The folder you want is C:\onnxruntime-extracted\onnxruntime-win-x64-1.20.0
```

## 4. Place the project

Unzip `vocasynth.zip` (the one I gave you) to, say, `C:\VocaSynth`.

Copy the ONNX Runtime files into the project's expected location:
```powershell
Copy-Item -Recurse C:\onnxruntime-extracted\onnxruntime-win-x64-1.20.0\* C:\VocaSynth\third_party\onnxruntime\
```

## 5. Add the model files

**The project will not build/run correctly without these** — they're not
included because they're large binary ML weights, not source code:

- `C:\VocaSynth\models\default_voice\model.onnx`
- `C:\VocaSynth\models\hubert_base.onnx`
- `C:\VocaSynth\models\rmvpe.onnx`

See the "Where to actually get these" section at the bottom of this file.
Without them the app will build and launch, but rendering will fail with a
"model not loaded" error — which is still useful for testing the UI.

## 6. Configure and build

```powershell
cd C:\VocaSynth
cmake -B build -S . `
  -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake `
  -DVCPKG_TARGET_TRIPLET=x64-windows `
  -DONNXRUNTIME_ROOT=C:\VocaSynth\third_party\onnxruntime `
  -DCMAKE_BUILD_TYPE=Release

cmake --build build --config Release
```

If this succeeds, your exe is at:
```
C:\VocaSynth\build\Release\VocaSynth.exe
```

## 7. Make it actually runnable standalone (bundle Qt DLLs)

Qt apps need their DLLs alongside the exe (or on PATH). Use `windeployqt`,
which vcpkg already installed:

```powershell
C:\vcpkg\installed\x64-windows\tools\qt6\bin\windeployqt.exe C:\VocaSynth\build\Release\VocaSynth.exe
```

This copies every Qt DLL/plugin VocaSynth.exe needs into the same folder.
Also manually copy:
```powershell
Copy-Item C:\VocaSynth\third_party\onnxruntime\lib\onnxruntime.dll C:\VocaSynth\build\Release\
Copy-Item C:\vcpkg\installed\x64-windows\bin\sndfile.dll C:\VocaSynth\build\Release\
Copy-Item C:\vcpkg\installed\x64-windows\bin\samplerate.dll C:\VocaSynth\build\Release\
```

At this point `C:\VocaSynth\build\Release\` is a fully self-contained folder
— zip it up and it'll run on another Windows machine with no installs.

## One-shot automated script

Save as `build.ps1` in `C:\VocaSynth` and run `.\build.ps1` — does steps 2-7
assuming step 1 (VS2022/CMake/Git/vcpkg) is already installed:

```powershell
$ErrorActionPreference = "Stop"
$VcpkgRoot = "C:\vcpkg"
$ProjectRoot = $PSScriptRoot

Write-Host "==> Installing dependencies via vcpkg (this is slow the first time)..."
& "$VcpkgRoot\vcpkg.exe" install qt6-base:x64-windows qt6-multimedia:x64-windows libsndfile:x64-windows libsamplerate:x64-windows

if (-not (Test-Path "$ProjectRoot\third_party\onnxruntime\lib\onnxruntime.dll")) {
    Write-Host "==> Downloading ONNX Runtime..."
    Invoke-WebRequest -Uri "https://github.com/microsoft/onnxruntime/releases/download/v1.20.0/onnxruntime-win-x64-1.20.0.zip" -OutFile "$env:TEMP\ort.zip"
    Expand-Archive "$env:TEMP\ort.zip" -DestinationPath "$env:TEMP\ort" -Force
    New-Item -ItemType Directory -Force -Path "$ProjectRoot\third_party\onnxruntime" | Out-Null
    Copy-Item -Recurse "$env:TEMP\ort\onnxruntime-win-x64-1.20.0\*" "$ProjectRoot\third_party\onnxruntime\"
}

foreach ($m in @("models\default_voice\model.onnx", "models\hubert_base.onnx", "models\rmvpe.onnx")) {
    if (-not (Test-Path "$ProjectRoot\$m")) {
        Write-Warning "$m is missing. The app will build but synthesis/conversion will fail until you add it."
    }
}

Write-Host "==> Configuring..."
cmake -B "$ProjectRoot\build" -S $ProjectRoot `
  -DCMAKE_TOOLCHAIN_FILE="$VcpkgRoot\scripts\buildsystems\vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows `
  -DONNXRUNTIME_ROOT="$ProjectRoot\third_party\onnxruntime" `
  -DCMAKE_BUILD_TYPE=Release

Write-Host "==> Building..."
cmake --build "$ProjectRoot\build" --config Release

$ExeDir = "$ProjectRoot\build\Release"
Write-Host "==> Bundling Qt + native DLLs..."
& "$VcpkgRoot\installed\x64-windows\tools\qt6\bin\windeployqt.exe" "$ExeDir\VocaSynth.exe"
Copy-Item "$ProjectRoot\third_party\onnxruntime\lib\onnxruntime.dll" $ExeDir -Force
Copy-Item "$VcpkgRoot\installed\x64-windows\bin\sndfile.dll" $ExeDir -Force
Copy-Item "$VcpkgRoot\installed\x64-windows\bin\samplerate.dll" $ExeDir -Force

Write-Host "==> Done. VocaSynth.exe is at: $ExeDir\VocaSynth.exe"
```

## Troubleshooting

- **"onnxruntime.lib not found" during cmake configure**: double check
  `third_party\onnxruntime\lib\` actually contains `onnxruntime.lib` (not
  just the `.dll`) — the release zip includes both.
- **CMake can't find Qt6**: confirm `vcpkg integrate install` ran without
  errors, and that you passed `-DCMAKE_TOOLCHAIN_FILE` pointing at vcpkg's
  `vcpkg.cmake`.
- **Exe launches then immediately closes**: run it from a terminal
  (`cmd` or PowerShell), not by double-click, so you can see the error —
  it's almost always a missing DLL or missing `models\*.onnx` file.
- **Antivirus flags the exe**: expected for unsigned, freshly-built
  binaries; this is a Windows SmartScreen/AV heuristic on any new unsigned
  exe, not a sign anything is wrong with the build.

## Where to actually get the model files

These aren't bundled in the zip because they're large binary ML weights:

- **`hubert_base.onnx` / `rmvpe.onnx`**: the RVC-Project community has
  already exported these; search the RVC-Project GitHub releases/discussions
  for "hubert onnx" / "rmvpe onnx" exports, or run the export scripts in
  `RVC-Project/Retrieval-based-Voice-Conversion-WebUI` yourself (needs Python
  + PyTorch once, on your dev machine, to produce the file — not at runtime).
- **`default_voice/model.onnx`**: export an open-source DiffSinger
  checkpoint (e.g. from the `openvpi/DiffSinger` releases) to ONNX using
  that repo's own export script. Check each model's license before bundling
  it with a distributed app.
- **RVC voicebank `.pth` → `.onnx`**: this is what `tools/pth2onnx/convert.py`
  does at runtime inside the app itself — you don't need to do this one
  manually, just the three base models above.
