# How it works

## From power-on to an app

1. GRUB starts Debian.
2. `eee-guard boot` puts a waiting update in place, if there is one.
3. The user `kid` is logged in automatically on the first console. That account has no password, no command line, and can't log in any other way.
4. X starts `session`, which sets 800×480 and keeps the launcher running. There is no window manager.
5. The launcher reads `apps.conf` and starts each app as a separate program. When the app ends, the launcher is back.
6. A few minutes later, `eee-update` looks for a new version, if a home Wi-Fi is saved.

## The pieces

Everything that ends up on the Eee PC is in [`vm/system/base`](../vm/system/base).

| File | What it is |
|---|---|
| `launcher.c` | Home, planets, USB copy, phone screens, time limits |
| `lavori.h` | *I miei lavori*: folders, search, bin. Part of the launcher |
| `rete.h` | Choosing the home Wi-Fi at the first start. Part of the launcher |
| `blocco.h` | Sleep and the lock screen, part of the launcher |
| `kit.h` | What all apps share: window, pictures, text, messages, safe saving |
| `disegno.c`, `architetto.c`, `robot.c` and so on | The apps, one file each, some with a `.h` file for their texts and levels |
| `immagini.h`, `campo.h` | Pictures to move, size and turn; a field to write in |
| `comune.h` | What the creative apps share: the question before leaving, hidden drafts, works of other apps |
| `aiuto.h`, `tasti.h` | The **?** button and its explanations, and the keyboard page |
| `suoni.h` | Short sounds, computed when they are needed |
| `batteria.h`, `canzoni_suono.h`, `tastiera_suono.h` | The sound of the music apps, shared with `eee-mp3` |
| `cartoni-gif.c`, `eee-mp3.c`, `mp3.h` | Turn a film into a GIF, and a song or rhythm into an MP3, when it is copied out |
| `missioni.c`, `premi.h` | The daily missions and the sticker albums, and how an app says that something was finished |
| `ripasso.c`, `ripasso.h` | Questions that went wrong and when they come back; how each day went |
| `sfide.conf` | The challenges that parents can send |
| `mercato_domande.h`, `letture_testi.h` | The questions of *Mercato* and the texts of *Letture* |
| `VERSION` | Name of the last version, such as `0.1.0` |
| `apps.conf` | Which app is on which planet, and the line that describes it |
| `eee-usb` | Finds a USB stick and copies works to it |
| `eee-parents`, `parents/index.html` | The [parents' page](parents-page.md) |
| `eee-update`, `eee-guard`, `units/` | [Updates](updates.md), and going back when one fails |
| `eee-test.c`, `hwreport.sh` | Hardware test page, and report of the first starts |
| `firewall.nft` | The firewall of the finished image |
| `grow.sh` | Makes the system fill the whole card at the first start |
| `install.sh` | Turns a minimal Debian into this system |
| `build.sh`, `pack.sh`, `image.sh` | Compile it, make an update package, make a bootable image |
| `art/` | Finished pictures and fonts |

[`vm/system/program`](../vm/system/program) is the Windows program that makes, tries and publishes updates, and [`vm/system/first-setup`](../vm/system/first-setup) the scripts that create the virtual machine. [`launcher-design`](../launcher-design) holds the Python scripts that draw the pictures.

## On the Eee PC

| Path | Content |
|---|---|
| `/usr/local/lib/eee` | Link to the version in use, inside `/usr/local/lib/eee-versions` |
| `/home/kid/I miei lavori` | The child's works, with folders one level deep; never changed by an update. `.cestino` in it is the bin |
| `/home/kid/.ripasso`, `.risposte`, `.tempo`, `.diario` and others | Progress of the apps, one file or folder each |
| `/home/kid/.bozze` | Drafts of works that were not saved yet |
| `/var/lib/eee` | Logs and the minutes used today |
| `/var/lib/eee-parents` | Parents' settings, readable by root only except for the limits |
| `/var/lib/eee-update` | State of the updates |
| `/etc/eee` | Address of the updates and the public key that must have signed them |

## How works are saved

Every work is a normal PNG picture, so it opens on any computer. Copies of films, songs and rhythms for the USB stick and the phone are turned into GIF and MP3; if that fails, the PNG is copied as it is. Apps that need more, such as the rooms of a house, the notes of a song or the sheets of a film, add their own data after the end of the picture, closed by an eight-letter mark. The file is written under a temporary name and swapped at the end, so a power cut can't ruin a work that was already saved.

## What the child's account may do

`sudo` allows exactly four things without a password: turn off, open the maintainer's console (which asks for its own password), copy works to a USB stick, and start the parents' page. A USB stick is mounted only during a copy, and nothing on it can be executed. More in [Security](security.md).

## Sleep

`eee-parents`, which runs as root, asks systemd to leave the power button, the sleep key and the lid alone (`systemd-inhibit`). The launcher reads those keys, shows the lock screen above every app and asks `eee-parents` for the real sleep (`systemctl suspend`). If `eee-parents` stops, systemd handles the keys again. All of this is in the update package, so it needed no new image.

To try it without the keys, start the launcher with `EEE_LOCKTEST=1`.

## Speed

The real processor runs at 630 MHz. A simple shell loop that takes 11.7 seconds there is how the virtual machine was calibrated (a processor cap of 3% on the PC where it was measured; yours may need another value, `$CpuCap` in the scripts). With `EEE_TIMES=1`, which `session` sets, apps write their drawing times to `/var/lib/eee/session.log`.
