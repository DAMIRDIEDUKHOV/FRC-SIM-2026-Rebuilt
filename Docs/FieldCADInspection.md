# Field CAD inspection: `CAD/Source/Field/REBUILT_Field.step`

Status: **pre-import inspection**, done by parsing the STEP text directly. It gets updated after the Datasmith import with measured bounds and per-part classification.

## File facts
| Item | Value |
|---|---|
| Size | 20.2 MB (ASCII STEP) |
| Schema | AP242 (`AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF`) |
| Generator | Onshape → HOOPS Exchange 2026.8, exported 2026-12-13 |
| Root assembly | `FE-2026: REBUILT™ Playing Field` |
| **Length unit** | **Millimeter**: all 797 length-unit declarations are `SI_UNIT(.MILLI.,.METRE.)`. There are no inch or foot units. |
| Angle unit | Degree (radian-based conversion) |
| Model tolerance | 1e-5 mm |
| Leaf parts | 2,918 occurrences |

Onshape didn't offer a unit choice for this STEP export, but the file is unambiguous: everything is in millimeters. Datasmith converts mm to Unreal cm on import, so no manual scaling is needed.

## CAD coordinate frame
- The CAD origin is at the **field center** on the carpet surface. Z is up.
- X runs along the field length. Alliance-zone tape lines sit at X ≈ ±4242–4293 mm.
- Y runs across the field width. The tape lines span Y ±4028 mm, which gives 8.057 m.
- Mapping to the project's WPILib frame: `field = CAD + (8.27 m, 4.035 m, 0)`. The X and Y signs are still to be confirmed after import, using the blue/red tape and AprilTag positions.

## Top-level structure
| Assembly | Count | Parts each | Notes |
|---|---:|---:|---|
| GE-26900 Fuel | 456 | 1 | Pre-staged FUEL. 504 − 456 = 48 robot preloads. **Not imported in V1** (FUEL arrives in V3). |
| FE-2026-01 Playing Field Carpet | 2 | 1 | |
| Gaffer tape (red/blue/white, various) | 8 | 1 | Field markings |
| GE-26600 Depot | 2 | 5 | |
| GE-26100 Bump | 4 | 40 | |
| GE-26200 Trench | 2 | 69 | Each has a Fixed and a Hinged assembly. Whether this means 2 or 4 trench structures is to be confirmed from geometry. |
| GE-26500 Tower | 2 | 60 | Includes rungs ×3, uprights, AprilTags 15/16 and 31/32 |
| GE-26000 Outpost | 2 | 70 | Includes the chute assembly and AprilTags 13/14 and 29/30 |
| GE-26300 Hub | 2 | 454 | Includes the Fuel Counter (129 parts), net, lights, and AprilTags 2–5, 8–11, 18–21, 24–27 |
| FE-2026-02 Welded Perimeter Assy | 1 | 976 | Guardrails ×2 (227 parts each), driver stations ×6, corner supports, sponsor panels |

### Bodies directly on the root assembly
| Body | Size (mm) | Decision |
|---|---|---|
| Gaffer Tape, Red, 2in × 317.19in | 51 × 8057 | Keep (marking) |
| Gaffer Tape, Blue, 2in × 317.19in | 51 × 8057 | Keep (marking) |
| Gaffer Tape, White, 2in × 316.19in | 51 × 8031 | Keep (center line) |
| Gaffer Tape, Black, 3in × 888in | 22555 × 76 | Review after import |
| Carpet Seaming Tape, 3in × 888in | 22555 × 76 | Review after import |
| **BLOCK CAD: SCORING TABLE** | 6096 × 762 × 914, at Y 5486–6248 (outside the field) | **Excluded at the user's request.** It's a single placeholder solid. It gets removed after import in Unreal; the source STEP is not edited. |

## Import result (2026-12-13)

**Import route: glTF, not STEP.** The Datasmith STEP import crashed UE 5.9 twice with an access violation inside the CAD library: first in `CADLibrary` with sewing on, then in `CADInterfaces` with sewing off. The field was re-exported from Onshape as glTF (`REBUILT_Field.gltf`, 267 MB, meters, Fine resolution) and imported with Interchange (`Tools/Python/import_field_gltf.py`). The STEP file stays as the dimensional reference.

The importer raised one non-fatal ensure, `MeshSceneNode` in `InterchangeMeshHelper.cpp:820`. The import still succeeded.

Result: 311 static meshes (Nanite on), 30 materials (all opaque), about 2,000 static mesh actors under `FieldCAD_Root`.

