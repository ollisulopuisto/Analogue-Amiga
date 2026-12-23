# Roadmap

Machine profiles and acceleration: see AMIGA_MODEL_AND_ACCELERATION_PLAN.md.

## Waiting for a hardware test

- v26.12.23.1: AmigaVision boot on a fresh install, Workbench boot and large file copies from a hard disk image,
  the on-screen keyboard, the mouse toggle.

## Known gaps

- Timing: the CPU's memory request (`ram_cs`) needs up to 12.6 ns and has 8.8; it is not relaxed in the rules.
  A real fix changes how the request is registered.
- Timing: go through `timing_paths.rpt` from the build. Paths that still miss,
  and signals between clk_74a and the system clock that have no synchroniser.
- A failed write to the SD card is not reported to the Amiga.
- Hard disk images without a partition table (RDB) are not supported.
