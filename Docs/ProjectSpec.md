# FRC REBUILT 2026 Simulator: project specification

This is a condensed but complete copy of the project brief the team lead gave on 2026-12-13. It's the **source of truth for scope**: every requirement is kept, only the repeated prose has been trimmed. Progress is tracked in [Progress.md](Progress.md).

**Sources**
- Field CAD (Onshape): https://cad.onshape.com/documents/8a691e28680da30504859fce/w/c6aa636fb23edb3f1e272fb1/e/f4e47c668796f504844c94a0
- Robot CAD (Onshape): https://cad.onshape.com/documents/9e1bfce6332afd190c7928c1/w/29dfac631518d3775ec2e401/e/71da14d17150d8d79ec896dc
- Game Manual (TU22 as linked; check later Team Updates): https://firstfrc.blob.core.windows.net/frc2026/Manual/2026GameManual.pdf

CAD is the geometry reference. The manual is the reference for field specs, gameplay and scoring.

**Uses:** driver practice, robot engineering and mechanism testing, robot physics, FUEL physics, auto and teleop practice, scoring, multiplayer, recording and replay, strategy analysis.

**Process:** five versions, each functional and tested before the next begins.

---

## Phase 0: foundation
- Inspect the existing install and project: UE version, structure, plugins, rendering, physics, input, levels, assets. Don't reinstall or recreate it.
- Pick built-in systems where practical: Chaos, Enhanced Input, Datasmith/CAD importers, UE replication, and Sequencer or custom recording. No unnecessary plugins.
- Modular architecture that keeps these separate: field, robot, robot components, robot physics, FUEL physics, game rules, match management, input, networking, recording, UI, config. Physics and gameplay must not depend on UI.
- Consistent coordinate system with meters as the engineering unit. Document the Unreal conversions. Consistent field and robot origins and axes. All CAD on the same reference.
- Folders: Assets/{Field, Robots, RobotComponents, Fuel, Materials, Animations}, Blueprints/{Field, Robot, Mechanisms, Physics, GameRules, Networking, UI}, Data/{Field, Robot, Rules, Simulation}. Reusable components, no giant Blueprint. Document each component's responsibility.
- **Done when:** the install works, the project opens without errors, the architecture is in place, the CAD import workflow is tested, physics and coordinate conventions are documented, and no unnecessary default assets remain in the field level.

## V1: complete 3D field reconstruction (field only: no robots, FUEL, scoring or gameplay)
1. **Remove the default landscape** completely, with its materials, terrain and demo objects. Keep the project settings and required lighting. Don't place the field over the landscape.
2. **Import the field CAD.** Inspect it first: assembly, parts, names, transforms, dimensions, materials, repeated, duplicate and missing parts. Reliable export/import workflow: export assemblies separately where possible, keep names, positions, hierarchy, exact dimensions and moving components. STEP or Parasolid as the intermediate if needed. **No arbitrary scaling.** Validate against the manual.
3. **Component organization** (not one mesh):
   - Main: carpet, perimeter, guardrails, markings, center line, alliance zones, neutral zone, starting lines.
   - Structures: 2 HUBs, 4 BUMPs, 4 TRENCHes, 2 TOWERs, 2 DEPOTs, 2 OUTPOSTs, alliance walls, driver stations, human player areas, chutes.
   - Also: AprilTags, HUB exits, tower rungs and uprights, guardrail gates, supports, field electronics.
   - Each major structure gets its own hierarchy.
4. **Cleanup:** identify decorative, internal, duplicate, missing-surface, fastener, wrong-transform and broken parts. Simplify when needed. Never remove what's needed for robot or FUEL collision, dimensions, visibility or gameplay. Keep detailed geometry separate from collision geometry.
5. **Reference dimensions:** field ≈ 16.54 × 8.07 m. BUMP ≈ 1.854 W × 1.128 D × 0.165 H. TRENCH ≈ 1.668 W × 1.194 D × 1.022 H. HUB footprint ≈ 1.194². TOWER height ≈ 1.988. These are for validation; the CAD and drawings are final.
6. **Collision** for carpet, guardrails, HUB, BUMP, TRENCH, TOWER, DEPOT, OUTPOST and alliance wall:
   - It must match the visible structures, and robots can't pass through solids.
   - Robots must be able to drive over BUMPs and under TRENCHes.
   - FUEL must interact with everything relevant.
   - No oversized invisible boxes. Prefer simplified collision.
