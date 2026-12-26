# CLAUDE.md

Instructions and project map for coding agents. Trust the map; check the
code only for what you are about to change. If something here is wrong or
missing, fix this file in the same change.

## What this is

FliderMovementSystem is an Unreal Engine 5.9 plugin that adds physics-based
flight to any actor with a physics body. `UFliderMovementComponent` is the
product. The pawn, map, controller and HUD in the demo are only examples.

It is its own git repository and is developed inside a host project's
`Plugins` folder. `README.md` is the documentation for users of the plugin.

## Working rules

- **The user decides, agents build.** The user wrote this plugin. Ask before
  any choice the request does not settle, including small ones such as a
  default value, a colour or a name. Don't invent design rules.
- **Answer the whole request.** End with every requested item marked done,
  partly done or not done, and why.
- **Change only what was asked.** Don't restyle, rename or reword code or
  comments you are not changing.
- **Keep it independent.** No references to a host project's code, content or
  settings, and no new plugin dependency without asking. The component must
  not assume a certain pawn, mesh or body shape, or a parent class.
- **Leave the host project alone** unless the user asks for a change there.
  Build the plugin correctly and clearly even if that breaks the host project,
  and list what breaks.
- **Default flight stays the same** unless the user asks to change it. New
  features do nothing until they are used.
- **Fix it, never disable it.** Don't stub out, comment out, skip or weaken a
  feature or test to get a build or a result through.
- **Follow Unreal's standards.** Use standard Unreal and C++ practice, with no
  workarounds for speed. Clean structure matters more than speed or features.
  If the correct way is blocked, say so instead of hacking around it. Comment
  anything unclear or outside standard practice.
- **Proof, not "done".** Back every claim with a test result, a log or a
  screenshot, and say what you did not test.
- **One task per thread.** Closed threads stay closed; new work gets a new
  thread.
- **One driver at a time.** Only one session drives the editor or a build at a
  time, and only one at a time touches a given binary asset.

## Code

`Source/FliderMovementSystem/` is one Runtime module. It depends on Core,
CoreUObject, Engine, Slate and SlateCore. The `.uplugin` also enables the
EnhancedInput plugin, which the input assets use.

- `UFliderMovementComponent`: the flight model (thrust, lift, drag, gravity,
  stability, turning), its tuning values, and the functions to read and control
  the flight. It flies the owner's root, or the body given to `SetPhysicsTarget`.
- `AFliderDemoPawn`: the plane's mesh as physics body plus the component.
  Parent of `BP_FliderDemoPawn`.
- `Private/Tests/FliderFlightTests.cpp`: the automation tests.
- `Config/DefaultFliderMovementSystem.ini`: redirects for renamed classes and assets.
  Add one when you rename something a project may use.

How the flight model behaves:

- Thrust, lift and drag are forces on the body's own mass. The tuning values
  are made for 100 kg. The component has no mass setting.
- Gravity is constant and accelerates every mass the same.
- Turning and stability ignore mass, shape and inertia.
- Pitch, roll and yaw input is not clamped. Throttle is clamped to 0 to 1.
- Known gap: the plane falls slowly without thrust, because there is no stall
  yet. The user postponed the stall and `IsStalled`. Don't add them unasked.

New public functions and properties are usable from Blueprint and each has its
own comment in the header. Describe user-facing ones in `README.md`.

## Content

- `Content/Demo/`: map `L_FliderDemo`, `BP_FliderDemoGameMode`,
  `BP_FliderDemoPawn` (camera and flying keys), `BP_FliderDemoPlayerController`
  (the demo's other keys, mouse cursor toggle, HUD), `BPW_FliderDemoHUD`, and the
  demo's own input assets and materials.
- `Content/Tests/BP_FliderTestPawn`: a pawn based directly on `APawn`, for the
  test that reads the getters from Blueprint.
- `Content/Input/`: input actions and `IMC_Flider`.
- `Content/`: `SM_Flider` is the pawn's mesh, with simple collision.
  `SM_Flider_V2` is its original, `SM_Flider_V3` has no simple collision.

Save every asset right after editing it, and before Play or a level switch.
Unsaved assets make the editor show a prompt that blocks the user.

## Build and test

- The plugin is built with its host project. Changes only inside `.cpp`
  function bodies can use Live Coding. For anything else, close the editor
  first, and warn the user before closing it.
- If the host project has its own agent instructions or build scripts, follow
  them for building and for using the editor.
- Run all `FliderMovementSystem.*` automation tests before each commit that
  changes code, config or content, after the last change. Commits that only
  change docs don't need them. For plugin work run only these, not the host
  project's tests, even if its instructions ask for all tests. In the editor:
  Tools > Session Frontend > Automation. With the editor closed (command
  untested):

```
"<engine>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<host>.uproject" -ExecCmds="Automation RunTests FliderMovementSystem; Quit" -unattended -nopause -NullRHI -nosound -TestExit="Automation Test Queue Empty" -log
```

- `Flight.DemoPawnFliesAsBefore` compares against a recorded flight. If it
  fails, default flight changed. Don't record it again unless the user asked
  for that change. The bare actor and axes offset tests use the same record.
- Play `L_FliderDemo` after changing the component or the demo.

## Git

- Work on `main`. No feature branches or worktrees unless the user asks for one.
- Group commits by feature or fix, and keep unrelated changes separate.
- Push only when the user says so.
