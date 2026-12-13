# Progress tracker

Scope: [ProjectSpec.md](ProjectSpec.md). Workflow: **one step at a time.** After each step the team lead tests it in Unreal and approves it, and only then is the step pushed to GitHub and the next one started.

## Current status: V1 (field), step 5 of 6: cameras (awaiting approval)

### Phase 0: foundation ✅
| Item | Status | Commit |
|---|---|---|
| Inspect UE 5.9 install and project | ✅ | — |
| Git + LFS, GitHub remote (DAMIRDIEDUKHOV/FRC-SIM-2026-Rebuilt) | ✅ | e835371 |
| Datasmith CAD importer enabled (STEP turned out unusable; see below) | ✅ | e835371 |
| Clean non-World-Partition `L_Field` as startup map (the landscape level isn't used) | ✅ | 86ea9a0 |
| Field CAD units check (STEP = mm) and pre-import inspection | ✅ | 86ea9a0 |

### V1: field
| Step | Status | Notes |
|---|---|---|
| Import field CAD | ✅ 277174d | STEP via Datasmith **crashed UE 5.9 twice**, so it's imported from the Onshape **glTF** through Interchange. Rotated to the WPILib frame. FUEL (456) and the scoring table removed at the user's request. Nanite on. |
| Grey carpet | ✅ ab45e39 | `M_FieldSurface` / `MI_Carpet` |
| 1. Organize hierarchy | ✅ 218e2e4 | Groups, alliance/side names, `AprilTag_ID01–32`, element tags. BUMP and HUB dimensions resolved. |
| 2. C++ foundation | ✅ fc05df0 | `FFieldCoordinates`, `UFieldSubsystem` (72 elements), `Field.List`, tests `FRSim.*` 4/4 |
| 3. Collision | ✅ 5981823 | Hulls for normal parts; exact (fallback) triangles for the HUB and chute; floor box. Probes 17/17. See FieldCollision.md |
| 4. Materials + arena lighting | ✅ 38d7309 | CAD color plus a surface class (aluminum/steel/HDPE/paint/velcro/alliance/tape), 18-panel RectLight rig at a fixed EV 9.2, real tag36h11 AprilTags verified 32/32. See FieldMaterials.md |
| 5. Cameras | ⏳ awaiting approval | `AFieldCameraPawn` + HUD + `AFieldViewerGameMode`: free, top-down ortho, iso, blue/red DS (cycle stations), focus (cycle, or F = crosshair); 0.6 s blends. Registry bounds fixed. Tests 9/9. See FieldCameras.md |
| 6. Validation + V1 report + `v1.0` tag | ⬜ | `validate_field.py`, screenshots, Docs/Reports/V1.md |

### Not started: V2, V3, V4, V5

## Decisions log
- **2026-12-13:** Core logic is in C++, with Blueprints and data for configuration.
- **2026-12-13:** The engineering frame is WPILib field meters (origin at the blue wall, scoring-table corner). Unreal = (X·100, −Y·100, Z·100).
- **2026-12-13:** The field is imported from glTF, not STEP (the UE 5.9 CAD library crashes on it). The STEP is kept as the dimension reference.
- **2026-12-13:** The scoring table is left out of the game (user request).
- **2026-12-13:** The 267 MB field glTF is kept local only (.gitignore). The imported assets are in git LFS.
- **2026-12-13:** Materials keep the exact CAD color and add only roughness and metalness per class. Translucent CAD materials are kept as-is.
- **2026-12-13:** Exposure is fixed (EV100 9.2) instead of auto, for reproducible visuals.
- **2026-12-13:** Field elements are identified by actor tags, which `UFieldSubsystem` reads at BeginPlay. There's no separate FieldActor Blueprint.

## Environment notes
- PC: 16 GB RAM, about 16 GB free disk. Close Chrome before heavy imports.
- Build: `Engine/Build/BatchFiles/Build.bat FRSimRebuilt2026Editor Win64 Development -Project=…` with the editor **closed**.
- Tests: `UnrealEditor-Cmd.exe <uproject> -ExecCmds="Automation RunTests FRSim; Quit" -unattended -nullrhi`.
- The unreal-mcp server runs inside the editor at 127.0.0.1:8000. Reconnect with `/mcp` after an editor restart.
