"""Organize the imported REBUILT field into a clean, named hierarchy.

Run this inside the Unreal Editor with /Game/Maps/L_Field open, after
import_field_gltf.py and the orientation step. It's safe to re-run: actors
already organized (those carrying a "CAD.<original label>" tag) are reused.

Naming (WPILib field frame: blue alliance wall at x = 0, +y to the left of
the blue driver station):
  Alliance  Blue when x < 8.27 m, Red otherwise.
  Side      "TableSide" for y < 4.035 m (the side the scoring table stands on),
            "FarSide" otherwise. These are field-fixed, so they mean the same
            thing for both alliances.

Every element gets actor tags that later code (C++ FieldElementComponent,
rules, AI) can query:
  FieldElement.<Type>, Alliance.<Blue|Red|None>, Side.<...>, CAD.<original label>.
"""
import re
import unreal

FIELD_CENTER_X = 8.27   # m
FIELD_CENTER_Y = 4.035  # m

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def all_actors():
    return eas.get_all_level_actors()


def descendants(a):
    out, st = [], [a]
    while st:
        x = st.pop()
        ch = x.get_attached_actors()
        out += ch
        st += ch
    return out


def wpilib_center(a):
    """Bounds center of an actor and its children, in WPILib meters."""
    mn, mx = [1e18] * 3, [-1e18] * 3
    for s in [a] + descendants(a):
        if isinstance(s, unreal.StaticMeshActor):
            o, e = s.get_actor_bounds(False)
            for i, (c, x) in enumerate(((o.x, e.x), (o.y, e.y), (o.z, e.z))):
                mn[i] = min(mn[i], c - x)
                mx[i] = max(mx[i], c + x)
    cx = (mn[0] + mx[0]) / 200.0
    cy = -(mn[1] + mx[1]) / 200.0
    return cx, cy


def alliance_of(a):
    return "Blue" if wpilib_center(a)[0] < FIELD_CENTER_X else "Red"


def side_of(a):
    return "TableSide" if wpilib_center(a)[1] < FIELD_CENTER_Y else "FarSide"


def original_label(a):
    for t in a.tags:
        s = str(t)
        if s.startswith("CAD."):
            return s[4:]
    return a.get_actor_label()


def tag(a, element, alliance="None", side=None):
    orig = original_label(a)
    tags = [unreal.Name("FieldElement." + element), unreal.Name("Alliance." + alliance),
            unreal.Name("CAD." + orig)]
    if side:
        tags.append(unreal.Name("Side." + side))
    a.tags = tags


def attach_keep_world(child, parent):
    child.attach_to_actor(parent, "", unreal.AttachmentRule.KEEP_WORLD,
                          unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)


def get_group(field, name):
    for c in field.get_attached_actors():
        if c.get_actor_label() == name and "FieldGroup" in [str(t) for t in c.tags]:
            c.root_component.set_mobility(unreal.ComponentMobility.STATIC)
            return c
    g = eas.spawn_actor_from_class(unreal.Actor, field.get_actor_location(), field.get_actor_rotation())
    g.set_actor_label(name)
    g.tags = [unreal.Name("FieldGroup")]
    # Static field parts can't attach to a movable parent.
    g.root_component.set_mobility(unreal.ComponentMobility.STATIC)
    attach_keep_world(g, field)
    return g


