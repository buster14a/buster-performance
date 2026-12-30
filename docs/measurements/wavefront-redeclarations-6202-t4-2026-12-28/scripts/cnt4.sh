#!/bin/bash
# cnt4.sh "ARM..." CORPUS... : sends /root/t4/pads-ARM dirs and runs count4.sh under the lock, waits up to 9 min and prints the ratios to the first arm
D=buster-fast-bench/claude-6202-t4-prof; chmod +x /root/t4/pads/count4.sh; rm -rf /tmp/p4; mkdir -p /tmp/p4/pads; cp /root/t4/pads/count4.sh /tmp/p4/
for a in $1; do case $a in base|head) ;; *) cp -r /root/t4/$a /tmp/p4/pads/$a;; esac; done
tar czf /tmp/p4.tgz -C /tmp/p4 .; tailscale ssh david@benchpress "cd ~/$D && rm -rf pads count4.done && tar xzf -" < /tmp/p4.tgz || exit 1
tailscale ssh david@benchpress "cd ~/$D; EXCLUSIVE_OWNER=claude-6202-t4-prof EXCLUSIVE_TITLE='T4 of #6202: counts at eight places, 25 s' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6970 nohup setsid ~/buster-fast-bench/exclusive.sh ./count4.sh '$1' ${*:2} > count4.log 2>&1 < /dev/null & sleep 1; echo sent"
