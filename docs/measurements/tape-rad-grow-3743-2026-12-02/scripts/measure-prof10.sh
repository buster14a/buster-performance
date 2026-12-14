#!/usr/bin/env bash
# Per-symbol profiles of #3950's tree (eng8) on three RAD units, the flags kept as an array (measure-prof9.sh's
# bash -c string lost BUILD_GIT_HASH's quotes and profiled the full pipeline), each unit checked to stay on the path.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
kit=$PWD/raddebugger-tape-5b0d5f6
mkdir -p prof10
cat > prof10/loop.sh <<'EOR'
#!/usr/bin/env bash
kit=$1; unit=$2
source "$kit/options.sh"
cd "$kit/raddebugger/build"
for i in $(seq 1 20); do
    ~/buster-fast-bench/3743-claude-rad/eng8/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-prof10.o
done
EOR
cat > prof10/run.sh <<'EOR'
#!/usr/bin/env bash
kit=$1; unit=$2; out=$3
source "$kit/options.sh"
( cd "$kit/raddebugger/build" && BUSTER_TEST_TAPE_BAILS=/dev/shm/3743-prof10.bails ~/buster-fast-bench/3743-claude-rad/eng8/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-prof10.o )
echo "bails: $(cat /dev/shm/3743-prof10.bails 2>/dev/null | head -c 200)"
rm -f /dev/shm/3743-prof10.bails
perf record -q -e cycles:u -c 20011 -o "$out" -- ~/buster-fast-bench/3743-claude-rad/prof10/loop.sh "$kit" "$unit" > /dev/null 2>&1
EOR
chmod +x prof10/loop.sh prof10/run.sh
for unit in radbin/radbin_main raddbg/raddbg_main metagen/metagen_main; do
    name=$(basename $unit)
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./prof10/run.sh "$kit" "$unit" /dev/shm/3743-prof10.data
    perf report -i /dev/shm/3743-prof10.data --no-children --comm compiler --sort sym -q --stdio 2>/dev/null | head -70 > prof10/$name.txt
    rm -f /dev/shm/3743-prof10.data /dev/shm/3743-prof10.o
    echo "$name done"
done
echo done
} > measure-prof10.log 2>&1
