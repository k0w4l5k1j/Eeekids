# Parents' page

On the home screen of the child's computer, *Collega un telefono* ("Connect a phone") shows a QR code. The phone opens a page, in Italian, with nothing to install.

## What parents can do

- Look at the child's works, download or delete them, and send photos to the computer.
- Set the minutes per day and a time in the evening when it stops, or give 30 minutes more.
- Choose which apps are visible, and the volume.
- See at once when the connection is closed, and after about 20 seconds when it is lost.
- Save the home Wi-Fi, choose when to install an update, and download a report for whoever maintains the computer.

There are no limits until a parent sets one. Five minutes before the end the child sees a warning; then the app saves and closes, the screen says *Per oggi basta!* ("That's all for today!") and the computer turns off.

## How the phone connects

- **No home Wi-Fi saved:** the Eee PC makes its own network, `EeeKids`. The first QR code joins it, the second opens the page.
- **Home Wi-Fi saved:** the Eee PC joins it, and one QR code opens the page.

The Wi-Fi is on only while that screen is open, or while the computer looks for an update. Its own network turns off after 10 minutes without use.

## How it is protected

- The QR code holds a secret that is new every time the screen is opened. Without seeing the screen, nobody can even try a PIN.
- The first phone that connects chooses a PIN of 6 numbers. After 5 wrong tries there is a wait, which gets longer and doesn't start again when the screen is closed.
- Each computer makes its own random network password of 12 letters and numbers.
- A home Wi-Fi without a password is refused.
- The firewall opens the page's port only while the screen is open, and only for the local network.
- The home Wi-Fi password is not kept as typed, only as the derived key that Wi-Fi needs. That key still opens the home network, so it is in a file only root can read.

Its limit: the page uses plain HTTP, so it relies on the password of the Wi-Fi. The rest is in [Security](security.md).

If the PIN is forgotten, open the maintainer's console (Ctrl + Alt + A) and run:

```sh
sudo /usr/local/lib/eee/eee-parents reset-pin
```

## In the virtual machine

There is no Wi-Fi card there, so the page pretends to have networks around. Open it on the PC at <http://localhost:8701> while the phone screen is open in the machine.
