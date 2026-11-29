#!/bin/sh
# Find the R11S on the LAN by probing port 22 and checking the kernel string.
#   ./find-phone.sh [subnet-prefix]   e.g. 192.168.0
PREFIX="${1:-192.168.0}"
SSH_OPTS="-o BatchMode=yes -o ConnectTimeout=2 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null"
echo "scanning $PREFIX.0/24 ..."
for i in $(seq 1 254); do
	( timeout 1 sh -c "echo > /dev/tcp/$PREFIX.$i/22" 2>/dev/null && echo "$PREFIX.$i" ) &
done > /tmp/r11s-scan.$$ 2>/dev/null
wait
sort -u /tmp/r11s-scan.$$ | while read -r ip; do
	k=$(ssh $SSH_OPTS root@"$ip" 'uname -r' 2>/dev/null)
	case "$k" in *sdm660*|*Nan5heng*) echo "R11S: $ip (kernel $k)" ;; esac
done
rm -f /tmp/r11s-scan.$$
