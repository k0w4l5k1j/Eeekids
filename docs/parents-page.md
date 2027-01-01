# Parents' page

Parents look after the child's computer from their phone, on a page in Italian, with nothing to install. This is the page of version 0.6.0. Versions 0.1 and 0.2 had one shared PIN, two QR codes, and a page that was there only while *Collega un telefono* was open.

## What parents can do

- Look at the child's works in their folders, download them (films as GIF, songs as MP3), put them in the bin or empty it, and send photos to the computer.
- Set the minutes per day and a time in the evening when it stops, or give 30 minutes more.
- Choose which apps are visible, the volume, and whether the computer really sleeps.
- See how the [week](#the-week-and-challenges) went, and send a challenge.
- Make everything [as new](#as-new).
- See at once when the connection is closed, and after about 20 seconds when it is lost.
- Save the home Wi-Fi, choose when to install an update, and download a report for whoever maintains the computer.

There are no limits until a parent sets one. Five minutes before the end the child sees a warning; then the computer [locks](#sleep-and-the-lock-screen).

## The week and challenges

*Settimana* ("Week") shows the minutes of the last seven days, day by day and app by app, how many answers were right at the first try, what is being practised in *Ripasso* and what was learnt. Mistakes are part of playing, and the page says so. The help in *Missioni* tells the child that parents can see this.

*Manda una sfida* ("Send a challenge") picks an app and something to do in it, with a message of up to 80 letters. It appears in *Missioni* and is worth two envelopes of stickers. At most five can be open at a time.

What the child writes in *Il mio diario* is not shown on the phone, only the minutes spent there. The diary has no lock: whoever uses the computer can open it, and its help says so.

## Sleep and the lock screen

![The lock screen](images/blocco.png)

The power button, the sleep key, the lid and *Spegni* all lead to the lock screen. The app that was open is paused and goes on later. The computer then sleeps; to wake it, press the power button. Switching off needs two seconds on *Tieni premuto: spegni* ("Hold: switch off").

When the time is over the screen says *Tempo scaduto!* ("Time's up!"), or *È ora di dormire!* ("Time for bed!") in the evening. A parent types their code there and chooses how much more time to give, or gives it from the phone. While the computer sleeps its Wi-Fi is off, so wake it before using the phone.

With *Sospensione vera* ("Real sleep") turned off on the phone, only the screen goes dark, and the computer switches itself off after half an hour.

## As new

*Riporta tutto come nuovo* ("Make everything as new") deletes the works and the progress in every game. It asks for the parent's code, offers to save the works on the phone first, and restarts the computer. The version of the programs stays.

*Prepara per un'altra famiglia* ("Prepare for another family") also deletes people, codes, phones, the home Wi-Fi and the limits. The computer then starts with the guide. Deleted data could still be partly recovered from the card, so write a new card before giving the computer to a stranger.

## How a phone connects

**The very first time**, a guide on the child's computer leads through four steps: choose the home Wi-Fi, scan a code, create a profile, put the icon on the phone.

![The guide for parents at the first start](images/guida.png)

The home Wi-Fi is chosen on the computer, and its password is typed there with the real keyboard. This works only while no parent has a profile. Afterwards the Wi-Fi is changed from the phone. *Senza Wi-Fi per ora* ("Without Wi-Fi for now") skips it and uses the computer's own network, as below.

![Choosing the home Wi-Fi](images/wifi.png)

**For each phone**, open *Collega un telefono* ("Connect a phone") on the child's computer and scan the QR code. Type a name and choose 6 numbers. From then on the phone is remembered, and the page only asks for the 6 numbers, again after 10 minutes without use.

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
