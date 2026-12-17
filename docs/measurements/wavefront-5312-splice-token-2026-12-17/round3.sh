#!/bin/bash
# Final head (head2): Lua and musl pairs, corpus objects and wf_gates, one hold per run.
D=~/buster-fast-bench/5312-claude
B=$D/bin
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
K=~/buster-fast-bench/4961-fable52/corpora
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
X=~/buster-fast-bench/exclusive.sh
cd $D && rm -rf head && git clone -q --depth 1 https://github.com/buster14a/buster head && (cd head && git -c user.name=agent -c user.email=agent@localhost am -q ../5312-final.patch && git log --oneline -2)
M=$P/libc/musl
MI="-I$M/arch/x86_64 -I$M/arch/generic -I$P/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$P/musl-generated/obj/include -I$M/include"
LUA=$(ls $K/lua-src/*.c | grep -v '/luac.c$' | sort)
mkdir -p /dev/shm/5312-lua /dev/shm/5312-musl
for pad in 64 1040 2112; do
  echo "== pair Lua 33-unit batch pad $pad"
  (cd /dev/shm/5312-lua && $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 31 --pair -- base $B/cc-base-p$pad -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $LUA ::: head $B/cc-head2-p$pad -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $LUA 2>&1 | grep -E "after itself|^pair")
  echo "== pair musl batch pad $pad"
  (cd /dev/shm/5312-musl && $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 15 --pair -- base $B/cc-base-p$pad -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $MI -c $(cat $D/musl.list) ::: head $B/cc-head2-p$pad -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $MI -c $(cat $D/musl.list) 2>&1 | grep -E "after itself|^pair")
done
rm -rf /dev/shm/5312-lua /dev/shm/5312-musl
sed -i 's#\$B/buster-wf-cc-head "#$B/buster-wf-cc-head2 "#g' objcmp.sh
$X timeout -k 5 900 ./objcmp.sh > objcmp2.log 2>&1
./gates.sh > gates2.log 2>&1
echo "== round3 done $(date -u)"