def run():
    root = [a for a in all_actors() if a.get_actor_label() == "FieldCAD_Root"][0]
    field = root.get_attached_actors()[0]
    field.set_actor_label("REBUILT_Field")

    groups = {n: get_group(field, n) for n in
              ["Floor", "Perimeter", "Hubs", "Bumps", "Trenches", "Towers", "Outposts", "Depots"]}

    # Gather candidates from the field root and the groups (re-run safety).
    candidates = []
    for parent in [field] + list(groups.values()):
        candidates += [c for c in parent.get_attached_actors() if "FieldGroup" not in [str(t) for t in c.tags]]

    report = []
    for a in candidates:
        orig = original_label(a)
        if "Hub_<" in orig or orig.startswith("GE-26300"):
            al = alliance_of(a); tag(a, "Hub", al); a.set_actor_label("Hub_" + al)
            attach_keep_world(a, groups["Hubs"])
        elif orig.startswith("GE-26100"):
            al, sd = alliance_of(a), side_of(a); tag(a, "Bump", al, sd); a.set_actor_label("Bump_%s_%s" % (al, sd))
            attach_keep_world(a, groups["Bumps"])
        elif orig.startswith("GE-26200"):
            # One assembly holds two physical trenches (fixed + hinged), one on each side.
            for part in list(a.get_attached_actors()):
                al, sd = alliance_of(part), side_of(part)
                tag(part, "Trench", al, sd)
                part.set_actor_label("Trench_%s_%s" % (al, sd))
                attach_keep_world(part, groups["Trenches"])
            if not a.get_attached_actors():
                eas.destroy_actor(a)
            continue
        elif orig.startswith("GE-26201") or orig.startswith("GE-26202"):
            al, sd = alliance_of(a), side_of(a); tag(a, "Trench", al, sd); a.set_actor_label("Trench_%s_%s" % (al, sd))
            attach_keep_world(a, groups["Trenches"])
        elif orig.startswith("GE-26500"):
            al = alliance_of(a); tag(a, "Tower", al); a.set_actor_label("Tower_" + al)
            attach_keep_world(a, groups["Towers"])
        elif orig.startswith("GE-26000"):
            al = alliance_of(a); tag(a, "Outpost", al); a.set_actor_label("Outpost_" + al)
            attach_keep_world(a, groups["Outposts"])
        elif orig.startswith("GE-26600"):
            al = alliance_of(a); tag(a, "Depot", al); a.set_actor_label("Depot_" + al)
            attach_keep_world(a, groups["Depots"])
        elif orig.startswith("FE-2026-02"):
            tag(a, "Perimeter"); a.set_actor_label("WeldedPerimeter")
            attach_keep_world(a, groups["Perimeter"])
            organize_perimeter(a)
        elif "Playing_Field_Carpet" in orig:
            sd = side_of(a); tag(a, "Carpet", "None", sd); a.set_actor_label("Carpet_" + sd)
            attach_keep_world(a, groups["Floor"])
        elif "Tape" in orig:
            tag(a, "Marking"); a.set_actor_label(tape_name(a, orig))
            attach_keep_world(a, groups["Floor"])
        else:
            report.append("unclassified: " + orig)

    rename_apriltags()
    return report


def organize_perimeter(perim):
    ds = []
    for c in perim.get_attached_actors():
        orig = original_label(c)
        if orig.startswith("Driver_Station_<") or orig.startswith("Driver Station"):
            ds.append(c)
        elif "Configurable_Guardrail" in orig:
            sd = side_of(c); tag(c, "Guardrail", "None", sd); c.set_actor_label("Guardrail_" + sd)
    # Driver stations: three per alliance, named by position along the wall.
    for al in ("Blue", "Red"):
        mine = sorted([d for d in ds if alliance_of(d) == al], key=lambda d: wpilib_center(d)[1])
        for d, pos in zip(mine, ("TableSide", "Center", "FarSide")):
            tag(d, "DriverStation", al, pos)
            d.set_actor_label("DriverStation_%s_%s" % (al, pos))


def tape_name(a, orig):
    color = next((c for c in ("Red", "Blue", "White", "Black") if c in orig), "")
    if "Seaming" in orig:
        return "CarpetSeam_Center"
    if color == "Black":
        return "Tape_Black_CarpetSeam"
    if "317" in orig or "316" in orig:
        x = wpilib_center(a)[0]
        if abs(x - FIELD_CENTER_X) < 0.2:
            return "Tape_White_CenterLine"
        return "Tape_%s_AllianceZoneLine" % color
    al = alliance_of(a)
    if color in ("Red", "Blue"):
        return "Tape_%s_%s" % (color, side_of(a))
    return "Tape_%s_%s_%s" % (color, al, side_of(a))


def rename_apriltags():
    for a in all_actors():
        if isinstance(a, unreal.StaticMeshActor):
            continue
        orig = original_label(a)
        m = re.match(r"FE-00083-ID(\d+)", orig)
        if m:
            tid = int(m.group(1))
            al = alliance_of(a)
            tag(a, "AprilTag", al)
            a.tags = list(a.tags) + [unreal.Name("AprilTagID.%d" % tid)]
            a.set_actor_label("AprilTag_ID%02d" % tid)


if __name__ == "__main__":
    print(run())
