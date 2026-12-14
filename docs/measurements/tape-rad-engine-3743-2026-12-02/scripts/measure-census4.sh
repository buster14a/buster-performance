#!/usr/bin/env bash
# The engine's census (census4: main 962a5c53f, eng1-src.patch, census4-full.patch): where the engine's time goes,
# by the macro each hit starts from, over RAD's five units and the X-list units. After measure-eng10.sh is done.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -q '^done' measure-eng10.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../census4 962a5c53f >/dev/null 2>&1
git -C census4 apply "$PWD"/census4-full.patch && git -C census4 diff --stat | tail -1
./bp-build.sh census4; tail -1 build-census4.log
mkdir -p census4-out
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
cat > census4-run.sh <<'EOR'
#!/usr/bin/env bash
cd ~/buster-fast-bench/3743-claude-rad
kit=$PWD/raddebugger-tape-5b0d5f6
out=$PWD/census4-out
source "$kit/options.sh"
for unit in "${rad_units[@]}"; do
    name=$(basename "$unit")
    (cd "$kit/raddebugger/build" && taskset -c 2 ~/buster-fast-bench/3743-claude-rad/census4/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-c4.o 2> "$out/$name.txt")
done
for f in xl-none xl-plain xl-paste xl-str xlist; do
    (cd xlist && taskset -c 2 ../census4/build/compiler --tape -c -w -O0 $f.c -o /dev/shm/3743-c4.o 2> "$out/$f.txt")
done
rm -f /dev/shm/3743-c4.o
EOR
chmod +x census4-run.sh
~/buster-fast-bench/exclusive.sh ./census4-run.sh
ls census4-out
echo done
} > measure-census4.log 2>&1
