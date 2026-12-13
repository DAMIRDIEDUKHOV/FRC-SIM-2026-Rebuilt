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

## Planned exclusions (V1)
- `BLOCK CAD: SCORING TABLE`, at the user's request.
- `GE-26900 Fuel` ×456, which belongs to V3 FUEL physics.
- Fasteners (hex bolts and similar), unless needed for appearance. The final list comes after import.
