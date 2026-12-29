# Parents' page

On the home screen of the child's computer, *Collega un telefono* ("Connect a phone") shows a QR code. The phone opens a page, in Italian, with nothing to install.

This page describes version 0.2.0, the newest release. The code in this repository is already the next one: see [Coming in 0.3.0](#coming-in-030).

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

## Coming in 0.3.0

- **At home, the page is always reachable.** With the home Wi-Fi saved, the Eee PC stays connected and answers at <http://eeekids.local>, or at the address shown on its screen.
- **A phone is introduced once**, with *Collega un telefono*: scan the code, type a name, choose 6 numbers. The phone is then remembered, and the page only asks for the 6 numbers, again after 10 minutes without use.
- **Each parent has a name and a code.** Under *Impostazioni*, *Chi può entrare*, parents change them, add or remove a person, or unlink other phones. The PIN of an older version becomes the person *Genitori*.
- **Without a home Wi-Fi there is one QR code.** It joins the `EeeKids` network, and the page opens as the phone's "sign in to network" page. If it doesn't, open `10.7.7.1`.
- Two cards on the page help to save the home Wi-Fi and to put the icon on the phone's home screen.

What changes in the protection:

- A phone that was never introduced can't even try a code. A phone is introduced only while *Collega un telefono* is open, with the code on the screen.
- Wrong codes are counted for each phone, so nobody can lock the others out. Changing a code asks for the old one.
- Only a hash of what identifies a phone is saved, and a phone not used for a year is forgotten.
- The page's port is now open the whole time on the home Wi-Fi, to devices in that network. Guests belong on the router's guest network.

`reset-pin` will forget every person and phone.

## In the virtual machine

There is no Wi-Fi card there, so the page pretends to have networks around. Open it on the PC at <http://localhost:8701> while the phone screen is open in the machine.
