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
- **Example Setup Included** - Pre-configured Blueprint example (BP_Flider) with a simple mesh to get you started quickly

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

### Physics body

- All forces are applied as accelerations, so the tuning values do not depend on the body's mass, shape or inertia. Changing the body needs no retuning.
- The component turns off engine gravity and linear damping on the body and sets its angular damping. Turn off `bConfigurePhysicsTarget` to manage these yourself.
- The body's X axis is taken as the nose. If your mesh points another way, set `FlightAxesOffset`. `SM_Flider_V2` has its nose along +Y and needs a yaw of 90.
- `SM_Flider_V2` has simple collision that covers its nose and wings, so it can be the physics body itself. `SM_Flider_V3` has no simple collision.

### Example pawn

`AFliderPawn` and its Blueprint `BP_Flider` are an example: a physics sphere, the component, a mesh, a camera and input. To try it, enable "Show Plugin Content" in the Content Browser settings, drag `BP_Flider` into a level and possess it. The sphere is smaller than the mesh, so the nose and wings pass through walls; use the mesh as the body if that matters to your game.

### Upgrading from 1.0

The tuning values, `bDebugForces` and the force functions moved from `AFliderPawn` to its `FlightMovement` component, for example `Pawn->Gravity` is now `Pawn->FlightMovement->Gravity`. Values changed in a Blueprint child of `AFliderPawn` have to be set again on the component. `ApplyThrottle` now clamps its input to 0 to 1.

### Simulation experiment

`AFliderSimGameMode`, `AFliderVisualizer`, the `FliderSim` files and `L_Simulation` are a separate experiment in running a simulation on its own thread. The movement component does not use them.

## Example Project

Want to see the FliderMovementSystem in action? Check out the example project featuring a Flider flying through a procedural city:

**[Download Example Project on itch.io](https://flykiller13.itch.io/flider)**

## Support

For questions, issues, or support:
- LinkedIn: [Ron Yoffe](https://www.linkedin.com/in/ron-yoffe-2ba5b41b8)

## Technical Details

- **Engine Compatibility**: Unreal Engine 5.6.1+
- **Plugin Version**: 1.0
- **Category**: Simulation
- **Module Type**: Runtime

## License


---

**Created by Ron Yoffe**
