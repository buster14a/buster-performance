# Reproducing the pre-move frame census

Use a complete clone of [buster](https://github.com/buster14a/buster), including the topic commits for [#6267](https://github.com/buster14a/buster/pull/6267), [#6090](https://github.com/buster14a/buster/issues/6090) and [#6525](https://github.com/buster14a/buster/pull/6525). Use the full IDs (`data/revisions.tsv`)†, especially if a branch has moved. The two rows whose type is `tree` refer to the reconstructions below. Neither patch goes into the compiler branch.

The local machine was x86-64 Debian 13, Clang and LLVM 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), GNU binutils 2.44, Git 2.52.0, Python 3.12.14 for the existing COFF generator, Capstone 5.0.7 and Valgrind 3.24.0. Packages (`data/packages.txt`)† lists the Debian pool paths and SHA-256 for the relevant add-ons. Development headers for the pinned RAD build are required. The driver digest also depends on the system linker and static libraries.

Use Bash, `LC_ALL=C` and fresh directories. Set `ROOT` to the compiler clone at `26024aa7ff434c8013c06b9e750b89f694c0c2c9`, `PERF` to the performance clone and `R` to this record there. Only the scratch tree receives builds. The original `W` was `/workspace/scratch/6314`. Paths affect debug data, linked files, logs, receipts and sometimes outputs. Compare text, code counts and the hashes within one experiment if paths change. The archived verification receipts (`data/receipts.jsonl`)† include actual paths and producer hashes.

## Inputs and common flags

```bash
set -euo pipefail
export LC_ALL=C W=/workspace/scratch/6314
mkdir -p "$W"/{work,builds,trees,results}
cd "$ROOT"
test "$(git rev-parse HEAD)" = 26024aa7ff434c8013c06b9e750b89f694c0c2c9
BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags > "$W/host.flags"
mapfile -d '' -t arch < "$W/host.flags"
clang -O2 tools/ci/fetch-pinned.c -o "$W/fetch-pinned"
"$W/fetch-pinned" wavefront "$W/inputs"
ln -s "$W/inputs" "$W/work/inputs"
mkdir -p "$W/inputs/raddebugger/build"
resource=$(clang -print-resource-dir)
read -ra ft <<<"$(pkg-config --cflags freetype2)"
rad=(-w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
     -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
     '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103)
fixed=('-D__TIME__="12:34:56"' '-D__DATE__="Dec 24 2026"')
inc=(-nostdinc -I../src -I../local "${ft[@]}" -isystem "$resource/include"
     -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
```

The frozen arch array was `-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5`. For a relocatable Debian installation we unpacked packages below `$W/deps`, set `DEPS=$W/deps/usr`, used `$DEPS/lib/x86_64-linux-gnu` on library search paths, and set `PKG_CONFIG_SYSROOT_DIR=$W/deps` with the corresponding `PKG_CONFIG_PATH`. Our `ft` expanded to three `-I` paths under `$DEPS/include` in order, `freetype2`, the directory itself, and `libpng16`. The compiler's staged resource directory supplied the Clang headers. The input hashes (`data/inputs.sha256`)† are relative to `$W/work`.

## Reconstruct the controls without changing the checkout

```bash
cd "$ROOT"
(
    export GIT_INDEX_FILE="$W/replay.index"
    git read-tree b558749d2b6d31edeb6afad69932db533067b1db
    git apply --cached "$R/kit/replay.patch"
    test "$(git write-tree)" = 6d7aec42259c56bb1006826f2b553312d3fd3bb3
)
(
    export GIT_INDEX_FILE="$W/without.index"
    if git merge-tree --write-tree --merge-base=f85c1a247 045c85cb7^ f85c1a247^ > "$W/conflict"; then
        exit 1
    else
        test "$?" = 1
    fi
    tree=$(head -1 "$W/conflict")
    git read-tree "$tree"
    p=tools/wavefront/wf_opt_b2_test.c
    blob=$(git show "$tree:$p" | sed -e '/^<<<<<<< /d' -e '/^=======$/,/^>>>>>>> /d' \
      -e 's/b2_run_wide_refusals(quiet) && b2_run_call_prices.*/b2_run_wide_refusals(quiet)) ? 0 : 1;/' \
      -e '/^ *b2_run_price_memory(quiet) && b2_run_many_prices/d' | git hash-object -w --stdin)
    test "$blob" = 5a909ca7512b1a6b950ea0eadf55deb9323ae885
    git update-index --cacheinfo "100644,$blob,$p"
    test "$(git write-tree)" = 1881bf1b3766c10a95cbb5f0542bf543319d5d56
)
```