7. **Materials and lighting:** carpet, blue, red and neutral markings, transparent guardrails, aluminum, HUB, tower, BUMP and TRENCH surfaces. Lighting and shadows. Recognizable from top-down, isometric, driver-station and free views.
8. **Cameras:** free, top-down, isometric, blue DS, red DS, and focus on a selected element. Smooth transitions.
- **Done when:** the landscape is gone, the field is complete at correct dimensions, structures are positioned correctly, the hierarchy is organized, collision works, materials and lighting work, cameras work, and the field can be explored without errors. Deliver a clean standalone field level, checked top-down and in 3D before V2.

## V2: robot CAD, construction and controls
- **Import the robot CAD.** Inspect the whole assembly; don't assume it imports cleanly. Identify: chassis, frame, bumpers, wheels, swerve modules, drive and steer motors, gearboxes, shafts, bearings, intake, its pivots and rollers, shooter, flywheels, hopper, belts, rollers, gates, feeder, turret, climber, hardware. **Write a CAD inspection report** classifying every component as required visual, required moving, required collision, decorative, unnecessary, or broken/incomplete.
- **Cleanup process:**
  - Disable individual parts or whole subassemblies, and remove decorative or duplicate parts.
  - Replace missing parts with simplified models, but only when needed for appearance or operation.
  - Generate collision independently of visuals, and preserve the positions of what remains.
  - A missing gear, bolt, shaft or bearing must never block the import.
- **Dev-only CAD inspection mode:** hide or show and select parts; inspect names, dimensions, local transforms and parents; find missing references and overlaps. Save the cleaned assembly as a separate version. **Never overwrite the source CAD.**
- **Keep the hierarchy** (not one mesh). For example: Robot → Chassis (Frame, Bumpers, Battery), Drivetrain (Module FL/FR/BL/BR), Intake (pivot, roller, gears), Hopper (structure, belts/rollers), Shooter (flywheel, housing, hood, turret), Climber (frame, winch, arms). Parent-child for every moving part, with correct pivots.
- **Robot coordinate system:** origin, forward/left/right, center, CG, and mechanism mounts. Independent of field pose. Forward is configurable by intake side. Every transform uses this system.
- **Drivetrain (swerve):**
  - 4 independent modules, each with wheel and steer rotation.
  - Drive and steer motor speeds, wheel diameter, gear ratio.
  - Velocity, angular velocity, acceleration, braking, traction.
  - Movement follows the actual drivetrain config.
  - Robot-relative and field-relative modes.
  - Live display of X, Y, heading, velocity and angular velocity.
- **Mechanism animation:** the real CAD parts animate, not a whole assembly moving as one block.
  - Intake: pivot, roller, gears, deploy and retract.
  - Shooter: flywheel, turret, hood, feeder, gate.
  - Hopper: belts, rollers, transport.
  - Climber: arms, winch, extend and retract, climb.
  - **Gear and linkage:** keep relative positions, rotation axes and ratios. Gears drive connected mechanisms; never animate them independently. Where the CAD connection is incomplete, add a configurable simplified linkage.
- **Component physics:** mass, local position, rotation, collision, parent, limits and constraints for every major mechanism. Mechanism position affects CG, weight distribution, collision and stability. Visual and physics representations are separate.
- **Keyboard and mouse:**
  - Defaults: WASD move, Q/E rotate, Space brake, Shift precision, plus custom intake, shooter, outtake and climb keys.
  - A settings page to reassign every action, with duplicate detection and conflict resolution, modifier combos, and per-binding or full reset.
  - Multiple profiles that can be renamed and switched. Changes take effect immediately.
  - No movement input while typing in text fields.
- **Controllers:**
  - Xbox, PS4 DualShock and PS5 DualSense, over USB and Bluetooth, through an abstraction layer (Enhanced Input plus a platform backend). Verify each one separately.
  - Settings page: connection status, name, axes, triggers, buttons, D-pad and errors.
  - Full remapping, stick inversion, deadband, sensitivity, trigger thresholds, profiles and vibration.
  - Keyboard and controller work at the same time.
- **Done when:**
  - CAD: imports, broken parts can be removed and missing ones replaced, the hierarchy is preserved, and dimensions are correct.
  - Driving: the robot moves with working drivetrain physics.
  - Mechanisms: the intake pivots and its gears animate, the flywheel rotates, and the other mechanisms animate.
  - Inputs: position is tracked, keyboard and remapping work, Xbox, PS4 and PS5 work, and robot- and field-relative modes work.
  - The robot is drivable on the V1 field.

## V3: physics and gameplay simulation
- **Physics architecture:** UE physics as the base, with a consistent update loop. Keep separate: robot, drivetrain, mechanism, FUEL, field collision, projectile, scoring detection. **Controlled timestep**, independent of frame rate.
- **Robot physics:**
  - Mass, inertia, CG, friction, traction, acceleration and deceleration, rotation, braking, collision response, all from the configured drivetrain.
  - Stability: weight distribution, mechanism position, CG, acceleration and rotation, BUMP and TRENCH interaction. Behavior changes when mechanisms extend.
