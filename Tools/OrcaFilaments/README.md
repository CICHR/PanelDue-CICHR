# OrcaSlicer filaments to RepRapFirmware

`orca_filaments.py` makes the filament folders that the panel's Filaments page uses. You pick one of your OrcaSlicer printer profiles, and it lists the filament profiles made for that printer (the ones whose *Compatible printers* list names it). For every ticked filament it writes:

```
filaments/<name>/load.g     run by M701: heat, feed, purge
filaments/<name>/unload.g   run by M702: heat, form the tip, pull the filament out
filaments/<name>/config.g   run by M703: pressure advance and other per-filament settings
```

Copy the `filaments` folder to the root of the printer's SD card, or let the tool upload it.

## Start it

Double-click `OrcaFilaments.bat`, or run:

```bat
python Tools\OrcaFilaments\orca_filaments.py
```

It needs Python 3.9 or newer with Tkinter, which the python.org installer includes. It reads your OrcaSlicer user profiles from `%APPDATA%\OrcaSlicer\user` and never changes them.

## In the window

1. Pick the printer. Its filaments appear with nozzle and bed temperature and pressure advance.
2. Click **Use** to tick or untick a filament. Double-click a folder name to rename it.
3. Set the lengths:
   - **Feed length**: a fast move before purging, for a Bowden tube or a filament parked back in a multi-material setup. Leave it at 0 for a direct drive.
   - **Purge length**: pushed through the nozzle at half the filament's maximum volumetric speed.
   - **Unload length**: how far the filament is pulled back in total.
4. **Preview** shows the three files for the selected filament.
5. **Export to folder..** writes them, for example to the SD card. **Upload to printer..** sends them to a Duet in standalone mode over its HTTP API, using the address from the printer profile.

Folder names are the profile name without the `@printer` part. The panel lists names of up to 20 characters, so longer names lose the vendor or get shortened. Names shown in red need a change before export.

## What goes in the files

- Temperatures come from *Nozzle temperature*. The bed temperatures for each plate type are written as comments only, because the bed is set by the print job.
- `config.g` sets pressure advance with `M572` when it is on in the filament profile. **Always write pressure advance** writes it even when it is off there.
- An *Idle temperature* above 0 becomes the tool's standby temperature (`M568 R`).
- When the printer profile uses firmware retraction, `config.g` also writes `M207` from the filament's retraction settings, or from the printer's when the filament has none.

The files use RepRapFirmware 3.3 or newer meta commands (`if`, `state.currentTool`). PanelDue CICHR selects the tool before `M701`, so the files work on whatever tool is active.

## Command line

```bat
python orca_filaments.py --list-printers
python orca_filaments.py --printer "CC_FFFT02 0.4 nozzle" --out E:\
python orca_filaments.py --printer "CC_FFFT02 0.4 nozzle" --upload 192.168.1.100 --password secret
```

`--feed`, `--purge` and `--unload` set the lengths, `--always-pa` writes pressure advance, and `--generic` also takes filament profiles that are not tied to a printer.

## Limits

- Recent OrcaSlicer versions pack the built-in system profiles into `.opc` files that this tool can't read. Your own profiles are read in full. If one inherits from a system profile, only the values saved in your profile are used, and the tool warns about it.
- Uploading works with Duet boards in standalone mode. It does not work with a Raspberry Pi running Duet Software Framework; export to a folder and upload with Duet Web Control instead.
