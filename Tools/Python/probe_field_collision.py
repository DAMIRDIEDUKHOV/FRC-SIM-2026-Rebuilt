"""Collision probes for the REBUILT field (re-runnable, editor world).

Each probe traces or sweeps against the field and reports PASS or FAIL with
the measured numbers. All positions are WPILib field meters (x toward red,
y left of blue DS); conversion matches FFieldCoordinates
(UE = x*100, -y*100, z*100).
"""
import unreal

ROBOT_HALF = 0.45   # 0.9 m square footprint (frame + bumpers), worst-case legal size

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors = {a.get_actor_label(): a for a in eas.get_all_level_actors()}


def ue(x, y, z):
    return unreal.Vector(x * 100.0, -y * 100.0, z * 100.0)


def fm(v):
    return (round(v.x / 100.0, 3), round(-v.y / 100.0, 3), round(v.z / 100.0, 3))


def owner_label(hit_actor):
    a = hit_actor
    while a and a.get_attach_parent_actor() and not any(str(t).startswith("FieldElement.") for t in a.tags):
        a = a.get_attach_parent_actor()
    return a.get_actor_label() if a else None


def unpack(hit):
    if hit is None:
        return None
    t = hit.to_tuple()
    blocking, loc, impact, actor = t[0], t[4], t[5], t[9]
    if not blocking:
        return None
    return {"loc": fm(loc), "impact": fm(impact), "actor": owner_label(actor),
            "part": actor.get_actor_label() if actor else None}


def line(a, b):
    return unpack(unreal.SystemLibrary.line_trace_single(
        world, ue(*a), ue(*b), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [],
        unreal.DrawDebugTrace.NONE, True))


def sweep_box(a, b, half_xy, height):
    """Robot-like box, bottom 1 cm above carpet, moving from a to b (x, y)."""
    zc = 0.01 + height / 2.0
    half = unreal.Vector(half_xy * 100.0, half_xy * 100.0, height * 50.0)
    return unpack(unreal.SystemLibrary.box_trace_single(
        world, ue(a[0], a[1], zc), ue(b[0], b[1], zc), half, unreal.Rotator(0, 0, 0),
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True))


def bounds_m(label):
    mn, mx, stack = [1e18] * 3, [-1e18] * 3, [actors[label]]
    while stack:
        a = stack.pop()
        stack += a.get_attached_actors()
        if isinstance(a, unreal.StaticMeshActor):
            o, e = a.get_actor_bounds(False)
            for i, (c, w) in enumerate(((o.x, e.x), (o.y, e.y), (o.z, e.z))):
                mn[i], mx[i] = min(mn[i], c - w), max(mx[i], c + w)
    return {"xmin": mn[0] / 100, "xmax": mx[0] / 100, "ymin": -mx[1] / 100, "ymax": -mn[1] / 100,
            "zmax": mx[2] / 100}


def run():
    R = []

    def check(name, ok, detail):
        R.append({"probe": name, "result": "PASS" if ok else "FAIL", "detail": detail})

    # 1. Open carpet: surface at z ~ 0.
    h = line((2.0, 2.0, 2.0), (2.0, 2.0, -1.0))
    check("carpet surface", bool(h) and abs(h["impact"][2]) < 0.01, h)

    # 2. BUMP height profile along x through its centre (should ramp 0 -> 0.165 -> 0).
    b = bounds_m("Bump_Blue_TableSide")
    yc = (b["ymin"] + b["ymax"]) / 2
    prof = []
    x = b["xmin"] - 0.05
    while x <= b["xmax"] + 0.05:
        hh = line((x, yc, 1.0), (x, yc, -1.0))
        prof.append((round(x, 2), hh["impact"][2] if hh else None))
        x += 0.1
    top = max(p[1] or 0 for p in prof)
    ramps = [p[1] for p in prof if p[1] is not None and 0.02 < p[1] < top - 0.02]
    check("bump profile", abs(top - 0.165) < 0.01 and len(ramps) >= 2,
          {"top_m": top, "profile_x_z": prof})

    # 3. TRENCH clearance: a 0.50 m tall robot drives under, a 0.60 m tall one is stopped.
    for tl in ("Trench_Blue_TableSide", "Trench_Blue_FarSide", "Trench_Red_TableSide", "Trench_Red_FarSide"):
        t = bounds_m(tl)
        ty = (t["ymin"] + t["ymax"]) / 2
        a, c = (t["xmin"] - 1.0, ty), (t["xmax"] + 1.0, ty)
        low = sweep_box(a, c, 0.30, 0.50)
        tall = sweep_box(a, c, 0.30, 0.60)
        check(f"{tl} 0.50 m robot passes", low is None, low)
        check(f"{tl} 0.60 m robot blocked", tall is not None and tl in (tall["actor"] or ""), tall)

    # 4. Guardrails: robot sweeping toward each side stops at the rail (y = 0 / 8.069).
    far = sweep_box((3.0, 4.0), (3.0, 9.5), ROBOT_HALF, 0.3)
    near = sweep_box((3.0, 4.0), (3.0, -1.5), ROBOT_HALF, 0.3)
    check("far guardrail stops robot", bool(far) and 7.9 < far["loc"][1] + ROBOT_HALF < 8.2, far)
    check("table guardrail stops robot", bool(near) and -0.1 < near["loc"][1] - ROBOT_HALF < 0.15, near)

    # 5. Alliance walls: robot driving toward each wall stops near x = 0 / 16.541.
    blue = sweep_box((3.0, 7.3), (-1.5, 7.3), ROBOT_HALF, 0.3)
    red = sweep_box((13.5, 0.8), (18.0, 0.8), ROBOT_HALF, 0.3)
    check("blue alliance wall stops robot", bool(blue) and blue["loc"][0] - ROBOT_HALF < 0.3, blue)
    check("red alliance wall stops robot", bool(red) and red["loc"][0] + ROBOT_HALF > 16.2, red)

    # 6. HUB: robot is stopped by its walls; a ball dropped into the top opening goes inside.
    hb = bounds_m("Hub_Blue")
    hub = sweep_box((2.6, 4.04), (6.0, 4.04), ROBOT_HALF, 0.3)
    check("hub wall stops robot", bool(hub) and hub["actor"] == "Hub_Blue", hub)
    hc = ((hb["xmin"] + hb["xmax"]) / 2, (hb["ymin"] + hb["ymax"]) / 2)
    drop = unpack(unreal.SystemLibrary.sphere_trace_single(
        world, ue(hc[0], hc[1], 3.5), ue(hc[0], hc[1], 0.0), 7.5, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,
        True, [], unreal.DrawDebugTrace.NONE, True))
    check("ball falls into hub opening (below 1.27 m rim)", bool(drop) and drop["loc"][2] < 1.27, drop)

    # 7. TOWER rungs: a horizontal line at rung height hits the tower.
    tw = bounds_m("Tower_Blue")
    rung = line((3.0, (tw["ymin"] + tw["ymax"]) / 2, 1.143), (-0.5, (tw["ymin"] + tw["ymax"]) / 2, 1.143))
    check("tower rung/upright blocks at rung height", bool(rung) and rung["actor"] == "Tower_Blue", rung)

    passed = sum(r["result"] == "PASS" for r in R)
    return {"passed": f"{passed}/{len(R)}", "probes": R}
