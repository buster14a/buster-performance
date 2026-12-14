#!/usr/bin/env bash
cd /home/david/buster-fast-bench/3824-claude-store || exit 1
status=0
while read -r o perm; do
    for t in base head; do
        objs=""; for f in $perm; do objs="$objs /home/david/buster-fast-bench/3824-claude-store/obj-$t/$f.o"; done
        cc -o /home/david/buster-fast-bench/3824-claude-store/exe/lua-$t-o$o $objs -lm -ldl || status=1
    done
done < orders.txt
for n in 0 528 1056 1584 2112 2640 3168 3696; do for t in base head; do cc -o /home/david/buster-fast-bench/3824-claude-store/exe/st-$t-s$n /home/david/buster-fast-bench/3824-claude-store/pad/pad$n.o /home/david/buster-fast-bench/3824-claude-store/obj-$t/speedtest1.o -lm || status=1; done; done
cd /home/david/buster-fast-bench/3824-claude-store/inputs/lua || exit 1
for e in /home/david/buster-fast-bench/3824-claude-store/exe/lua-*; do
    bad=''
    for s in calls tables strings arithmetic closures; do $e $s.lua > /home/david/buster-fast-bench/3824-claude-store/check/out.txt 2>&1; rc=$?; { [ $rc = 0 ] && cmp -s /home/david/buster-fast-bench/3824-claude-store/check/out.txt /home/david/buster-fast-bench/3824-claude-store/inputs/ref/$s-clang0.out; } || bad="$bad $s:$rc"; done
    echo "exe/$(basename $e) ${bad:-ok}" >> /home/david/buster-fast-bench/3824-claude-store/checks.txt
done
for e in /home/david/buster-fast-bench/3824-claude-store/exe/st-*; do
    d=$(mktemp -d /dev/shm/st3824s.XXXXXX) && mkdir $d/db $d/tmp && cd $d/db && SQLITE_TMPDIR=$d/tmp $e --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify speedtest1.db > /home/david/buster-fast-bench/3824-claude-store/check/st.txt 2>&1; rc=$?; cd /home/david/buster-fast-bench/3824-claude-store; rm -rf $d
    if [ $rc = 0 ] && grep -qx "Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739" /home/david/buster-fast-bench/3824-claude-store/check/st.txt; then echo "exe/$(basename $e) ok" >> /home/david/buster-fast-bench/3824-claude-store/checks.txt; else echo "exe/$(basename $e) failed:$rc $(grep 'Verification Hash' /home/david/buster-fast-bench/3824-claude-store/check/st.txt)" >> /home/david/buster-fast-bench/3824-claude-store/checks.txt; fi
done
exit $status
