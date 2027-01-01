# EeeKids

A small, fast and friendly computer for a child, made from an **Asus Eee PC 701** from 2007: a 900 MHz processor, a 7-inch screen of 800×480 and an SD card for a disk.

There is no desktop. The computer starts straight into a launcher where every planet is a subject, and every app is written from scratch to be light, to fit the small screen, and to look and work like the others. Everything the child sees is in Italian.

![The home screen: eight planets, one for each subject](docs/images/home.png)

> **In breve.** EeeKids trasforma un vecchio Asus Eee PC 701 in un computer semplice per bambini: si accende e mostra dei pianeti, uno per materia, con app fatte apposta. I lavori stanno in un posto solo, si mettono in cartelle, si copiano su chiavetta con un clic, e i genitori gestiscono tutto dal telefono.

## Apps

31 apps on eight planets, and small missions for every day.

| | | |
|---|---|---|
| ![Disegno](docs/images/disegno.png) **Disegno**: brushes, rainbow, bucket, shapes and stickers, a mirror, pictures and photos to move and turn, pages to colour and drawings to learn step by step | ![Mattoncini](docs/images/mattoncini.png) **Mattoncini**: build with toy bricks, freely or from 32 models | ![Cartoni animati](docs/images/cartoni.png) **Cartoni animati**: make a small film sheet by sheet, or drag a character while it records. Copied out, it becomes a GIF |
| ![A castle in Architetto](docs/images/architetto-castle.png) **Architetto**: draw the plan of a house or a castle on a grid, then see it as a model, with furniture, garden, moat and dragon | ![Photos in Architetto](docs/images/architetto-foto.png) **Photos in Architetto**: stand in front of what you built, walk around it, take walls away to look inside, and take a photo | ![Fumetti](docs/images/fumetti.png) **Fumetti**: comics of up to 8 pages, with characters, places, balloons and sound words |
| ![Meteoriti](docs/images/meteoriti.png) **Meteoriti**: shoot the rock with the right answer | ![Tabelline](docs/images/tabelline.png) **Tabelline**: a car race where right answers of the times tables give speed | ![Geometria](docs/images/geometria.png) **Geometria**: tangram, cutting shapes, aiming by degrees, fences to measure |
| ![Robot](docs/images/robot.png) **Robot**: first programming: blocks tell a robot gardener what to do, with 10 lessons and 30 gardens | ![Pizzeria](docs/images/pizzeria.png) **Pizzeria**: cut pizzas and serve fractions to the customers | ![Sistema solare](docs/images/sistema.png) **Sistema solare**: fly a rocket among the planets and look at 22 places from the cabin |
| ![Corpo umano](docs/images/corpo.png) **Corpo umano**: the body layer by layer, from the skin to the blood, with close-ups | ![Animali](docs/images/animali.png) **Animali**: find 36 animals in six places, dinosaurs too, photograph them, then play with what you learned | ![Circuiti](docs/images/circuiti.png) **Circuiti**: join batteries, bulbs, switches and motors in a lab, with 12 challenges |
| ![Italia](docs/images/italia.png) **Italia**: explore 20 regions and 102 cities, then play with them | ![Mondo](docs/images/mondo.png) **Mondo**: 197 countries to explore, find, travel between or guess from clues | ![Bandiere](docs/images/bandiere.png) **Bandiere**: recognise the flags of the world, colour them from memory, invent one |
| ![Tastiera](docs/images/tastiera.png) **Tastiera**: a piano on the keyboard, with recording, a music staff, songs to learn and a rhythm game | ![Canzoni](docs/images/canzoni.png) **Canzoni**: write a song on a grid, with words, and hear a band of animals play it. Copied out, it becomes an MP3 | ![Ritmi](docs/images/ritmi.png) **Ritmi**: a drum kit to play with the mouse or the keys, and record in a loop |
| ![Scacchi](docs/images/scacchi.png) **Scacchi**: learn the pieces and six openings, solve 96 problems, play against four robots or a friend | ![Sudoku](docs/images/sudoku.png) **Sudoku**: three sizes, with help that says where to look and why | ![Memoria](docs/images/memoria.png) **Memoria**: find pairs of pictures, sums or flags, and repeat lights and sounds |
| ![Labirinto](docs/images/labirinto.png) **Labirinto**: 40 mazes with keys, caves, robots and portals, a race for two, and mazes of one's own | ![Parole](docs/images/parole.png) **Parole**: the secret word, mixed-up letters, and words hidden in a grid | ![Missioni](docs/images/missioni.png) **Missioni**: three small missions a day, with stickers for an album. Skipping a day costs nothing |
| ![Il computer](docs/images/computer.png) **Il computer**: eight lessons for using any computer: mouse, keyboard, windows, files, copying, writing, searching, staying safe | ![Scrivi](docs/images/scrivi.png) **Scrivi**: write stories and letters, with one's own pictures in them | ![Mercato](docs/images/mercato.png) **Mercato**: everyday maths with money, times, recipes, graphs and chance, in six places |
| ![Letture](docs/images/letture.png) **Letture**: 16 readings on four levels: stories, true things, and stories where the reader decides. Hard words explain themselves | ![Crea una storia](docs/images/storia.png) **Crea una storia**: from the idea to a finished book in seven steps, with works made in the other apps | ![Il mio diario](docs/images/diario.png) **Il mio diario**: a page a day with words, moods and what was made that day |
| ![Ripasso](docs/images/ripasso.png) **Ripasso**: questions that went wrong in the games come back after 1, 3, 7 and 21 days | ![I miei lavori](docs/images/lavori.png) **I miei lavori** ("My works"): everything the child made, with folders, search and a bin | |

