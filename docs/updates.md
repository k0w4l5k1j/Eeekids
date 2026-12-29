# Updates

> **Not published yet.** Good, old, forged, damaged and broken updates were tried over a simulated home Wi-Fi. Making, signing and installing one with `make-update.bat` worked in the virtual machine. Publishing, a real download from GitHub and an update of the real Eee PC have not been tried yet.

The maintainer changes something, tries it in the virtual machine, and publishes it as a release here on GitHub. The Eee PC finds it over the home Wi-Fi.

## On the Eee PC

1. If a home Wi-Fi is saved, `eee-update` looks for a new version, at most about once a day. Parents can also ask for it from their page.
2. It downloads `latest.json` and `latest.json.sig` from the [latest release](https://github.com/k0w4l5k1j/eeekids/releases/latest), and stops unless they were signed with the maintainer's key.
3. If the version is newer, it downloads the package and compares its size and SHA-256 with `latest.json`.
4. It unpacks it into a folder of its own and checks that every program finds its libraries.
5. At the next start, `eee-guard` switches to the new version, as a trial.
6. If the launcher stays on and the tools answer, the version is kept. If not, the computer goes back to the one before and doesn't try that version again.

At least one older version stays on the disk. An update replaces only the programs: never the child's works, the parents' settings, `eee-guard` itself or Debian.

## A release

Each release has the tag `v<version>`, where the version is the UTC date and time, such as `v202612291830`, and three files:

| File | Content |
|---|---|
| `eeekids-<version>.tar.xz` | The compiled programs, 32-bit, and their pictures |
| `latest.json` | Version, file name, size, SHA-256 and what is new |
| `latest.json.sig` | Signature of `latest.json`, made with `ssh-keygen -Y sign` |

The address in `vm/base/update-url.txt` ends in `/releases/latest/download`, which GitHub always points to the newest release. Releases marked as *pre-release* are skipped, so they are safe for trials. A published release is never changed: a fix is a new, higher version.

## Making one

1. Run `vm/make-update.bat`. It compiles the package in the virtual machine, signs it on the PC, installs it in the machine as the Eee PC would, restarts it and waits for the result.
2. If it says that the update works, the three files are in `vm/updates/<version>`.
3. Run `vm/publish-update.bat`. It takes the newest version that worked in the machine, asks for confirmation, and uploads the three files as a release. With [GitHub CLI](https://cli.github.com/), signed in once with `gh auth login`, it does everything by itself. Without it, it opens the release page, already filled in, and a folder with the three files to drag onto it. In your own copy, change `$Repo` at the top of `publish-update.ps1`.

## The key

The private key is created on the maintainer's PC, in `.ssh\eeekids-update` in the Windows user folder. It must never be in this repository, in the image or on the Eee PC, which only has the public half. Whoever has it can install programs on the child's computer; if it is lost, no more updates can be sent without someone sitting at the Eee PC. Keep a backup in a safe place.
