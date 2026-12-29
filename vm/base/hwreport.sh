#!/bin/bash
# Runs at the first 5 starts of a new image (later: put a file named again.txt on EEE-REPORT): turns the sound on, checks the hardware and
# saves the results on the small EEE-REPORT partition, which Windows can read.
export LC_ALL=C PATH=/usr/sbin:/usr/bin:/sbin:/bin
m=/run/eee-fat; mkdir -p $m
if [ "$(cat /var/lib/eee/boots 2>/dev/null || echo 0)" -gt 5 ]; then
    mount -o ro LABEL=EEE-REPORT $m && { [ -e $m/again.txt ]; a=$?; umount $m; [ $a = 0 ]; } || exit 0
fi
say() { echo "$1" > /run/eee-report; chmod 644 /run/eee-report; }
say 'Controllo del computer in corso, aspetta un minuto...'
for c in Master PCM Speaker Headphone Front LineOut 'Line Out' iSpeaker; do
    amixer -q sset "$c" 85% unmute 2>/dev/null
done
rfkill unblock all 2>/dev/null
sleep 25        # let the desktop page finish starting, so the speed test is fair

s=$(date +%s%N); i=0; while [ $i -lt 200000 ]; do i=$((i+1)); done; e=$(date +%s%N)
speed=$(( (e - s) / 1000000 ))

mkdir -p -m 700 /run/eee-parents; exec 9>/run/eee-parents/lock; flock -w 60 9      # not while a phone is connected
nets=0; scan='no wireless card found'
for d in /sys/class/net/*/wireless; do
    [ -e "$d" ] || continue
    n=$(basename "$(dirname "$d")")
    ip link set "$n" up
    sleep 3
    scan=$(iw dev "$n" scan 2>&1)
    nets=$(grep -c '^BSS ' <<<"$scan")
    scan="$n: $nets networks found; $(grep -v -e SSID -e '^BSS' <<<"$scan" | head -2 | tr '\n' ' ')"
done
exec 9>&-
own=$(timeout 100 /usr/local/lib/eee/eee-parents check 2>/run/eee-parents/check.log)       # can the card make its own network?

disk=$(lsblk -no PKNAME "$(findmnt -no SOURCE /)")
read_speed=$(dd if="/dev/$disk" of=/dev/null bs=1M count=64 iflag=direct 2>&1 | tail -1)

ok=no
if mount LABEL=EEE-REPORT $m; then
    f=$m/report.txt
    {
        echo "EEE REPORT boot $(cat /var/lib/eee/boots 2>/dev/null)"
        echo "SPEED $speed"; echo "WIFI $scan"; echo "OWN-NETWORK $own"; echo "DISK $read_speed"
        echo '--- cpu, memory'; grep -m1 'model name' /proc/cpuinfo; grep MHz /proc/cpuinfo; free -m
        echo '--- space'; df -h /; systemctl status eee-grow --no-pager | tail -n 4; date; cat /usr/local/lib/eee/version
        echo '--- boot time'; systemd-analyze; systemd-analyze blame | head -15
        echo '--- devices'; lspci -nnk; lsusb; lsblk; rfkill
        echo '--- wifi'; iw reg get; iw phy | sed -n '/Supported interface modes/,/Band/p;/Frequencies/,/Supported commands/p;/Supported Ciphers/,/Available/p'; cat /run/eee-parents/check.log /run/eee-parents/hostapd.log
        echo '--- input'; grep -E '^N:|^H:' /proc/bus/input/devices
        echo '--- sound'; aplay -l; amixer
        echo '--- screen'; cat /var/lib/eee/session.log; tail -n 40 /var/lib/eee/x.log
        echo '--- warnings'; journalctl -b -p warning --no-pager | tail -n 150
    } > $f 2>&1
    sync; umount $m && ok=yes
fi
if [ $ok = yes ]; then say "Rapporto salvato. Reti Wi-Fi trovate: $nets. Rete propria: ${own/WORKS/sì}. Velocità: $speed ms."
else say 'Rapporto NON salvato.'; fi

# once more later, when the launcher has been used: how smooth it was
sleep 240       # time to try a phone
if mount LABEL=EEE-REPORT $m; then
    { echo "--- launcher log"; cat /var/lib/eee/session.log; free -m
        echo '--- parents page'; cat /var/lib/eee-parents/log; tail -n 40 /run/eee-parents/{hostapd,dnsmasq,wpa,dhcp}.log; } >> $m/report.txt 2>&1
    sync; umount $m
fi
