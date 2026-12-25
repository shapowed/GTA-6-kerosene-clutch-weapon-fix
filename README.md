# Clutch No Gun
![Clutch No Gun](banner.jpg)

**Driving manual in GTA 6 with the clutch on L1, and your character keeps pulling out a gun? This fixes that.** L1 works the clutch and nothing else.

An addon for the Kerosene mod menu.

> **The trade-off:** no drive-bys while you're driving in Manual with the clutch on L1. Everywhere else your guns work as normal.

## When it's active
| Situation | Guns |
|---|---|
| Driving in **Manual**, Controller Clutch on **L1** | Blocked |
| Driving in Automatic | Normal |
| Controller Clutch Off or on R1 | Normal |
| Passenger, or on foot | Normal |

It follows Kerosene's settings by itself, so there's no button to press.

## What you need
- GTA VI running through VODKA, story mode
- [Kerosene](https://kerosene.gg), with its Drivetrain set to Manual. Tested with 0.14.0-alpha

## Install
1. Download **ClutchNoGun-1.0.1.zip** from [Releases](../../releases/latest) and unzip it.
2. Put **ClutchNoGun.asi** in your mods folder, next to **Kerosene.asi**. Usually that is `%LOCALAPPDATA%\VODKA\mods` (press Windows + R and paste it in).
3. Restart the game.

You'll find it in the Kerosene menu under **Addons > Clutch No Gun**. To uninstall, close the game and delete **ClutchNoGun.asi**.

## Turn it off for a while
Switch off **Block the Gun in Manual** on its page in the menu. The page also shows what the addon is doing right now.

Or close the game and use `ClutchNoGun-OFF.bat` and `ClutchNoGun-ON.bat` from the zip. Put them in the VODKA folder first, the one that has `mods` in it.

## Tested
1.0.0 was confirmed working in the game with a PS5 DualSense over USB, GTA VI 1.0.2.1 and Kerosene 0.14.0-alpha. 1.0.1 only adds the check that the clutch is on L1.

Known: the weapon wheel may flash for a moment on the first press.

<details>
<summary><b>How it works</b></summary>

- **Why it was needed:** with Controller Clutch = L1 and Auto Clutch While Armed = Off, Kerosene hides L1 from the game's gamepad input, but on this setup the gun still came out. This works around it from the game's side.
- **What it does:** every frame, while you're the driver in that mode, it tells the game to ignore the aim, shoot, holster, weapon wheel and weapon select buttons (`PAD::DISABLE_CONTROL_ACTION`). The full list is in the source; the names come from Kerosene's `restricted.cpp`.
- **How it knows the mode:** it reads `mods\Kerosene\drivetrain.ini` (`enabled`, `trans_mode`, `ctrl_clutch`) and checks for changes twice a second.
- **What it leaves alone:** nothing is kept between frames, so your guns are back the moment you get out or switch. It never touches your weapons, steering, gas, brakes, camera or Kerosene's own clutch and shift buttons.

</details>

## Build it yourself
`KEROSENE=/path/to/Kerosene sh build.sh` (uses Zig's compiler: `pip install ziglang`)

## Credits
- [Kerosene](https://github.com/ACDevkit/Kerosene) by ACDevkit and contributors, MIT
- [ViceHook](https://github.com/0x000NULL/vicehook) by 0x000NULL, MIT

My other addons: [Car Copy](https://github.com/shapowed/GTA-6-Car-Copy) and [Quick Teleport](https://github.com/shapowed/GTA-6-quick-teleport). Licence: [MIT](LICENSE).

<sub>The picture is a photo from the game, not of the addon itself. It shows my [BMW M2 mod](https://github.com/shapowed/GTA-6-BMW-M2); car model by [Ddiaz Design](https://sketchfab.com/ddiaz-design), CC BY-NC-SA 4.0.</sub>
