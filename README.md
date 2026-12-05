# Crosshair Ref Event Fix

An SKSE plugin that stops the flood of `OnCrosshairRefChange(None)` events behind Papyrus stack
dumps like this one:

```
Suspended stack count is over our warning threshold, dumping stacks:
Event: sslSystemConfig.OnCrosshairRefChange, Frequency: 369
Event: SimplyKnockMainScript.OnCrosshairRefChange, Frequency: 385
...
    [SexLabQuestFramework (39000D62)].sslSystemConfig.OnCrosshairRefChange() - (requested call)
        [param 0]: None
```

One DLL for Skyrim SE, AE and VR. It has no settings, no ESP and no scripts.

## What goes wrong

1. Each frame the player's update picks what is under the crosshair. If the player's **Activate
   control is disabled** (`Game.DisablePlayerControls(abActivate = true)`, as in the Helgen intro
   and other scripted scenes), the engine skips the pick, clears the target and asks for a
   crosshair refresh anyway. It does this on every frame, whether or not anything changed.
2. SKSE raises its crosshair event on every refresh. With nothing under the crosshair the event
   carries `None`.
3. Every script registered with `RegisterForCrosshairRef` gets `OnCrosshairRefChange(None)` once
   per frame. Six registered scripts at 60 fps is 360 calls a second. Papyrus runs one call per
   script at a time, so the rest wait as suspended stacks until the VM dumps them to the log.

No single mod causes it. Any mod that registers for the crosshair event adds to the pile, and any
mod that disables the Activate control starts it.

SKSE64 for Skyrim 1.6 already drops "multiple null objects in a row". SKSE64 2.0.20 (Skyrim SE
1.5.97) does not, and this plugin is for that build. On a build that has the fix the plugin finds
nothing to drop.

## What the plugin does

It adds a sink at the front of SKSE's crosshair event source. An event with no reference is stopped
there when the event before it had no reference either. The first `None` after a real target still
arrives, and so does every event that carries a reference, repeats included.

A run of 120 or more dropped events is written to
`Documents/My Games/Skyrim Special Edition/SKSE/CrosshairRefEventFix.log`:

```
The game is refreshing an empty crosshair every frame: dropping the repeats
Dropped 5231 repeated empty crosshair events
```

## Install

Copy `deploy/` into a mod manager as a mod, or copy `deploy/SKSE/Plugins/CrosshairRefEventFix.dll`
to `Data/SKSE/Plugins/`. Needs SKSE and Address Library for SKSE Plugins.

## Build

Needs Visual Studio 2022 with the C++ workload and `VCPKG_ROOT` pointing at a vcpkg checkout.

```
powershell.exe -ExecutionPolicy Bypass -File ./build.ps1 -Stage
```

The DLL lands in `build/release/` and, with `-Stage`, in `deploy/SKSE/Plugins/`.
