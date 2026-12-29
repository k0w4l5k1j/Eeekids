# What has been tested, and where

Updated on 29 December 2026. "Virtual screen" means a program running on a 64-bit PC in an 800×480 window. That shows whether it works, but not how fast it is on the Eee PC.

| Part | Virtual screen | Virtual machine | Real Eee PC 701 |
|---|---|---|---|
| Base system: start, 800×480, sound, no way out for the child | n/a | yes | yes, from a USB stick |
| Launcher | yes | first version | not yet |
| Disegno, Architetto, Tastiera, Meteoriti, Italia | yes | installed, not checked one by one | not yet |
| Sistema solare | yes | not yet | not yet |
| Scacchi | yes, also as a 32-bit program; the rules match Stockfish on 3,200 positions | not yet | not yet |
| Parents' page | with simulated Wi-Fi cards | the screen with the code opens; the page did not load on the PC at first, and the fix is not confirmed yet | not yet |
| Updates | good, old, forged, damaged and broken ones, over a simulated home Wi-Fi; not a real download from GitHub | not yet | not yet |

## Measured on the real Eee PC

| | |
|---|---|
| Processor | Celeron M, running at 630 MHz |
| Memory | 2 GB, of which about 340 MB in use after the start |
| Time to start | 53 seconds, from a USB stick |
| Reading from the USB stick | 34 MB per second |
| Wi-Fi | the card finds networks; whether it can make its own is not tested yet |

## Before a release

1. Compile with `build.sh`: there should be no warnings.
2. Open and close every app from the launcher. Close one with `SIGTERM` too, and check that its work was saved.
3. Run `make-update.bat` and wait for its result.
4. Update the table above, and say where each thing was tried.
