# Deadline RenderMan Denoiser

A Qt desktop tool that submits RenderMan `denoise_batch` denoising jobs to **Deadline** - one job per AOV group, processing the full frame sequence in a single task.

[![Screenshot](./doc/denoise.png)](./doc/denoise.png)

---

## Prerequisites

| Dependency | Notes |
|---|---|
| **RenderMan** ≥ 26 | `RMANTREE` env var must point to the install folder |
| **Deadline** | `DEADLINE_PATH` env var must point to the folder containing `deadlinecommand.exe` |
| **Qt** ≥ 6.9 | MinGW 64-bit or MSVC |

---

## Build

### Qt Creator
1. Open `DenoiserDeadline.pro` in Qt Creator
2. Configure the kit (Qt 6.x, MinGW 64-bit recommended)
3. **Build → Build Project** (`Ctrl+B`)

### Command line
```bash
qmake DenoiserDeadline.pro
mingw32-make -j4       # Windows / MinGW
# or
nmake                  # Windows / MSVC
```

The compiled binary ends up in `build/<kit>/release/`.

---

## Usage

1. **Input file** - pick the first EXR of your sequence (e.g. `beauty.0001.exr`).  
   Drag & drop is supported. The filename must contain a 4+ digit frame number.

2. **Output folder** - absolute or relative to the source folder. Default: `../denoised`.

3. **Frames** - *All Frames* auto-detects the sequence range; *Frame Range* lets you type a custom range (`1-10`, `1,5,10`…).

4. **Select AOVs** - opens a channel picker populated from the EXR file.  
   Common passes (beauty, diffuse, specular, LGT*, normal…) are pre-selected.

5. **Deadline settings** - fill in job name, pool, priority, etc.

6. **Denoise** - validates inputs, writes a `_SETTINGS.json` config file, and submits one Deadline job per AOV group via `deadlinecommand.exe`.

### AOV → Job mapping

| Deadline job | Matched AOVs |
|---|---|
| `alpha` | `alpha`, `opacity`, `transmission`, `a` |
| `diffuse` | `diffuse`, `subsurface` |
| `specular` | `specular` |
| `normal` | `normal` |
| `beauty` | everything else (`Ci`, `rgba`, custom…) |

---

## Project structure

```
DenoiserDeadline/
├── src/          # C++ sources
├── include/      # Headers
├── ui/           # Qt Designer forms
├── rc/           # Icons, stylesheets
└── rc.qrc        # Qt resource file
```

---

## Output files

| File | Description |
|---|---|
| `<name>_SETTINGS.json` | Config passed to `denoise_batch.exe` |
| `<name>_denoised.####.exr` | Denoised EXR sequence |
