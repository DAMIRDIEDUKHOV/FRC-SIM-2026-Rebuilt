"""Indoor arena lighting for L_Field (re-runnable).

Replaces the outdoor sun/atmosphere with:
  * a grid of overhead soft panels (RectLights) at truss height, 5000 K
  * a SkyLight using a neutral grey cubemap, as fill from the arena surroundings
  * an unbound PostProcessVolume with fixed exposure, so brightness doesn't
    change between top-down, driver-station and close-up cameras.
Physical units: light flux in lumens, exposure in EV100. See Docs/FieldMaterials.md.
"""
import unreal

GRID_X = (-1.6, 2.07, 6.20, 10.34, 14.47, 18.14)   # field meters; outer rows light the driver stations
GRID_Y = (1.6, 4.035, 6.47)
HEIGHT_M = 10.0
PANEL_CM = 250.0
LUMENS_PER_PANEL = 100000.0   # 18 panels (12 over the field, 6 over the driver stations) at 10 m -> ~1300 lux on the carpet
TEMPERATURE_K = 5000.0
SKY_INTENSITY = 1.0
EXPOSURE_EV100 = 9.2          # ~ log2(1300 lux / 2.5): grey carpet reads as grey, whites not clipped

FOLDER = "Lighting"
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def ue(x, y, z):
    return unreal.Vector(x * 100.0, -y * 100.0, z * 100.0)


def remove(pred):
    n = 0
    for a in eas.get_all_level_actors():
        if pred(a):
            a.destroy_actor()
            n += 1
    return n


def run():
    removed = remove(lambda a: isinstance(a, (unreal.DirectionalLight, unreal.SkyAtmosphere))
                     or a.get_actor_label().startswith("ArenaLight_")
                     or a.get_actor_label() == "ArenaExposure")

    lights = []
    for ix, x in enumerate(GRID_X):
        for iy, y in enumerate(GRID_Y):
            a = eas.spawn_actor_from_class(unreal.RectLight, ue(x, y, HEIGHT_M), unreal.Rotator(0, -90, 0))
            a.set_actor_label("ArenaLight_%d_%d" % (ix, iy))
            a.set_folder_path(FOLDER)
            c = a.rect_light_component
            c.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
            c.set_editor_property("intensity", LUMENS_PER_PANEL)
            c.set_editor_property("source_width", PANEL_CM)
            c.set_editor_property("source_height", PANEL_CM)
            c.set_editor_property("barn_door_angle", 88.0)
            c.set_editor_property("attenuation_radius", 4000.0)
            c.set_editor_property("use_temperature", True)
            c.set_editor_property("temperature", TEMPERATURE_K)
            c.set_editor_property("cast_shadows", True)
            c.set_mobility(unreal.ComponentMobility.MOVABLE)
            lights.append(a.get_actor_label())

    sky = [a for a in eas.get_all_level_actors() if isinstance(a, unreal.SkyLight)]
    sky = sky[0] if sky else eas.spawn_actor_from_class(unreal.SkyLight, ue(8.27, 4.035, 5.0))
    sky.set_actor_label("ArenaFill_SkyLight")
    sky.set_folder_path(FOLDER)
    sc = sky.light_component
    sc.set_editor_property("real_time_capture", False)
    sc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    sc.set_editor_property("cubemap", unreal.load_asset("/Engine/EngineResources/GrayTextureCube"))
    sc.set_editor_property("intensity", SKY_INTENSITY)
    sc.recapture_sky()

    ppv = eas.spawn_actor_from_class(unreal.PostProcessVolume, ue(8.27, 4.035, 1.0))
    ppv.set_actor_label("ArenaExposure")
    ppv.set_folder_path(FOLDER)
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")
    for k, v in (("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM),
                 ("auto_exposure_min_brightness", EXPOSURE_EV100),
                 ("auto_exposure_max_brightness", EXPOSURE_EV100),
                 ("auto_exposure_bias", 0.0)):
        s.set_editor_property("override_" + k, True)
        s.set_editor_property(k, v)
    ppv.set_editor_property("settings", s)

    return {"removed": removed, "panels": len(lights), "sky": sky.get_actor_label(), "exposure_ev100": EXPOSURE_EV100}
