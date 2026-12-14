#!/usr/bin/env bash
# Zydis's amalgamation alone against raddbg_main.c on main+#3951's tree (grow4): stays on the path, its share of
# raddbg_main.c's cycles, and a per-symbol profile.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
kit=$PWD/raddebugger-tape-5b0d5f6
cc=$PWD/grow4/build/compiler
mkdir -p zyd1
cp zyd/zydis_only.c "$kit/raddebugger/src/zydis_only.c"
cat > zyd1/run.sh <<'EOR'
#!/usr/bin/env bash
kit=$1; cc=$2; unit=$3; out=$4
source "$kit/options.sh"
cd "$kit/raddebugger/build"
BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-zyd1.bails "$cc" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-zyd1.o
echo "$unit status $? bails: $(cat /dev/shm/3743-zyd1.bails 2>/dev/null | head -c 300)"
rm -f /dev/shm/3743-zyd1.bails
perf stat -r 10 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults -x, -o "$out.stat" "$cc" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-zyd1.o
cat "$out.stat"
EOR
cat > zyd1/loop.sh <<'EOR'
#!/usr/bin/env bash
kit=$1; cc=$2; unit=$3
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for i in $(seq 1 20); do
    "$cc" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-zyd1.o
done
EOR
chmod +x zyd1/run.sh zyd1/loop.sh
for unit in zydis_only raddbg/raddbg_main; do
    name=$(basename $unit)
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./zyd1/run.sh "$kit" "$cc" "$unit" "$PWD/zyd1/$name"
done
~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 20011 -o /dev/shm/3743-zyd1.data -- ./zyd1/loop.sh "$kit" "$cc" zydis_only > /dev/null 2>&1
perf report -i /dev/shm/3743-zyd1.data --no-children --comm compiler --sort sym -q --stdio 2>/dev/null | head -60 > zyd1/zydis_only.prof.txt
rm -f /dev/shm/3743-zyd1.data /dev/shm/3743-zyd1.o
echo done
} > measure-zyd1.log 2>&1
