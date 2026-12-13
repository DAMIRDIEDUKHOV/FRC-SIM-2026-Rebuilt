"""Set up field collision on the imported REBUILT field.

Re-runnable. For every StaticMeshActor under REBUILT_Field:
  * decorative or tiny parts (vinyl, tape, fasteners, the aesthetic HUB net,
    parts under 5 cm) -> component profile NoCollision
  * everything else -> component profile BlockAll, and its mesh asset gets:
      - "hull": one convex hull per part, with CTF_UseSimpleAsComplex. Exact
        for panels, plates, tubes and ramps.
      - "complex": the part's triangles from the lightweight Nanite fallback
        mesh (CTF_UseComplexAsSimple). Used only for the frames and bent
        sheets that FUEL must pass through or around: every HUB part (roof
        opening, funnel, diffusers, ramps, net-pole frames) and the OUTPOST
        chute, where a convex hull would close an opening.

The CAD geometry itself is never modified; only collision data is added.
See Docs/FieldCollision.md.
"""
import unreal

SKIP_NAME_KEYS = ("Vinyl", "Tape", "Gaff", "Rivet", "PEM_", "Screw", "screw", "Spacer",
                  "Washer", "Nut_", "Bolt", "Net__Aesthetic", "Gas_Spring", "Lever_Handle")
# Parts with frames, bends or openings that a single convex hull would close
# (it would put a lid on the HUB, for example). They get their exact
# triangles from the lightweight Nanite fallback mesh instead.
COMPLEX_NAME_KEYS = ("Chute",)
# Every HUB part: FUEL passes through its roof opening, funnel, diffusers and
# ramps, so a single convex hull would block the scoring path.
COMPLEX_ELEMENT_PREFIXES = ("Hub_",)
MIN_SIZE_M = 0.05          # parts whose largest dimension is below this get no collision
MIN_THICKNESS_M = 0.001    # sheet decals (vinyl) thinner than this get no collision
FLOOR_LAYER_M = 0.006      # parts entirely below this height are floor markings
HULL_MAX_VERTS = 64

smes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)


def field_parts():
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    root = [a for a in eas.get_all_level_actors() if a.get_actor_label() == "REBUILT_Field"][0]
    out, stack = [], [root]
    while stack:
        x = stack.pop()
        stack += x.get_attached_actors()
        if isinstance(x, unreal.StaticMeshActor):
            out.append(x)
    return out


def world_size_m(actor):
    _, e = actor.get_actor_bounds(False)
    return sorted([2 * e.x / 100.0, 2 * e.y / 100.0, 2 * e.z / 100.0])


def classify(actor):
    label = actor.get_actor_label()
    if label.startswith("Carpet_") or "Carpet" in label and actor.get_attach_parent_actor() and \
            actor.get_attach_parent_actor().get_actor_label().startswith("Carpet_"):
        return "floor"
    if any(k in label for k in SKIP_NAME_KEYS):
        return "skip"
    s = world_size_m(actor)
    o, e = actor.get_actor_bounds(False)
    if (o.z + e.z) / 100.0 < FLOOR_LAYER_M:
        return "skip"   # tape / seams lying on the carpet: covered by the floor collider
    if s[2] < MIN_SIZE_M or s[0] < MIN_THICKNESS_M and s[1] > 0.05 and "Carpet" not in label:
        return "skip"
    if any(k in label for k in COMPLEX_NAME_KEYS) or element_label(actor).startswith(COMPLEX_ELEMENT_PREFIXES):
        return "complex"
    return "hull"


def element_label(actor):
    """Label of the tagged field element (Hub_Blue, ...) that owns this part."""
    a = actor
    while a:
        if any(str(t).startswith("FieldElement.") for t in a.tags):
            return a.get_actor_label()
        a = a.get_attach_parent_actor()
    return ""


