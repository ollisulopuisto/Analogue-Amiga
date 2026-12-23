# Changelog

Changes of this fork, newest first. Upstream is Mazamars312/Analogue-Amiga.

## [v26.12.23.1] - 2026-12-23

- Hard disk reads fetch up to 16 KB from the SD card at a time. Plain sector
  reads used to ask the Pocket for every 512 bytes separately: 32 requests
  for 16 KB are now one.
- On-screen keyboard: left and right wrap around at the ends of a row, and
  the empty stop between F10 and HELP is gone (upstream issue 43).
- The mouse message says what happened: it showed "Mouse Disabled" when the
  mouse was switched on, and the other way round.
- Not tried on a Pocket yet.