**Orientation fix:** Onshape's glTF is Z-up, but Interchange assumed glTF's usual Y-up, so the field arrived on its side. `FieldCAD_Root` gets rotation (roll −90, yaw 180) and location (827, −403.5, 0) cm. That maps CAD `(Xc, Yc, Zc)` to WPILib `(−Xc + 8.27, −Yc + 4.035, Zc)`. It's a proper rotation, not a mirror. In the CAD, blue sits at +X, which is why the X flip is needed.

**Removed in Unreal (the source files are untouched):** 456 FUEL occurrences, the scoring table, and their mesh assets `mesh0_mesh` (FUEL) and `mesh26_mesh` (scoring table).

### Measured dimensions (WPILib meters, from actor bounds)
| Check | Measured | Reference | Result |
|---|---|---|---|
| Field length (inner faces of the alliance walls, from the DEPOT faces) | 0.000 → 16.541 | 16.54 | ✓ |
| Blue alliance line / center line / red alliance line, x | 4.00 / 8.27 / 12.54 | symmetric about 8.27 | ✓ |
| BUMP height × depth | 0.165 × 1.128 | 0.165 × 1.128 | ✓ |
| BUMP width (assembly) | 2.233 | 1.854 | ✗ Differs. To be checked per sub-part (the assembly may include side ramps or bases). |
| TRENCH height × depth | 1.022 × 1.194 | 1.022 × 1.194 | ✓ |
| TRENCH count | 2 assemblies, each spanning the full width (fixed + hinged sides) | 4 | ✓ 4 physical trenches |
| TOWER height | 1.991 | 1.988 | ✓ (+3 mm) |
| HUB footprint (assembly, includes ramps and net poles) | 1.531 × 1.494 | 1.194 × 1.194 | To be checked on the base only |
| Blue structures at low x | Hub<2> (tags 18–27), Tower<2> (31/32), Outpost<2> (29/30) | — | ✓ |

### Dimension follow-ups (resolved)
- **BUMP width:** the driving surface (the two `GE-26101 Bump Plastic` ramps) spans **1.856 m**, which matches the 1.854 m reference ✓. The 2.233 m figure is the steel base frame underneath, which extends past the ramps.
- **HUB footprint:** the outer panels span **1.194 × 1.194 m** ✓. The 1.53 m figure came from the ramps and net poles.
- **TRENCH:** each `GE-26200 Trench` assembly holds two physical trenches, a fixed one (scoring-table side, 1.803 m including its guardrail mount) and a hinged one (far side, **1.666 m** vs 1.668 ✓). Height 1.022 ✓, depth 1.194 ✓.

## Outliner organization (`Tools/Python/organize_field.py`)
```
FieldCAD_Root               (orientation transform: do not edit)
└─ REBUILT_Field
   ├─ Floor      Carpet_TableSide/FarSide, Tape_*_AllianceZoneLine, Tape_White_CenterLine, other tape
   ├─ Perimeter  WeldedPerimeter → Guardrail_TableSide/FarSide, DriverStation_{Blue|Red}_{TableSide|Center|FarSide}, supports
   ├─ Hubs       Hub_Blue, Hub_Red
   ├─ Bumps      Bump_{Blue|Red}_{TableSide|FarSide}
   ├─ Trenches   Trench_{Blue|Red}_{TableSide|FarSide}
   ├─ Towers     Tower_Blue, Tower_Red
   ├─ Outposts   Outpost_Blue, Outpost_Red
   └─ Depots     Depot_Blue, Depot_Red
AprilTag_ID01 … AprilTag_ID32 are renamed in place inside their structures. 1–16 are Red, 17–32 are Blue.
```
- **Alliance:** Blue when x < 8.27 m.
- **Side:** "TableSide" when y < 4.035 m, which is the side the (removed) scoring table stands on. "FarSide" otherwise. These are field-fixed, so they mean the same thing for both alliances.
- **Actor tags on each element:** `FieldElement.<Type>`, `Alliance.<Blue|Red|None>`, `Side.<…>`, `CAD.<original label>`, and `AprilTagID.<n>` for tags.
- CAD part names below each element are left as exported.

## Planned exclusions (V1)
- `BLOCK CAD: SCORING TABLE`, at the user's request.
- `GE-26900 Fuel` ×456, which belongs to V3 FUEL physics.
- Fasteners (hex bolts and similar), unless needed for appearance. The final list comes after import.
