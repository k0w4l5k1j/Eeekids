# Making a new app

An app is one C file that includes [`kit.h`](../vm/base/kit.h). `disegno.c` is a good example to read first.

## Rules every app follows

- It fits in 800×480, with **Esci** at the top left on its main screens, **Indietro** on the inner ones, and the **?** button next to it, which `kit_start` adds. Nothing may cover the drawing or the game.
- All texts are in Italian, short, and written for a child.
- It looks like the others: Rubik, the *Spazio* colours in `kit.h`, round buttons.
- One yellow button per screen, for the main action. White is for other actions, green for *Aiuto* (a hint), red only for deleting and turning off.
- The top bar comes from `card_barra`: Esci, **?**, title, undo, redo, Nuovo, Apri, Salva, always in that order.
- Right click opens `menu_destro`. The wheel zooms or scrolls and never turns. R turns, F flips, Canc deletes, and Ctrl + C, X, V, D, Z, Y, S, O and N do what they do everywhere.
- Levels are called *Facile*, *Medio*, *Difficile* and *Esperto*, and none is locked.
- `aiuto_tell` points to a function that explains the screen of the moment. It opens by itself the first time. Its last page lists the keys that really work there, with `aiuto_key`. See the top of [`aiuto.h`](../vm/base/aiuto.h).
- It calls `fatto("prova")` from `premi.h` when something is finished, if it should be part of the missions. Then it also needs a row in `missioni.c`.
- It works with the touchpad and with the keyboard.
- It draws again only what changed. On the Eee PC a full screen costs time.
- Works go to *I miei lavori* through `save_work` or `save_png`, and only when the child saves. Before leaving, `chiedi_salva` from [`comune.h`](../vm/base/comune.h) asks what to do with unsaved work.
- `bozza_salva` keeps a hidden draft every few seconds, and on `SDL_QUIT`. The next opening goes on from it.
- Works of other apps are chosen with `scegli_lavoro`.
- It keeps the draft and ends on `SDL_QUIT`, without asking anything. The launcher sends `SIGTERM` when the time for today is over, and SDL turns that into `SDL_QUIT`.
- It passes unused Ctrl + Alt combinations to `kit_key`, so the maintainer's console always opens.

## Smallest possible app

```c
/* Prova: a small example. */
#include "kit.h"

int main(void)
{
    SDL_Event e;
    kit_start("Prova");                                 /* window, fonts, folders */
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);
    text(f28, "Ciao!", W / 2, 200, WHITE, 1, 0);        /* 1 = centred */
    SDL_UpdateWindowSurface(win);
    while (SDL_WaitEvent(&e)) {
        if (e.type == SDL_QUIT) break;
        if (e.type == SDL_KEYDOWN && !kit_key(&e.key) && e.key.keysym.sym == SDLK_ESCAPE) break;
    }
    return 0;
}
```

## Add it to the launcher

1. Save it as `vm/base/prova.c` and add `prova` to the list in `build.sh`.
2. Add a line to `apps.conf`: `planet|picture|name|command`, for example `5|prova|Prova|/usr/local/lib/eee/prova`. A planet holds at most five apps. A line `#=prova|A few words` under it says what one does there.
3. Put its picture in `art/moon_prova.png`, in the same size as the other `moon_` files.
4. Run `install-base.bat` to see it in the virtual machine.

## Run it on your own computer

On Debian or Ubuntu:

```sh
sudo apt install gcc libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev libqrencode-dev libx11-dev
cd vm/base
EEE_PACK=/tmp/eee bash build.sh      # compiles into /tmp/eee, installs nothing
EEE_DIR=/tmp/eee /tmp/eee/disegno
```

Works are saved in `I miei lavori` in your home folder. To try it without one, start it with another `HOME`.

## Pictures

The scripts in `launcher-design` draw the pictures and write them to `vm/base/art`. They need Python 3, Google Chrome and ImageMagick, and are run from their own folder: `art.py` for the launcher, `art_<app>.py` for each app. `art_colora.py` makes the pages to colour of *Disegno*, and most of the newer scripts need Pillow. `art_fumetti.py` and `art_animali.py` take shapes from `art_cartoni.py` and `animali_disegni.py`. `modelli_mattoncini.py` holds the models of *Mattoncini*, and `art_bandiere.py` needs the npm package `flag-icons`. `art_computer.py` draws the planet *Computer*. `esempi.py` and `esempio_animali.py` made example pictures for the help; `esempio_animali.py` needs screenshots that are not in the repository. `art_ritmi.py` needs `art_canzoni.py` beside it. `art_corpo.py` takes its shapes from `corpo_art.py` and needs Pillow. The maps, flags and texts of *Mondo* come from `launcher-design/mondo`: `paesi.txt` holds the texts, `dati.py` and `figure.py` make the files. `art_italia.py` also needs NumPy, Pillow, Shapely and the map files named at its top. The chess problems come from `launcher-design/scacchi`, which needs the Python package `chess`. You only need these scripts to change a picture, not to build the system.
