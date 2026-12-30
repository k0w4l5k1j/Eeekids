# EeeKids

A small, fast and friendly computer for a child, made from an **Asus Eee PC 701** from 2007: a 900 MHz processor, a 7-inch screen of 800×480 and an SD card for a disk.

There is no desktop. The computer starts straight into a launcher where every planet is a subject, and every app is written from scratch to be light, to fit the small screen, and to look and work like the others. Everything the child sees is in Italian.

![The home screen: six planets, one for each subject](docs/images/home.png)

> **In breve.** EeeKids trasforma un vecchio Asus Eee PC 701 in un computer semplice per bambini: si accende e mostra dei pianeti, uno per materia, con app fatte apposta. I lavori si salvano da soli in un posto solo, si copiano su chiavetta con un clic, e i genitori gestiscono tutto dal telefono.

## Apps

| | |
|---|---|
| ![Disegno](docs/images/disegno.png) **Disegno**: brushes, spray, rainbow, bucket, shapes, and stickers to resize and turn | ![Architetto](docs/images/architetto-model.png) **Architetto**: draw the plan of a house on a grid, with balconies, many roofs and furniture, then see it as a model |
| ![Meteoriti](docs/images/meteoriti.png) **Meteoriti**: shoot the rock with the right answer | ![Italia](docs/images/italia.png) **Italia**: explore 20 regions and 102 cities, then play with them |
| ![Tastiera](docs/images/tastiera.png) **Tastiera**: a piano on the keyboard, with recording, a music staff, songs to learn and a rhythm game | ![Scacchi](docs/images/scacchi.png) **Scacchi**: chess against four robots, with hints that explain why, or for two players |
| ![Sistema solare](docs/images/sistema.png) **Sistema solare**: fly a rocket among the planets, look at 22 places from the cabin, and play three games | ![Corpo umano](docs/images/corpo.png) **Corpo umano**: look at the body layer by layer, from the skin to the blood, zoom in on 8 parts, and put a skeleton together |
| ![Castles](docs/images/architetto-castle.png) **Castles in Architetto**: draw the walls, and the towers grow at the corners; then add a gate, a moat, buildings and a dragon | ![Mondo](docs/images/mondo.png) **Mondo**: explore the 197 countries of the world, then find them on the map, travel between them or guess them from clues |

More apps are planned. The ones that are not ready yet are already on their planet, marked "in arrivo" ("coming soon").

## What makes it different

- **Made for this machine.** C and SDL2 with plain software drawing, no window manager, no browser. Pictures are drawn in advance, and apps redraw only what changes.
- **One place for everything.** Works are saved in *I miei lavori* ("My works"). Copying them to a USB stick takes one button.
- **Parents use their phone.** A phone is introduced once with a QR code. After that, at home, it opens a page at any time to download works, set the minutes per day and choose which apps are visible. See [Parents' page](docs/parents-page.md).
- **Updates from far away.** Small signed packages arrive over the home Wi-Fi. If a new version doesn't work, the computer goes back to the one before. See [Updates](docs/updates.md).
- **Closed by default.** No accounts, no ads, no tracking, and a firewall that lets nothing in. The only things it asks for online are the time and an update. See [Security](docs/security.md).

## Status

This is a young project, in active development. The system, several apps and the parents' page have run on a real Eee PC 701; the first [releases](https://github.com/k0w4l5k1j/eeekids/releases) are out, and the Eee PC has installed one over the home Wi-Fi. [What has been tested, and where](docs/testing.md) keeps an honest list.

## Try it

You need a Windows PC with VirtualBox, or VirtualBox installed by the first script. In short: run `vm/create-vm.bat`, install Debian 12 in the virtual machine, then run `vm/setup-screen.bat` and `vm/install-base.bat`. The [step-by-step guide](docs/getting-started.md) explains each one, and how to make a USB stick for a real Eee PC.

On Linux you can also [run a single app in a window](docs/new-app.md#run-it-on-your-own-computer), without a virtual machine.

## Documentation

| Read this | To find out |
|---|---|
| [The idea](docs/idea.md) | Why the project exists, and the choices behind it |
| [Getting started](docs/getting-started.md) | How to build the virtual machine and the image for the Eee PC |
| [How it works](docs/architecture.md) | What happens from power-on to an app, and where each file is |
| [Making a new app](docs/new-app.md) | The rules every app follows, and how to add one |
| [Parents' page](docs/parents-page.md) | What parents can do from a phone, and how it is protected |
| [Security](docs/security.md) | How the computer and the family are protected, and the known limits |
| [Updates](docs/updates.md) | How a new version is made, signed, published and installed |
| [Changelog](CHANGELOG.md) | What changed in each version |
| [Testing](docs/testing.md) | What was tried in the virtual machine, on the Eee PC, or not yet |
| [Credits](CREDITS.md) | Fonts, map data and libraries |

## Licence

The code and the pictures of this project are under the [MIT licence](LICENSE): use them, change them and share them.
Fonts and map data have their own licences, listed in [CREDITS.md](CREDITS.md).
