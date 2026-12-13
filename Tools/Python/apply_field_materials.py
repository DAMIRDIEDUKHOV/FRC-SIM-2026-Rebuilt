"""Assign physically based materials to the REBUILT field (re-runnable).

The Onshape glTF materials only carry a colour per part (a *linear* glTF
baseColorFactor), shared across unrelated parts. This script keeps each part's
exact CAD colour and adds the physical surface class it lacks (metal vs paint,
roughness), set as a per-component override. Only the alliance plastics, tape
and AprilTags get fixed colours. The imported CAD materials and meshes stay untouched,
so a re-import plus a re-run restores everything.

Translucent CAD materials (polycarbonate guardrails, HUB windows and funnel,
tower vinyl) are kept as imported: they already render as translucent.
See Docs/FieldMaterials.md.
"""
import unreal

MASTER = "/Game/Assets/Materials/M_FieldSurface"
DEST = "/Game/Assets/Materials/Field"

# Surface classes: (roughness, metallic). Base colour comes from the CAD part.
CLASSES = {
    "Aluminum": (0.35, 1.0),
    "Steel": (0.30, 1.0),
    "Paint": (0.50, 0.0),          # powder coat / painted sheet metal
    "HDPE": (0.55, 0.0),           # white plastic sheet: HUB internals, diffusers, ramps
    "Velcro": (0.95, 0.0),
}
# Fixed-colour materials: name -> (linear base colour, roughness, metallic)
FIXED = {
    "MI_Alliance_Red":    ((0.55, 0.015, 0.012), 0.45, 0.0),
    "MI_Alliance_Blue":   ((0.010, 0.045, 0.50), 0.45, 0.0),
    "MI_Tape_Red":        ((0.55, 0.012, 0.010), 0.80, 0.0),
    "MI_Tape_Blue":       ((0.010, 0.040, 0.48), 0.80, 0.0),
    "MI_Tape_White":      ((0.80, 0.80, 0.80), 0.80, 0.0),
    "MI_Tape_Black":      ((0.012, 0.012, 0.012), 0.85, 0.0),
    "MI_Tape_Yellow":     ((0.85, 0.55, 0.005), 0.80, 0.0),
}

mel = unreal.MaterialEditingLibrary
atools = unreal.AssetToolsHelpers.get_asset_tools()


def make_mi(name, rgb, rough, metal):
    path = "%s/%s" % (DEST, name)
    mi = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else \
        atools.create_asset(name, DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, unreal.load_asset(MASTER))
    mel.set_material_instance_vector_parameter_value(mi, "BaseColor", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rough)
    mel.set_material_instance_scalar_parameter_value(mi, "Metallic", metal)
    mel.update_material_instance(mi)
    return mi


_cache = {}


def material_for(target, c):
    """target is a FIXED name, or a CLASSES name combined with the CAD colour c."""
    if target in FIXED:
        key = target
        if key not in _cache:
            rgb, rough, metal = FIXED[target]
            _cache[key] = make_mi(target, rgb, rough, metal)
        return _cache[key]
    key = "MI_%s_%s" % (target, "_".join("%03d" % round(v * 1000) for v in c[:3]))
    if key not in _cache:
        rough, metal = CLASSES[target]
        _cache[key] = make_mi(key, c[:3], rough, metal)
    return _cache[key]


def cad_color(mat):
    """(r, g, b, translucent) from an imported glTF material instance, or None."""
    if not isinstance(mat, unreal.MaterialInstanceConstant):
        return None
    rgb, alpha = None, 1.0
    for p in mat.get_editor_property("vector_parameter_values"):
        if str(p.parameter_info.name) == "BaseColorFactor":
            v = p.parameter_value
            rgb, alpha = (v.r, v.g, v.b), v.a
    translucent = any(str(p.parameter_info.name) == "AlphaMode" and p.parameter_value > 0.5
                      for p in mat.get_editor_property("scalar_parameter_values"))
    if rgb is None:
        rgb = (1.0, 1.0, 1.0)  # glTF default factor
    return rgb[0], rgb[1], rgb[2], translucent or alpha < 0.99


def near(c, rgb, tol=0.02):
    return all(abs(c[i] - rgb[i]) <= tol for i in range(3))


def grey(c):
    return abs(c[0] - c[1]) < 0.02 and abs(c[1] - c[2]) < 0.02


def classify(label, c):
    """Return a FIXED or CLASSES name, or None to keep the CAD material."""
    if "AprilTag_Vinyl" in label:
        return "AprilTag"                                # handled by apply_apriltags.py
    if "AprilTag_Base" in label:
        return None          # clear polycarbonate plate (CAD); an opaque plate z-fights with the vinyl print
    if c is None or c[3]:
        return None                                      # unknown or translucent: keep CAD
    if "Hook_Tape" in label or "Loop_Tape" in label:
        return "Velcro"
    is_tape = "Tape" in label or "Gaff" in label
    if near(c, (1, 0, 0)):
        return "MI_Tape_Red" if is_tape else "MI_Alliance_Red"
    if near(c, (0, 0, 1)):
        return "MI_Tape_Blue" if is_tape else "MI_Alliance_Blue"
    if c[0] > 0.9 and 0.6 < c[1] < 0.8 and c[2] < 0.1:
        return "MI_Tape_Yellow" if is_tape else "Paint"
    if is_tape:
        if grey(c) and c[0] > 0.85:
            return "MI_Tape_White"
        if grey(c) and c[0] < 0.1:
            return "MI_Tape_Black"
        return None                                      # e.g. carpet seam tape: keep CAD
    # Metals by CAD shade (Onshape default appearances): steel hardware (blue-grey 0.60-0.69,
    # bearings 0.70, warm 0.80/0.78/0.71) and aluminium (0.60-0.90 neutral greys).
    lo, hi = min(c[:3]), max(c[:3])
    if hi - lo > 0.12:
        return None                                      # saturated non-alliance colour: keep CAD
    g = sum(c[:3]) / 3.0
    if hi - lo > 0.03:                                   # tinted greys: bolts, bearings
        return "Steel"
    if g >= 0.91:
        return "HDPE"            # 0.918-1.0: HUB internals, ramps, diffusers, light mounts, DS sheets
    if g >= 0.60:
        return "Aluminum"        # 0.6-0.9: extrusions, Z-braces, field border, rivets, crossbars
    if g >= 0.45:
        return "Steel"           # 0.5: shafts
    if 0.35 <= g < 0.45:
        return "Velcro"          # 0.4: hook/loop strips
    return "Paint"               # <= 0.3: braces, hard stops, DS frames, tower base angles


def run():
    _cache.clear()
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    root = [a for a in eas.get_all_level_actors() if a.get_actor_label() == "REBUILT_Field"][0]
    stack, counts, kept = [root], {}, {}
    while stack:
        a = stack.pop()
        stack += a.get_attached_actors()
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        label = a.get_actor_label()
        if label.startswith("Carpet_"):
            continue                                     # MI_Carpet already applied
        comp = a.static_mesh_component
        mesh = comp.static_mesh
        for i in range(comp.get_num_materials()):
            src = mesh.get_material(i)                   # always classify from the CAD material
            c = cad_color(src)
            target = classify(label, c)
            if target == "AprilTag":
                continue                                 # textured per tag by apply_apriltags.py
            if target:
                comp.set_material(i, material_for(target, c))
                counts[target] = counts.get(target, 0) + 1
            else:
                comp.set_material(i, src)                # undo any earlier override
                key = src.get_name()[:28] if src else "None"
                kept[key] = kept.get(key, 0) + 1
    return {"assigned": counts, "kept_cad": kept}
