# FRC REBUILT 2026 Simulator (Unreal Engine 5.9)

A 3D robot and field simulator for the FRC 2026 REBUILT game.

| Version | Scope | Status |
|---|---|---|
| Phase 0 | Project foundation, CAD import pipeline, conventions | In progress |
| V1 | Field reconstruction | Not started |
| V2 | Robot CAD, mechanisms, controls | — |
| V3 | Physics, FUEL, shooting | — |
| V4 | Official match system and rules | — |
| V5 | Seven-PC LAN, recording, replay | — |

## Setup
1. Install Unreal Engine 5.9 and Git LFS (`git lfs install`).
2. Clone the repo, then right-click `FRSimRebuilt2026.uproject` → *Generate Visual Studio project files*.
3. Open `FRSimRebuilt2026.uproject`. Accept the prompt to build the modules.

## Layout
- `Source/`: C++ simulation code (core logic).
- `Content/`: Unreal assets.
- `CAD/Source/`: the original Onshape exports. Read-only.
- `Docs/`: architecture, conventions, and milestone reports.
