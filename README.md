# FliderMovementSystem

A physics-based flight movement system plugin for Unreal Engine 5.

## Overview

FliderMovementSystem is a simulation plugin that provides realistic flight mechanics for Unreal Engine projects. The system is designed to create dynamic and engaging flying experiences with physics-based movement.

## Features

The Flider system includes:

- **Reusable Movement Component** - Add flight to any pawn or actor with a physics body
- **Physics-Based Flight Mechanics** - Realistic flight simulation with natural movement dynamics
- **Customizable Flight Parameters** - Adjust forces, and control characteristics to suit your needs
- **Blueprint-Ready** - Easy to integrate with existing Unreal Engine projects
- **Demo Map Included** - `L_FliderDemo`, ready to play, with a pre-configured pawn (`BP_FliderDemoPawn`) and cubes to fly into

## Installation

1. Download or clone the FliderMovementSystem plugin
2. Copy the `FliderMovementSystem` folder to your project's `Plugins` directory
    - If the `Plugins` folder doesn't exist in your project root, create it
3. Open your Unreal Engine project
4. Go to **Edit > Plugins**
5. Search for "FliderMovementSystem" in the plugins list
6. Check the box to enable the plugin
7. Restart the Unreal Engine Editor when prompted

## Getting Started

Add **Flider Movement Component** (`UFliderMovementComponent`) to your own pawn or actor. You do not need to inherit from anything in this plugin.

1. Give the actor a root primitive that simulates physics: a sphere, a capsule or a mesh with simple collision.
2. Add the Flider Movement Component. It flies the root by default; call `SetPhysicsTarget` to fly another primitive.
3. Every frame, pass input to `Pitch`, `Roll`, `Yaw` and `ApplyThrottle` (0 to 1).

The component's own tick applies gravity, lift, drag and stability. In C++, add `FliderMovementSystem` to your module's dependencies:

```cpp
Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
SetRootComponent(Body);
Body->SetSimulatePhysics(true);
FlightMovement = CreateDefaultSubobject<UFliderMovementComponent>(TEXT("FlightMovement"));
```

### Thrust

- `GetThrustLevel` returns the thrust being applied (0 to 1), after clamping and the limit. It drops to 0 when `ApplyThrottle` is no longer called.
- `OnThrustApplied` fires on every `ApplyThrottle` with that level.
- `SetThrottleLimit` caps thrust. Use 0 to cut it, for example when out of fuel, and 1 to give it back.

### Flight state

All of this can be read and used from Blueprint.

