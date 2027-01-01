# Changelog

What changed in each version, newest first. The packages are on the [releases page](https://github.com/k0w4l5k1j/eeekids/releases). How versions are numbered is in [Updates](docs/updates.md#version-numbers).

## 0.6.0 – 1 January 2027

Four new apps and an eighth planet: 31 apps in all.

**New: the planet Storie**

- *Letture*: 16 readings on four levels: seven stories, five true things, and four stories where the reader decides. Hard words explain themselves. Questions come first from memory, then with the page to look at.
- *Crea una storia*: from the idea to a finished book, in seven steps. The text, drawings, comic or film and music are made in the other apps and come back into the story. The book is saved as pictures.
- *Il mio diario*: a page a day with words, six moods and what was made that day.

**New: learn**

- *Mercato*, a stall on the planet Matematica: money, times, recipes, graphs and chance in six places, with four levels and no clock.
- *Ripasso*, opened from *Missioni*: questions that went wrong in eight games and in the true readings come back after 1, 3, 7 and 21 days.

**Everywhere**

- Pictures put into *Disegno*, *Fumetti* and *Cartoni animati* can be moved, made bigger or smaller, and turned, also after drawing on them and after saving.
- The help ends with a list of every action and its key. The keyboard drawing is behind a switch, which every app remembers.
- *Missioni* has a second album of 40 stickers, which opens when the first is full.

**For parents**

- A new page on the phone, *Settimana* ("Week"): minutes per day and app, what is being practised and what was learnt.
- Parents can send a challenge, with a few words of their own. It shows up in *Missioni* and is worth two envelopes of stickers.

**For the maintainer**

- One window, started with `vm/EeeKids.bat`, takes the place of the separate scripts. Its three buttons make an update, try it in the virtual machine and publish it. The system's files moved from `vm/base` to `vm/system/base`.

## 0.5.0 – 31 December 2026

The biggest update so far: 27 apps on seven planets, and one design for all of them.

**New: the planet Computer**

- *Il computer*: eight short lessons about using any computer: mouse, keyboard, windows, files and folders, copy and paste, writing, finding things, staying safe.
- *Scrivi*: write stories and letters, with colours, sizes and one's own pictures.

**Everywhere**

- The same bar in every app: leave, help, undo, redo, new, open, save. Right click opens the same small menu, the wheel zooms or scrolls, R turns, Canc deletes, and the usual Ctrl shortcuts work.
- The help opens by itself the first time an app is opened. Many explanations now have pictures, and the last page is a keyboard to try the shortcuts on.
- Leaving asks *Vuoi salvare?* ("Do you want to save?") instead of saving by itself. If the computer switches off suddenly, the unsaved work is still there at the next opening.
- Works made in one app can be used in others, and copy and paste work between programs.

**I miei lavori**

- Folders, search, sorting, and a bin that things can be taken back from.
- A click opens the work on the whole screen; films and songs play.
- On the USB stick and on the phone, films become GIF, and songs and rhythms MP3.

**Apps**

- *Architetto*: *Foto*. Stand in front of the house or castle, walk around it, take walls and roofs away to see inside, choose the sky and take a photo. Photos can be backgrounds in *Disegno*, *Cartoni animati* and *Fumetti*.
- *Geometria*: new games in place of the old ones. *Tangram*, *Taglia* (cutting shapes), *Angoli* (aiming by degrees) and *Recinto* (area and perimeter).
- *Ritmi*: now a drum kit to play and record. *Canzoni*: opens with the band building a famous song one part at a time.
- *Robot*: ten lessons before the challenges.
- *Scacchi*: six classic openings, with the reason for each move.
- *Corpo umano*: close-ups of muscles and bones too.
- *Animali*: take photos and use them in other apps.
- *Mondo*: in *Viaggio* the choices are real neighbours when there are enough of them; in *Il detective* the later clues are hidden and cost points.
- *Mattoncini*: right click takes a brick away.

**For parents**

- At the very first start the home Wi-Fi is chosen on the computer itself, with its own keyboard. After a parent has a profile, it can only be changed from the phone.

**For the maintainer**

- `finish-update.bat` finishes an update when `make-update.bat` stopped waiting for the virtual machine, and `help-update.bat` shows what the machine says.

## 0.4.4 – 30 December 2026

- The **?** on the phone screen explains the step you are at: what is happening, what to do on the phone, and what to try if the page does not open.

## 0.4.3 – 30 December 2026

- **A guide at the first start.** It says what the parents' phone is for and leads through four steps, each with its tick: scan the code, create a profile, choose the home Wi-Fi, use the phone at home. Until that is done, a button for parents stays on the first page.
- *Riporta tutto come nuovo* can also prepare the computer for another family: then people, codes, phones, home Wi-Fi and limits go too.
- Putting the page's icon on the phone is explained in the words that Android and iPhone use.

## 0.4.2 – 30 December 2026

- **Sleep and a lock screen.** The power button, the sleep key and closing the lid put the computer to sleep. When it wakes up it shows the time and a button to go in, and the open app is still there.
- **Switching off** needs the button held for two seconds, so it doesn't happen by accident.
- **When the time is over** the computer locks instead of turning off. A parent can type their code there and give more time, or do it from the phone.
- *Riporta tutto come nuovo*, on the parents' page, deletes the works and the progress in every game. It asks for the parent's code and offers to save the works first.
- A lightning symbol shows when the battery is charging.

## 0.4.1 – 30 December 2026

There was no public 0.4.0: everything in it is here. All six planets are now full of apps, 25 in all.

**New: create**

- *Fumetti*: comics of up to 8 pages, with 14 characters, places, balloons and sound words.
- *Mattoncini*: toy bricks. Build freely with 72 pieces, or copy 32 models step by step.
- *Cartoni animati*: small films of up to 60 sheets. Draw sheet by sheet, or drag a character while it records. A film is an animated PNG, so a browser plays it too.
- *Canzoni*: write a song with two instruments, chords, rhythm and words, and hear a band play it. With 16 well-known melodies.
- *Ritmi*: a drum machine with 7 instruments, and rhythms to hear and rebuild.

**New: learn**

- *Tabelline*: a car race with the times tables. Results that are hard to remember come up more often.
- *Geometria*: mirror, angles, areas and perimeters on squared paper.
- *Robot*: first programming with blocks, in 30 gardens.
- *Pizzeria*: fractions, in 12 days of work.
- *Animali*: 36 animals to find in six places, and games about them.
- *Circuiti*: a lab for electric circuits, with 12 challenges. It starts with the rules about mains sockets.
- *Bandiere*: the flags of 197 countries to recognise, colour and invent.

**New: play**

- *Sudoku*, *Memoria*, *Labirinto* and *Parole*.

**Everywhere**

- A **?** button, or F1, in every app and menu shows what each part does.
- *Missioni*: three small missions a day. Each gives an envelope with a sticker for the album.
- The home screen has a button back to the last app. A line under each planet says what one does in the chosen app, and *Nuovo!* marks apps that were never opened.
- Same buttons, colours and level names in every app, small sounds, and the volume keys.

**Better**

- *Architetto* asks first whether to build a house or a castle. The land is bigger, with zoom, and objects have better sizes.
- *Disegno* has 12 pages to colour, 12 drawings to learn step by step, and a mirror. Works of other apps open as a copy, so they can't be overwritten.
- *Scacchi* teaches the pieces, and has 96 problems with checkmate in one or two moves.
- *Mondo*: in *Viaggio* the whole trip stays in view and the next country is chosen by its name. The magnifier opens with a click.

**Good to know:** houses and castles saved with 0.4.1 don't open in 0.3.0 or older. Older works open in 0.4.1. The update needs about 171 MB free on the card.

## 0.3.0 – 30 December 2026

- **The parents' page is always there at home.** Once the home Wi-Fi is saved, a phone in the same network opens it at `eeekids.local`, without going to the child's computer first.
- **A phone is introduced once.** The first time, a parent scans the code on the screen, types a name and chooses 6 numbers. From then on that phone only asks for the 6 numbers. Each parent has their own, and phones can be removed.
- **One QR code instead of two.** Without a home Wi-Fi, a single code joins the `EeeKids` network and the page opens.
- The page guides parents through saving the home Wi-Fi and putting its icon on the phone's home screen.
- ***Mondo*, a new app on Geografia.** 197 countries, continent by continent, with flags, capitals, languages and a fact for each, and three games: find the country, travel through its neighbours, and the detective.

## 0.2.0 – 30 December 2026

- **Castles in *Architetto*.** Draw the walls in the plan and the towers appear at the corners. Then come gates, a moat of water or lava, buildings, and colours for stones, roofs and flags. An older version can't open a castle.
- ***Corpo umano*, a new app on Scienze.** The human body in five layers: skin, muscles, bones, organs and blood. There are 48 parts with three facts each, 8 close-ups, a heartbeat to hear, and two puzzles.
- **Steadier updates.** If a download is cut off or its files don't match, the Eee PC tries up to four times before it gives up, and comes back a few hours later. The check of the signature is as strict as before.
- When an update can't be installed, the parents' page says why with a short code, listed in [Updates](docs/updates.md#when-an-update-doesnt-arrive).
- `publish-update.bat` checks that all three public files are complete and belong together.

## 0.1.1 – 29 December 2026

- **Updates when you want them.** When a phone connects over the home Wi-Fi, the Eee PC looks for an update. The page then asks whether to install it now, with a restart, or at the next start.
- **"Suona", a new game in *Tastiera*.** Notes come down and must be played in time; each one is rated by how well it was timed. The instruments are now in a menu.
- **Clearer buttons.** *Home* is now *Esci* ("Leave") on the main screens of an app, and *Indietro* ("Back") on the inner ones.
- *Spegni la rete* ("Turn off the network") is at the top left of *Collega un telefono*.
- The parents' page and the reports show a readable version number, such as `0.1.1 · 29/12/2026`.

## 0.1.0 – 29 December 2026

The first public version. Its release has the date number `202612292123` as its tag, because readable numbers came right after it.

**Apps**

- *Spazio*, the launcher: six planets, *I miei lavori* and one-button copy to a USB stick.
- *Disegno*: brushes, rainbow, bucket and shapes, with stickers that can be resized and turned.
- *Architetto*: houses with two floors, balconies, many roofs, furniture and garden.
- *Tastiera*: a piano with five instruments, recording, a music staff and six songs to learn.
- *Meteoriti*: a spaceship game for mental arithmetic.
- *Italia*: 20 regions and 102 cities to explore, and games.
- *Scacchi*: chess against four robots or for two players.
- *Sistema solare*: 22 places to visit, and three games.

**Parents**

- A page for the phone, opened with a QR code: works, time limits, visible apps, volume and home Wi-Fi.
- Works can be deleted from the phone. The phone says when the connection is closed or lost.

**Security**

- The phone page needs the code on the screen and a PIN of 6 numbers.
- A new image has a firewall that lets nothing in, no remote login, and no command line for the child. These parts come only with the image, not with an update.

**Updates**

- Signed updates over the home Wi-Fi, which go back to the previous version by themselves if the new one doesn't work.
