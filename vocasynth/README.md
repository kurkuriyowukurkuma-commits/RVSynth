# VocaSynth

A Vocaloid-style singing synthesizer: a bundled open-source DiffSinger voice
provides the base/neutral vocal performance, and RVC (Retrieval-based Voice
Conversion) reskins it with a user-uploaded "voicebank." The end-user client
is a native C++/Qt application — **no Python is ever installed, run visibly,
or required on the user's system.**

## How "no Python" is actually achieved

| Stage | Tech | Python needed? |
|---|---|---|
| Score editing (piano roll) | Qt/C++ | No |
| Base singing synthesis | DiffSinger exported to ONNX, run via ONNX Runtime C++ API | No |
| Voice conversion (RVC) | HuBERT + RMVPE + generator, all ONNX, run via ONNX Runtime C++ API | No |
| **Uploading a `.pth` voicebank** (one-time, per voicebank) | Bundled, embedded Python+PyTorch interpreter invoked silently in the background | **Yes, but invisible & private to the app** |
| Uploading a `.onnx` voicebank | Direct file copy | No |

The embedded interpreter under `tools/pth2onnx/embedded_runtime/` is a
private copy the app ships with itself (like Blender's or DaVinci Resolve's
bundled Python) — it is not on `PATH`, not registered anywhere, and is
invoked with `PYTHONPATH`/`PYTHONHOME` stripped so it cannot interact with
anything the user has installed. The user experience is: pick a `.pth` file,
see a progress bar, get a ready-to-use voicebank. If they only ever upload
pre-converted `.onnx` voicebanks, the embedded interpreter is never touched
at all and could be omitted from the install entirely (see "Lite build" below).

## Building

### Prerequisites (build machine only — none of this ships to end users except the final binaries/libs below)
- CMake 3.21+, a C++20 compiler, Qt 6
- ONNX Runtime C++ distribution (prebuilt binaries from
  https://github.com/microsoft/onnxruntime/releases) extracted to
  `third_party/onnxruntime/`
- libsndfile, libsamplerate (dev packages)

```bash
cmake -B build -DONNXRUNTIME_ROOT=/path/to/onnxruntime
cmake --build build --config Release
```

### Bundled models (`models/`)
Populate before packaging:
- `models/default_voice/model.onnx` — an ONNX export of an open-source
  DiffSinger voice (e.g. a CC-BY/CC0-licensed model such as Opencpop-based
  checkpoints used by OpenUtau's DiffSinger plugin ecosystem). Must be
  exported with `torch.onnx.export` from the training repo's inference
  script; license each bundled voice carefully before shipping.
- `models/hubert_base.onnx` — ONNX export of the ContentVec/HuBERT encoder
  RVC uses (export script included in the RVC-Project repo).
- `models/rmvpe.onnx` — ONNX export of RMVPE pitch extractor (also has an
  official export script in the RVC-Project repo).

None of these require Python at *runtime* — only the one-time export step
(done by you, the developer, before shipping) uses Python.

### Embedded Python runtime for `.pth` conversion (`tools/pth2onnx/embedded_runtime/`)
Build this once per target platform using
[python-build-standalone](https://github.com/indygreg/python-build-standalone)
(a fully self-contained, relocatable CPython build):

```bash
# Example for Linux x86_64, CPython 3.11
curl -LO https://github.com/indygreg/python-build-standalone/releases/download/<tag>/cpython-3.11.<ver>-x86_64-unknown-linux-gnu-install_only.tar.gz
tar xzf cpython-3.11.*.tar.gz -C tools/pth2onnx/embedded_runtime/ --strip-components=1

tools/pth2onnx/embedded_runtime/bin/python3 -m pip install torch --index-url https://download.pytorch.org/whl/cpu onnx
```

Repeat for Windows (`-pc-windows-msvc-shared`) and macOS targets, each
packaged into the respective platform's installer. This runtime is
**internal tooling bundled with the product**, not a user-facing dependency.

### Lite build (skip embedded Python entirely)
If you'd rather not ship ~400MB of embedded PyTorch, set
`-DVOCASYNTH_SKIP_EMBEDDED_PYTHON=ON` and only accept pre-converted `.onnx`
voicebanks in the UI (host a small web conversion service separately for
users who still have raw `.pth` files, and link to it from the upload
dialog instead of running it locally).

## Project layout
```
include/vocasynth/     Public headers for the core pipeline
src/core/              DiffSinger + RVC engines, pipeline, audio IO (pure C++)
src/app/               Qt UI: main window, piano roll, voicebank manager
tools/pth2onnx/         Embedded-Python-only conversion script + vendored
                        RVC generator model definition
models/                 Bundled default voice + RVC feature/pitch ONNX models
```
