#!/bin/bash
# Copies this system into a bootable image for an SD card or USB stick. Run as root.
# usage: image.sh OUTPUT.img [SOURCE_ROOT]
set -euo pipefail
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin DEBIAN_FRONTEND=noninteractive
here=$(cd "$(dirname "$0")" && pwd); img=$1; src=${2:-/}
if [ "$src" = / ]; then
    echo '== Tools'
    apt-get update -q
    apt-get install -y -q --no-install-recommends rsync dosfstools fdisk iw rfkill iproute2 pciutils usbutils grub-pc-bin
fi
m=$(mktemp -d /var/tmp/eee-img.XXXX); loop=
cleanup() {
    set +e
    for d in dev/pts dev proc sys; do mountpoint -q "$m/$d" && umount "$m/$d"; done
    mountpoint -q "$m" && umount "$m"
    [ -n "$loop" ] && losetup -d "$loop"
    [ -n "${l1:-}" ] && losetup -d "$l1"
    [ -n "${l2:-}" ] && losetup -d "$l2"
    rmdir "$m"
}
trap cleanup EXIT

if [ "$src" = / ] && ! { [ -s /etc/eee/update-signers ] && [ -x /usr/local/sbin/eee-guard ]; }; then
    echo 'This VM can not take updates yet. Run install-base.bat first, then this again.'; exit 1
fi
echo '== Empty image'
used=$(du -sxm --exclude=var/tmp --exclude=var/cache/apt "$src" 2>/dev/null | cut -f1)
root_mb=$(( used * 115 / 100 + 400 ))
rm -f "$img"; truncate -s $(( root_mb + 66 ))M "$img"
# 1 MB gap for the boot loader, 64 MB for the report (Windows reads it), the rest for the system
printf 'label: dos\nstart=2048, size=131072, type=c\nstart=133120, type=83, bootable\n' | sfdisk -q "$img"
end=$(( $(stat -c %s "$img") - 133120 * 512 ))
loop=$(losetup -f --show "$img")
l1=$(losetup -f --show -o $(( 2048 * 512 )) --sizelimit $(( 131072 * 512 )) "$img")
l2=$(losetup -f --show -o $(( 133120 * 512 )) --sizelimit $end "$img")
mkfs.vfat -n EEE-REPORT "$l1" >/dev/null
mkfs.ext4 -q -L eee-root -O ^metadata_csum_seed,^orphan_file "$l2" 2>/dev/null || mkfs.ext4 -q -L eee-root "$l2"
mount "$l2" "$m"

echo '== Copying the system'
rsync -aHAXx --exclude='/var/tmp/*' --exclude='/tmp/*' --exclude='/var/cache/apt/*' --exclude='/var/log/journal/*' \
    --exclude=/root/eee-base --exclude=/root/eee-site --exclude=/var/lib/eee-update --exclude=/root/.ssh --exclude=/swapfile --exclude=/lost+found "${src%/}/" "$m/"

echo '== Settings for the Eee PC'
uuid=$(blkid -s UUID -o value "$l2")
echo "UUID=$uuid / ext4 noatime,commit=60,errors=remount-ro 0 1
tmpfs /tmp tmpfs size=256M 0 0" > "$m/etc/fstab"
echo eeekids > "$m/etc/hostname"
printf '127.0.0.1 localhost\n127.0.1.1 eeekids\n' > "$m/etc/hosts"
printf 'XKBMODEL="pc105"\nXKBLAYOUT="it"\nXKBVARIANT=""\nXKBOPTIONS=""\nBACKSPACE="guess"\n' > "$m/etc/default/keyboard"
rm -f "$m"/etc/console-setup/cached_*
[ -d "$m/etc/network" ] && printf 'auto lo\niface lo inet loopback\n' > "$m/etc/network/interfaces"
# nothing private from the VM: no key, no remote access, no logs, no counters
rm -f "$m"/etc/ssh/ssh_host_* "$m"/etc/systemd/system/multi-user.target.wants/ssh.service "$m"/etc/systemd/system/sshd.service \
    "$m"/var/lib/systemd/random-seed "$m"/var/lib/eee/* "$m"/var/lib/eee-parents/* "$m"/home/*/.bash_history "$m"/root/.bash_history
