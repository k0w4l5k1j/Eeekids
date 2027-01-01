# Getting started

These steps build the system in a virtual machine on Windows 10 or 11, and then an image for a real Eee PC. Steps 1, 3 and 4 are started by double-clicking a file in `vm/system/first-setup`. They are needed only once. After that, everything is in one window: `vm/EeeKids.bat`.

Download the project with **Code → Download ZIP** (or `git clone`) and keep the folder: the keys, logs and packages are saved inside `vm`.

## 1. Create the virtual machine

Run **`create-vm.bat`**. It offers to install VirtualBox if it is missing, downloads the Debian 12 32-bit installer, checks it against Debian's published checksum, and creates a machine called `EeePC-701`. It never touches an existing virtual machine.

## 2. Install Debian

Start the machine and follow the installer:

- user name: `eeeadmin` (the scripts suggest it), with a long password you will remember: it also goes into the image, and protects the maintainer's console;
- root password: leave it **empty**, so that `eeeadmin` can use `sudo`;
- software: untick every desktop, tick **SSH server** and **standard system utilities**.

## 3. Set the screen

Run **`setup-screen.bat`**. It sets 800×480 and slows the virtual processor down to about the speed of the real one. It asks for the Debian password a few times.

## 4. Install EeeKids

Run **`install-base.bat`**. It copies `vm/system/base` into the machine, installs what is needed, compiles the launcher and the apps, and restarts. When it finishes, the planets are on the screen.

The child's works are kept if you run it again. When you change something in `vm/system/base`, make an [update](updates.md#making-one) instead.

This step creates two keys on your PC:

| Key | Where | What for |
|---|---|---|
| `vm-key` | in `vm/system` | lets the scripts into the virtual machine |
| `eeekids-update` | in `.ssh` in your Windows user folder | signs updates; **keep a backup, and never share it** |

Neither goes into the image for the Eee PC, and `.gitignore` keeps `vm-key` out of the repository.

## 5. Make the image for a real Eee PC

> **If you are building your own version**, first change the address in `vm/system/base/update-url.txt` to your own releases, or delete that file to turn updates off.

Open **`vm/EeeKids.bat`** and press *Make the card image*. It installs Debian's newest fixes in the virtual machine and creates a `.img.gz` file in `vm/card-image`, without keys, logs or remote access, and with an Italian keyboard. Before the end you should read `Security check: all closed`. If a check fails, no image is made.

> **Warning:** the next step erases the USB stick or SD card completely.

The same image works on a USB stick, to try it, and on an SD card, to keep it. At the first start it grows to fill the whole stick or card. It starts clean, without the drawings made in the virtual machine.

Write the image with [balenaEtcher](https://etcher.balena.io/), put the stick or card into the Eee PC, press **Esc** while it starts, and choose it from the list.

During its first five starts it also checks the hardware, and writes a report on the small `EEE-REPORT` partition, which Windows can open. The report leaves out network names and addresses, but it describes the computer and its logs, so look through it before you share it.

## Useful keys

| Keys | What they do |
|---|---|
| Ctrl + Alt + A | Text console for the maintainer, protected by the `eeeadmin` password |
| Ctrl + Alt + F1 | Back from the console |
| Ctrl + Alt + P | Hardware test page (from the launcher) |
