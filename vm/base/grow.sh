#!/bin/bash
# First start from a new card or stick: makes the system use all of it. Safe to stop halfway, it runs again next time.
export LC_ALL=C PATH=/usr/sbin:/usr/bin:/sbin:/bin
set -e
root=$(findmnt -no SOURCE /); disk=/dev/$(lsblk -no PKNAME "$root"); n=$(cat "/sys/class/block/$(basename "$root")/partition")
echo ', +' | sfdisk -q --no-reread --force -N "$n" "$disk"
partx -u -n "$n" "$disk"
resize2fs "$root"
rm -f /etc/eee/grow; sync
