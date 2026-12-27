# Recheck the historical numbers without a measurement host

These commands read archived data only. They were checked against buster-performance [`3a07e72b4c`](https://github.com/buster14a/buster-performance/commit/3a07e72b4c8a80213785be275137ed0f28431968) and the pre-move compiler tree [`69c57d1c6`](https://github.com/buster14a/buster/commit/69c57d1c6b800185c0e62993bb03ede6bc409b85). They leave the source directories untouched. The readers supplied with the older records are used as published.

Use Bash in this record's directory. Set `B` to the absolute path of a compiler clone containing that commit and `P` to the absolute path of a performance clone containing the snapshot. A shallow clone may need to fetch those commits first.

```sh
set -euo pipefail
export LC_ALL=C
here=$PWD
out=$(mktemp -d)
cd "$out"
git -C "$B" archive 69c57d1c6b800185c0e62993bb03ede6bc409b85 tools/wavefront tools/ci src/buster/compiler | tar xf -
stage=wavefront-opt-stage0-5520-2026-12-22
branch=wavefront-opt-6075-branch-exits-2026-12-26
frame=wavefront-frame-places-6292-2026-12-26
ft=ftlc-comparison-2026-12-26
closed=wavefront-registers-closing-5620-2026-12-27
joined=wavefront-opt-6075-tested-joins-2026-12-26
agg=wavefront-6315-aggregate-promotion-2026-12-26
labels=wavefront-static-labels-6065-2026-12-27
old=wavefront-opt-5520-handoff-2026-12-26
pred=wavefront-opt-6075-predicate-values-2026-12-26
width=wavefront-opt-6075-compare-width-2026-12-26
copies=wavefront-struct-copies-6086-2026-12-24
small=wavefront-small-functions-6090-2026-12-24
git -C "$P" archive 3a07e72b4c8a80213785be275137ed0f28431968 \
    docs/measurements/{"$stage","$branch","$frame","$ft","$closed","$joined","$agg","$labels"} \
    docs/measurements/{"$old","$pred","$width","$copies","$small"} |
    tar xf - --strip-components=2
```

## Program comparisons

```sh
python3 -I "$stage/tool/tables.py" "$stage/results" > stage.txt
sed -n '2,11p' stage.txt | cmp - <(sed -n '42,51p' "$stage/README.md")
clang -O2 -std=c17 "$frame/kit/whole-report.c" -lm -o whole-report
cat "$branch"/time/whole-p1-*.tsv | ./whole-report p1 main p1 clang2 gcc2 clang3 gcc3
cat "$frame"/revised/data/whole-second-*.tsv | ./whole-report second main2 shared
cat "$labels"/runtime/data/whole-labels-{0246,1357}.tsv | ./whole-report eight base head
for table in layouts programs relative; do
    cmp "p1.$table.tsv" "$branch/time/p1.$table.tsv"
    cmp "second.$table.tsv" "$frame/revised/data/second.$table.tsv"
    cmp "eight.$table.tsv" "$labels/runtime/data/eight.$table.tsv"
done
clang -O2 -std=c17 "$frame/kit/guard.c" -lm -o guard
cat "$labels"/runtime/data/guard-{0,3,6}.tsv | ./guard > guard.tsv
cmp guard.tsv "$labels/runtime/data/summary.tsv"
clang -std=c17 -O2 -Wall -Wextra -Werror "$here/tools/compare.c" -lm -o compare
./compare p1 main clang2 gcc2 clang3 gcc3 < p1.layouts.tsv > branch.tsv
./compare head base < eight.layouts.tsv > labels.tsv
cmp branch.tsv "$here/history/branch.tsv"
cmp labels.tsv "$here/history/labels.tsv"
python3 -I "$copies/scripts/med.py" "$copies"/raw/final/run.*.txt > copies.txt
cmp copies.txt "$copies/tables-final.txt"
python3 -I "$small/scripts/med6.py" "$small"/raw/6-final/run/* > inliner.txt
python3 -I "$small/scripts/med6.py" "$small"/raw/6-final/compile/compile.sqlite3* > inliner-compile.txt
```

The [comparison reader](tools/compare.c) consumes the eight layouts per program, requires all observations, and checks that Lua adds up. Its first argument is the numerator. Each remaining argument is a denominator. The two score rows show geometric means of paired ratios. `six` uses each program once and `st+5scripts` uses speedtest1 and each Lua script once. The last two columns report the limits when omitting any one layout, a sensitivity check on the observed sample. Minima, maxima and win counts refer to wall time.

In the inliner tables `m29` is the runtime control and `mg3` the candidate. Sum the five Lua rows. In the compiler comparison, take the mean of both two-placement groups for `f38` and use the two available placements for `m37`.

```sh
clang -std=c17 -O2 "$old/kit/whole-report.c" -lm -o whole-old
cat "$old"/time/whole-pick-*.tsv | ./whole-old pick b7b s4 d1 m5
cat "$old"/time/whole-addrs-*.tsv | ./whole-old addrs b7b a2 a3
./whole-old f6 b7b f6 < "$old/time/whole-f6.tsv"
cat "$pred"/time/whole-turn5-*.tsv | ./whole-old turn5 b64 r5 t5
cat "$width"/time/whole-width-all-*.tsv | ./whole-old width b64 n1 n4 n5
for table in layouts programs relative; do
    for data in pick addrs f6; do
        cmp "$data.$table.tsv" "$old/time/$data.$table.tsv"
    done
    cmp "turn5.$table.tsv" "$pred/time/turn5.$table.tsv"
    cmp "width.$table.tsv" "$width/time/width.$table.tsv"
done
clang -std=c17 -O2 "$width/kit/lua-extra.c" -lm -o lua-extra
cat "$width"/time/lua-{layout4,many}.tsv | ./lua-extra > lua-extra.tsv 2> lua-extra-all.tsv
cmp lua-extra.tsv "$width/time/lua-extra.tsv"
cmp lua-extra-all.tsv "$width/time/lua-extra-all.tsv"
```

For the additional arithmetic checks, use the four local sort and reduction commands for `copies`, `extra`, `shift` and `wide` in [the static label recipe](../wavefront-static-labels-6065-2026-12-27/REPRODUCE.md) on copies of the input TSVs. The resulting four `*.summary.tsv` files matched exactly. For promotion, use the [older raw files](../wavefront-6315-aggregate-promotion-2026-12-26/runtime/). Ignore comments and round 0. Field 1 identifies an arm, prefixed with the script name for Lua. Fields 2, 3, 4 and 6 are round, status, user cycles and user instructions. Within each pad, for each arm take the median over rounds 1–5 for Lua, 1–7 otherwise. Average the two pad medians for that arm, then form a ratio to `main`. Keep `main2` as a separate control.

## FTLC, registers and dispatch

```sh
python3 -I "$ft/scripts/rtsumm.py" "$ft/raw/speedtest1.raw" > speedtest1.txt
python3 -I "$ft/scripts/rtsumm.py" "$ft"/raw/luarun.{1,2}.raw > lua.txt
python3 -I "$ft/scripts/dispsumm.py" "$ft/raw/disp.raw" > dispatch.txt
for name in speedtest1 lua dispatch; do
    cmp "$name.txt" "$ft/results/$name.txt"
done
python3 -I "$ft/scripts/summ.py" \
    "$ft"/raw/{hello.st.fast,sqlite.st.fast,sqlite.st.slow,lua.st.fast,lua.st.slow,hello.mt.fast,sqlite.mt.fast,lua.mt.fast,lua.mt.slow}.raw > times.txt
sed '/^$/d' "$ft/results/compile-time.txt" | cmp - times.txt
for kind in plain seeded; do
    python3 -I "$joined/scripts/gapstable.py" "$closed/raw/$kind.txt" Q=With > "$kind.table"
done
clang -std=c17 -O2 -Wall -Wextra -Werror "$here/tools/history.c" -lm -o history
./history "$closed"/raw/{plain,seeded}.txt "$ft/raw/disp.raw" > paired.tsv
cmp paired.tsv "$here/history/paired.tsv"
```

[The paired reader](tools/history.c) checks the workload, arm, build and round keys, complete blocks, positive finite observations, exit status, and the reported digests where available. It calculates each contrast within a build before computing the mean and standard error across builds. The Lua sum is a ratio of sums. The geometric mean gives equal weight to scripts within each build. `se_pp` is the sample standard deviation of the twelve percentage changes divided by the square root of twelve, in percentage points. `wins_12` counts strictly lower cycle totals or ratios. This measures variation over the sampled builds. There is no assumption that twelve builds guarantee the same result at an arbitrary address.

## Compiler sweeps

The [reader](tools/read-sweep.c) includes the archived `wf_bench` and calls its local settings and report functions. The ordinary live `--sweep report` command also fetches data over SSH. Here the original receipts must stay fixed.

```sh
clang -O2 -Itools/wavefront "$here/tools/read-sweep.c" -lm -o read-sweep
for part in y1 y2 y3; do
    d="$closed/sweep/$part"
    ./read-sweep "$d" > "$part.report"
    cmp -n "$(wc -c < "$part.report")" "$part.report" "$d/report.txt"
done
./read-sweep "$frame/revised/sweep/sweep-2" > frame.report
./read-sweep "$labels/initial/sweep" > initial.report
cmp -n "$(wc -c < "$labels/initial/sweep/report.md")" initial.report "$labels/initial/sweep/report.md"
status=0
./read-sweep "$labels/integrated/sweep" > integrated.report || status=$?
test "$status" = 1
cmp -n "$(wc -c < integrated.report)" integrated.report "$labels/integrated/sweep/report.md"
status=0
./read-sweep "$labels/sweep" > revised.report || status=$?
test "$status" = 1
cmp -n "$(wc -c < revised.report)" revised.report "$labels/sweep/report.md"
grep -F '| musl1336 at p2112 | 1.0104 |' revised.report
mkdir promotion
cp -R "$agg/sweep/manifest" "$agg/sweep/raw" promotion/
printf '%s\n' 'reported 9700X (no machine file)' > promotion/machine
status=0
./read-sweep promotion > promotion.report || status=$?
test "$status" = 1
grep -F '| lnk at p0 | 1.0113 |' promotion.report
clang -std=c17 -O2 "$frame/kit/cold.c" -lm -o cold
mkdir combined
cp "$closed"/sweep/{y1,y2,y3}/raw/*.raw combined/
./cold combined > registers.cold.tsv 2> registers.pads.tsv
./cold promotion/raw > promotion.cold.tsv 2> promotion.pads.tsv
./cold "$labels/sweep/raw" > labels.cold.tsv 2> labels.pads.tsv
for study in registers promotion labels; do
    for kind in cold pads; do
        cmp "$study.$kind.tsv" "$here/history/$study.$kind.tsv"
    done
done
```

The prefix comparisons allow for different versions of the appended evidence lines. The temporary machine description for the promotion record supplies a missing display label only. Its provenance still depends on the original author. The archived cold reader chooses the retest when present. Its last column in the placement file counts copies per label. Each arm has two labels.