def apply_mesh_collision(mesh, mode):
    smes.remove_collisions(mesh)
    bs = mesh.get_editor_property("body_setup")
    if mode == "complex":
        bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    else:
        smes.set_convex_decomposition_collisions(mesh, 1, HULL_MAX_VERTS, 100000)
        bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    # Re-applying the Nanite settings (default AUTO fallback, which is lightweight) goes through
    # UStaticMesh::PostEditChange, which rebuilds the mesh and re-creates the physics state of every
    # placed component, so the new collision is actually live.
    ns = mesh.get_editor_property("nanite_settings")
    ns.set_editor_property("fallback_target", unreal.NaniteFallbackTarget.AUTO)
    mesh.set_editor_property("nanite_settings", ns)
    mesh.modify()


FLOOR_LABEL = "FloorCollision"
FLOOR_MARGIN_CM = 300.0     # floor extends past the guardrails / alliance walls
FLOOR_THICKNESS_CM = 50.0


def make_floor_collider(top_cm):
    """One solid box under the carpet: its top face is the carpet surface. Invisible."""
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for a in eas.get_all_level_actors():
        if a.get_actor_label() == FLOOR_LABEL:
            a.destroy_actor()
    cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")   # 100 cm cube, pivot at centre
    length = 1654.1 + 2 * FLOOR_MARGIN_CM
    width = 806.9 + 2 * FLOOR_MARGIN_CM
    loc = unreal.Vector(827.05, -403.45, top_cm - FLOOR_THICKNESS_CM / 2)
    a = eas.spawn_actor_from_object(cube, loc)
    a.set_actor_label(FLOOR_LABEL)
    a.set_actor_scale3d(unreal.Vector(length / 100, width / 100, FLOOR_THICKNESS_CM / 100))
    a.static_mesh_component.set_collision_profile_name("BlockAll")
    a.static_mesh_component.set_editor_property("visible", False)
    a.static_mesh_component.set_editor_property("hidden_in_game", True)
    a.set_actor_hidden_in_game(True)
    a.tags = ["FieldCollision"]
    eas_root = [x for x in eas.get_all_level_actors() if x.get_actor_label() == "Floor"]
    if eas_root:
        a.attach_to_actor(eas_root[0], "", unreal.AttachmentRule.KEEP_WORLD,
                          unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
    return a


def run():
    parts = field_parts()
    mesh_mode = {}
    counts = {"skip": 0, "hull": 0, "complex": 0, "floor": 0}
    floor_top_cm = None
    for a in parts:
        mode = classify(a)
        counts[mode] += 1
        comp = a.static_mesh_component
        if mode in ("skip", "floor"):
            comp.set_collision_profile_name("NoCollision")
            if mode == "floor":
                o, e = a.get_actor_bounds(False)
                floor_top_cm = o.z + e.z if floor_top_cm is None else max(floor_top_cm, o.z + e.z)
            continue
        comp.set_collision_profile_name("BlockAll")
        mesh = comp.static_mesh
        # A mesh shared by several parts takes the strongest mode any of them needs.
        prev = mesh_mode.get(mesh)
        if prev != "complex":
            mesh_mode[mesh] = mode

    with unreal.ScopedSlowTask(len(mesh_mode), "Generating field collision") as task:
        task.make_dialog(False)
        for mesh, mode in mesh_mode.items():
            task.enter_progress_frame(1)
            apply_mesh_collision(mesh, mode)

    make_floor_collider(floor_top_cm if floor_top_cm is not None else 0.0)
    hull_meshes = [m for m, md in mesh_mode.items() if md == "hull"]
    complex_meshes = [m for m, md in mesh_mode.items() if md == "complex"]
    return {"parts": len(parts), "by_mode": counts, "floor_top_cm": floor_top_cm,
            "hull_meshes": len(hull_meshes),
            "hull_meshes_missing_hull": [m.get_name() for m in hull_meshes if smes.get_convex_collision_count(m) < 1],
            "complex_meshes": len(complex_meshes),
            "complex_lod0_verts": sum(unreal.EditorStaticMeshLibrary.get_number_verts(m, 0) for m in complex_meshes)}
