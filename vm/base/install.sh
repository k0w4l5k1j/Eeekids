#!/bin/bash
# Turns a minimal Debian 12 into the kid's base system. Run as root. Safe to run again.
set -euo pipefail
cd "$(dirname "$0")"
export DEBIAN_FRONTEND=noninteractive PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
echo '== Packages (this is the long part)'
apt-get update -q
apt-get -y -q -o Dpkg::Options::=--force-confdef -o Dpkg::Options::=--force-confold dist-upgrade      # the newest security fixes
apt-get install -y -q --no-install-recommends sudo kbd locales dbus libpam-systemd xauth xinit \
    xserver-xorg-core xserver-xorg-input-libinput x11-xserver-utils x11-xkb-utils xkb-data alsa-utils \
    fonts-dejavu-core libsdl2-2.0-0 libsdl2-ttf-2.0-0 libsdl2-image-2.0-0 \
    gcc libc6-dev libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev libqrencode-dev libx11-dev \
    python3 hostapd dnsmasq-base wpasupplicant isc-dhcp-client iw rfkill iproute2 wireless-regdb tzdata \
    openssh-client ca-certificates nftables
apt-get install -y -q --no-install-recommends util-linux-extra || true      # hwclock, to keep the time set from the phone
# our own program (eee-parents) starts these only while "Collega un telefono" is open
systemctl disable --now hostapd wpa_supplicant 2>/dev/null || true
systemctl mask hostapd wpa_supplicant 2>/dev/null || true

echo '== Italian texts'
sed -i 's/^# *it_IT.UTF-8 UTF-8/it_IT.UTF-8 UTF-8/' /etc/locale.gen
locale-gen

echo '== User kid'
id kid >/dev/null 2>&1 || useradd --create-home --shell /bin/bash kid
passwd -l kid >/dev/null            # no password: the only way in is the automatic login
usermod -aG audio,video,input kid
install -d -o kid -g kid /var/lib/eee

echo '== Programs'
install -d -m 755 /var/lib/eee-parents
install -d -m 755 /var/lib/eee-update; rm -f /var/lib/eee-update/{next,trial}
bash build.sh /
works="/home/kid/I miei lavori"
if [ ! -d "$works" ]; then          # two examples to try the page with; the kid's folder is never touched again
    install -d -o kid -g kid "$works"
    install -o kid -g kid -m 644 esempi/* "$works/"
fi
install -m 755 eee-guard /usr/local/sbin/eee-guard      # stays the same when the programs are updated
install -d /etc/eee
if [ -f update-key.pub ]; then echo "eeekids $(cut -d' ' -f1,2 update-key.pub)" > /etc/eee/update-signers; fi
if [ -f update-url.txt ]; then tr -d '\r' < update-url.txt > /etc/eee/update-url; fi
for u in eee-guard.service eee-guard-watch.service eee-update.service eee-update.timer; do install -m 644 "units/$u" /etc/systemd/system/; done
systemctl daemon-reload
systemctl enable eee-guard.service eee-guard-watch.service eee-update.timer
install -d /etc/X11/xorg.conf.d
cat > /etc/X11/xorg.conf.d/10-eee.conf <<'X'
Section "ServerFlags"
    Option "DontVTSwitch" "true"
    Option "DontZap" "true"
EndSection
Section "Device"
    Identifier "screen card"
    Driver "modesetting"
    Option "AccelMethod" "none"
EndSection
Section "InputClass"
    Identifier "touchpad"
    MatchIsTouchpad "on"
    Driver "libinput"
    Option "Tapping" "on"
EndSection
X

echo '== Automatic login'
# this is the kid's login "shell": there is no command line to fall back to, whatever is pressed
cat > /usr/local/sbin/eee-login.new <<'X'
#!/bin/bash
trap '' INT QUIT TSTP
export PATH=/usr/local/bin:/usr/bin:/bin
cd "$HOME" || exit 1
if [ $# = 0 ] && [ "$(tty)" = /dev/tty1 ]; then
    n=$(cat /var/lib/eee/boots 2>/dev/null || echo 0)
    b=$(cat /proc/sys/kernel/random/boot_id)
    if [ "$b" != "$(cat /var/lib/eee/boot_id 2>/dev/null)" ]; then
        echo $((n + 1)) > /var/lib/eee/boots
        echo "$b" > /var/lib/eee/boot_id
    fi
    startx /usr/local/lib/eee/session -- vt1 -nolisten tcp >/var/lib/eee/x.log 2>&1
fi
sleep 3
X
chmod 755 /usr/local/sbin/eee-login.new; mv /usr/local/sbin/eee-login.new /usr/local/sbin/eee-login
usermod -s /usr/local/sbin/eee-login kid
rm -f /home/kid/.bash_profile /home/kid/.bashrc /home/kid/.profile /home/kid/.bash_logout
printf 'kernel.sysrq = 0\n' > /etc/sysctl.d/90-eee-keys.conf
install -d /etc/systemd/system/getty@tty1.service.d
cat > /etc/systemd/system/getty@tty1.service.d/autologin.conf <<'X'
[Service]
ExecStart=
ExecStart=-/sbin/agetty --autologin kid --noclear %I $TERM
X
cat > /etc/sudoers.d/eee.new <<'X'
kid ALL=(root) NOPASSWD: /usr/bin/systemctl poweroff, /usr/local/lib/eee/admin-console, /usr/local/lib/eee/eee-usb copy *, /usr/local/lib/eee/eee-parents ""
X
chmod 440 /etc/sudoers.d/eee.new
visudo -cf /etc/sudoers.d/eee.new
mv /etc/sudoers.d/eee.new /etc/sudoers.d/eee
systemctl set-default multi-user.target
systemctl daemon-reload

echo '== Sound level'
amixer -q sset Master 80% unmute || echo 'no Master volume control'
amixer -q sset PCM 100% unmute || true
alsactl store || true
echo '== Installed'
