# What has been tested, and where

Updated on 30 December 2026. "Virtual screen" means a program running on a 64-bit PC in an 800×480 window. That shows whether it works, but not how fast it is on the Eee PC.

| Part | Virtual screen | Virtual machine | Real Eee PC 701 |
|---|---|---|---|
| Base system: start, 800×480, sound, no way out for the child | n/a | yes | yes, from a USB stick |
| Launcher | yes | yes | yes |
| Architetto, Tastiera, Scacchi, Sistema solare | yes | not checked one by one | yes, opened and used for a short time |
| Disegno, Italia, Meteoriti | yes | not checked one by one | no result noted yet |
| Corpo umano, castles in Architetto (0.2.0) | yes | no result noted yet | not yet |
| Mondo (0.3.0) | yes, every game and continent | not yet | not yet |
| New parents' page (0.3.0) | desktop Chrome and simulated Wi-Fi | not yet | not yet; no real iPhone or Android tried |
| Parents' page up to 0.2.0 | with simulated Wi-Fi cards | the screen with the code; the page itself is not confirmed | yes: its own Wi-Fi, a phone, and joining the home Wi-Fi |
| Firewall and closed image | a test image in a simulated computer, and simulated Wi-Fi | n/a | not yet |
| Updates | good, old, forged, damaged and broken ones, over a simulated home Wi-Fi | yes: `202612292057` and 0.1.1 were packed, signed, installed and kept | yes: 0.1.0 was installed from GitHub over the home Wi-Fi. 0.1.1 was refused once, a minute after it was published, and accepted on the next try; the restart is not confirmed yet. 0.2.0 and 0.3.0 are published and their checksums are right, but they are not confirmed there |

The apps and the phone page were tried on the Eee PC with version `202612291919`, from before 0.1.0. Version 0.1.0 also runs there, but its new parts have not been reported on one by one:

- the newest pictures always show in *I miei lavori*;
- the phone says when the connection is closed or lost;
- songs to learn have their own button in *Tastiera*;
- stickers in *Disegno* can be made bigger and turned by dragging;
- the new *Architetto*, with balconies, more roofs and more objects;
- the parents' page with the code from the screen and a PIN of 6 numbers, and deleting works from it;
- the firewall and the closed image described in [Security](security.md), which need a new image.

New in 0.1.1, installed in the virtual machine but not reported on one by one:

- choosing on the phone when an update is installed;
- the *Esci* and *Indietro* buttons;
- the "Suona" game in *Tastiera*.

New in 0.2.0, tried only on a virtual screen: castles in *Architetto*, and *Corpo umano*. How the heartbeat sounds has not been checked on speakers.

Also new in 0.2.0, tried only in simulations: trying again after a bad download, and the codes for updates that don't arrive.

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
