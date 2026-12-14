#!/usr/bin/env bash
# fast4 (main 539c558f8 with runs of plain blocks lexed by front_lex_plain, a function of its own)
# against m539 (main 539c558f8): eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../m539 539c558f8 >/dev/null 2>&1
git -C repo worktree add --detach ../fast4 539c558f8 >/dev/null 2>&1
git -C fast4 apply "$PWD"/zyd/fast4-src.patch && git -C fast4 diff --stat | tail -1
[ -x m539/build/compiler ] || { ./bp-build.sh m539; tail -1 build-m539.log; }
./bp-build.sh fast4; tail -1 build-fast4.log
[ -d shifts-m539 ] || { ./bp-shifts.sh m539; tail -1 shifts-m539.log; }
./bp-shifts.sh fast4; tail -1 shifts-fast4.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("m539@$s=shifts-m539/compiler-$s" "fast4@$s=shifts-fast4/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-fast4 5 "${args[@]}"
python3 ab-sweep.py sweep-fast4/runs.tsv > sweep-fast4/summary.txt 2>&1; tail -3 sweep-fast4/summary.txt
echo done
} > measure-fast4.log 2>&1
# sqlite3.c's profile by symbol with both builds (placement 0)
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
cat > /dev/shm/3743-sqlprof.sh <<'INNER'
#!/usr/bin/env bash
cd /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for t in m539 fast4; do
  data=/dev/shm/3743-sqlprof-$t.data
  taskset -c 2 perf record -q -e cycles:u -c 10007 -o $data -- bash -c 'for i in $(seq 20); do "$0" --tape -c -w sqlite3.c -o /dev/shm/3743-sqlprof.o; done' ~/buster-fast-bench/3743-claude-rad/shifts-$t/compiler-0 2>/dev/null
  perf report -i $data --no-children --sort symbol -q --stdio -F overhead,sym 2>/dev/null | sort -rn | head -40 > ~/buster-fast-bench/3743-claude-rad/sweep-fast4/sqlite-$t.report
  rm -f $data /dev/shm/3743-sqlprof.o
done
INNER
chmod +x /dev/shm/3743-sqlprof.sh
~/buster-fast-bench/exclusive.sh timeout -k 5 600 /dev/shm/3743-sqlprof.sh >> measure-fast4.log 2>&1
rm -f /dev/shm/3743-sqlprof.sh
echo profiled >> measure-fast4.log
