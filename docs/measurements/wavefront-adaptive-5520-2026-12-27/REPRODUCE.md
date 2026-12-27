# Reproducing the screen

Use the [December 27 setup](../wavefront-opt-whole-6092-2026-12-27/REPRODUCE.md)
at buster-performance `35b498257253deb0255007b7efb2d6acd8bab112` through the preparation of the dynamic inputs,
including all 48 clang2 reference binaries, the common files, COFF objects,
Debian sysroot and watch. I reused those staged files on benchpress, in a
separate directory. The source and toolchain lists in that record (1,390
and 1,978 entries respectively) and its 48 clang2 executable hashes passed
`sha256sum --quiet -c`. Use a fresh directory. Set `T` to this record,
`S` to that scoreboard directory. Paths below are absolute. Use Bash
with `set -euo pipefail`. Use the 9700X's exclusive.sh as described in
[Buster's guide](https://github.com/buster14a/buster/blob/e03e5b4b8/docs/commands/benchpress.md)
for each build and each run separately, with the owner, title, link and
a timeout. The code blocks show commands inside each grant.

## Build the drivers and tools

Use the host PATH for these commands. Bring over `kit/build`,
`kit/whole`, `kit/runner`, `watch`, `lua` and `common` from the
[linked kit and preparation steps](../wavefront-opt-whole-6092-2026-12-27/REPRODUCE.md#dynamic-executables).
Check out Buster e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f at
`srcbase`, and the same revision at `second`. The latter gets the patch
from [the corrected plan](https://github.com/buster14a/buster-performance/commit/647f466037db7517bca5be3850af5c35320a9e3b).
Build the three static drivers with the staged Clang 23.1.4 and host headers
and link with the host's GNU tools. The staged linker could not load libbfd
on its own. I reused the objects from that attempt for the stock optimizer.
The compiled programs share the #6092 Debian headers, host Clang 23.1.1
link and libraries. Rebuilding in different paths or at another time can
change bytes. Compare within a run.

```bash
git -C second apply "$T/policy.patch"
cp "$S/tools/compile.c" .
patch -p1 < "$T/compile.patch"
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic compile.c -o compile
clang -std=c17 -O2 "$S/tools/stamp.c" -o stamp
set -euo pipefail
cc=$PWD/kitroot/usr/bin/clang
flags=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
for d in opt.main cc.o0 opt.policy; do
  f=${d%.*}
  dir=srcbase
  if [[ $d = opt.policy ]]; then dir=second; fi
  read -ra c < <(sed -n "s/^buster-$f compile //p" $dir/src/buster/app/drivers.flags)
  read -ra l < <(sed -n "s/^buster-$f link //p" $dir/src/buster/app/drivers.flags)
  (cd "$dir"; "$cc" "${flags[@]}" "${c[@]}" -Isrc -c "src/buster/app/$f.c" -o "../$d.o")
  "$cc" -B/usr/bin --gcc-install-dir=/usr/lib/gcc/x86_64-pc-linux-gnu/16 "$d.o" -o "$d" "${l[@]}"
  sha256sum "$d" "$d.o"
done
```

## Verified program builds

Use the unmodified `kit/whole` and `kit/runner` from the scoreboard.
Use only the link step from `kit/build`, since the modified compile
tool already generated all objects with the same headers as timed builds.
The first preflight failed on Lua. Its diagnostic and the subsequent
change are in [the plan](PLAN.md).

```bash
mkdir -p data logs
sed -e 's@o=\$root/obj@o=$root/out/objects/obj@' -e '/^cc_one()/,/^}/c\cc_one() { :; }' kit/build >kit/link
arms=(main o0 o1 none p0 p1 p2 p3 p4 p5)
for b in st lua bz zl rad link; do
   ./compile build objects "$b" 0 1 "${arms[@]}" 2>"logs/$b.check"
done
for a in "${arms[@]}"; do
   bash kit/link "$a" st lua bz zl rad link >"data/$a.build"
done
sha256sum out/objects/obj/*/*.o > data/verified
for o in out/objects/obj/main/*.o; do [[ $o = */link.o ]] || cmp "$o" "out/objects/obj/p0/${o##*/}"; done
for f in main p0; do
   cut -f2-4 "data/$f.build" >"logs/$f.text"
   cut -f5 "data/$f.build" | cut -d' ' -f1 >"logs/$f.sha"
done
cmp logs/{main,p0}.text
cmp logs/{main,p0}.sha
sha256sum bin/* > data/binaries
```

## Measurements

Pin to CPU 2 (SMT sibling offline, performance governor). In the compile
turn run the following. The check on rows 1 and 5 compares the normalized
radlink hashes of main and p0 in lexical order. The other 60 objects per
arm must match exactly between verification and the last timed round.
The scoreboard's [stamp.c](../wavefront-opt-whole-6092-2026-12-27/tools/stamp.c)
requires a unique adjacent date and time and records the offset and values.

```bash
grep '  bin/clang2\.' "$S/checks/play" >oracles
set -euo pipefail
test -s data/verified
sha256sum --quiet -c oracles
sha256sum --quiet -c data/verified
sha256sum bin/* > data/binaries
normal() {
   for o in out/objects/obj/*/link.o; do
      printf '%s\t' "$o"
      ./stamp "$o" | sha256sum
   done
}
normal >data/verified.normal 2>data/stamps
cmp <(cut -f2 data/verified.normal | sed -n 1p) <(cut -f2 data/verified.normal | sed -n 5p)
set -euo pipefail
arms=(main o0 o1 none p0 p1 p2 p3 p4 p5)
test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
test "$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor)" = performance
test -s data/binaries
sha256sum --quiet -c data/binaries
for b in st lua bz zl rad link; do
   ./compile measure objects "$b" 0 10 "${arms[@]}" >"data/$b.objects"
done
sha256sum out/objects/obj/*/*.o > data/timed
diff -u data/verified data/timed >data/delta || test $? = 1
normal >data/timed.normal 2>>data/stamps
cmp data/{verified,timed}.normal
cmp <(grep -v /link.o data/verified) <(grep -v /link.o data/timed)
```

Use one separate grant per layout `k` from 0 to 7, on CPU 2.
The published logs replace the campaign directory with `ROOT`.

```bash
kit/whole run$k "main o0 o1 none p0 p1 p2 p3 p4 p5" "$k" 4 st arithmetic calls closures strings tables bz zl rad link >"data/run$k.log"
```

The [scoreboard's watch format and order](../wavefront-opt-whole-6092-2026-12-27/REPRODUCE.md#timing-the-executables)
apply. The build tool reverses alternate rounds and rotates each pair.
In an objects row, the first five fields are objects, program, arm,
round, unit. In a runtime row, the first four fields are arm, workload,
layout, round. The 17 remaining fields are wall ns, user and system µs,
voluntary and involuntary context switches, then count, enabled and
running times for each user event (cycles, instructions, branches,
branch misses). No extrapolation. Each .build line names the arm,
program, layout, .text bytes and binary digest with filename.

## Read the results

```bash
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic "$T/census.c" -o census
for b in st lua bz zl rad link; do ./census <logs/$b.check >data/$b.functions; done
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic "$T/frontier.c" -lm -o frontier
./frontier >results.tsv
```

The function tables give the ordinal of each nonempty translation unit,
zero-based index in that unit, name, captured token count, repeat bit,
six-bit eligibility mask (bit zero for p0) and actual emission outcomes
in p0 through p5 order. A plus means verified optimized code, minus
means -O0 and a dot means no standalone body. An unused body may have
been inlined. The lists exclude the plain driver. The compressed
information about each decision in these tables replaces the repeated
--opt-list logs.

Use the [boundary fixture](checks/boundary.c) for the crossing at token
63 (counting from zero), a loop, backward jump and required inline body.
I used Clang 22.1.8 on an AVX-512 cloud host for these functional checks
only. I also ran the patched optimizer's opt1 and IR suites. From the
patched checkout, with `driver` pointing to its buster-opt, run

```bash
for i in 0 1 2 3 4 5; do
    "$driver" --experiment=$i --opt-list --opt-strict --opt-verify -O2 -c "$T/checks/boundary.c" -o b.o 2>actual
    cmp actual "$T/checks/p$i.log"
    clang -no-pie b.o -o fixture
    ./fixture
done
```

## Follow-up at 560d650c9f636f49f7e87ac10687f62c8c5779d1

Use a new empty directory containing the same inputs, kit, stamp,
compile and oracle files. Both checkouts start at this newer main.
This time the experimental driver reuses the p4 slot with one change.
Use the following patch instead of applying policy.patch directly.

```bash
sed 's/^+                352u,$/+                1023u,/' "$T/policy.patch" >large.patch
echo "e143928d09a83a7a87dca0bbbb8571fbf9d2acc2247e4bf70008f6dab40df686  large.patch" | sha256sum -c -
git -C second apply "$PWD/large.patch"
```

Build only opt.main and opt.policy. Use `arms=(main p4)` for the
verified and measured builds. Skip the comparisons of main with p0.
Keep the checks of timed against verified objects. For this two-arm
comparison use one turn for all eight layouts, with the same four rounds.

```bash
kit/whole extra "main p4" "0 1 2 3 4 5 6 7" 4 st arithmetic calls closures strings tables bz zl rad link >data/extra.log
```

Build both readers with `-DBUSTER_FOLLOW` added. Run them in this
directory. Each function has a one-bit eligibility mask and a single
outcome. In [follow](follow/) only, p4 denotes the 1,024-token rule.

## Separate SQLite budget

In the first campaign directory run the following under the lock on CPU 2.
This uses the host headers and x86-64 like the fixed #5520 budget, unlike
the x86-64-v3 scoreboard object build. The event counts are means over
15 fresh processes per arm. These runs are sequential and do not estimate
small wall time differences.

```bash
set -euo pipefail
export LC_ALL=C
x=$PWD
d=$(mktemp -d /dev/shm/adaptive.XXXXXXXX)
trap 'rm -f "$d/verify.o" "$d/st.o" "$d/st" "$d/timed.o"; rmdir "$d"' EXIT
cd inputs/corpus/sqlite
for a in main p0 p1 p2 p3 p4 p5; do
    cmd=("$x/opt.main")
    if [[ $a != main ]]; then cmd=("$x/opt.policy" "--experiment=${a#p}"); fi
    cmd+=(-O2 --opt-strict -march=x86-64 -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c)
    "${cmd[@]}" --opt-verify sqlite3.c -o "$d/verify.o"
    "${cmd[@]}" --opt-verify -I. "$x/speedtest1.c" -o "$d/st.o"
    clang -no-pie "$d/verify.o" "$d/st.o" -lm -o "$d/st"
    echo "$a"
    "$d/st" --size 25 --verify --testset main | grep -Fx 'Verification Hash: 5023208 ed0917c807661e420b1e89d9398a5a5984abccaf5ad8f397'
    perf stat -j -r 15 -e task-clock,cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults -o "$x/data/$a.budget" -- "${cmd[@]}" sqlite3.c -o "$d/timed.o"
    cmp "$d/verify.o" "$d/timed.o"
    sha256sum < "$d/timed.o"
done
```
