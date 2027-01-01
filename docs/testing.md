# What has been tested, and where

Updated on 1 January 2027. "Virtual screen" means a program running on a 64-bit PC in an 800×480 window. That shows whether it works, but not how fast it is on the Eee PC.

| Part | Virtual screen | Virtual machine | Real Eee PC 701 |
|---|---|---|---|
| Base system: start, 800×480, sound, no way out for the child | n/a | yes | yes, from a USB stick |
| Launcher | yes | yes | yes |
| Architetto, Tastiera, Scacchi, Sistema solare | yes | not checked one by one | yes, opened and used for a short time |
| Disegno, Italia, Meteoriti | yes | not checked one by one | no result noted yet |
| Corpo umano, castles in Architetto (0.2.0) | yes | no result noted yet | not yet |
| Mondo (0.3.0) | yes, every game and continent | not yet | not yet |
| The 16 new apps, *Missioni* and the **?** button (0.4.1) | yes, started from the launcher as 32-bit programs, and used with random clicks and memory checks | the update was installed and started; no result app by app yet | not yet |
| New parts of Architetto, Disegno, Scacchi, Mondo and the launcher (0.4.1) | yes | the update was installed and started; no result one by one yet | not yet |
| Everything new in 0.6.0 | yes, as 32-bit programs with memory checks: all 31 apps from the launcher, random clicks, damaged save files, works and progress of 0.5.0 | the update was installed and started; no result one by one yet | not yet |
| *Settimana* and challenges on the phone page (0.6.0) | in desktop Chrome, also with wrong requests | no result noted yet | not yet; no real phone tried |
| The EeeKids program for Windows | n/a | started on Windows; it made and published 0.6.0 | n/a |
| Everything new in 0.5.0 | yes, as 32-bit programs with memory checks: all 27 apps from the launcher, a minute of random clicks in each, the eight lessons to the end, works saved by 0.4.1 | the update was installed and started; no result one by one yet | the update was installed; no result for the apps, the sound or the speed yet |
| GIF and MP3 copies (0.5.0) | yes; nobody has listened to an MP3 yet | no result noted yet | not yet; no real stick or phone tried |
| Home Wi-Fi chosen at the first start (0.5.0) | with simulated Wi-Fi | not yet | not yet |
| Sleep and lock screen (0.4.2) | yes, without real sleep: wrong codes, more time, switching off | no result noted yet | only the system's own command, by hand: it slept once and woke with the power button |
| *Riporta tutto come nuovo* (0.4.2, 0.4.3) | yes, with simulated Wi-Fi: wrong code, unknown phone, links, power cut | no result noted yet | not yet |
| Guide at the first start and its **?** (0.4.3, 0.4.4) | yes, with simulated Wi-Fi | no result noted yet | not yet; no real iPhone or Android tried |
| New parents' page (0.3.0) | desktop Chrome and simulated Wi-Fi | not yet | not yet; no real iPhone or Android tried |
| Parents' page up to 0.2.0 | with simulated Wi-Fi cards | the screen with the code; the page itself is not confirmed | yes: its own Wi-Fi, a phone, and joining the home Wi-Fi |
| Firewall and closed image | a test image in a simulated computer, and simulated Wi-Fi | n/a | not yet |
| Updates | good, old, forged, damaged and broken ones, over a simulated home Wi-Fi | yes: `202612292057`, 0.1.1, 0.4.1, 0.4.4, 0.5.0 and 0.6.0 were packed, signed, installed and kept | yes: 0.1.0 was installed from GitHub over the home Wi-Fi. 0.1.1 was refused once, a minute after it was published, and accepted on the next try. 0.5.0 was installed there on 31 December 2026. 0.6.0 is published, and its signature and checksum are right, but it is not confirmed there yet. The versions between are published and their checksums are right, but they were not confirmed one by one |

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

New in 0.4.1, still to be checked on the Eee PC:

- **Speed.** On a virtual screen slowed down to the processor speed measured on the Eee PC, apps started in 0.8 to 3.3 seconds and used 13 to 31 MB. The slowest drawing was the race in *Tabelline*.
- **Sound.** Nobody has heard the new sounds, songs and rhythms on real speakers, and the volume keys were never tried on a real machine.
- **How hard the games are.** No child has tried the new ones yet, so the levels are a guess.
- **The update.** Going straight from 0.3.0 to 0.4.1 worked in a simulated system with a test key, and so did going back to 0.3.0 when the new version was broken on purpose. Parents' settings, works and game progress stayed. It has not been tried with a real download from GitHub.

New in 0.4.2 to 0.4.4, still to be checked on the Eee PC:

- going to sleep from the launcher, with the power button and with the lid;
- the Wi-Fi after waking up, and how long the battery lasts asleep;
- the guide and the page with real phones.

While 0.4.4 was being made, `make-update.bat` stopped answering once, when the virtual machine restarted. It now gives up on a connection that does not answer. With 0.5.0 it gave up too early, although the update had worked; `finish-update.bat` then asked the machine again and finished it. Since 0.6.0 the EeeKids program takes the place of these scripts. If the machine stays silent, it gives the machine full speed for a moment and asks again.

New in 0.6.0, still to be checked on the Eee PC: how smoothly a full-size photo moves in *Disegno*, and the speed and sound of the four new apps. The 16 readings were compared with sources on the web, but a person should still read them once.

New in 0.5.0, still to be checked on the Eee PC:

- **Speed.** Measured on a PC, starting takes about as long as in 0.4.1, and memory stays under 34 MB. How smooth *Foto* in *Architetto* and the drum kit are on the real processor is a guess.
- **Turning songs into MP3.** At the simulated speed most took 2 to 5 seconds, and a five-minute recording about 45.
- **The keyboard page** was drawn from a photo of the Italian Eee PC 701 and still has to be compared with a real one.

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
3. Press *Make the update* in the EeeKids program and wait for its result.
4. Update the table above, and say where each thing was tried.
