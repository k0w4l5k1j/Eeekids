# Updates

> **State.** The first version is published, and its files have been downloaded from GitHub and checked. Making, signing and installing an update worked in the virtual machine. The real Eee PC has downloaded updates from GitHub over the home Wi-Fi: 0.1.0 was the first, and 0.5.0 was installed on 31 December 2026. 0.6.0 is published but not confirmed there yet.

The maintainer changes something, tries it in the virtual machine, and publishes it as a release here on GitHub. The Eee PC finds it over the home Wi-Fi.

## On the Eee PC

1. If a home Wi-Fi is saved, `eee-update` looks for a new version, at most about once a day. It also looks when a phone connects over the home Wi-Fi, and parents can ask for it from their page.
2. It downloads `latest.json` and `latest.json.sig` from the [latest release](https://github.com/k0w4l5k1j/eeekids/releases/latest), and stops unless they were signed with the maintainer's key.
3. If the version is newer, it downloads the package and compares its size and SHA-256 with `latest.json`.
4. It unpacks it into a folder of its own and checks that every program finds its libraries.
5. The parents' page asks whether to restart now or wait for the next start. At that start, `eee-guard` switches to the new version, as a trial.
6. If the launcher stays on and the tools answer, the version is kept. If not, the computer goes back to the one before and doesn't try that version again.

At least one older version stays on the disk. An update replaces only the programs: never the child's works, the parents' settings, `eee-guard` itself or Debian.

## When an update doesn't arrive

The Eee PC tries up to four times, then keeps the version it has and tries again by itself later. The parents' page shows a code:

| Code | What happened |
|---|---|
| `RETE` | No connection to the internet, or it was cut off. The page says this in words, without the code |
| `FIRMA` | `latest.json` and its signature don't match. Just after a release this can happen for a minute, while GitHub puts the new files in place |
| `PACCHETTO` | The package doesn't match its checksum |
| `FILE` | A file is missing or is not as expected |
| `SPAZIO` | The card is too full. The update to 0.6.0 needs about 200 MB free |
| `PROGRAMMI` | A program doesn't find its libraries on this system |

A code that comes back every time is for the maintainer. The report that parents can download has the details.

## Version numbers

Every version has two numbers:

| Number | Example | What for |
|---|---|---|
| Name | `0.1.1` | For people: release title and tag, package name, changelog, parents' page |
| Date number | `202612301015` | For the Eee PC: UTC date and time, and the only thing that decides what is newer |

The name has three parts. A version with only fixes raises the last one (`0.1.0` → `0.1.1`). Something new raises the middle one and starts the last one again (`0.1.1` → `0.2.0`). `1.0.0` is kept for when the system is considered finished.

[`vm/system/base/VERSION`](../vm/system/base/VERSION) holds the name of the last version that worked in the virtual machine. The EeeKids program writes it, so there is no need to edit it.

## A release

Each release has the tag `v<name>`, the title `EeeKids <name>`, and three files:

| File | Content |
|---|---|
| `eeekids-<name>.tar.xz` | The compiled programs, 32-bit, and their pictures |
| `latest.json` | Date number (`version`), `name`, `file`, `size`, `sha256` and `notes` |
| `latest.json.sig` | Signature of `latest.json`, made with `ssh-keygen -Y sign` |

Rules for every release:

- It must be marked **Set as the latest release**. The address in `vm/system/base/update-url.txt` ends in `/releases/latest/download`, so the Eee PC sees only that one. Left to itself, GitHub could rank the long tag of the first release higher.
- A trial is marked *pre-release*, and the Eee PC doesn't see it.
- Its tag and files are never changed or replaced. A fix is a new version.

The first release, 0.1.0, is the exception: its tag is the date number, `v202612292123`, and its `latest.json` has no `name`. Its tag and files must stay as they are.

## Making one

Open `vm/EeeKids.bat`. It starts the EeeKids program from its source, [`EeeKids.cs`](../vm/system/program/EeeKids.cs), with the .NET that is part of Windows. The yellow button is always the next step.

1. **Make the update.** It asks for the version number and for what is new. Then it builds the package in the virtual machine, signs it on the PC, installs it in the machine as the Eee PC would, restarts the machine and waits for the result.
2. **Try it in the VM.** It opens the machine, to use the new version as the child would. If the first step ended without an answer, this button asks the machine again.
3. Move the lines under *Not released yet* in [CHANGELOG.md](../CHANGELOG.md) to the new version.
4. **Publish it.** Only a version that worked in the machine can be published. With [GitHub CLI](https://cli.github.com/), signed in once with `gh auth login`, the upload happens by itself. Without it, the program opens the release page, already filled in, and a folder with the three files to drag onto it. Then it downloads them again, as the Eee PC would, and says if all is well.

The packages are kept in `vm/updates/<date number>`, and `vm/logs` has one file per day. In your own copy, change `Repo` near the top of `EeeKids.cs`.

## The key

The private key is created on the maintainer's PC, in `.ssh\eeekids-update` in the Windows user folder. It must never be in this repository, in the image or on the Eee PC, which only has the public half. Whoever has it can install programs on the child's computer; if it is lost, no more updates can be sent without someone sitting at the Eee PC. Keep a backup in a safe place.
