# Clutch No Gun 1.0.0 (Kerosene addon)

Stops the gun, aim and weapon wheel from coming out on L1 while you drive in Kerosene's **Manual** transmission, so L1 only works Kerosene's controller clutch.

Confirmed working in game by the author (PS5 DualSense over USB, GTA VI 1.0.2.1, Kerosene 0.14.0-alpha).

## Why it was needed
With Drivetrain > Controller Clutch = L1 and Auto Clutch While Armed = Off, Kerosene hides L1 from the game's GameInput pad, but the gun still came out on L1 in this setup (DualSense read by the layer through SDL3, GameInput filter reporting 1 reading table hooked). This addon works around that from the game's side.

## What it does
- Every frame, while the player is the **driver** and Kerosene's Drivetrain is **on and in Manual**, it calls `PAD::DISABLE_CONTROL_ACTION(0, hash, TRUE)` on the weapon side of the controls: `INPUT_VEH_AIM`, `INPUT_VEH_ATTACK`, `INPUT_VEH_TOGGLE_HOLSTER`, the vehicle weapon select inputs, `INPUT_AIM` / `INPUT_ATTACK`, the weapon wheel (`INPUT_OPEN_WHEEL_MENU`, `INPUT_SELECT_ITEM_WHEEL`, ...) and the quick-select / select-weapon inputs (list in the source; names from Kerosene's restricted.cpp).
- Manual or Automatic comes from Kerosene's own `mods\Kerosene\drivetrain.ini` (`enabled=1` and `trans_mode=0`), read again when the file changes (checked twice a second).
- Nothing is kept between frames: Automatic, passengers and on foot are untouched, and weapons work again the moment you get out or switch. It doesn't touch weapons, inventory or `_DISABLE_WEAPON_SELECTION_FOR_PED`.
- Steering, gas, brake, handbrake, camera and Kerosene's clutch/shift buttons are never disabled.

## Install / turn off
- Download `ClutchNoGun-1.0.0.zip` from Releases and put `ClutchNoGun.asi` in `VODKA\mods` (next to `Kerosene.asi`) and start the game.
- Kerosene menu: **Addons > Clutch No Gun > Block the Gun in Manual** (saved), with a Status line.
- Or close the game and run `ClutchNoGun-OFF.bat` / `ClutchNoGun-ON.bat` from the VODKA folder.

## Build
`build.sh` with Zig's clang (`pip install ziglang`) and a Kerosene checkout (`KEROSENE=/path/to/Kerosene sh build.sh`). Addon API 1.3, id `io.github.cyclo.clutch-no-gun`. MIT.

Known: the weapon wheel may flash for a moment on the first press.
