# Credits

## In this repository

| What | From | Licence |
|---|---|---|
| Rubik fonts, in `vm/system/base/art` and `launcher-design/fonts` | [The Rubik Project Authors](https://github.com/googlefonts/rubik) | [SIL Open Font License 1.1](vm/system/base/art/OFL.txt) |
| Borders of the Italian regions, and places of the cities, in the app *Italia* | [ISTAT](https://www.istat.it/), 1 January 2026, through [guglielmo/geojson-italy](https://github.com/guglielmo/geojson-italy) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Changed: simplified and turned into pictures |
| Neighbouring countries and lakes in the same app, and the coastlines of the Earth in *Sistema solare* | [Natural Earth](https://www.naturalearthdata.com/) | Public domain |
| Maps of the countries in the app *Mondo* | [Natural Earth](https://www.naturalearthdata.com/), Italian point of view | Public domain. Changed: simplified and turned into pictures |
| Flags in *Mondo*, *Bandiere* and *Memoria* | [flag-icons](https://github.com/lipis/flag-icons) | [MIT](vm/system/base/art/mondo_bandiere_licenza.txt). This text must stay with the app |
| MP3 encoder [`mp3.h`](vm/system/base/mp3.h), used only by `eee-mp3` | [shine 3.1.1](https://github.com/toots/shine), by Gabriel Bouvigne, Patrick Roberts, Pete Everett, Jean-Georges Fritsch and others | [GNU Library General Public License 2](vm/system/base/mp3-LICENZA.txt). Changed: joined into one file, two shifts corrected; the top of the file says more. This text must stay with the program |
| Number of people in *Mondo* | [Unicode CLDR](https://cldr.unicode.org/) | [Unicode License](https://www.unicode.org/license.txt) |

The population and area figures in *Italia* are ISTAT data of 1 January 2026, read on [tuttitalia.it](https://www.tuttitalia.it/) and rounded.

The 96 problems in *Scacchi* were made for this project by a program that plays random games, and checked move by move with [python-chess](https://github.com/niklasf/python-chess), which is not included.

The facts in *Animali* and *Corpo umano* were written for this project. The sources they were checked against are named at the top of [`animali_dati.h`](vm/system/base/animali_dati.h), [`animali_livelli.h`](vm/system/base/animali_livelli.h) and [`corpo_dati.h`](vm/system/base/art/corpo_dati.h).

The melodies in *Tastiera* and *Canzoni* are simple arrangements of traditional or public-domain tunes. All other pictures were drawn for this project.

The credit for the map must stay visible in the app, also in a changed version.

## Used, but not included

[Debian](https://www.debian.org/), [SDL2](https://www.libsdl.org/) with SDL_image and SDL_ttf, [libqrencode](https://fukuchi.org/works/qrencode/), Python, hostapd, dnsmasq and wpa_supplicant are installed from Debian's packages, each under its own licence.

Asus and Eee PC are trademarks of ASUSTeK Computer Inc. This project is not connected with Asus.

Made with the help of [Claude](https://claude.com/claude-code).
