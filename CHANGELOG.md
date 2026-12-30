# Changelog

Changes of this fork, newest first. Upstream is Mazamars312/Analogue-Amiga.

## [v26.12.30.4] - 2026-12-30

- The picture centres itself on what the game shows. Screen X-Position and
  Screen Y-Position are gone from the menu.
- New menu entries Aspect (Correct or Stretch) and Crop (none, 320x256, 272x256
  or 256x240) to fill more of the screen. NTSC screens have one crop.
- Interlaced screens are sent one field at a time.
- The game files list up to four disks of a game.
- From October's picture work, which never reached a release.

## [v26.12.30.3] - 2026-12-30

- Games start straight from the Pocket's menu again: the core asks for a game
  first, and Library and Recents remember it. `utils/build-instances.py` makes
  one small file per game from the floppy images on the card. This was tried in
  October but never reached a release.
- With `--per-game-settings` the script also makes the Pocket remember Control
  Mode and the other settings separately for each game.
- "00 Boot without disk" starts the core as before, from the hard disk if there
  is one.
- Floppy Drive 3 is no longer in the menu, which has room for 20 entries.

## [v26.12.30.2] - 2026-12-30

- Driving mode: gas and brake are also on the lower triggers (R2 and L2) of a
  docked controller. R1 and L1 still work.
- Driving mode: holding R (gas) on the Pocket no longer turns the joystick off.

## [v26.12.30.1] - 2026-12-30

- Floppies load again. No release since 7 November could read one: the Amiga
  stayed at the insert-disk screen, because an optimisation had removed two
  reads that start the disk transfer.
- A disk that is in the drive at start, or arrives after it, is shown to the
  Amiga properly. If it is not read within 10 seconds, the Amiga is reset once
  (first two minutes only).
- Inserting a disk into an empty DF0 no longer resets the Amiga.
- Hard disk writes send up to 16 KB to the SD card at a time instead of asking
  the Pocket for every 512 bytes separately.

## [v26.12.23.2] - 2026-12-23

- The timing rules for the FPGA build name the right clocks. Several names had
  been wrong since 2023, so the memory chip's rules were dropped, unrelated
  clocks were compared and the build tool worked on the wrong paths.
- The logic analyser left in upstream's project is no longer built into the
  core, which frees space.
- The memory chip's pins use the registers in the pins, as Minimig on MiSTer
  does. Data read from it could arrive too late before.
- A memory request of the 68020 that is read while its address is still
  settling no longer reaches the memory controller.
- The memory cache picks its data after the register that feeds the 68020, so
  it arrives in time. No access takes longer.
- The build fails when a timing rule is dropped, warns when timing is missed
  and lists the paths concerned.

## [v26.12.23.1] - 2026-12-23

- The CPU, chipset and memory menus are back. Release b744d65 (16 December)
  had removed them, which left "Custom Settings" at a 68000 with 512 KB and
  AmigaVision unable to boot. Slow memory is not back: the Pocket's menu has
  room for 15 entries here, and the A500 profile includes it.
- Hard disk reads fetch up to 16 KB from the SD card at a time. Plain sector
  reads used to ask the Pocket for every 512 bytes separately: 32 requests
  for 16 KB are now one.
- On-screen keyboard: left and right wrap around at the ends of a row, and
  the empty stop between F10 and HELP is gone (upstream issue 43).
- The mouse message says what happened: it showed "Mouse Disabled" when the
  mouse was switched on, and the other way round.
- Not tried on a Pocket yet.
