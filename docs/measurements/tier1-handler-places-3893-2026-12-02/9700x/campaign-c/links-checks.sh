#!/usr/bin/env bash
cd /home/david/buster-fast-bench/3893-claude-unmerge-c || exit 1
status=0
for n in 0 528 1056 1584 2112 2640 3168 3696 4224 4752 5280 5808 6336 6864 7392 7920 8448 8976 9504 10032 10560 11088 11616 12144 12672 13200 13728 14256 14784 15312 15840 16368; do for t in base head; do cc -o /home/david/buster-fast-bench/3893-claude-unmerge-c/exe/st-$t-s$n /home/david/buster-fast-bench/3893-claude-unmerge-c/pad/pad$n.o /home/david/buster-fast-bench/3893-claude-unmerge-c/obj-$t/speedtest1.o -lm || status=1; done; done
for e in /home/david/buster-fast-bench/3893-claude-unmerge-c/exe/st-*; do
    d=$(mktemp -d /dev/shm/st3893.XXXXXX) && mkdir $d/db $d/tmp && cd $d/db && SQLITE_TMPDIR=$d/tmp $e --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify speedtest1.db > /home/david/buster-fast-bench/3893-claude-unmerge-c/check/st.txt 2>&1; rc=$?; cd /home/david/buster-fast-bench/3893-claude-unmerge-c; rm -rf $d
    if [ $rc = 0 ] && grep -qx "Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739" /home/david/buster-fast-bench/3893-claude-unmerge-c/check/st.txt; then echo "exe/$(basename $e) ok" >> /home/david/buster-fast-bench/3893-claude-unmerge-c/checks.txt; else echo "exe/$(basename $e) failed:$rc $(grep 'Verification Hash' /home/david/buster-fast-bench/3893-claude-unmerge-c/check/st.txt)" >> /home/david/buster-fast-bench/3893-claude-unmerge-c/checks.txt; fi
done
exit $status
