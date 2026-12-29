# What has been tested, and where

Updated on 29 December 2026. "Virtual screen" means a program running on a 64-bit PC in an 800×480 window. That shows whether it works, but not how fast it is on the Eee PC.

| Part | Virtual screen | Virtual machine | Real Eee PC 701 |
|---|---|---|---|
| Base system: start, 800×480, sound, no way out for the child | n/a | yes | yes, from a USB stick |
| Launcher | yes | yes | yes |
| Architetto, Tastiera, Scacchi, Sistema solare | yes | not checked one by one | yes, opened and used for a short time |
| Disegno, Italia, Meteoriti | yes | not checked one by one | no result noted yet |
| Parents' page | with simulated Wi-Fi cards | the screen with the code; the page itself is not confirmed | yes: its own Wi-Fi, a phone, and joining the home Wi-Fi |
| Firewall and closed image | a test image in a simulated computer, and simulated Wi-Fi | n/a | not yet |
| Updates | good, old, forged, damaged and broken ones, over a simulated home Wi-Fi | yes: version `202612292057` was packed, signed, installed and kept | not yet. The files of 0.1.0 were downloaded from GitHub to a PC, and their checksum is right |

The Eee PC ran version `202612291919`, from before 0.1.0. The code here is a little newer. These changes were made after that test and have only been tried on a virtual screen:

- the newest pictures always show in *I miei lavori*;
- the phone says when the connection is closed or lost;
- songs to learn have their own button in *Tastiera*;
- stickers in *Disegno* can be made bigger and turned by dragging;
- the new *Architetto*, with balconies, more roofs and more objects;
- the parents' page with the code from the screen and a PIN of 6 numbers, and deleting works from it;
- choosing on the phone when an update is installed, with a stand-in for the restart, and the *Esci* and *Indietro* buttons;
- the "Suona" game in *Tastiera*;
- the firewall and the closed image described in [Security](security.md).

## Measured on the real Eee PC

| | |
|---|---|
| Processor | Celeron M, running at 630 MHz |
| Memory | 2 GB, of which about 330 MB in use |
| Time to start, from a USB stick | 53 seconds for the base system, 1 minute 16 seconds with everything; the reason is being looked at |
| Reading from the USB stick | 34 MB per second |
| Opening an app | *Architetto* 0.3 s, *Scacchi* 0.4 s, *Sistema solare* 0.6 s, *Tastiera* 1.5 s |
| Drawing in *Tastiera* | 8.4 ms per picture on average, 14 ms at most |
| Wi-Fi | finds networks, makes its own, and joins a home network |

## Before a release

1. Compile with `build.sh`: there should be no warnings.
2. Open and close every app from the launcher. Close one with `SIGTERM` too, and check that its work was saved.
3. Run `make-update.bat` and wait for its result.
4. Update the table above, and say where each thing was tried.