The latter is the same tree we got with `git revert -n -m 1` of #6536 then #6485 in an isolated checkout and the same resolution. `src` is conflict-free, tree `a6efa8929fe91a3d4658b7f7d396b153bd1ce3e2`. This does not identify the private test-file resolution in #6548.

## Build the drivers and objects

Repeat the following for the desired row from revisions.tsv†. The traced driver writes eight little-endian 32-bit words per record on descriptor 3. The trace is an observation of the original layout. No generated instructions are modified. `B` starts a function, `A` is a live static row, `T` a copy temporary, `W` records existing remapping, `V` a slot occupant, `S/E` the B2 and emitter extents and `F` the text range. The [consumer](kit/frame.c) checks their order, sizes and alignments, interval sharing and actual decoded pushes. The patches differ only where the historical sources require it.

```bash
a=26024aa7f
read -r id trace_sha < <(awk -v key="$a" '$1==key{print $3,$6}' "$R/data/revisions.tsv")
d=$W/builds/$a
src=$W/trees/$a
overlay=$W/trace-$a
mkdir -p "$d" "$src"
git -C "$ROOT" archive "$id" src tools/wavefront | tar -C "$src" -xf -
cd "$src"
read -ra ccflags <<<"$(sed -n 's/^buster-wf-opt compile //p' tools/wavefront/drivers.flags)"
read -ra link <<<"$(sed -n 's/^buster-wf-opt link //p' tools/wavefront/drivers.flags)"
clang "${arch[@]}" "${ccflags[@]}" -Isrc tools/wavefront/wf_opt_cc.c -o "$d/opt" "${link[@]}"
if test "$trace_sha" != -; then
    case "$a" in
        replay) trace=trace-replay ;;
        1881bf1b3|7b7c81d0a|221ff40df|8f5394519) trace=trace-pre6485 ;;
        *) trace=trace ;;
    esac
    mkdir -p "$overlay/src/buster/compiler"
    cp src/buster/compiler/c_wavefront_opt_{b2_soa,codegen,emit}.c "$overlay/src/buster/compiler/"
    patch -d "$overlay" --batch -F0 -p1 < "$R/kit/$trace.patch"
    clang "${arch[@]}" "${ccflags[@]}" -I"$overlay/src" -Isrc tools/wavefront/wf_opt_cc.c \
          -o "$d/trace" "${link[@]}"
fi
cd "$W/inputs/raddebugger/build"
opt=(--wf-opt -O2)
if test "$a" = replay; then opt+=(-fno-inline -U__NO_INLINE__); fi
for u in radbin lnk sqlite3 lvm; do
    case "$u" in
        radbin) args=(-c -w -O0 "${rad[@]:1}" "${inc[@]}" ../src/radbin/radbin_main.c) ;;
        lnk) args=(-c -w -O0 "${rad[@]:1}" "${inc[@]}" ../src/linker/lnk.c) ;;
        sqlite3) args=(-isystem "$resource/include" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
                       -I"$W/inputs/corpus/sqlite" "$W/inputs/corpus/sqlite/sqlite3.c") ;;
        lvm) args=(-isystem "$resource/include" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
                   -c "$W/inputs/lua/src/lvm.c") ;;
    esac
    flags=("${args[@]}" "${fixed[@]}" "${opt[@]}")
    "$d/opt" "${flags[@]}" --opt-verify="$d/$u.jsonl" -o "$d/$u.o"
    "$d/opt" "${flags[@]}" -o "$d/$u.plain.o"
    cmp "$d/$u.o" "$d/$u.plain.o"
    llvm-objcopy --dump-section=".text=$d/$u.text" "$d/$u.o" /dev/null
    if test "$trace_sha" != -; then
        "$d/trace" "${flags[@]}" --opt-verify="$d/$u.traced.jsonl" -o "$d/$u.traced.o" 3>"$d/$u.frames"
        cmp "$d/$u.o" "$d/$u.traced.o"
    fi
done
```

`6d7aec422` uses the same source as `replay` with ordinary inlining enabled. For the inlining sensitivity check (`data/sensitivity.tsv`)† substitute the following declaration for the single `wf_inl_fast` declaration in that tree's `src/buster/compiler/c_wavefront_opt_inline.c`. Replace each `N` with 16, 24, 32, 48, 64 or 96. Use the same overlay include method, then ordinary verified and plain builds. Each inline blob is pinned.

