# Getting VocaSynth.exe with zero local compiling

This repo includes `.github/workflows/build-windows.yml`, which makes
GitHub's own servers compile the Windows `.exe` for you. You never install
Visual Studio, Qt, or run any build command yourself.

## One-time setup (~5 minutes, no coding)

1. Create a free GitHub account if you don't have one: https://github.com/signup
2. Create a new repository: https://github.com/new (any name, e.g. `vocasynth`, Public or Private both work)
3. Upload the project:
   - On the new repo's page, click **"uploading an existing file"**
   - Unzip `vocasynth.zip` on your computer first
   - Drag the *unzipped contents* (not the zip itself) into the upload box
   - Scroll down, click **"Commit changes"**

That's it — the moment you commit, the workflow file you just uploaded
triggers automatically.

## Watching it build

1. Go to the **"Actions"** tab at the top of your repo
2. You'll see a run called "Build Windows exe" with a yellow dot (running) →
   green check (done) or red X (failed)
3. Click into it to watch live logs if you're curious. A full build
   (installing Qt6 etc. from scratch) takes roughly **15-25 minutes** the
   first time; GitHub caches the dependencies, so later runs are faster.

## Downloading your exe

1. Once the run shows a green check, click into it
2. Scroll to the bottom **"Artifacts"** section
3. Click **`VocaSynth-windows-x64`** — downloads a zip containing
   `VocaSynth.exe` plus every DLL it needs, ready to run on any Windows PC

Double-click `VocaSynth.exe` inside that downloaded folder. No installer, no
Python, no compiler, nothing else needed on the machine you run it on.

## Re-running after you add the model files

The build works right now and produces a launchable exe, but rendering
will fail until the three `.onnx` model files are in the repo (see
`BUILD_WINDOWS.md`'s last section for where to get them):
- `models/default_voice/model.onnx`
- `models/hubert_base.onnx`
- `models/rmvpe.onnx`

Once you have them, just drag them into the repo the same way (upload →
commit) — GitHub Actions will automatically re-run and bake them into the
next downloadable build.

## Triggering a rebuild manually (no code change needed)

Go to **Actions → Build Windows exe → "Run workflow"** button (top right) →
**"Run workflow"** again to confirm. Useful after adding model files without
otherwise touching any source code.

## If the build fails (red X)

Click into the failed run, click the red-X step, read the error — it's
almost always one of:
- A typo/missing file from how the upload went (check the repo's file tree
  matches the original zip's structure)
- A version mismatch in one of the download URLs in the workflow (ONNX
  Runtime occasionally renames release assets between versions — update the
  version number in `.github/workflows/build-windows.yml` if so)

You can also just paste the error back to me and I'll fix the workflow file.
