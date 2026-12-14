#!/usr/bin/env bash
# Per-symbol profiles of the pull request's build (final1) on three RAD units, each checked to stay on the path.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
kit=$PWD/raddebugger-tape-5b0d5f6
mkdir -p prof11
cat > prof11/loop.sh <<'EOR'
#!/usr/bin/env bash
kit=$1; unit=$2
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for i in $(seq 1 20); do
    ~/buster-fast-bench/3743-claude-rad/final1/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-prof11.o
done
EOR
cat > prof11/run.sh <<'EOR'
#!/usr/bin/env bash
kit=$1; unit=$2; out=$3
source "$kit/options.sh"
( cd "$kit/raddebugger/build" && BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-prof11.bails ~/buster-fast-bench/3743-claude-rad/final1/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-prof11.o )
echo "bails: $(cat /dev/shm/3743-prof11.bails 2>/dev/null | head -c 200)"
rm -f /dev/shm/3743-prof11.bails
perf record -q -e cycles:u -c 200003 -o "$out" -- ~/buster-fast-bench/3743-claude-rad/prof11/loop.sh "$kit" "$unit" > /dev/null 2>&1
EOR
chmod +x prof11/loop.sh prof11/run.sh
for unit in raddbg/raddbg_main radbin/radbin_main linker/lnk metagen/metagen_main; do
    name=$(basename $unit)
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./prof11/run.sh "$kit" "$unit" /dev/shm/3743-prof11.data
    perf report -i /dev/shm/3743-prof11.data --no-children --comm compiler --sort sym -q --stdio 2>/dev/null | head -70 > prof11/$name.txt
    rm -f /dev/shm/3743-prof11.data /dev/shm/3743-prof11.o
    echo "$name done"
done
echo done
} > measure-prof11.log 2>&1