# the kid starts with an empty computer: no drawings, games or examples from the VM
if [ -d "$m/home/kid" ]; then
    find "$m/home/kid" -mindepth 1 -maxdepth 1 ! -name .bash_profile ! -name .bashrc ! -name .profile ! -name .bash_logout -exec rm -rf {} +
    install -d -o kid -g kid "$m/home/kid/I miei lavori"
fi
: > "$m/etc/machine-id"
install -d "$m/etc/eee"
rm -f "$m/etc/eee/update-url"                           # the VM may be set to its own test updates
if [ -f "$here/update-url.txt" ]; then tr -d '\r' < "$here/update-url.txt" > "$m/etc/eee/update-url"; fi
install -m 755 "$here/hwreport.sh" "$m/usr/local/sbin/eee-hwreport"      # outside the versions, so an update keeps it
install -m 755 "$here/grow.sh" "$m/usr/local/sbin/eee-grow"; touch "$m/etc/eee/grow"
rm -f "$m/etc/localtime"; ln -s /usr/share/zoneinfo/Europe/Rome "$m/etc/localtime"; echo Europe/Rome > "$m/etc/timezone"
cat > "$m/etc/systemd/system/eee-grow.service" <<'X'
[Unit]
Description=Use the whole card
ConditionPathExists=/etc/eee/grow
[Service]
Type=oneshot
ExecStart=/usr/local/sbin/eee-grow
[Install]
WantedBy=multi-user.target
X
ln -sf ../eee-grow.service "$m/etc/systemd/system/multi-user.target.wants/eee-grow.service"
cat > "$m/etc/systemd/system/eee-hwreport.service" <<'X'
[Unit]
Description=Hardware report of the first starts
After=sound.target systemd-udev-settle.service
[Service]
ExecStart=/usr/local/sbin/eee-hwreport
[Install]
WantedBy=multi-user.target
X
ln -sf ../eee-hwreport.service "$m/etc/systemd/system/multi-user.target.wants/eee-hwreport.service"
install -d "$m/etc/initramfs-tools/conf.d"
echo 'RESUME=none' > "$m/etc/initramfs-tools/conf.d/resume"
echo 'MODULES=most' > "$m/etc/initramfs-tools/conf.d/driver-policy"
# the Eee PC knows its own screen size, so no forced mode here
sed -i -e '/^GRUB_GFX/d' -e '/^GRUB_TERMINAL=/d' -e '/^GRUB_DISABLE_OS_PROBER=/d' -e 's/^GRUB_TIMEOUT=.*/GRUB_TIMEOUT=2/' \
    -e "s/^GRUB_CMDLINE_LINUX_DEFAULT=.*/GRUB_CMDLINE_LINUX_DEFAULT=\"${EEE_CMDLINE:-quiet}\"/" "$m/etc/default/grub"
printf 'GRUB_TERMINAL=console\nGRUB_DISABLE_OS_PROBER=true\n' >> "$m/etc/default/grub"

echo '== Boot files'
for d in dev dev/pts proc sys; do mount --bind "/$d" "$m/$d"; done
if [ "$src" = / ]; then bash "$here/build.sh" "$m"; fi
if [ -x "$m/usr/bin/setupcon" ]; then chroot "$m" setupcon --save-only --force || true; fi    # keyboard and font for the admin console
chroot "$m" update-initramfs -u -k all
grub-install --target=i386-pc --boot-directory="$m/boot" --modules='biosdisk part_msdos ext2 search_fs_uuid' "$loop"
# written by hand: update-grub would describe the VM's disk, not this one
k=$(basename "$(find "$m/boot" -name 'vmlinuz-*' | sort -V | tail -1)"); v=${k#vmlinuz-}
cmd=$(. "$m/etc/default/grub"; echo "${GRUB_CMDLINE_LINUX_DEFAULT:-quiet}")
cat > "$m/boot/grub/grub.cfg" <<X
set timeout=2
set default=0
search --no-floppy --fs-uuid --set=root $uuid
menuentry 'EeeKids' { linux /boot/vmlinuz-$v root=UUID=$uuid ro $cmd
  initrd /boot/initrd.img-$v }
menuentry 'EeeKids (safe start)' { linux /boot/vmlinuz-$v root=UUID=$uuid ro nomodeset systemd.unit=multi-user.target
  initrd /boot/initrd.img-$v }
X
sync
for d in dev/pts dev proc sys; do umount "$m/$d"; done
umount "$m"
e2fsck -fp "$l2" || [ $? -le 1 ]
echo "== Image ready: $(( $(stat -c %s "$img") / 1000000 )) MB"
