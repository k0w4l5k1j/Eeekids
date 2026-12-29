# Security

The Eee PC belongs to a child, sits in a family's home and is looked after from far away. So it should need no attention, open no doors, and keep what is on it private. This page describes the finished image. The virtual machine is more open on purpose, because the PC works on it over SSH.

In 0.3.0, not released yet, the Eee PC stays on the home Wi-Fi and the parents' page is reachable there all the time, but only phones introduced before can try a code. The points below that say "only while the screen is open" are about 0.2.0. See [Coming in 0.3.0](parents-page.md#coming-in-030).

## No open doors

- **Firewall.** Nothing from outside gets in ([`firewall.nft`](../vm/base/firewall.nft)). The port of the parents' page opens only while *Collega un telefono* is on the screen, and only for the local network. IPv6 is off.
- **No remote login.** The SSH server is removed from the image, along with every key.
- **Wi-Fi is off** unless that screen is open or the computer looks for an update. It never joins a home network without a password.

## The child's account

- It has no password and no command line. Closing the launcher only starts it again.
- It can do four things as administrator: turn off, open the maintainer's console, copy to a USB stick, start the parents' page.
- The start menu can't be edited, and the special keyboard keys of the kernel are off.

## Phones and sticks

- The parents' page needs the code on the Eee PC's screen, new each time, and then the PIN. See [Parents' page](parents-page.md#how-it-is-protected).
- Nothing on a USB stick can be executed, and links on it are not followed.

## Updates

Only packages signed with the maintainer's key are installed. See [Updates](updates.md). They carry only the launcher and the apps: changes to the system, and Debian's own fixes, arrive with a new image. `make-image.bat` takes Debian's newest ones.

## Reports

Reports for the maintainer leave out network and phone names, hardware addresses and home addresses. They still describe the computer and its logs, so don't publish them.

## Checked when the image is made

`image.sh` looks for a login server, login keys, a missing firewall, a command line for the child and an open start menu. If it finds one, it stops and makes no image. A good one ends with `Security check: all closed`.

## Known limits

- The card is not encrypted: whoever takes it out can read it.
- The parents' page uses plain HTTP, protected by the Wi-Fi password.
- The maintainer's console is as strong as the password chosen when Debian was installed. Choose a long one.

## Found a problem?

Please don't describe it in a public issue. Use **Security → Report a vulnerability** on the project's GitHub page if it is there, or open an issue that only asks for a private contact.