```c
static const WfInlRule wf_inl_fast = { .rows = Nu, .loop = Nu, .few = Nu, .cost = 0, .once = Nu };
```

For the additional #6292 pair use `a=05bdbfe16` and `a=a96b69af5`. From the same RAD build directory, with `p` the same relative source and `u` its name, run the following. Omit `--opt-verify` for the plain comparison. With system headers use `DEPS=/usr`. The [counting tool](https://github.com/buster14a/buster-performance/blob/5eaee2e3fc2924bfa7e02a6a1b8a3817cbf8b852/docs/measurements/wavefront-frame-places-6292-2026-12-26/kit/static-count.c) is from the earlier record.

```bash
kit6292=$PERF/docs/measurements/wavefront-frame-places-6292-2026-12-26/kit
clang -O2 "$kit6292/static-count.c" -o "$W/static-count"
d=$W/builds/$a
"$d/opt" -O2 --opt-strict --opt-verify="$d/$u.kit.jsonl" -isystem "$resource/include" "${fixed[@]}" \
    -c -std=gnu17 -march=x86-64 -ffp-contract=off -fno-pie -w -fno-strict-aliasing \
    "${rad[@]}" -I../src -I../local -I"$DEPS/include/freetype2" -I"$DEPS/include/libpng16" \
    -isystem "$DEPS/include" "$p" -o "$d/$u.pinned.o"
llvm-objcopy --dump-section=".text=$d/$u.pinned.text" "$d/$u.pinned.o" /dev/null
objdump -dw --no-show-raw-insn "$d/$u.pinned.o" | "$W/static-count" "$a" "$u"
```

## Static counts

Use the original main's tools for **every** arm. The [decoder](kit/decode.c) uses `wf_opt_objsem.c` to delimit instructions and mask inline tables. LLVM and Capstone must agree on code boundaries and stack bases. The raw ModR/M mode gives the displacement width. Compressed EVEX sites, indexed stack references and unidentified regions do not enter a proposed relocation.

```bash
src=$W/trees/26024aa7f
for prog in census legacy counts partition bounds plans examine; do
    clang -std=gnu17 -O2 -Wall -Wextra -Werror -Wno-unused-function -I"$src/src" -I"$src/tools/wavefront" \
          -isystem "$DEPS/include" "${arch[@]}" "$R/kit/$prog.c" -L"$DEPS/lib/x86_64-linux-gnu" \
          -lcapstone -o "$W/$prog"
done
cd "$W/builds"
"$W/census"                         # header
"$W/census" "$a" "$u" "$a/$u.o"     # one row of static.tsv
objdump -dw --no-show-raw-insn "$a/$u.o" | "$W/legacy"
```

For the `-kit` rows in static.tsv†, use `$u.pinned.o`. For legacy.tsv†, prepend the arm, unit and `wc -c` of the dumped section. The three residual columns bin by exact depth, floor and ceiling. All have a fixed 13 groups per function. For a complete replay check `sha256sum -c "$R/data/artifacts.sha256"` in `$W/builds`.

## Executed counts

