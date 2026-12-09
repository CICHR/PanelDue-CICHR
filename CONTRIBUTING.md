# Contributing

## Development workflow

1. Build the target you use on hardware before making UI changes.
2. Use `UX_PREVIEW.bat` for 800×480 layout work.
3. Keep target-specific assumptions out of shared UI code where possible.
4. Verify that text fits both the intended popup/button and the supported display size, in every language in `src/UI/Strings.hpp`. Names that come from the printer should go through `DisplayField::FitChars`.
5. Change icons in `Tools/IconSet/icons.py` and regenerate the table (see [docs/BUILD.md](docs/BUILD.md#regenerating-the-icon-set)); do not hand-edit it.
6. Avoid unnecessary full-display refreshes; update only fields whose displayed state changed.
7. Run a clean build for every target affected by display or hardware-level changes.

## Code constraints

The firmware runs on SAM microcontrollers with limited flash and RAM. Avoid runtime heap allocation. Existing UI objects are normally allocated during initialization and reused.

## Pull requests

Include:

- affected PanelDue target(s),
- RepRapFirmware version used for testing,
- a short reproduction description for bug fixes,
- screenshots for visible UI changes when practical.
