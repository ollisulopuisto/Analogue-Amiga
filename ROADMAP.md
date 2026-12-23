# Roadmap

Machine profiles and acceleration: see AMIGA_MODEL_AND_ACCELERATION_PLAN.md.

## Waiting for a hardware test

- v26.12.23.1: AmigaVision boot on a fresh install, Workbench boot and large file copies from a hard disk image,
  the on-screen keyboard, the mouse toggle.

## Known gaps

- Timing: go through `timing_paths.rpt` from the build. Paths that still miss,
  and signals between clk_74a and the system clock that have no synchroniser.
- A failed write to the SD card is not reported to the Amiga.
- Hard disk images without a partition table (RDB) are not supported.
