# Field viewer cameras (V1 step 5)

The code is in `Source/FRSimRebuilt2026/Camera/`. `AFieldViewerGameMode` is the project default (`Config/DefaultEngine.ini`). It spawns `AFieldCameraPawn` with `AFieldCameraHUD`. The level doesn't need a PlayerStart; the pawn places its own camera.

| Key | Mode | Controls |
|---|---|---|
| 1 | Free fly (starts where the current view is) | WASD move, Q/E down/up, mouse look, wheel = speed (0.25–30 m/s), Shift ×3 |
| 2 | Top-down, **orthographic**: blue wall left, red right, scoring table at the bottom | WASD pan, wheel zoom (2–40 m wide) |
| 3 | Isometric 3/4 view from the blue / scoring-table corner (pitch −35.26°, FOV 30°), whole field framed | mouse orbit, wheel zoom, WASD pan |
| 4 | Blue driver station eye view (1.70 m eye height, 0.55 m behind the station). **Press again** to cycle Center → FarSide → TableSide | mouse turns the head (±100°/±60°), wheel zooms |
| 5 | Red driver station, same as 4 | same |
| 6 | Focus/orbit a field element. **Press again** for the next one (HUBs, TOWERs, OUTPOSTs, DEPOTs, TRENCHes, BUMPs) | mouse orbit, wheel zoom, WASD pan |
| F | Focus the element under the center crosshair (trace → `UFieldSubsystem::FindElementForActor`) | |
| H | Hide/show the overlay | |

## How it works
- **Blends:** every mode change blends from the current view to the new mode's live target pose over `BlendDuration` (0.6 s), using a smoothstep ease.
  - Location lerps, rotation slerps along the shortest path, FOV lerps.
  - The blend itself always runs in perspective. Top-down switches to orthographic only at the end, and its perspective FOV during the blend frames the same width, so the switch barely shows.
- **Framing:** framing comes from `FFieldCameraMath` (pure functions). Driver station poses use the real station footprints from the field registry. Focus distance fits the element's bounding sphere in the current viewport aspect.
- **Input:** Enhanced Input. The actions and mapping context are built in code, so no hand-made assets are needed. Designers can override this with `InputMapping` and the action properties.
- **Overlay:** the HUD shows the camera position in **field meters (WPILib frame)** and the heading, so it doubles as a live check of the coordinate conversion. For example, the blue driver view should show x ≈ −0.9 m, heading 0°; red should show heading 180°.

## Registry fix in this step
The registry measured element bounds with `GetActorBounds(..., bIncludeFromChildActors)`. That only covers child-actor *components*, not the attached CAD part actors, so element sizes were wrong. `UFieldSubsystem` now takes the union of the bounds of every attached actor's visible primitives (hidden-in-game actors such as `FloorCollision` are left out). It also has `FindElementForActor`, which walks up the attach chain from any CAD part to its element.

## Tests
`FRSim.Camera.*` (5 tests):
- TopDown: orientation, centering, ortho width = perspective width.
- Isometric: aimed at the center, all 4 corners inside a 16:9 view.
- DriverStation: eye behind the station, height, heading 0 for blue / 180 for red.
- FocusFit.
- Blend: ease monotonic, exact endpoints, ortho only at the end, shortest-path yaw.

Together with the earlier tests: **9/9 pass**.
