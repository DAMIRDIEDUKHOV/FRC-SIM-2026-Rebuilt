# Field materials, lighting and AprilTags (V1 step 4)

The scripts below are all re-runnable editor scripts in `Tools/Python/`. They change component material overrides and level actors only. **The imported CAD meshes and their CAD materials are never edited.** Running `apply_field_materials.run()` again re-derives every override from the CAD material.

## 1. Surface materials (`apply_field_materials.py`)

There is one master, `/Game/Assets/Materials/M_FieldSurface`, with the parameters BaseColor, Roughness and Metallic. Instances go in `/Game/Assets/Materials/Field/`.

Each part is classified from its **CAD material color**. The glTF `BaseColorFactor` is *linear*, so the CAD's exact color is kept, and only the surface class (roughness and metalness) is added:

| CAD color (linear) | Class | Roughness | Metallic | Parts |
|---|---|---|---|---|
| neutral grey ≥ 0.91 | HDPE (white plastic) | 0.55 | 0 | 46 |
| neutral grey 0.60–0.91 | Aluminum | 0.35 | 1 | 1190 |
| neutral grey 0.45–0.60, or a slightly tinted grey | Steel | 0.30 | 1 | 520 |
| neutral grey 0.35–0.45, Hook/Loop names | Velcro | 0.95 | 0 | 236 |
| darker neutral, yellow non-tape | Paint (powder coat) | 0.50 | 0 | 270 |
| red / blue plastic | `MI_Alliance_Red` / `MI_Alliance_Blue` | 0.45 | 0 | 35 + 35 |
| tape parts (red/blue/white/black/yellow) | `MI_Tape_*` | 0.80–0.85 | 0 | 21 |
| translucent (polycarbonate, glass) | **kept as CAD** (translucent blend) | — | — | — |
| `AprilTag_Base` (clear plate) | **kept as CAD**: an opaque plate z-fights with the vinyl print | — | — | 32 |
| `Carpet_*` | `MI_Carpet` (grey, an earlier step) | — | — | — |

Instances are shared per class and color (`MI_<Class>_<rrr_ggg_bbb>`).

The only part still on `WorldGridMaterial` is the invisible `FloorCollision` box (hidden in game).

## 2. Arena lighting (`setup_arena_lighting.py`)

The target is a well-lit indoor competition venue, not an outdoor scene. The script removes the template's DirectionalLight and SkyAtmosphere.

- **18 RectLights** (`ArenaLight_ix_iy`) 10 m above the carpet on a 6 × 3 grid: X = −1.6, 2.07, 6.20, 10.34, 14.47, 18.14 m by Y = 1.6, 4.035, 6.47 m. The outer X rows light the driver stations.
  - Each is 100 000 lm, a 2.5 m panel, barn doors 88°, 5000 K, shadows on.
  - The result is about **1300 lux on the carpet**.
- **SkyLight** `ArenaFill_SkyLight`: a uniform grey cubemap (`/Engine/EngineResources/GrayTextureCube`) at intensity 1, for soft fill under structures.
- **Fixed exposure**: an unbound PostProcessVolume `ArenaExposure` with min = max = **EV100 9.2** (log2(1300 lx / 2.5)). Auto-exposure doesn't pump while the camera moves between bright and dark areas, so screenshots are reproducible.

Everything is in the `Lighting` outliner folder.

**Tooling note:** the SceneCapture `Capture` tool (offscreen) **ignores exposure** (EV 8.6, 11 and 13 all looked the same), so brightness must be judged with `CaptureEditorViewport` (a real viewport, exposure applied). The level viewport has to be visible on screen for that tool to work.

## 3. AprilTags (`apply_apriltags.py`, `verify_apriltags.py`)

In the CAD, each tag's vinyl is a plain 26.7 cm square with UVs but no image.

- **Source images:** the official AprilRobotics tag36h11 images, IDs 1–32, stored in `CAD/Source/AprilTags/tag36_11_000NN.png` (10 × 10 px with a white border). They're imported to `/Game/Assets/Field/AprilTags/T_AprilTag_IDnn`:
  - nearest filtering, no mips, uncompressed, clamped;
  - so the cell edges are exactly sharp at any distance.
- **`M_AprilTag`:** rescales the CAD UVs about the center, so the 10-cell image covers **20.64 cm**. That's the 6.5 in black square plus its white border cell, the FRC size used since 2024; it gets checked against the manual in step 6.
  - Scale U = V = 26.7 / 20.64 = 1.294.
  - V is flipped, because the CAD UV v axis runs bottom-to-top.
  - The margin stays white via the clamped border pixels.
- **Per tag:** `MI_AprilTag_IDnn` is applied to the vinyl parts of `AprilTag_IDnn`.

### Orientation check (automated)

`capture_field_views.tag_view(id)` places a camera 1 m square-on in front of each tag. It picks the side with the most free space along the tag normal, which is the printed side.

`verify_apriltags.py <png> <id>` finds the black tag square nearest the image center and samples its 8 × 8 cells. It then compares them with **every rotation and mirror of all 32 official images**. PASS means:
- the expected ID,
- **0 wrong cells**,
- **unrotated and unmirrored** (`rot0`),
- and an aspect ratio of 1 ± 0.03.

| Run | Result |
|---|---|
| First render (no V flip, separate V scale) | Tags decoded but as `rot180_mirror` (= vertical flip) and 11 % too tall. Fixed with FLIP_V and equal U/V scale. |
| Base-color renders (no lighting), all 32 tags | **31/32 PASS** (rot0, 0 wrong cells, aspect 1.00) |
| Tag 14 | A real OUTPOST frame bar crosses in front of it in the CAD, so the full square is never visible. All **48 visible cells match ID 14, rot0, 0 wrong**. |
| Lit renders | 25–27/32. The failures are the right ID and orientation with 1 cell misread under a hard shadow edge (not a texture error). |

The tag-to-element assignment is: HUB Red 2–5, 8–11; HUB Blue 18–21, 24–27; TRENCH Red 1, 6, 7, 12; TRENCH Blue 17, 22, 23, 28; OUTPOST Red 13, 14; OUTPOST Blue 29, 30; TOWER Red 15, 16; TOWER Blue 31, 32.

## 4. Screenshots (`capture_field_views.py`)

Standard views (top, iso, hub_blue, blue_ds and AprilTag close-ups) are saved to `Saved/FieldViews/` (not in git). Use `capture_viewport_all(call_tool, prefix)` for exposure-correct shots.
