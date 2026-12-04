# Face AR — FFGL plugin for Resolume Arena / Avenue

![Face AR](docs/banner.png)

🇵🇹 [Versão portuguesa](README.md)

An effect that detects faces in video (camera, NDI, clip…) and places accessories that follow the face: ears, glasses, cap, crown, mask, clown nose, moustache, or your own PNGs.

**Christmas and New Year:** Santa hat, elf hat, reindeer antlers and nose, Santa beard, holly headband, gift bow, party hat, 2027 glasses, gold top hat and star headband.

All built-in accessories (green background = Christmas and New Year):

![Accessories](docs/accessories_en.png)

- Windows (`FaceAR.dll`, 64-bit) and macOS (`FaceAR.bundle`, universal Apple Silicon + Intel)
- No external dependencies: detection uses [libfacedetection](https://github.com/ShiqiYu/libfacedetection) (CPU CNN, 5 facial landmarks), built into the plugin
- Detection runs on its own thread and never blocks rendering
- Multiple faces at once; follows head tilt and, with 3D perspective, also turning left/right and up/down
- Interface in English and Portuguese

## Install

Download the files from [Releases](https://github.com/tiagoventura7/FaceAR/releases).

| System | Copy to |
|---|---|
| Windows | `Documents\Resolume Arena\Extra Effects\FaceAR.dll` |
| macOS | `~/Documents/Resolume Arena/Extra Effects/FaceAR.bundle` |

On Windows there are two builds. Use `FaceAR-windows.dll` on CPUs with AVX2 (Intel 4th gen/Haswell or newer, AMD Ryzen). Use `FaceAR-windows-sem-AVX2.dll` on older CPUs (e.g. Intel i7-2xxx/3xxx); with the wrong one, Arena crashes when the effect loads. Either way, rename the file to `FaceAR.dll`.

Restart Arena. The effect appears as **Face AR** under *Effects*. Apply it to the camera layer or clip.

**macOS:** the bundle is not notarized. If Resolume doesn't load it, run once:
`xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena/Extra\ Effects/FaceAR.bundle`

## Parameters

With **Language = Auto** the plugin follows the operating system language (Portuguese if the system is in Portuguese, English otherwise).

| Parameter | What it does |
|---|---|
| Accessory | Picks the accessory (built-in + your folder) |
| Size | 0.25x – 4x (centre = 1x) |
| Position X / Y | Moves the accessory, in eye distances (±2) |
| Rotation | Extra rotation, ±90° |
| Opacity | Accessory transparency |
| Max. faces | How many faces get an accessory (1–8), largest first |
| Sensitivity | Higher catches harder faces, with more false positives |
| Smoothing | Higher = less jitter, more lag |
| Detection res. | 256–640 px. Higher catches small/distant faces, uses more CPU |
| Show points | Shows the 5 detected landmarks (handy for tuning) |
| Accessories only | Outputs only the accessories on a transparent background, to use on another layer |
| 3D perspective | 0% = accessory stuck flat to the image (2D). 100% = follows the head turning left/right and up/down, with perspective (the far side shrinks, hats move with the head). Default 80% |
| Language | Auto, Português or English |
| Preview | **On select** (default): when you pick an accessory a thumbnail shows in the bottom-left corner for 2.5 s. **Gallery**: shows every accessory in a grid, in list order, with the selected one highlighted. **Off**: nothing |

⚠️ The preview is drawn into the effect's output, so the audience sees it too. For live shows set **Preview = Off** (or use the gallery only while preparing). FFGL has no way to show images inside Resolume's parameter list.

### 3D perspective

With the head turned, the accessory tilts in perspective and hats follow the centre of the head:

![3D perspective](docs/perspective_en.png)

### Preview

| On select | Gallery |
|---|---|
| ![Thumbnail on select](docs/preview_card.png) | ![Gallery](docs/preview_gallery.png) |

*Images rendered by the plugin itself (the faces are illustrations).*

## Custom accessories

Create the folder **`Documents/FaceAR`** (Windows) or **`~/Documents/FaceAR`** (macOS) and put PNGs with transparency in it. They appear at the end of the *Accessory* list, after the Christmas/New Year ones, after restarting Arena (or re-adding the effect).

By default the centre of the image sits between the eyes, 2.5× the eye distance wide. To fine-tune, add a `.txt` with the same name as the PNG (e.g. `hat.png` + `hat.txt`):

```
anchor = eyes        # eyes | nose | mouth
point  = 0.5 1.0     # image point (0-1, from the top-left corner) placed on the anchor
offset = 0 -1.1      # offset in eye distances (negative Y = up)
width  = 3.0         # image width in eye distances
depth  = 0.8         # optional: rotation pivot behind the face (0 = face plane, ~0.8 = head centre)
```

Without `depth`, accessories placed above the eyebrows (hats, ears, headbands) rotate around the head centre and the rest around the face plane.

Portuguese keys (`ancora`, `ponto`, `posicao`, `largura`, `olhos`, `nariz`, `boca`) also work.

## Building

Requires CMake ≥ 3.20 and git. Dependencies (Resolume FFGL SDK and libfacedetection) are downloaded automatically.

**Windows** (Visual Studio 2022):
```
cmake -S . -B build -A x64
cmake --build build --config Release
```

**macOS** (Xcode Command Line Tools):
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
codesign --force --deep --sign - build/FaceAR.bundle
```

`-DFACEAR_AVX2=OFF` builds without AVX2 (for older x86 CPUs).

**GitHub Actions** builds every push. A release is created by a `v*` tag, or by a commit on `main` with `[release]` in its message (version taken from `VERSION`).

To change the built-in accessories, edit `tools/make_assets.py` (needs `pillow`) and run `python tools/make_assets.py`.

## Limitations

- Head rotation is estimated from just 5 landmarks (eyes, nose, mouth). It works well up to about 45° left/right and 30° up/down; accessories are flat images tilted in perspective, not 3D models.
- Accessories are drawn on top, with no occlusion.
- Detects reasonably frontal faces, up to about ±60°.

## Licences

Includes libfacedetection (BSD 3-Clause), the FFGL SDK (BSD) and stb_image (public domain). See `third_party/licenses`. The built-in accessories are original drawings generated by `tools/make_assets.py`.