- **FUEL:** 5.91 in (15 cm) diameter, 0.203–0.227 kg. Gravity, bounce, roll, friction, collisions, airborne flight, surface interactions.
- **Distribution:** 504 FUEL per match, staged in the depots, outpost chutes, robot preloads and the neutral zone. Official staging plus configurable practice staging, with a field reset.
- **Robot and FUEL interaction:**
  - Intake: physical collection, deploy, rollers, hopper transfer, capacity.
  - Hopper: storage, movement, feeding, capacity tracking.
  - Shooter: flywheel, launch, RPM, hood, turret aim, dumper chassis aim.
  - Feeder and gate: transfer, delays, open and close, reliability.
  - Outtake: physical release, direction, speed.
- **Hopper visualization:** a colored fill instead of individual balls, with the true count kept internally. It follows the hopper's capacity and geometry, rises on intake and falls on shooting. Balls become individual objects when launched or released.
- **Turret vs dumper:**
  - Turret: independent rotation, auto-aim whenever shooting, compensates for robot motion, computes the trajectory. 1 or 2 turrets, valid mounting positions, configurable accuracy.
  - Dumper: no turret settings. The chassis auto-rotates to the HUB, the shooter direction is fixed, it shoots in batches with capacity from the physical dimensions, and accuracy is configurable.
  - The UI stays simple: balls per second, accuracy, shooter type and presets. RPM, hood angle and aim are computed internally.
- **Field physics:**
  - BUMP: drive over it with wheel contact, ramp motion and possible traction loss.
  - TRENCH: drive under it with height and clearance checks, and detect collisions with the upper structure.
  - HUB: FUEL enters at the top, interacts with the walls, leaves through the outlets, and scoring sensors detect valid passage.
  - TOWER: contact, rung interaction and climbing physics, with climb state from position and contact.
  - DEPOT: staged FUEL that robots can collect.
  - OUTPOST: FUEL enters through the chute, is transported, and storage is simulated.
- **Projectiles:** initial velocity, angle, gravity, robot velocity, shooter orientation, collision, target opening, accuracy variation. Optional trajectory visualization. **Never award points just because the shooter fired**: a FUEL ball must physically complete the scoring interaction.
- **Done when:**
  - Robot: physics is realistic, the intake collects, hopper capacity works, the shooter launches, the feeder and gate work, and turret and dumper behave differently.
  - FUEL and field: FUEL interacts with the field, the BUMP, the TRENCH and the HUB.
  - Climbing is physical.
  - Scoring detection doesn't depend on animations.

## V4: official 2026 REBUILT game system
- Rule source is the manual (check Team Updates; the PDF is TU22). Don't invent rules.
- **State machine:** pre-match, robot placement, ready, AUTO, Transition Shift, Shifts 1–4, Endgame, complete, scoring assessment, reset.
- **Timing (2:40 total):** AUTO 20 s, Transition 10 s, Shifts 1–4 at 25 s each, Endgame 30 s. Official scoring-assessment delays. Not a generic countdown.
- **HUB activation:**
  - Both HUBs are active in AUTO, Transition and Endgame. In Shifts, only one is active, alternating based on the AUTO result; an AUTO tie uses the official FMS selection.
  - The display shows active and inactive lighting, transition warnings and scoreboard indicators.
