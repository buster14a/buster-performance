# Cross-check on six whole programs

This is a second question after the [required runtime comparison](../README.md#paired-runtime-on-the-9700x). Would the short-return rule help over more placements, with a fixed Lua hash seed and two compression programs and a linker? Use the [#6092 inputs and runner](https://github.com/buster14a/buster-performance/blob/35b498257253deb0255007b7efb2d6acd8bab112/docs/measurements/wavefront-opt-whole-6092-2026-12-27/REPRODUCE.md). Keep this run separate from the #5521 suite. For instance, SQLite here runs `speedtest1 --size 25 --verify --testset main`, both speedtest1 and SQLite are built by each compiler, and the five Lua scripts together count as one program.

**The result was flat.** Across eight placements, eight pairs per placement and 1,280 timed processes, elapsed time for the short rule divided by base was **0.99998**. The user cycle ratio was **0.99987**. Four placements favored each build on elapsed time. Omitting any one layout put the wall-time ratio between 0.99934 and 1.00081. All four counters ran for the full enabled time. The [ratios](ratios.tsv) and [raw data](data/) include every placement. An independent build reproduced all 144 executables, the 122 Buster objects and 636 merge decisions.

## Code that ran

| Program | Short returns shared | First placement, base text bytes | Change |
|---|---:|---:|---:|
| [SQLite](traced.st.trace) | 384 | 933,514 | −9,024 |
| [Lua](traced.lua.trace) | 25 | 216,428 | −448 |
| [bzip2](traced.bz.trace) | 42 | 80,080 | −784 |
| [zlib](traced.zl.trace) | 35 | 72,291 | −928 |
| [RAD binary converter](traced.rad.trace) | 13 | 608,089 | −299 |
| [RAD linker](traced.link.trace) | 137 | 1,375,065 | −3,392 |

The [two production drivers](pin.sha) match the sweep's first placement. [Base](base.final) and [short returns](fast.final) each have eight placements of six programs. The [61 objects per arm](objects.sha) and all their linked programs matched the two builds from `560d650c9`. The two [label observers](../steps.md#visits-to-the-short-returns) and the [scalar audit](../kit/check.h) also reproduced their respective binaries. Both [base](base.objcheck) and [trial](fast.objcheck) passed the object checker on all 3,819 functions. The trace files use the [same fields](../census.md#file-formats) as the primary comparison.

## Reproduction

Use the [main reproduction instructions](../steps.md) including the runtime programs, the newer checkout and both label observers. Set `newer` to the scratch directory of the newer checkout, `P` to a checkout of buster-performance at [`35b498257253deb0255007b7efb2d6acd8bab112`](https://github.com/buster14a/buster-performance/commit/35b498257253deb0255007b7efb2d6acd8bab112), and keep `W` and `R` as before. Use absolute paths. For the RAD headers, use Debian 13's development packages extracted to `$W/apt/root` following [the earlier recipe](https://github.com/buster14a/buster-performance/blob/35b498257253deb0255007b7efb2d6acd8bab112/docs/measurements/wavefront-opt-whole-6092-2026-12-27/REPRODUCE.md#local-preparation). Clang 23.1.4 must be first on PATH. The kit supplies its resource include path and the development header path.

Use the archived build and run scripts directly. Set the date and time macros in the linker unit because this version of RAD embeds its build time. Without that control even rebuilding the same source can change the object. Lua has `luai_makeseed(L)=0x5eedu`. The first four programs use `-march=x86-64-v3`, RAD uses `-march=x86-64 -mcx16`. All six use `-ffp-contract=off`.

```bash
set -euo pipefail
export LC_ALL=C
M=$P/docs/measurements
T=$M/wavefront-opt-whole-6092-2026-12-27
F=$M/wavefront-frame-places-6292-2026-12-26
U=$M/wavefront-inline-programs-6090-2026-12-24
X=$W/whole
mkdir -p "$X"/{kit,common,checks,data,coff,bin}
cd "$X"
cp "$F"/kit/{whole,build,runner,watch.c} kit/
chmod +x kit/{whole,build,runner}
ln -s "$W"/{inputs,speedtest1.c,apt,lua} .
curl -fsSL --retry 2 --max-time 60 https://zlib.net/fossils/zlib-1.3.1.tar.gz -o zl.tar.gz
curl -fsSL --retry 2 --max-time 60 https://sourceware.org/pub/bzip2/bzip2-1.0.8.tar.gz -o bz.tar.gz
grep -v '  opt_bench/' "$T/checks/pinned" |sha256sum --quiet -c -
tar -xzf zl.tar.gz
tar -xzf bz.tar.gz
sha256sum kit/{whole,runner,build,watch.c} bz.tar.gz zl.tar.gz > checks/kit.sha

sha256sum --quiet -c "$R/whole/kit.sha"
sed 's/cc_one "\$prog" -fno-strict-aliasing/cc_one "$prog" -D__DATE__="\\"Dec 27 2026\\"" -D__TIME__="\\"00:00:00\\"" -fno-strict-aliasing/' kit/build > kit/fixed
chmod +x kit/fixed
ln -s "$W"/{base.opt,fast.opt,dry.opt,hot.opt} .
ln -s "$W/afast.opt" traced.opt
ln -s "$newer/base.opt" nextbase.opt
ln -s "$newer/fast.opt" nextfast.opt
cp "$W/common/"pad{0,528,1056,1584,2112,2640,3168,3696}.o common/
for s in $(find inputs/raddebugger/src -name 'blake3*unix.S'|sort); do
    clang -c "$s" -o common/$(basename "$s" .S).o
done
head -c 1572864 inputs/corpus/sqlite/sqlite3.c > common/book
head -c 4194304 inputs/corpus/sqlite/sqlite3.c > common/long
cp "$W/common/debug" common/
clang -std=c17 -O2 kit/watch.c -o watch -lm
sha256sum common/* watch lua/* > checks/inputs.sha
sha256sum base.opt fast.opt > checks/pin.sha
sha256sum --quiet -c "$R/whole/pin.sha"
(
    cd coff
    python3 "$U/scripts/coff-objects.py" 240
    printf '%s\n' *.c | xargs -P1 -n10 clang --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector
    printf '%s\n' *.o > objs.rsp
    test "$(wc -l <objs.rsp)" = 241
)
sha256sum coff/*.o coff/objs.rsp >checks/coff.sha
```

[The original COFF objects](coff.sha) record creation time and absolute debug paths. Use the same files for both arms and Clang within a run. Rebuild the [manifest](run.sha) for your paths and timestamps. The SQLite debug input uses the same [compilation directory](../steps.md#runtime-builds-and-controls) as in the main experiment.

```bash
for a in base fast clang2; do
    kit/build "$a" st lua bz zl rad > "checks/$a.final"
    kit/fixed "$a" link >> "checks/$a.final"
    awk -F'\t' '{print $5}' "checks/$a.final" | sha256sum --quiet -c -
done
for a in nextbase nextfast traced dry hot; do
    case "$a" in nextbase|dry) ref=base;; *) ref=fast;; esac
    for b in st lua bz zl rad link; do
        if [[ $b == link ]]; then script=kit/fixed; else script=kit/build; fi
        "$script" "$a" "$b" > "checks/$a.$b.build" 2> "checks/$a.$b.trace"
        for k in {0..7}; do cmp "bin/$a.$b.$k" "bin/$ref.$b.$k"; done
    done
    for o in obj/"$ref"/*.o; do cmp "$o" "obj/$a/$(basename "$o")"; done
done
for a in base fast; do
    "$W/wf_objcheck" --jobs 1 obj/"$a"/*.o
    cmp "checks/$a.final" "$R/whole/$a.final"
done
for f in checks/traced.*.trace; do cmp "$f" "$R/whole/${f#*/}"; done
sha256sum --quiet -c "$R/whole/objects.sha"
test "$(wc -l <checks/clang2.final)" = 48
cat checks/{inputs,coff}.sha > checks/run.sha
sha256sum kit/whole kit/runner >> checks/run.sha
awk -F'\t' '{print $5}' checks/{base,fast,clang2}.final >> checks/run.sha
sha256sum --quiet -c checks/run.sha
wc -l checks/run.sha
cd "$W"; tar chzf whole.tgz whole/{checks/run.sha,common,coff/*.o,coff/objs.rsp,lua,bin/{base,fast,clang2}.*,kit/whole,kit/runner,watch}; du -h whole.tgz
```

Transfer `whole.tgz` to an empty staging directory on the 9700X, extract it there, and use [the same exclusive lock and CPU checks](../steps.md#cold-counters-and-stage-counters). There is one hold per placement. The watch program starts a fresh process each time. Every timed result must agree with the [Clang 23.1.4 reference at -O2](clang2.final), including the SQLite hash, RAD RDI, linked PE, PDB and RDI files. Each compression reference is also checked by decompression. The two builds run in both orders equally often at each placement.

```bash
cd whole
mkdir -p data
time_layout()
{
    trap 'observe >&2' EXIT
    sha256sum --quiet -c checks/run.sha
    kit/whole "pair-$1" "base fast" "$1" 8 st arithmetic calls closures strings tables bz zl rad link
    test "$(wc -l < "data/pair-$1.tsv")" -eq 160
}
for k in {0..7}; do
    locked time_layout "$k" > "data/pair-$k.out" 2> "data/pair-$k.log"
done
```

Copy the `data` directory back under `$X` on the build host, or take the `pair-*.tsv` files from [this record](data/) to reproduce the reports offline. The [change to the reader](../kit/eight.patch) computes an eight-sample median as the average of the fourth and fifth sorted observations. The checks below also verify the arm schedule and 100% scheduled time on the four user-mode events. The [layout table](regular.layouts.tsv) gives each median. The [ratios](ratios.tsv) use the original #6092 comparator. The `six` row weights the six programs equally, taking a sum of five script medians for Lua within each layout. The extra SQLite-plus-scripts row in that file still uses the `main` input.

```bash
cd "$X"
patch -o eight.c "$F/kit/whole-report.c" < "$R/kit/eight.patch"
clang -std=c17 -O2 -Wall -Wextra -Werror eight.c -o eight -lm
clang -std=c17 -O2 -Wall -Wextra -Werror "$T/tools/compare.c" -o compare -lm
awk -F'\t' '
BEGIN {split("st arithmetic calls closures strings tables bz zl rad link",names," ")}
{
    k=int((NR-1)/160); r=int((NR-1)/20)%8; j=int((NR-1)/2)%10; i=(NR-1)%2
    a=(k+j+int(r/2)+(r%2?1-i:i))%2
    if(NF!=21||$1!=(a?"fast":"base")||$2!=names[j+1]||$3!=k||$4!=r||$5<=0) exit 1
    for(c=10;c<=19;c+=3) if($c<=0||$(c+1)<=0||$(c+1)!=$(c+2)) exit 1
}
END {if(NR!=1280) exit 1}' data/pair-{0..7}.tsv
cat data/pair-{0..7}.tsv | ./eight regular base fast
./compare fast base < regular.layouts.tsv > ratios.tsv
for f in regular.layouts regular.programs regular.relative ratios; do
    cmp "$f.tsv" "$R/whole/$f.tsv"
done
```