| | |
|---|---|
| ![The planet Storie](docs/images/storie.png) A planet and its apps | ![The help of Sudoku](docs/images/aiuto.png) The **?** button explains one part at a time |
| ![The list of keys](docs/images/tasti.png) The help ends with every action and its key. A switch shows the keyboard, to try them on | ![Choosing the home Wi-Fi](docs/images/wifi.png) The first start: a parent chooses the home Wi-Fi, then the phone |

Most games have four levels, *Facile*, *Medio*, *Difficile* and *Esperto*. All of them are open from the start, so a game can grow with the child.

## What makes it different

- **Made for this machine.** C and SDL2 with plain software drawing, no window manager, no browser. Pictures are drawn in advance, and apps redraw only what changes.
- **Easy to find the way.** Every screen has the same buttons in the same place, and the same keys and mouse actions do the same thing in every app. The **?** button lights up one part at a time and says what it does. The first time an app opens, it does so by itself.
- **Apps that work together.** A drawing can go into a comic, a photo of a castle can be the background of a cartoon, and copy and paste work between programs.
- **Learning a real computer.** Files, folders, right click and the usual shortcuts work here as they do elsewhere, and *Il computer* teaches them.
- **One place for everything.** Works are in *I miei lavori*, in folders if the child likes. Copying them to a USB stick takes one button, and films and songs become GIF and MP3 files on the way.
- **Parents use their phone.** A phone is introduced once with a QR code. After that, at home, it opens a page at any time to download works, set the minutes per day and choose which apps are visible. They can also see how the week went and send a challenge. See [Parents' page](docs/parents-page.md).
- **Updates from far away.** Small signed packages arrive over the home Wi-Fi. If a new version doesn't work, the computer goes back to the one before. See [Updates](docs/updates.md).
- **Closed by default.** No accounts, no ads, no tracking, and a firewall that lets nothing in. The only things it asks for online are the time and an update. See [Security](docs/security.md).

## Status

This is a young project, in active development. The system, several apps and the parents' page have run on a real Eee PC 701; the first [releases](https://github.com/k0w4l5k1j/eeekids/releases) are out, and the Eee PC has installed one over the home Wi-Fi. [What has been tested, and where](docs/testing.md) keeps an honest list.

## Try it

You need a Windows PC with VirtualBox, or VirtualBox installed by the first script. In short: run `create-vm.bat` in `vm/system/first-setup`, install Debian 12 in the virtual machine, then run `setup-screen.bat` and `install-base.bat` from the same folder. After that, `vm/EeeKids.bat` opens one window that makes, tries and publishes updates. The [step-by-step guide](docs/getting-started.md) explains each one, and how to make a USB stick for a real Eee PC.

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
| [Credits](CREDITS.md) | Fonts, map data, the MP3 encoder and libraries |

## Licence

The code and the pictures of this project are under the [MIT licence](LICENSE): use them, change them and share them.
Fonts, map data and the MP3 encoder have their own licences, listed in [CREDITS.md](CREDITS.md).
