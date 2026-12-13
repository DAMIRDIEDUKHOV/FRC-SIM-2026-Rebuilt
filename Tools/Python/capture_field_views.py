"""Render fixed review views of the field to PNG (offscreen, editor world).

Usage from editor Python (async, via the MCP Python tool):
    import capture_field_views as cfv
    await cfv.capture_all(call_tool, "before")   # files: Saved/FieldViews/<tag>_<view>.png

Views are defined in WPILib field meters (x toward red, y left of blue DS).
"""
import os
import base64
import shutil
import unreal

OUT_DIR = os.path.join(unreal.Paths.project_saved_dir(), "FieldViews")


def ue(x, y, z):
    return unreal.Vector(x * 100.0, -y * 100.0, z * 100.0)


def look(eye, target, fov=70.0):
    e, t = ue(*eye), ue(*target)
    r = unreal.MathLibrary.find_look_at_rotation(e, t)
    return {"location": {"x": e.x, "y": e.y, "z": e.z},
            "rotation": {"pitch": r.pitch, "yaw": r.yaw, "roll": 0.0},
            "projectionMode": "Perspective", "fOV": fov}


def tag_view(tag_id, dist=1.0, side_cm=0.0, up_cm=0.0):
    """Camera square-on to an AprilTag, on its open (printed) side.

    The printed side is the one with the most free space in front of it along the
    tag normal (the mounting structure is directly behind the tag). side_cm/up_cm shift
    the eye along the tag plane (still looking at the tag centre) to see past frame bars."""
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = unreal.EditorLevelLibrary.get_editor_world()
    tag = [a for a in eas.get_all_level_actors() if a.get_actor_label() == "AprilTag_ID%02d" % tag_id][0]
    parts, mn, mx, stack = [], [1e18] * 3, [-1e18] * 3, [tag]
    while stack:
        a = stack.pop()
        stack += a.get_attached_actors()
        parts.append(a)
        if isinstance(a, unreal.StaticMeshActor):
            o, e = a.get_actor_bounds(False)
            for i, (c, w) in enumerate(((o.x, e.x), (o.y, e.y), (o.z, e.z))):
                mn[i], mx[i] = min(mn[i], c - w), max(mx[i], c + w)
    centre = unreal.Vector(*[(mn[i] + mx[i]) / 2.0 for i in range(3)])
    size = [(mx[i] - mn[i]) for i in range(3)]
    axis = unreal.Vector(1, 0, 0) if size[0] < size[1] else unreal.Vector(0, 1, 0)
    free = {}
    for sign in (1.0, -1.0):          # pick the side with the most open space in front of the tag
        end = centre + axis * (sign * 250.0)
        hit = unreal.SystemLibrary.line_trace_single(
            world, centre, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, parts,
            unreal.DrawDebugTrace.NONE, True)
        t = hit.to_tuple() if hit is not None else None
        free[sign] = t[3] if t and t[0] else 1e9
    best = max(free, key=free.get)
    lateral = unreal.Vector(0, 1, 0) if axis.x else unreal.Vector(1, 0, 0)
    eye = centre + axis * (best * dist * 100.0) + lateral * side_cm + unreal.Vector(0, 0, up_cm)
    r = unreal.MathLibrary.find_look_at_rotation(eye, centre)
    return {"location": {"x": eye.x, "y": eye.y, "z": eye.z},
            "rotation": {"pitch": r.pitch, "yaw": r.yaw, "roll": 0.0},
            "projectionMode": "Perspective", "fOV": 40.0}


def views():
    return {
        "top": {"location": {"x": 827.05, "y": -403.45, "z": 4000.0},
                "rotation": {"pitch": -90.0, "yaw": 0.0, "roll": 0.0},
                "projectionMode": "Orthographic", "orthoWidth": 1900.0},
        "iso": look((-2.5, -2.5, 7.0), (8.27, 4.035, 0.0), fov=75.0),
        "hub_blue": look((2.4, 1.6, 2.4), (4.78, 4.04, 0.9), fov=60.0),
        "blue_ds": look((-1.2, 5.6, 1.8), (8.27, 4.035, 0.5), fov=80.0),
        "apriltag_26": tag_view(26),
    }


def save_image(img, dst):
    """The Capture tool returns the image as base64 PNG in img["data"]."""
    data = img["data"]
    with open(dst, "wb") as f:
        f.write(base64.b64decode(data) if isinstance(data, str) else bytes(data))
    return dst


async def capture_all(call_tool, tag, width=1600, height=900):
    os.makedirs(OUT_DIR, exist_ok=True)
    world = {"refPath": unreal.EditorLevelLibrary.get_editor_world().get_path_name()}
    out = {}
    for name, cam in views().items():
        res = await call_tool("SceneCaptureToolset.SceneCaptureToolset.Capture", world=world, camera=cam, mode="Lit",
                              options={"width": width, "height": height, "screenPercentage": 1.0,
                                       "visualizationSubMode": ""})
        out[name] = save_image(res["image"], os.path.join(OUT_DIR, "%s_%s.png" % (tag, name)))
    return out


async def capture_viewport_all(call_tool, tag, names=None):
    """Real editor-viewport screenshots (applies exposure and post-process, unlike the offscreen
    Capture). The viewport camera is restored afterwards. The top view becomes a high perspective view."""
    os.makedirs(OUT_DIR, exist_ok=True)
    out = {}
    for name, cam in views().items():
        if names and name not in names:
            continue
        if cam["projectionMode"] == "Orthographic":
            cam = look((8.27, 4.0, 19.0), (8.27, 4.035, 0.0))
        xf = {"translation": cam["location"], "rotation": cam["rotation"], "scale3D": {"x": 1, "y": 1, "z": 1}}
        res = await call_tool("SceneCaptureToolset.SceneCaptureToolset.CaptureEditorViewport",
                              captureTransform=xf, bShowUI=False)
        img = res["image"]
        try:
            out[name] = save_image(img, os.path.join(OUT_DIR, "%s_%s.png" % (tag, name)))
        except Exception as ex:   # noqa: BLE001 - report what came back instead
            out[name] = "no data: %s / %s" % (ex, str(img)[:200])
    return out
