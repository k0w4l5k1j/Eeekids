# Parents' page

Parents look after the child's computer from their phone, on a page in Italian, with nothing to install. This is the page of version 0.3.0. Versions 0.1 and 0.2 had one shared PIN, two QR codes, and a page that was there only while *Collega un telefono* was open.

## What parents can do

- Look at the child's works, download or delete them, and send photos to the computer.
- Set the minutes per day and a time in the evening when it stops, or give 30 minutes more.
- Choose which apps are visible, and the volume.
- See at once when the connection is closed, and after about 20 seconds when it is lost.
- Save the home Wi-Fi, choose when to install an update, and download a report for whoever maintains the computer.

There are no limits until a parent sets one. Five minutes before the end the child sees a warning; then the app saves and closes, the screen says *Per oggi basta!* ("That's all for today!") and the computer turns off.

## How a phone connects

**The first time**, open *Collega un telefono* ("Connect a phone") on the child's computer and scan the QR code. Type a name and choose 6 numbers. From then on the phone is remembered, and the page only asks for the 6 numbers, again after 10 minutes without use.

- **Home Wi-Fi saved:** the Eee PC stays connected to it, and the page is always there at <http://eeekids.local>, or at the address shown on its screen.
- **No home Wi-Fi saved:** while that screen is open, the Eee PC makes its own network, `EeeKids`. The QR code joins it, and the page opens as the phone's "sign in to network" page. If it doesn't, open `10.7.7.1`.

Two cards on the page help to save the home Wi-Fi and to put the icon on the phone's home screen.

Each parent has a name and a code. Under *Impostazioni*, *Chi può entrare*, parents change them, add or remove a person, or unlink other phones. After an update from an older version, the old PIN belongs to a person called *Genitori*.

## How it is protected

- A phone that was never introduced can't even try a code. It is introduced only while *Collega un telefono* is open, with a secret in the QR code that is new every time, or by joining the computer's own network, whose password is on the same screen.
- After 5 wrong codes there is a wait, which gets longer. Each phone has its own count, so nobody can lock the others out. Changing a code asks for the old one.
- Only a hash of what identifies a phone is saved, and a phone not used for a year is forgotten.
- Each computer makes its own random network password of 12 letters and numbers.
- A home Wi-Fi without a password is refused.
- The firewall opens the page's port on the home Wi-Fi, and in the computer's own network while the screen is open. Only addresses of local networks can reach it.
- The home Wi-Fi password is not kept as typed, only as the derived key that Wi-Fi needs. That key still opens the home network, so it is in a file only root can read.

Its limit: the page uses plain HTTP, so it relies on the password of the Wi-Fi. Guests belong on the router's guest network. The rest is in [Security](security.md).

If a code is forgotten, another parent can remove that person and add them again. If nobody can enter, open the maintainer's console (Ctrl + Alt + A). This forgets every person and phone:

```sh
sudo /usr/local/lib/eee/eee-parents reset-pin
```

## In the virtual machine

There is no Wi-Fi card there, so the page pretends to have networks around. Open it on the PC at <http://localhost:8701> while the phone screen is open in the machine.
