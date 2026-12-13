# Field CAD source (read-only)

The original Onshape exports of the 2026 REBUILT field. Don't edit files in this folder. Cleanup happens in Unreal, never on the source CAD.

Source: Onshape document 8a691e28680da30504859fce, the official 2026 REBUILT field.

| File | Use |
|---|---|
| `REBUILT_Field.step` | Exact B-rep reference (mm, AP242). Used for dimension checks. It **can't** be imported: the UE 5.9 Datasmith CAD importer crashes on it. |
| `REBUILT_Field.gltf` | **This is what gets imported** into Unreal (Interchange, `Tools/Python/import_field_gltf.py`). Onshape glTF export, Fine resolution, meters, Z-up. Kept out of git for now because of its size (267 MB). |
