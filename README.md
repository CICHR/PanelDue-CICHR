# PanelDue CICHR

A custom skin for PanelDue — same PanelDue + RepRapFirmware setup you already run, just a cleaner, more workshop-friendly UI on top of it.

Home page shows position, homing state and your quick-control tiles. Print page keeps temps, speed, extrusion factor, fans and outputs in one spot, and lets you cancel single objects mid-print. Every value change pops up the same way: name, icon, current value, then `SET`.

**Latest: v1.1.0.** Cancel objects, a Quick page, a Filaments page, a bed map in 2D and 3D, a phone-style keyboard for the console and M291 prompts, a new icon set, and text that fits its boxes in every language. Full list in [CHANGELOG.md](CHANGELOG.md).

## What it looks like

These screenshots come from the v1.1.0 firmware for the PanelDue v3 5.0". It ran in an emulator (see [docs/BUILD.md](docs/BUILD.md#checking-ram-without-hardware)) with sample printer data, and the images are what it drew on its screen.

![Home screen](docs/screenshots/HOME.png)

Home: printer name and status at the top, then cards for the bed and tool heaters, your fans and outputs, a Home all action and a small bed map preview. Below them are homing and position, Move and Macros. Files sits next to Move when no job is running.

![Quick page](docs/screenshots/QUICK.png)

Quick: 16 tiles for fans, outputs, macros and built-in actions. Tap a tile to use it. Hold it to choose what it does.

![Print page](docs/screenshots/PRINT.png)

Print: the file, temperatures, time, ETA and progress, baby stepping, pause, speed and extrusion factor, fans and outputs.

![Cancel objects](docs/screenshots/OBJECTS.png)

Cancel objects: the plate on the left and a zoomed view on the right. Pick a part on either map or step through them with the arrows, then cancel it. The crossed-out part is already cancelled.

![Filaments page](docs/screenshots/FILAMENTS.png)

Filaments: the filament loaded in each tool on the left, the `/filaments` folders on the right. Tap one to load it.

![Bed map](docs/screenshots/BEDMAP.png)

![Bed map in 3D](docs/screenshots/BEDMAP3D.png)

Bed map: `heightmap.csv` as coloured cells or as a 3D surface, with the highest and lowest point, range, mean and deviation. Tap a cell for its position and height.

![Move screen](docs/screenshots/MOVE.png)

Move: the panel on the left is a top-down view of the bed. Tap anywhere on it and the nozzle travels there, no jogging needed. The right side has jog buttons, step size, speed presets and extrude/retract.

![Icon set](docs/screenshots/ICONS.png)

The v1.1.0 icon set at the sizes the panel uses, drawn pixel for pixel the way the firmware draws them.


## Tested on

Actually flashed and running on a PanelDue v3, 5.0" (`v3-5.0`). The other targets build from the same source but haven't been tried on real hardware yet: `v2-4.3`, `v2-5.0`, `v2-7.0`, `v2-7.0c`, `v3-4.3`, `v3-7.0`, `v3-7.0c`, `5.0i`, `7.0i`. Their start-up RAM use is checked in an emulator with `Tools/RamCheck` (see [docs/BUILD.md](docs/BUILD.md#checking-ram-without-hardware)). (PanelDue v1 isn't supported.)

## What's actually different from stock PanelDue

Mostly the look — graphite / cyan / dark green colour schemes, tighter layout, the popup style for adjustments. The functional differences:

