"""Import the REBUILT field STEP into the open level using Datasmith CAD.

Run this inside the Unreal Editor (Python) with /Game/Maps/L_Field open. It's
re-runnable: delete the previous import (the DatasmithSceneActor and
/Game/Assets/Field/CAD_Import) first.

The source STEP is never modified. Units are read from the file, which is mm,
and Datasmith converts them to cm. No manual scale is applied.
"""
import os
import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
STEP_PATH = os.path.join(PROJECT_DIR, "CAD", "Source", "Field", "REBUILT_Field.step")
DEST = "/Game/Assets/Field/CAD_Import"

# Tessellation in cm and degrees. A 1 mm chord keeps HUB funnels and rungs
# round without exploding the triangle count.
CHORD_TOLERANCE_CM = 0.1
MAX_EDGE_LENGTH_CM = 0.0
NORMAL_TOLERANCE_DEG = 20.0


def run():
    if not os.path.isfile(STEP_PATH):
        raise RuntimeError("STEP not found: " + STEP_PATH)
    scene = unreal.DatasmithSceneElement.construct_datasmith_scene_from_file(STEP_PATH)
    if scene is None:
        raise RuntimeError("Datasmith could not open the STEP (is DatasmithCADImporter enabled?)")

    tess = scene.get_options(unreal.DatasmithCommonTessellationOptions)
    if tess:
        o = tess.options
        o.chord_tolerance = CHORD_TOLERANCE_CM
        o.max_edge_length = MAX_EDGE_LENGTH_CM
        o.normal_tolerance = NORMAL_TOLERANCE_DEG
        # Sewing ("ForceSew") crashed CADLibrary with an access violation on
        # this file (2026-12-13), so it's disabled. Onshape exports closed solids.
        o.stitching_technique = unreal.DatasmithCADStitchingTechnique.STITCHING_NONE
        tess.options = o

    imp = scene.get_options(unreal.DatasmithImportOptions)
    base = imp.base_options
    base.scene_handling = unreal.DatasmithImportScene.CURRENT_LEVEL
    base.include_geometry = True
    base.include_material = True
    base.include_light = False
    base.include_camera = False
    base.include_animation = False
    imp.base_options = base

    if not scene.translate_scene():
        raise RuntimeError("Datasmith translation failed")
    result = scene.import_scene(DEST)
    scene.destroy_scene()
    return result


if __name__ == "__main__":
    print(run())
