"""Import the REBUILT field glTF (Onshape export) into the open level using Interchange.

Run this inside the Unreal Editor (Python) with /Game/Maps/L_Field open.

The Datasmith STEP import crashed UE 5.9's CAD library twice (2026-12-13),
which is why this uses the glTF export instead. glTF is in meters and Y-up;
Interchange converts it to Unreal's cm, Z-up. No manual scale is applied.
The source file is never modified.
"""
import os
import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
GLTF_PATH = os.path.join(PROJECT_DIR, "CAD", "Source", "Field", "REBUILT_Field.gltf")
DEST = "/Game/Assets/Field/CAD_Import"


def run():
    if not os.path.isfile(GLTF_PATH):
        raise RuntimeError("glTF not found: " + GLTF_PATH)
    mgr = unreal.InterchangeManager.get_interchange_manager_scripted()
    src = unreal.InterchangeManager.create_source_data(GLTF_PATH)
    params = unreal.ImportAssetParameters()
    params.is_automated = True
    params.replace_existing = True
    params.import_level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).get_current_level()
    return mgr.import_scene(DEST, src, params)


if __name__ == "__main__":
    print(run())
