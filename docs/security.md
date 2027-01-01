# Security

The Eee PC belongs to a child, sits in a family's home and is looked after from far away. So it should need no attention, open no doors, and keep what is on it private. This page describes the finished image. The virtual machine is more open on purpose, because the PC works on it over SSH.

## No open doors

- **Firewall.** Nothing from outside gets in ([`firewall.nft`](../vm/system/base/firewall.nft)). The one exception is the parents' page: its port is open to devices in the home network, and in the computer's own network while *Collega un telefono* is on the screen. At home the computer also answers to the name `eeekids.local`. IPv6 is off.
- **No remote login.** The SSH server is removed from the image, along with every key.
- **Choosing the Wi-Fi on the computer** is possible only while no parent has a profile. `eee-parents` decides that, not the launcher.
- **Wi-Fi** stays connected to the home network that parents saved. Without one it is on only while that screen is open. It never joins a home network without a password.

## The child's account

- It has no password and no command line. Closing the launcher only starts it again.
- It can do four things as administrator: turn off, open the maintainer's console, copy to a USB stick, start the parents' page.
- The start menu can't be edited, and the special keyboard keys of the kernel are off.

## Phones and sticks

- Turning films and songs into GIF and MP3 is done with the child's account, never as administrator.
- The parents' page only lets a phone try a code if it was introduced in front of the Eee PC's screen. See [Parents' page](parents-page.md#how-it-is-protected).
- Nothing on a USB stick can be executed, and links on it are not followed.

## The lock screen

- Any parent's code opens it when the time is over. After 5 wrong codes there is a wait, which gets longer, and restarting does not clear the count.
- It is there to respect the time limit, not to protect the data: before the time is over, anyone can press *Entra* and go in.

## Making everything as new

- It asks for the parent's code, on a phone that was already introduced.
- The deleting runs with the child's account, so it can't touch anything else, and it does not follow links. If the power goes, it finishes at the next start.

## Updates

Only packages signed with the maintainer's key are installed. See [Updates](updates.md). They carry only the launcher and the apps: changes to the system, and Debian's own fixes, arrive with a new image. *Make the card image* in the EeeKids program takes Debian's newest ones.

## Reports

Reports for the maintainer leave out network and phone names, hardware addresses and home addresses. They still describe the computer and its logs, so don't publish them.

## Checked when the image is made

`image.sh` looks for a login server, login keys, a missing firewall, a command line for the child and an open start menu. If it finds one, it stops and makes no image. A good one ends with `Security check: all closed`.

## Known limits

- The card is not encrypted: whoever takes it out can read it.
- *Riporta tutto come nuovo* deletes files but does not overwrite the card, so part of them could be recovered. For a stranger, write a new card.
- The parents' page uses plain HTTP, protected by the Wi-Fi password.
- The maintainer's console is as strong as the password chosen when Debian was installed. Choose a long one.

## Found a problem?

Please don't describe it in a public issue. Use **Security → Report a vulnerability** on the project's GitHub page if it is there, or open an issue that only asks for a private contact.