- **Forces:** `GetLastThrustForce`, `GetLastLiftForce`, `GetLastDragForce` and `GetLastGravityForce` return what was applied in the last tick, in world space, as forces (kg cm/s²). Divide by the body's mass for the acceleration. `GetLastStabilityTorque` and `GetLastControlTorque` return angular acceleration (rad/s²), because turning ignores mass.
- **Applied input:** `GetAppliedPitch`, `GetAppliedRoll` and `GetAppliedYaw` return the input that acted in the last tick. Input is not clamped, so a value past 1 turns the plane faster and is returned as it is.
- **Flight data:** `IsAerodynamicsActive` (fast enough for lift, drag and stability, see `MinSpeedForAerodynamics`), `GetVerticalSpeed` (cm/s, up is positive) and `GetGLoad` (1 in level flight, 0 in free fall, measured against the component's `Gravity`).
- **Control:** `SetControlEnabled(false)` ignores input while the plane keeps falling and gliding, for an intro, death or a cutscene. `SetFlightEnabled(false)` suspends all of the component's forces.
- **Respawn:** move the body, then call `ResetMotion` to bring it to rest and clear its flight state.
- **Debugging:** `bDebugForces` draws arrows for thrust (red), lift (green), drag (purple), gravity (cyan), velocity (yellow), and the turning axes of stability (orange) and input (white), each with its real value.
  - All forces share one scale, measured against the plane's weight: `DebugWeightArrowLength` is the length of the weight arrow (50 cm by default). Lift as long as the weight arrow carries the plane.
  - Velocity and turning have their own scales, `DebugVelocityArrowScale` and `DebugTurnArrowScale`.
  - Arrows longer than `DebugMaxArrowLength` are cut off, with a gap before the head. Their number stays the real one.

### Physics body

- Thrust, lift and drag are real forces on the body's own mass, which you set on the body (Mass (kg) in its physics settings, or `SetMassOverrideInKg` during play, for example for cargo or fuel). A heavier plane speeds up more slowly, needs more speed to stay level and holds its speed longer. Gravity accelerates every mass the same.
- Pitch, roll, yaw and stability do not depend on the body's mass, shape or inertia, so changing the body does not change the controls.
- The tuning values are made for a 100 kg body, the mass of the demo pawn. At 100 kg `Throttle` is the plane's acceleration in cm/s²; at 200 kg the plane gets half. To fly a 200 kg body the same way, double `Throttle`, `LiftMultiplier` and `DragCoefficient`. If you do not set a mass, Unreal calculates one from the body's size.
- The component turns off engine gravity and linear damping on the body and sets its angular damping. Turn off `bConfigurePhysicsTarget` to manage these yourself.
- The body's X axis is taken as the nose. If your mesh points another way, set `FlightAxesOffset`, for example a yaw of 90 for a nose along +Y.
- A mesh needs simple collision to be the physics body. `SM_Flider` has it, covering the nose and wings, and its nose is along X. It is `SM_Flider_V2` at the size and direction the pawn uses. `SM_Flider_V3` has no simple collision.

### Demo

Enable "Show Plugin Content" in the Content Browser settings, open `FliderMovementSystem Content/Demo/L_FliderDemo` and press Play. The orange cubes are fixed, the blue ones can be knocked over.

| Input | Action |
| --- | --- |
| Left or right mouse button, mouse wheel | Thrust |
| W, S | Pitch |
| A, D | Roll |
| Q, E | Yaw |
| Mouse | Look around |
| F | Force arrows, with a legend |
| Tab | Mouse cursor on or off, to use the HUD |
| R | Restart |
| Esc | Exit |

- The HUD (`BPW_FliderDemoHUD`) shows speed, thrust, climb and load, and lets you change gravity, lift, drag, maximum throttle and the length of the force arrows while flying.
- `BP_FliderDemoPlayerController` holds the demo's own keys, the input mode and the HUD. The flying keys are on the pawn.
- `BP_FliderDemoGameMode` only sets the pawn and the controller. The map selects it in its World Settings, so your project's own game mode is not affected.
- `AFliderDemoPawn` and its Blueprint `BP_FliderDemoPawn` are an example: the plane's mesh as the physics body, the component, a camera and input. In your game, add the component to your own pawn instead.

### Upgrading from 1.0

`AFliderPawn` is now `AFliderDemoPawn`, and `BP_Flider` is now `Demo/BP_FliderDemoPawn`. Blueprints that use them are redirected; C++ code has to use the new name and include `FliderDemoPawn.h`.

The tuning values, `bDebugForces` and the force functions moved from the pawn to its `FlightMovement` component, for example `Pawn->Gravity` is now `Pawn->FlightMovement->Gravity`. Values changed in a Blueprint child of the pawn have to be set again on the component. `ApplyThrottle` now clamps its input to 0 to 1.

The pawn's root is now its mesh, `FliderMesh`, instead of `Sphere`. Collision settings changed on the sphere in a Blueprint child have to be set again on the mesh.

## Example Project

Want to see the FliderMovementSystem in action? Check out the example project featuring a Flider flying through a procedural city:

**[Download Example Project on itch.io](https://flykiller13.itch.io/flider)**

## Support

For questions, issues, or support:
- LinkedIn: [Ron Yoffe](https://www.linkedin.com/in/ron-yoffe-2ba5b41b8)

## Technical Details

- **Engine Compatibility**: Unreal Engine 5.9+
- **Plugin Version**: 1.0
- **Category**: Simulation
- **Module Type**: Runtime

## License


---

**Created by Ron Yoffe**
