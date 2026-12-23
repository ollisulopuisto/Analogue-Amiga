# Roadmap

Machine profiles and acceleration: see AMIGA_MODEL_AND_ACCELERATION_PLAN.md.

## Waiting for a hardware test

- v26.12.23.1: AmigaVision boot on a fresh install, Workbench boot and large file copies from a hard disk image,
  the on-screen keyboard, the mouse toggle.
- v26.12.23.2: everything that uses memory, with the 68000 and the 68020 (new memory pin registers and request check).

## Known gaps

- Timing: the path from the memory cache back to the 68020 and the cache's hit check were too long; both rebuilt in v26.12.23.2, see the build's report.
- Timing: go through `timing_paths.rpt` from the build. Paths that still miss,
  and signals between clk_74a and the system clock that have no synchroniser.
- A failed write to the SD card is not reported to the Amiga.
- Hard disk images without a partition table (RDB) are not supported.