- **Scoring:** FUEL, HUB activation, tower, AUTO and TELEOP points, Ranking Points, win and tie, Level 1/2/3 climb criteria, all from actual game conditions.
- **Rules engine** (separate, using the manual's rule IDs):
  - Covers boundaries, starting, alliance, AUTO, robot interaction, FUEL, scoring, climbing, penalties and disabling.
  - Outcomes: minor foul, major foul, yellow card, red card, disabled, RP ineligibility. A rule event log, plus automatic referee detection with a manual override for rules that need human judgment.
  - Keep separate: game-affecting rules, robot construction and inspection rules (with an optional inspection mode), and tournament admin (not gameplay).
- **Scoreboard:** FRC style, showing red and blue scores, timer, phase, HUB activation, FUEL scored, tower points, RPs, penalties and result. It can be moved, resized, minimized, expanded and hidden in practice. Separate from the 3D camera.
- **Six robots (3 v 3):** human, AI or mixed. AI collects, navigates, scores, avoids obstacles, coordinates, and climbs in Endgame. Configurable difficulty.
- **Practice modes:** Free Drive, Intake, Shooting, Climbing, Autonomous, Full Match, Strategy. Unlimited practice without the timer.
- **Done when:** the timer, state machine and HUB schedule work; FUEL and tower scoring and RPs work; violations are logged; the scoreboard is live; 6 robots and AI work; and a full match can be played and reset.

## V5: seven-PC LAN and recording
- **Architecture:** one central **authoritative server** (world, robot and FUEL physics, scoring, timer, state, HUB, rules, poses, mechanisms, recording, sync) plus 6 clients over a gigabit Ethernet switch. Clients handle rendering, cameras, assigned robot control, UI, input and telemetry, and never compute authoritative physics or scoring.
- **Lobby:**
  - The host starts and stops the session and assigns or removes clients, alliances, robot numbers and control permissions.
  - Default mapping: PC1–3 Blue 1–3, PC4–6 Red 1–3. Alternatives are allowed.
  - A PC can't control another's robot without host permission.
- **Ethernet:** LAN discovery. Shows host IP, status, connected PCs, latency, packet loss and sync status. Reconnects after drops and handles client and host shutdown. No internet needed.
- **Sync:** robot pose and velocity, mechanisms, FUEL, HUB state, score, timer, phase, climbs. Replication with interpolation, no redundant per-frame data, and every client sees the same match.
- **Recovery:**
  - Client drop: the match continues, the robot state is preserved, a warning shows, and the client can reconnect and regain control.
  - Host drop: treated as a server failure; preserve the latest recording and data.
- **Independent cameras per PC.** For example DS views, side views, overhead and free. The host can lock cameras, but all PCs show the same simulation.
- **Recording:** the host can start, stop, pause, save, rename, delete and load recordings. A recording holds the complete state:
  - Robots: poses, velocities and paths.
  - FUEL: positions, trajectories, collection and launches.
  - Mechanisms: movements, intake deployment, shooter state, turret angles, chassis alignment.
  - Match events: scoring, climbs, collisions, HUB status, timer, score changes, rule violations.

  Store events plus periodic snapshots, saving the simulation data, not just video.
- **Replay viewer:**
  - Playback: play, pause and resume, speed control, timeline scrubbing, jump to events.
  - Following: select robots, follow FUEL, robot paths and FUEL trajectories.
  - Events: scoring, collisions, climbs.
  - Cameras: top-down, free, follow robot, follow FUEL, DS, robot-relative, slow motion, focus on event. Not locked to the original cameras.
  - Paths: colored per robot, with show/hide per robot and for FUEL, velocity vectors, heading, shot trajectories, collision and scoring locations, and a selected robot's full path.
- **Analytics:** total, AUTO and TELEOP score; FUEL collected, scored and missed; average cycle time; shooting rate; intake efficiency; drive time; distance; climb; collisions; mechanism usage. Compare robots and export stats and trajectories.
- **Done when:** the host simulates and 6 clients connect over Ethernet; everyone sees the same match with an independent camera and their own robot; host permissions and disconnects work; recording and replay work; paths and trajectories are visible; the replay camera is free; and stats and export work.

---

## Global requirements
- **A. No skipped stages.** At the end of each version: build, test, fix, document done and unfinished work, and keep a backup. No giant Blueprints or source files.
- **B. Always working.** Never break earlier versions. Use source control with milestones or branches.
- **C. CAD accuracy.** Don't arbitrarily modify the CAD. Identify, document, and remove or replace only what's needed. The source stays untouched.
- **D. Physics accuracy.** Animations follow the simulation: flywheel = RPM, intake = pivot, robot = drivetrain, FUEL = projectile physics. Collision corresponds to the real objects.
- **E. Performance for 7 PCs.** Efficient collision, LOD, instancing, optimized physics, replication and recording. The server does the simulation; clients render and handle input.
- **F. Documentation:** architecture, CAD workflow, field and robot coordinates, physics math, network architecture, controller mappings, rules implementation, recording format, build instructions.
- **G. Milestone report** with 7 points: implemented, working, tested, failed, unfinished, design decisions, next milestone. **Never claim a feature works if it was only visually demonstrated.**

## Final acceptance criteria
1. Load the accurate field.
2. Import and configure the robot CAD.
3. Remove broken parts.
4. Drive with keyboard and mouse.
5. Drive with Xbox, PS4 or PS5.
6. Configure mappings.
7. Change robot specs and mechanisms.
8. Animate gears, pivots and flywheels.
9. Drivetrain physics.
10. Collect FUEL.
11. Configurable hopper.
12. Turret and dumper shooting.
13. Physical field interaction.
14. A full official-style match.
15. Official scoring and HUB activation.
16. Six robots.
17. Six PCs plus the central server.
18. Record.
19. Replay.
20. View paths and trajectories.
21. Analyze performance.

**Guiding principle:** accurate CAD, physical interactions, one authoritative game state. Never put visuals ahead of geometry, physics or function.
