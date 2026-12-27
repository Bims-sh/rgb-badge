# ADR 0012: App selection, settings by name, and a safer network side

- Status: Proposed
- Date: 2026-12-27
- Changes: ADR 0008 (stored settings, source layout), ADR 0010 and ADR 0011 (stream password)

## Context

- Every build had all 23 apps. Doom's engine alone takes 69 kB of internal RAM.
- Best scores and the chosen app were stored by their place in the app list. Adding CRYSIS and
  STREAM ahead of JUMP gave its score to CRYSIS.
- The picture stream sent the OTA password in the clear. Anyone who read it on the network could
  flash firmware of their own, which controls the rail.
- One failed I2C read of a rail sensor switched the rail off and ended the running app.
- The bench build had no loop watchdog, and a console client that stopped reading held the loop
  for about 10 s.
- `src/` was one folder of 40 files.

## Decision

- **`custom_apps` in `platformio.ini`** lists an environment's apps. `select_apps.py` writes the app
  list from it, and `doom/doom.py` leaves the engine out if DOOM is not in it. `bims` is the first
  such environment. `badge` and `pdb` keep every app.
  `custom_scenes` does the same for the saver's scenes.
- **Settings are stored by name** (`src/core/settings_store.h`), one key each: `best.JUMP` and so on. An
  app left out of a build keeps its score in the store. The old block is moved over once, by the
  list of 23 apps, and stays in the store unused.
- **The stream has its own password**, `STREAM_PASS` in `wifi_secret.h`. Without it there is no
  stream. The build fails if it is the same as `OTA_PASS`.
- **Rail sensors are read up to three times** if a read fails. A value that arrives and is over a
  limit still switches the rail off at once.
- **Both builds run the loop watchdog**, and a console client that does not read for 500 ms is
  disconnected.
- **`src/` has folders:** `core`, `apps`, `art`, `effects` and `hardware`.

## Consequences

- `STREAM_PASS` still crosses the network in the clear. Who reads it can draw on the badge, not flash it.
- An `OTA_PASS` that was used for streaming before should be changed.
- Scores that were already shifted by an earlier update stay with the wrong app.
- The watchdog is paused while a console command runs, in both builds, so a command that hangs with
  the rail on is not caught.
