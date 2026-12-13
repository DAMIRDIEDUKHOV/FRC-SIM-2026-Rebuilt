# Coordinate systems and units

## Engineering frame (used by all simulation code)
**WPILib field coordinates**: meters, right-handed, Z up. These are the coordinates teams already use in robot code (PathPlanner, AprilTag layouts and so on).

| Axis | Meaning |
|---|---|
| Origin | The blue alliance wall, at the right-hand corner as seen from the blue driver stations. This is the scoring-table guardrail. |
| +X | Toward the red alliance wall. The field runs 0 → 16.541 m. |
| +Y | To the left of a blue driver, toward the far guardrail. The field runs 0 → 8.069 m. |
| +Z | Up, from the carpet surface. |
| Heading | Radians, counter-clockwise-positive from +X. |

Mass is in kg, time in s, angles in rad, and velocity in m/s.

## Unreal frame
Unreal is centimeters, **left-handed**, Z up. The conversion lives in `Source/FRSimRebuilt2026/Core/FieldCoordinates.h` and nowhere else:

```
UE position (cm) = ( X·100, −Y·100, Z·100 )
UE velocity      = ( Vx·100, −Vy·100, Vz·100 )
UE yaw (deg)     = −heading (rad → deg)
```

So the field occupies UE X 0 → 1654.1 and UE Y 0 → −806.9, and its center is UE (827.05, −403.45, 0). Blueprints use `UFieldCoordinatesLibrary` (Field Meters To Unreal, Unreal To Field Meters, and so on).

Tests: `FRSim.Core.FieldCoordinates.*` (Session Frontend → Automation).

## Field CAD frame
The Onshape field CAD has its origin at the field center, X along the length, and **blue at +X**. Its glTF export is Z-up in meters, which Interchange mistakes for Y-up. The import is corrected by the transform on `FieldCAD_Root`: rotation (roll −90°, yaw 180°), location (827, −403.5, 0) cm. In effect:

```
field = ( −Xcad + 8.27,  −Ycad + 4.035,  Zcad )   [meters]
```

This is a proper rotation (no mirror). It was verified by DEPOT faces at x = 0.000 / 16.541 and by blue-numbered AprilTags (17–32) at the low-x end.

## Field-fixed naming
- **Alliance:** Blue when x < 8.27 m, Red otherwise.
- **Side:** `TableSide` when y < 4.035 m, `FarSide` otherwise, and `Center` for the middle driver station. These don't change with the viewer's alliance.

## Robot frame (V2, preview)
Robot coordinates will follow the same convention: origin at the frame center on the floor, +X forward (configurable to the intake side), +Y left, +Z up, meters.
