# Reproducing the revised comparison

Use the [original kit and setup](../REPRODUCE.md), including the eight corpora, Clang 23.1.4, pinned inputs, X11 and RAD headers, program inputs, common objects, Clang reference binaries and `watch`. The two revisions are [main](https://github.com/buster14a/buster/commit/05bdbfe16309204145b2e7e1260610dcf29bdbab) and [the candidate](https://github.com/buster14a/buster/commit/a96b69af53d510c37d8d48227c1811cbbaf99520). In the original sweep commands, replace `build/sweep-6292` with `build/sweep-2` and set `BUSTER_SWEEP_BASE=05bdbfe16309204145b2e7e1260610dcf29bdbab` from a checkout at `a96b69af53d510c37d8d48227c1811cbbaf99520`. The [placement log](checks/sweep-2.log) and [manifest](sweep/sweep-2/manifest) record the actual drivers. The `-O0` comparison uses the same two source directories. See [the hashes](checks/o0.log).

## Building the programs

The arm names are `main2` and `shared`. As in the original setup, put the kit in the working directory next to a checkout named `buster`. For a direct reproduction, take the p0 drivers. I first built the runtime drivers without the placement object, using the same compile and link flags from `drivers.flags`. I then rebuilt all six programs from the sweep's p0 drivers. [The comparison](checks/driver-match) checks all 61 object files and 48 linked executables per arm. The only differences were time strings from `__TIME__` in the linker. The `.text` sections also match for those files.

```bash
set -euo pipefail
cp ../buster/build/sweep-2/base/p0/buster-wf-cc main2.opt
cp ../buster/build/sweep-2/head/p0/buster-wf-cc shared.opt
for a in main2 shared; do
    kit/build "$a" st lua bz zl rad link >"logs/$a.build"
done
set -euo pipefail
export LC_ALL=C
: >logs/lua.extra.shared
for ((k=8;k<72;k++)); do
    p=$((k*528))
    clang -DWF_PAD_BYTES=$p -c ../buster/tools/wavefront/wf_pad.c -o common/pad$p.o
    for a in main2 shared; do
        objs=(obj/$a/lua_*.o)
        count=${#objs[@]}
        order=()
        for ((i=0;i<count;i++)); do order+=("${objs[$(((k*7+(k%2?count-1-i:i))%count))]}"); done
        f=bin/$a.lua.$k
        clang -no-pie common/pad$p.o "${order[@]}" -o "$f" -lm -ldl -lpthread -lrt
        sha256sum "$f" >>logs/lua.extra.shared
    done
done
set -euo pipefail
export LC_ALL=C
: >logs/lua.control.shared
for a in main2 shared; do
    objs=(obj/$a/lua_*.o)
    count=${#objs[@]}
    order=()
    for ((i=0;i<count;i++)); do order+=("${objs[$(((7+count-1-i)%count))]}"); done
    addr=$(nm bin/$a.lua.1 |awk '$3=="luaV_execute"{print $1}')
    for k in {72..75}; do
        pad=$((528+0x412000+16*(k-72)-16#$addr))
        clang -DWF_PAD_BYTES=$pad -c ../buster/tools/wavefront/wf_pad.c -o common/pad$pad.o
        f=bin/$a.lua.$k
        clang -no-pie common/pad$pad.o "${order[@]}" -o "$f" -lm -ldl -lpthread -lrt
        entry=$(nm "$f" |awk '$3=="luaV_execute"{print $1}')
        ((16#$entry==0x412000+16*(k-72)))
        echo "$a $k $pad $entry $(sha256sum "$f")" >>logs/lua.control.shared
    done
done
```

[Layouts 8 to 71](checks/lua.extra.shared) rotate the objects and pad like layouts 0 to 7. [Layouts 72 to 75](checks/lua.control.shared) keep layout 1's object order and compensate for earlier code size changes to place the interpreter at a chosen address. The pads belong to the measurement harness. The compiler source does not name any program or address.

For the mechanism check, the `head` executable at layout 74 is the earlier unrestricted build described in [the original record](../REPRODUCE.md). Copy [dispatch](dispatch) to `kit/dispatch` and run the following. The object hashes come from the function's range in `.text` before linking. `luaV_execute` still has varying relative offsets to other functions, so the linked disassemblies are compared separately, retaining the names of direct call targets and RIP-relative references.

```bash
bash kit/dispatch main2 head shared >data/dispatch.tsv
set -euo pipefail
export LC_ALL=C
for arm in main2 head shared; do
    objdump -dw --no-show-raw-insn -Mintel --disassemble=luaV_execute bin/$arm.lua.74 |
        sed -En '/^[[:space:]]*[0-9a-f]+:/ {s/(call +)[0-9a-f]+ </\1</g;s/\[rip[^]]*\]( +# )[0-9a-f]+ </[rip]\1</g;p}' > logs/$arm.normalized
done
cmp logs/main2.normalized logs/shared.normalized
sha256sum logs/{main2,head,shared}.normalized > logs/normalized.sha
for a in main2 head shared; do
    echo "$a"
    sed -n -E '/^ *412c(5[7-f]|6.|7[0-7]|b.|c.|d[0-4]):|call +<luaD_(prec|posc)all>/{p}' "logs/$a.normalized"
done >logs/members
for arm in main2 shared; do
    for k in {0..75}; do
        nm -S bin/$arm.lua.$k |awk -v a=$arm -v p=$k '$4=="luaV_execute"||$4=="luaD_precall"||$4=="luaD_poscall"{print a,p,$4,$1,$2}'
    done
done > data/addresses2
```

For the static counts use the [same reader](../kit/static-count.c) on `obj/main2` and `obj/shared`, and for the copy probe use the same commands with these arm names and directory `probe2`.

## Timings and offline checks

The [commands for the final binaries](checks/run2.cmd) run on benchpress after the original setup. Keep each invocation under the shared host lock. For the matched-address check, [trial2.cmd](checks/trial2.cmd) used the arm name `dispatch`. It predates the narrower check for more than one predecessor and target. Use copies of the final Lua binaries named `bin/dispatch.lua.K` for layouts 0, 1, 3, 6 and 72 through 75. Their hashes are in [driver-match](checks/driver-match).

[Trial 1](checks/trial.cmd) was an unretained experiment on `fbbb7ead7`. In `wf_b2_soa_match_addr`, after the slow PTRADD case, if an index was selected and the original base was a static alloca, the experiment removed that base operand, set `MEM_FRAME`, took the negative alloca offset as displacement and released one use of the alloca. The address checker required the absent base instead of zero terms. [These binaries](checks/lua.control.idx) have a different instruction mix. That trial is diagnostic only.

Use the same report readers from the original kit. The commands below relabel the arms on the readers' standard input. The stored TSVs keep their original names. Logs omit process lists and unrelated lock holders. Trailing spaces are removed from check logs and disassembly.

```bash
set -euo pipefail
clang -std=c17 -O2 kit/cold.c -o cold -lm
./cold sweep/sweep-2/raw >data/sweep-2.cold.tsv 2>data/sweep-2.pads.tsv
for file in guard frame-extra whole-report; do
    clang -std=c17 -O2 kit/$file.c -o "$file" -lm
done
cat data/whole-second-*.tsv | ./whole-report data/second main2 shared
sed 's/^main2\t/base\t/;s/^shared\t/head\t/' data/s-guard-{0,3,6}.tsv | ./guard >data/guard2.tsv
sed 's/^main2\t/base\t/;s/^shared\t/head\t/' data/s-extra-{1,8,40}.tsv | ./frame-extra >data/extra2.tsv 2>data/extra2.layouts.tsv
awk '$3<72 {print $2,$3,$1,$5,$4}' data/trial2.tsv|LC_ALL=C sort -k1,1 -k2,2n -k3,3 -k4,4n|awk 'BEGIN{OFS="\t";print "script","layout","base_ms","dispatch_ms","ratio"} NR%25==13{if ($3=="dispatch")d=$4;else printf "%s\t%d\t%.6f\t%.6f\t%.8f\n",$1,$2,$4/1e6,d/1e6,d/$4}' >data/trial2-original.tsv
for pair in trial:idx trial2:dispatch;do
    label=${pair%:*};arm=${pair#*:}
    sed "s/^main2\\t/base\\t/;s/^$arm\\t/head\\t/" data/$label.tsv |awk '$3>=72'|./guard control >data/$label-matched.tsv
done
```

The [compiler checks](../REPRODUCE.md#compiler-checks) use the candidate source. To reproduce the negative control for the shared dispatch test, put the `c_wavefront_opt_b2_soa.c` from `fbbb7ead7` under `build/pre-dispatch/buster/compiler/`, and add `-Ibuild/pre-dispatch` before `-Isrc` in the B2 test compile. Run `--self-test` with and without that include path.

## The tables control

Use the [four-copy](checks/tables2.cmd) and [eight-copy](checks/tables3.cmd) scripts on benchpress, with new file names and the original program layout. `base` here denotes the baseline files left over from the original run at `f7c7ae062`. All three match the new `main2` files byte for byte. `dispatch` and `shared` match as described above. For each placement the original comparison rotates through twelve files, the second through sixteen. The test stops on an output mismatch. Each sample is a fresh process. To reproduce the two summaries from the raw TSVs, run [tables-summary](tables-summary) from this directory. The reader checks the samples and uses all 25 in each median.

To check the combined mean ratios and the separate pooled medians from the record, run the following.

```bash
awk '/\t(new|modc)[0-9]/ { n[$1]++; a[$1]+=$4; b[$1]+=$5; if ($6>1.02) over[$1]++ }
     END { for(k in n) print k,n[k],a[k]/n[k],b[k]/n[k],b[k]/a[k],over[k]+0 }' data/tables{2,3}.summary.tsv
awk '$1~/^(ref|oldc|new|modc)/{ print $3,($1~/^(ref|oldc)/?1:2),$5 }' data/{tables2,tables3}.tsv |
    LC_ALL=C sort -k1n -k2n -k3n |
    awk 'NR%300==150{x=$3} NR%300==151{u=($3+x)/2e6; if ($2==1) a=u; else print $1,a,u,u/a}'
```

## Address groups

With the original kit in place, use the same 22.8 ms cutoff as in the original comparison.

```bash
sed 's/extra.layouts.tsv/extra2.layouts.tsv/g' kit/addresses.c >positions2.c
clang -std=c17 -O2 positions2.c -o positions2 -lm
sed -e 's/^main2 /base /' -e 's/^shared /head /' data/addresses2 | ./positions2 >data/positions2.tsv
```
### YARPGen controls

I used the [same command](../REPRODUCE.md#compiler-checks) with two workers, [these tools](checks/yp2.hashes), the revised optimizer and the unoptimized driver linked from the object checked above. For the seeds that hit the time limit in this environment, I used `kit/lock shared-ypcheck3 kit/ypcheck3` on benchpress with [ypcheck3](ypcheck3) in `kit`. Put the drivers and checkers under `tools2` and the manifest from `tests/wavefront/opt_exec/yarpgen_known.tsv` in the working directory. Each suspect seed runs along with its predecessor, a case with a normal answer. [The single-seed attempt](ypcheck2) stopped after the four listed refusals for 86. `wf_opt_diff` [requires a correct O2 comparison](https://github.com/buster14a/buster/blob/a96b69af53d510c37d8d48227c1811cbbaf99520/tools/wavefront/wf_opt_diff.c#L995) as well as a matching list of expected failures.
