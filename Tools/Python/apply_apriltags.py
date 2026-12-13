"""Print the real tag36h11 pattern on the 32 field AprilTags (re-runnable).

The field CAD models each tag's vinyl as a plain 26.7 cm square with UVs but no
image. This script:
  1. imports CAD/Source/AprilTags/tag36_11_000NN.png (official AprilRobotics
     tag36h11 images, 10x10 px including the white border) as textures with
     nearest filtering, no mips, uncompressed, clamped;
  2. builds M_AprilTag: it rescales the CAD UVs about the centre, so the 10-cell
     image covers TAG_IMAGE_CM of the vinyl and the margin stays white (the clamped
     edge pixels are white border). Scale sign = mirror control;
  3. gives each tag's vinyl parts an MI with its own ID texture.

TAG_IMAGE_CM assumes the FRC tag size used since 2024: a 6.5 in black square,
so the 10-cell image (with its 1-cell white border) is 8.125 in = 20.64 cm.
It's checked against the manual in the V1 validation step.
"""
import os
import unreal

SRC_DIR = os.path.join(unreal.Paths.project_dir(), "CAD", "Source", "AprilTags")
TEX_DIR = "/Game/Assets/Field/AprilTags"
MAT_PATH = "/Game/Assets/Materials/M_AprilTag"
MI_DIR = "/Game/Assets/Materials/AprilTags"

VINYL_CM = 26.7            # measured CAD vinyl square
TAG_IMAGE_CM = 20.64       # 10-cell tag36h11 image incl. white border (6.5 in black square)
FLIP_U = False             # verified by verify_apriltags.py: renders match the official images
FLIP_V = True              # the CAD UV v axis runs bottom-to-top; images are top-to-bottom

mel = unreal.MaterialEditingLibrary
atools = unreal.AssetToolsHelpers.get_asset_tools()


def import_textures():
    tasks = []
    for i in range(1, 33):
        f = os.path.join(SRC_DIR, "tag36_11_%05d.png" % i)
        t = unreal.AssetImportTask()
        t.filename = f
        t.destination_path = TEX_DIR
        t.destination_name = "T_AprilTag_ID%02d" % i
        t.automated = True
        t.replace_existing = True
        t.save = False
        tasks.append(t)
    atools.import_asset_tasks(tasks)
    texs = {}
    for i in range(1, 33):
        tex = unreal.load_asset("%s/T_AprilTag_ID%02d" % (TEX_DIR, i))
        tex.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
        tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
        tex.set_editor_property("srgb", True)
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
        texs[i] = tex
    return texs


def build_material(default_tex):
    if unreal.EditorAssetLibrary.does_asset_exist(MAT_PATH):
        unreal.EditorAssetLibrary.delete_asset(MAT_PATH)
    m = atools.create_asset("M_AprilTag", "/Game/Assets/Materials", unreal.Material, unreal.MaterialFactoryNew())
    uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    half = mel.create_material_expression(m, unreal.MaterialExpressionConstant2Vector, -900, 150)
    half.set_editor_property("r", 0.5)
    half.set_editor_property("g", 0.5)
    scale = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 300)
    scale.set_editor_property("parameter_name", "UVScale")
    scale.set_editor_property("default_value", unreal.LinearColor(1, 1, 0, 0))
    mask = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -700, 300)
    mask.set_editor_property("r", True)
    mask.set_editor_property("g", True)
    sub = mel.create_material_expression(m, unreal.MaterialExpressionSubtract, -650, 0)
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -500, 0)
    add = mel.create_material_expression(m, unreal.MaterialExpressionAdd, -350, 0)
    tex = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -200, 0)
    tex.set_editor_property("parameter_name", "TagTexture")
    tex.set_editor_property("texture", default_tex)
    tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    white = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -200, 250)
    white.set_editor_property("r", 0.82)
    tint = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, 50, 0)
    rough = mel.create_material_expression(m, unreal.MaterialExpressionConstant, 50, 200)
    rough.set_editor_property("r", 0.9)

    mel.connect_material_expressions(uv, "", sub, "A")
    mel.connect_material_expressions(half, "", sub, "B")
    mel.connect_material_expressions(scale, "", mask, "")
    mel.connect_material_expressions(sub, "", mul, "A")
    mel.connect_material_expressions(mask, "", mul, "B")
    mel.connect_material_expressions(mul, "", add, "A")
    mel.connect_material_expressions(half, "", add, "B")
    mel.connect_material_expressions(add, "", tex, "UVs")
    mel.connect_material_expressions(tex, "RGB", tint, "A")
    mel.connect_material_expressions(white, "", tint, "B")
    mel.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m)
    return m


def uv_scale():
    # CAD UV units -> fraction of the 10-cell image. One UV unit spans the 26.7 cm vinyl on both axes
    # (the CAD v range -0.061..1.062 is padding; a render check showed equal scales give a square tag).
    su = VINYL_CM / TAG_IMAGE_CM
    sv = su
    return (-su if FLIP_U else su), (-sv if FLIP_V else sv)


def run():
    texs = import_textures()
    mat = build_material(texs[1])
    su, sv = uv_scale()
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    applied = 0
    for a in eas.get_all_level_actors():
        label = a.get_actor_label()
        if not label.startswith("AprilTag_ID"):
            continue
        tid = int(label[len("AprilTag_ID"):])
        name = "MI_AprilTag_ID%02d" % tid
        path = "%s/%s" % (MI_DIR, name)
        mi = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else \
            atools.create_asset(name, MI_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(mi, mat)
        mel.set_material_instance_texture_parameter_value(mi, "TagTexture", texs[tid])
        mel.set_material_instance_vector_parameter_value(mi, "UVScale", unreal.LinearColor(su, sv, 0, 0))
        mel.update_material_instance(mi)
        stack = [a]
        while stack:
            x = stack.pop()
            stack += x.get_attached_actors()
            if isinstance(x, unreal.StaticMeshActor) and "AprilTag_Vinyl" in x.get_actor_label():
                x.static_mesh_component.set_material(0, mi)
                applied += 1
    return {"textures": len(texs), "vinyl_parts": applied, "uv_scale": (round(su, 4), round(sv, 4))}