The primary work follows [#6292's common setup](https://github.com/buster14a/buster-performance/blob/5eaee2e3fc2924bfa7e02a6a1b8a3817cbf8b852/docs/measurements/wavefront-frame-places-6292-2026-12-26/kit/common) with the [existing COFF generator](https://github.com/buster14a/buster-performance/blob/095ea40bdc4c960bc95b309f1625b77f1633ce2b/docs/measurements/wavefront-inline-programs-6090-2026-12-24/scripts/coff-objects.py). We also built a local debug radbin for a second input in the style of #5620. No other compiler was scored.

```bash
cd "$W/work"
mkdir -p common coff outputs
for s in $(find inputs/raddebugger/src -name 'blake3*unix.S' | sort); do
    clang -c "$s" -o common/"$(basename "$s" .S)".o
done
clang -g -O0 -no-pie -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION \
       inputs/corpus/sqlite/{sqlite3,shell}.c -o common/debug -lm -ldl
(
    cd "$W/inputs/raddebugger/build"
    clang -w -O0 "${rad[@]:1}" "${inc[@]}" "${fixed[@]}" -g -no-pie ../src/radbin/radbin_main.c \
          -o "$W/work/common/radbin_c0g" -lpthread -lm -lrt -ldl
)
(
    cd coff
    python3 "$PERF/docs/measurements/wavefront-inline-programs-6090-2026-12-24/scripts/coff-objects.py" 240
    printf '%s\n' *.c | xargs -P2 -n10 clang --target=x86_64-pc-windows-msvc -c -O0 \
        -g -gcodeview -fno-builtin -fno-stack-protector
    printf '%s\n' *.o > objs.rsp
    test "$(wc -l <objs.rsp)" = 241
    sha256sum *.o | sha256sum
)
```

Compare coff.sha256†. For each `a` and `u=radbin` or `u=lnk` below, keep the same output paths and a single worker. Run sequentially. For `self` use `u=radbin`, replace `common/debug` with `common/radbin_c0g`, write `radself.rdi` and use `self.cg`.

```bash
cd "$W/work"
d=$W/builds/$a
out=$W/work/outputs
other=()
if test "$u" = lnk; then other=(common/blake3*unix.o); fi
clang -no-pie "$d/$u.o" "${other[@]}" -lpthread -lm -lrt -ldl -o "$d/$u"
if test "$u" = lnk; then
    cd coff
    args=(/BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL
          /RAD_DEBUG /RAD_WORKERS:1 "/OUT:$out/output.exe" "/PDB:$out/output.pdb" @objs.rsp)
    files=(output.exe output.rdi output.pdb)
else
    args=(--rdi common/debug --out:"$out"/test.rdi --thread_count:1)
    files=(test.rdi)
fi
for run in native cg; do
    runner=()
    if test "$run" = cg; then
        runner=(valgrind --tool=callgrind --dump-instr=yes --dump-line=no --compress-strings=no
                --compress-pos=no --skip-plt=no --callgrind-out-file="$d/$u.cg")
    fi
    "${runner[@]}" "$d/$u" "${args[@]}" > "$d/$u.$run.log" 2>&1
    (cd "$out"; sha256sum "${files[@]}"; for f in "${files[@]}"; do mv "$f" "$d/$run.$f"; done) > "$d/$u.$run.sha"
done
cmp "$d/$u.native.sha" "$d/$u.cg.sha"
"$W/counts" "$d/$u.o" "$d/$u" "$d/$u.cg"
```

Log and executable hashes (`data/runs.sha256`)† identify the actual runs. Callgrind logs include PIDs. `counts` requires a common slide and exact ELF function sizes, drops the inclusive row after each `calls=` and reconciles every direct event against `summary` and `totals`. A hit inside the object must land on an instruction boundary. Process totals can vary. In the repeated, byte-identical `05bdbfe16` and `74ad17758` executables, total radbin object instructions differed by 95 in `main` and linker object instructions matched. The frame counts agree on both tools.

## Bound and plan tables

```bash
cd "$W/builds/$a"
extra=()
if test -s "$u.cg"; then extra=("$u" "$u.cg"); fi
for prog in partition bounds plans examine; do
    "$W/$prog" "$u.o" "$u.frames" "${extra[@]}"
done
DETAIL=1 "$W/examine" "$u.o" "$u.frames" "$u" "$u.cg"   # primary RAD runs only
```

Prefix each section by arm and unit. `partition` outputs inventory (`data/inventory.tsv`)† followed by regions (`data/regions.tsv`)†. Size bins use the raw size after zero substitution for objects and widest occupant for colors. `bounds` gives the relaxations (`data/bounds.tsv`)†, `plans` the layouts (`data/plans.tsv`)†, and `examine` the work and independent enumeration checks (`data/work.tsv`)†. Dashes indicate no execution sample. The regions, plans and bounds for `self` use `radbin.o` and `radbin.frames` with the secondary log. We compared the four object and trace files within each group `f85c1a247 / 74ad17758 / 05bdbfe16` and `a96b69af5 / 2c5c38f70`. The corresponding RAD files also match for `045c85cb7 / 26024aa7f`. Lua VM changes between the last two. The models use one representative per group.

The checks covered 27,511 eligible functions across the nine four-unit builds. On 12,916 with 1–8 items we also tried all permutations, stopping each prefix when the next byte was out of reach, and checked both optima against the DP. The non-compacting plans were checked against their own per-function bounds. For a sanitizer run of the kit replace `-O2` with `-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all`. On held RAD both forms of the tools agreed. Negative controls rejected a mismatched executable, a log without `totals:`, a changed first alloca offset (byte 36 of the radbin trace), a trace missing its last record and a trace for a different object.

## Restricting the pass to larger frames

Build `minimum.c` with the same commands as `examine.c`. For minimum.tsv† run it with the same inputs as `plans` on the two RAD units of the #6525 active pair and held main. Add `self`, SQLite and `raddbg` on held main. Use the same RAD command with `../src/raddbg/raddbg_main.c` for the extra unit. It has 391 references that use bytes in the last rounded eight-byte cell beyond the raw size. The model keeps those cells whole. For Lua this check uses #6292's runtime flags on all 33 translation units, which differ from the cold census flags on `lvm.c` alone. See the object and trace hashes (`data/extra.sha256`)† relative to `$W` and the receipts (`data/extra.jsonl`)†.

```bash
cd "$W/work"
mkdir -p "$W/lua-risk"
d=$W/builds/26024aa7f
objects=()
for file in inputs/lua/src/*.c; do
    name=$(basename "$file" .c)
    test "$name" != luac || continue
    p=$W/lua-risk/$name
    flags=(-O2 --opt-strict -isystem "$resource/include" -c -std=gnu17 -march=x86-64-v3
           -ffp-contract=off -fno-pie -w -DLUA_COMPAT_5_3 -DLUA_USE_POSIX '-Dluai_makeseed(L)=0x5eedu' "$file")
    "$d/trace" "${flags[@]}" --opt-verify="$p.trace.jsonl" -o "$p.traced.o" 3> "$p.frames"
    "$d/opt" "${flags[@]}" --opt-verify="$p.jsonl" -o "$p.o"
    cmp "$p.o" "$p.traced.o"
    if test -s "$p.frames"; then
        objects+=("$p.o" "$p.frames")
    else
        test "$(size -A "$p.o" | awk '$1==".text"{print $2+0}')" = 0
    fi
done
"$W/minimum" --set "${objects[@]}"
```

Only `lctype.c` and `lopcodes.c` have no text. None of the other 31 has a qualifying function at the six-row cutoff. This is a placement prediction. Check the actual Lua objects for identity on the integrated pair.

## Loop weights

Build [loops.c](kit/loops.c) alongside `examine.c`. For each of `74ad17758`, `77a32f95a` and `26024aa7f`, add the following just after building the traced driver, still in `$src`. This [observer](kit/loops.patch) only runs in the checker. A histogram record is eight little-endian 32-bit words. Its first three give function, IR row and total uses. The last five count users by loop depth capped at four. A row equal to the function's IR length marks its end.

```bash
other=$W/loops-$a
mkdir -p "$other/src/buster/compiler"
cp src/buster/compiler/c_wavefront_opt_{b2_soa,b2_verify,codegen,emit}.c "$other/src/buster/compiler/"
for p in loops trace; do patch -d "$other" --batch -F0 -p1 < "$R/kit/$p.patch"; done
clang "${arch[@]}" "${ccflags[@]}" -I"$other/src" -Isrc tools/wavefront/wf_opt_cc.c -o "$d/loops" "${link[@]}"
```

Inside the original four-unit loop add this after the traced compile.

```bash
"$d/loops" "${flags[@]}" --opt-verify="$d/$u.loops.jsonl" -o "$d/$u.loops.o" 3>"$d/$u.rows" 4>"$d/$u.loops"
cmp "$d/$u.o" "$d/$u.loops.o"
cmp "$d/$u.frames" "$d/$u.rows"
```

Use the same `extra` arguments as in the bound and plan tables, after collecting Callgrind logs.

```bash
cd "$W/builds/$a"
"$W/loops" "$u.o" "$u.frames" "$u.loops" "${extra[@]}" 2>"$u.loop-fns" >"$u.loop-weights"
```

Prefix each record by arm and unit. Standard output gives loops.tsv†, standard error gives the rows in loop-functions.tsv† for the runs with samples. The `radself` row uses `radbin.o radbin.frames radbin.loops radbin self.cg`. Check loops.sha256† in `$W/builds`.

## Checking the aligned bounds

Build [aligned.c](kit/aligned.c) like `examine.c` above. Run `"$W/aligned" --check` for all 4,096 sequences of six item classes at all four push budgets. Each item has an odd or even length in cells and alignment 8 or 16. The test varies lengths and weights deterministically, locates three sites per item and checks both optima against permutation. All 16,384 matched, with 6,985 tighter than the relaxation in at least one objective. We also ran this control under Clang ASan and UBSan.

Use `aligned` in place of `bounds` on the nine four-unit builds. Also run it on `raddbg.o raddbg.frames` and `radbin.o radbin.frames radbin self.cg` from the held main. Prefix the output by arm and unit for aligned.tsv†. `functions` counts nonempty regions, `exhaustive` those of one to eight items checked by complete permutation, and `tightened` those with a reduction against the relaxed optimum on either metric. `window` includes only eligible functions with at least six static locals and an original local extent over 80 bytes. The solver rejects a modeled six-row result that beats either of its independent maxima.