- **Names:** fans and outputs show up with the names you gave them in RepRapFirmware instead of generic labels like `F0` or `P7`.
- **Cancel objects:** pick a part on a top-down plate view and cancel it (`M486`). Needs a job with labelled objects; see [docs/RRF_INTEGRATION.md](docs/RRF_INTEGRATION.md#cancel-objects).
- **Quick page:** a 4×4 grid of tiles for the fans, outputs, macros and actions you use most (home, mesh, level, motors off). Tap an empty tile, or hold a filled one, to choose what it does. Macros can come from any folder.
- **Filaments:** load, unload or change filament per tool from RepRapFirmware's `/filaments` folders; the panel shows which filament each tool has loaded. See [docs/RRF_INTEGRATION.md](docs/RRF_INTEGRATION.md#filaments).
- **Bed map:** the bed height map as coloured cells with each height printed, or as a 3D surface you can turn. Tap a cell for its height, re-probe with one button, or put a small live preview on a Home card. Needs RepRapFirmware 3.6.1 or newer; see [docs/RRF_INTEGRATION.md](docs/RRF_INTEGRATION.md#bed-map).
- **Home layout:** tap an empty Home card to put a fan, output, macro or a heater (bed, tool, chamber) on it. Picking a heater moves its card there, so you can arrange the bed and tools in any order.
- **Keyboard:** a phone-style keyboard on the Console page that you can hide, and the same keyboard for macros that ask for a value with `M291 S4`–`S7`.

The Quick page, Filaments page, bed map and macros from subfolders need the larger RAM and flash settings page of the PanelDue v3, 5i and 7i. PanelDue v2 5" and 7" panels get the rest of the 800×480 changes and list up to 64 files per folder; 4.3" panels keep the compact 480×272 layout.

Fan names come straight from `fans[].name`, no setup needed.
```gcode
M950 F1 C"FAN1"                     ;Set FAN1 as Fan output F1
M106 P1 C"Chamber Ventilation" S0   ;Set F1 speed 0, name Fan - Chamber Ventilation
```

For outputs, something set up like:

```gcode
M950 P7 C"exp.heater7"                  ;Set exp.heater7 as output 7
M42 P7 S0                               ;Set Out7 to 0
global Out7Name = "Chamber Light"    	;Name Out7 as Chamber Light for PanelDue
```

shows up on the panel labeled `Chamber Light` instead of just "Out7".

## Building

```bat
BUILD_v3_5.0.bat v3-5.0
```

The script builds any target; with no target given it builds `v3-5.0`. Or build every target at once:

```bat
BUILD_ALL.bat
```

Each target gets two files in `output\`:

```
PanelDue-CICHR-v1.1.0-v3-5.0.bin           ← flash this normally
PanelDue-CICHR-v1.1.0-v3-5.0-nologo.bin    ← no boot splash, for splash dev
```

More: [docs/BUILD.md](docs/BUILD.md) · [docs/FLASHING.md](docs/FLASHING.md)

## Changing the splash screen

Edit the PNG, keep it exactly 800×480 (5"/7") or 480×272 (4.3"), same filename, then run:

```bat
MAKE_SPLASH.bat
```

and rebuild. It shows for 5 seconds or until touched, then goes straight into the UI — no separate loading screen after it.

Files: `SplashScreens/SplashScreen-CICHR-800x480.png` and `...-480x272.png`
Guide: [docs/SPLASH_SCREEN.md](docs/SPLASH_SCREEN.md)

## Filaments from OrcaSlicer

```bat
Tools\OrcaFilaments\OrcaFilaments.bat
```

Pick an OrcaSlicer printer profile and the filaments made for it. The tool writes `/filaments/<name>/load.g`, `unload.g` and `config.g` for the Filaments page, or uploads them to the Duet. Guide: [Tools/OrcaFilaments/README.md](Tools/OrcaFilaments/README.md)

## Preview without hardware

```bat
UX_PREVIEW.bat
```

Opens a browser preview of the 800×480 layout, fed by `preview/preview-config.js`.

## Docs

- [Changelog](CHANGELOG.md)
- [Build](docs/BUILD.md)
- [Flashing](docs/FLASHING.md)
- [RepRapFirmware integration](docs/RRF_INTEGRATION.md)
- [Splash screen](docs/SPLASH_SCREEN.md)
- [UX preview](docs/UX_PREVIEW.md)
- [Architecture](docs/ARCHITECTURE.md)

## License

GPL v3, except `src/ASF` which keeps its original Microchip/Atmel license. See [LICENSE](LICENSE) and [NOTICE.txt](NOTICE.txt).
