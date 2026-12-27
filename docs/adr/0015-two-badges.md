# ADR 0015: Two badges talk over ESP-NOW and measure their distance by FTM

- Status: Proposed
- Date: 2026-12-27
- Changes: ADR 0011 and ADR 0013 (Wi-Fi and MEET are off while one of these apps runs)

## Context

MEET (ADR 0013) lets badges notice and greet each other in KAOMOJI and SAVER.
Two badges should also know how far apart they are and play against each
other (rock, paper, scissors first). There is no common network at a
congress, and the ESP32-S3 has one 2.4 GHz radio for Wi-Fi and Bluetooth.

What other badges do with being near each other:

- Queercon 11 counts the badges around it and gives points for meeting one;
  Fri3d Friends greets a friend's badge that comes into range.
- CrowdClock keeps light shows in step over ESP-NOW: every badge broadcasts
  its clock and takes over one that is further ahead. THcon 2026 spreads
  colours from badge to badge.
- BSides Cape Town 2016 converts the badge that comes too close.
- Fri3d Friends and the Open Source Badge pair by pressing a button on both.

## Options considered

1. **Bluetooth LE.** The distance could only come from the signal's strength:
   Espressif lists direction finding and Channel Sounding as unsupported on
   the ESP32-S3. It stays what MEET uses, which only needs near and far and
   has to run beside Wi-Fi. Rejected for these apps.
2. **Both on one Wi-Fi network.** Needs an access point everywhere. Rejected.
3. **ESP-NOW for data, Wi-Fi FTM for the distance.** Both are in the
   prebuilt libraries. FTM measures the time of flight. Chosen.

## Decision

- **Only for apps that ask for it.** `BadgeApp::link` names the protocol.
  While such an app runs, the badge leaves its Wi-Fi network and has the
  radio on channel 6. MEET's Bluetooth and the settings page stop first, and
  all of them come back when the app is left. SETUP goes before the link.
- **One packet, ten times a second, with the whole state** (`src/core/link.h`).
  Nothing is acknowledged or repeated; a lost packet costs 100 ms.
- **The badge with the higher id measures** and sends the result in its
  packets. FTM needs an access point to answer it, so each badge opens one,
  hidden, with a random password and room for one station.
- **Zones, not centimetres.** TOUCH, CLOSE, ROOM and FAR come from the signal
  and the distance, whichever says nearer: a body weakens the signal and a
  detour lengthens the way, but neither makes a badge seem nearer.
- **Names.** The packet carries the owner's name from the settings. If both
  badges have the same one, the other is shown by an animal, always the same
  for the same badge.
- **DUEL commits before it reveals.** Each badge sends a hash of its choice
  and a random number, and both of those only after it has the other's hash.
- **TAG has a referee,** the badge with the lower id. DUEL and SYNC have none.
- **No contact swap, points for meetings or mesh.** With two badges there is
  nobody else to meet.

## Consequences

- No OTA update, no stream, no settings page and no MEET while one of these
  apps runs.
- The four apps and the radio take 25 kB of flash.
- Packets are neither encrypted nor signed. Anyone nearby can read them, pose
  as a badge or spoil a game. `link_receive()` and the apps check what they
  use, and `test/test_link.cpp` feeds them random packets. The packets reach
  neither the rail, nor the PD contract, nor any setting except the
  distance's zero.
- One other badge at a time: the nearest, or the one a game is running with.
- The radio uses the badge's hardware address, unlike MEET, so a badge can be
  recognised again while one of these apps runs.
- RADAR keeps the distance's zero as its best score, so resetting the scores
  on the settings page resets it too.
- Not yet tried on the badges: the zone limits, the distance's accuracy with
  the matrix's ground planes 4 mm behind the antenna, and the internal RAM
  left with the radio on (the `link: on` line on the console).
