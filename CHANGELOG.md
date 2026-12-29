# Changelog

What changed in each version, newest first. The packages are on the [releases page](https://github.com/k0w4l5k1j/eeekids/releases). How versions are numbered is in [Updates](docs/updates.md#version-numbers).

## Not released yet

The next version will be 0.3.0.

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
