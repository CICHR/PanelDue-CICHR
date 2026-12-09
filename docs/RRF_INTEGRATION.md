# RepRapFirmware integration

PanelDue CICHR is designed primarily for RepRapFirmware 3.x and communicates over the PanelDue serial channel. The default serial rate is `57600 baud`.

## Object-model data

The firmware requests and processes data for:

- boards,
- fans,
- heat,
- job state, including `job.build` objects for cancel objects,
- move/axes/extruders,
- network,
- sensors,
- spindles,
- state,
- tools,
- volumes.

The file manager separately requests G-code files, file information and macros.

## Fans and names

Fan values come from the RRF `fans[]` object. The display reads `fans[].name` and uses it when it is non-empty.

Example RRF configuration:

```gcode
M950 F0 C"fan0" Q500
M106 P0 C"Electronics"
```

The visible label can therefore be `Electronics` instead of `F0`.

## General-purpose outputs

RRF exposes configured GPIO/PWM output state under:

```text
state.gpOut[]
```

Each configured entry provides its current PWM value and, in newer RRF releases, frequency. Sparse/unconfigured entries may be null.

PanelDue CICHR requests the `state` object without RRF's PanelDue-only `p` filter so GP-output data required by this interface is present. It also makes a small unfiltered `state` live request periodically so output values remain current even when they are changed somewhere other than this touchscreen.

A typical configuration is:

```gcode
M950 P0 C"out1"
M950 P7 C"!out4"
M42 P0 S0
M42 P7 S0
```

When a valid `state.gpOut[n].pwm` value is received, output `n` becomes available in the UI. It is not removed merely because another object-model response is shorter.

### Output labels

Unlike fans, `state.gpOut[]` does not provide a separate friendly `name` field. For each detected output, PanelDue CICHR asks RepRapFirmware for:

```gcode
M950 Pn
```

and uses the assigned pin name returned by RRF as the label where possible. For example `M950 P7 C"!out4"` is displayed as `out4`.

If no usable pin label can be obtained, the fallback is `Output n`.

## Output troubleshooting

If an output is configured but does not appear, verify from the Duet console:

```gcode
M409 K"state" F"vn"
```

Look for a non-null entry under `gpOut` at the expected index.

Also run:

```gcode
M950 P0
M950 P1
```

or the output numbers you actually use. RRF should report the configured pin assignment.

The output must be created with `M950 Pn C"pin"`; a physical board pin used directly for another subsystem is not automatically a GP output.

## Cancel objects

While a job is printing or paused, the Print page shows an **Objects** button. The list comes from:

```text
job.build.currentObject
job.build.objects[].name / .cancelled / .x[] / .y[]
```

RRF flags `job.build` as not for PanelDue, so the `M409 K"job" F"vp"` request never contains it. PanelDue CICHR asks for it separately with `M409 K"job.build" F"v"` whenever `seqs.job` changes.

RRF fills `job.build.objects` when the slicer labels objects in the G-code (for example PrusaSlicer/SuperSlicer "Label objects" or Cura object labels) or when the file contains `M486 S` lines. In OrcaSlicer, turn on **Exclude objects** under Others → G-code output; with the RepRapFirmware flavour it writes `M486` lines. Objects without bounds still appear in the list but are not drawn on the plate.

The picker shows the whole plate (from the X/Y axis limits) on the left and a zoomed view around the selected object on the right. Cancelling sends:

```gcode
M486 P<n>
```

where `n` is the object index shown on the map. Up to 20 objects are shown.

If the button does nothing useful, check that RRF reports objects for the running job:

```gcode
M409 K"job.build" F"v"
```

## Filaments

The Filament page (v3, 5i and 7i panels) uses RepRapFirmware's filament mechanism. Each folder in `/filaments` is one filament and holds `load.g`, `unload.g` and `config.g`; Duet Web Control's Filaments page creates them. The panel reads:

```gcode
M20 S2 P"0:/filaments/"            ; list of filaments, when the page opens
M409 K"move.extruders" F"v"        ; loaded filament per extruder, every 3 s while the page is shown
```

`move.extruders` is not sent to PanelDue-filtered requests, so it has its own request. Only tools with exactly one extruder drive are listed, as RRF requires. Loading into a tool sends:

```gcode
T<n>
M702                               ; only when another filament is loaded
M701 S"<name>"
M703
```

Unload sends `T<n>` and `M702`. Up to 6 tools and 12 filaments are shown. Folder names longer than 20 characters are not listed, because a shortened name would make `M701` look for a folder that does not exist.

[Tools/OrcaFilaments](../Tools/OrcaFilaments/README.md) creates these folders from your OrcaSlicer filament profiles.

## Bed map

The bed map (v3, 5i and 7i panels) shows `/sys/heightmap.csv` from above as coloured cells, or as a 3D surface. It needs RepRapFirmware 3.6.1 or newer, which added `M36.2` for reading a height map over the PanelDue connection:

```gcode
M36.2 P"heightmap.csv" S<offset>   ; about 1 KB of whole lines per reply, repeated with the "next" offset
```

The panel reads the file when the view opens, when a Home card with the preview is first shown, and after a `G29` it sent has finished. Grids larger than 21 × 21 points are thinned to every second or third point for display; the statistics use every point. Heights are kept to within about 1.5 µm for a bed that is flat to ±0.2 mm. With older firmware no reply arrives and the view says so after 5 seconds.

The view has **Top view / 3D view**, **Turn** (quarter turns of the 3D view), **Probe** (`G29` after a confirmation, not while printing) and **Reload**. Tapping a cell in the top view shows its X, Y and height.

## Macros

The macro browser reads the Duet macro directory. The slot picker lists the first seven root-level macros; **Browse..** opens the macro browser so you can pick a macro from any subfolder (v3, 5i and 7i panels). The tile text is the macro file name without `.g`, and the tile runs it with `M98 P"0:/macros/<path>"`.

## Home quick-slot storage

Persistent quick-slot encoding uses:

```text
0x00         automatic / empty
0x10..0x17   fan 0..7
0x20..0x27   output 0..7
0x30..0x37   root macro 0..7
0x40..0x4B   heater card 0..11 (bed, tools, chamber in automatic order)
0x50..0x5B   macro file 0..11 (path stored separately, v3/5i/7i only)
0x65         bed map with a small preview (v3/5i/7i only)
```

Quick page tiles (v3, 5i and 7i) use the same codes for fans, outputs and macro files, plus `0x60..0x65` for the built-in actions Home all, Probe bed (`G29`), Load mesh (`G29 S1`), Level bed (`G32`), Motors off (`M18`) and Bed map.

Macro file paths are stored relative to the macros folder, without the `.g` extension, in the same flash page as the other settings. Older slots that point at root macro 0..7 (`0x30..0x37`) keep working; choosing a macro again stores its path.

Heater cards without an assignment fill the first free cards, as before. Choosing a heater for a card pins every heater card where it is, then moves the chosen one, so the others do not shift.

Assignments are stored in PanelDue flash memory with the display settings.

## Commands sent by the UI

Normal G-code is used for operations such as:

- homing,
- jogging,
- temperature changes,
- fan/output changes,
- manual extrusion,
- speed and extrusion-factor adjustment,
- file selection and printing,
- macro execution,
- cancelling objects (`M486 P<n>`),
- reading the height map for the bed map (`M36.2`).
