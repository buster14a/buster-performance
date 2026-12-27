# Reproducing the December 27 whole-program comparison

The compiler checkout was clean at [`afae25a2cfdcaa8aee6354ef988c7c01085ee021`](https://github.com/buster14a/buster/commit/afae25a2cfdcaa8aee6354ef988c7c01085ee021), the exact main after #6543. Its tree was `eb5b8a3b545f670b59199ae527c2a2f4c2eac2d0`. The source inputs, driver flags and comparison programs were fixed before testing any new optimizer change. The earlier experiments have [their own procedure](RECHECK.md).

## Local preparation

Use Bash in an empty directory on Debian 13, with GNU binutils 2.44, GCC 14.2.0 and Buster CI Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`). The driver build host must support the [host flags](checks/host.flags). Set `B` to the pinned Buster checkout, `P` to buster-performance at [`a0b1628309`](https://github.com/buster14a/buster-performance/commit/a0b1628309ba145056ede4c441d8345c3b561d72), and `T` to this record. Use absolute paths. All tags for programs and compiler variants occur in the [command manifest](checks/compile.args). `ROOT` there stands for the working directory. Columns one through five are the build kind, program, compiler, step and directory. Every remaining tab-separated field is one argument, including argv[0].

```sh
set -euo pipefail
export LC_ALL=C
R=$PWD
M=$P/docs/measurements
frame=$M/wavefront-frame-places-6292-2026-12-26
inline=$M/wavefront-inline-programs-6090-2026-12-24
ft=$M/ftlc-comparison-2026-12-26
mkdir -p kit tools base-bin apt/root common bin coff data logs checks
cp "$frame/kit/"{runner,build,whole,whole-report.c,watch.c,cold.c,guard.c} kit/
cc -O2 "$B/src/buster/tools/ci/session-toolchain.c" -o tools/session-toolchain
export PATH="$(cd "$B"; "$R/tools/session-toolchain" stage):$PATH"
export BUSTER_TOOLCHAIN=path
(cd "$B"
 BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags >"$R/base-bin/flags"
 mapfile -d '' -t arch <"$R/base-bin/flags"
 for driver in opt cc; do
     read -r -a compile < <(sed -n "s/^buster-$driver compile //p" src/buster/app/drivers.flags)
     read -r -a link < <(sed -n "s/^buster-$driver link //p" src/buster/app/drivers.flags)
     clang "${arch[@]}" "${compile[@]}" -Isrc -c "src/buster/app/$driver.c" -o "$R/base-bin/wf_$driver.o"
     clang "$R/base-bin/wf_$driver.o" -o "$R/base-bin/buster-$driver" "${link[@]}"
 done
 read -r -a compile < <(sed -n 's/^buster-wf compile //p' src/buster/app/drivers.flags)
 read -r -a link < <(sed -n 's/^buster-wf link //p' src/buster/app/drivers.flags)
 clang "${arch[@]}" "${compile[@]}" -Isrc src/tests/compiler/driver.c -o "$R/buster-wf" "${link[@]}"
 clang -O2 src/buster/tools/ci/fetch-pinned.c -o "$R/tools/fetch-pinned"
 "$R/tools/fetch-pinned" wavefront "$R/inputs"
 clang -O2 -Wall -Wextra -Werror src/buster/tools/dev/bench.c -o "$R/tools/wf_bench" -lm)
(cd base-bin; sha256sum -c "$T/checks/base-bin")
ln -s base-bin/buster-opt main.opt
ln -s base-bin/buster-cc o0.opt
cp -r "$B/src/samples/compiler/lua" .
ln -s "$B/src/samples/compiler/opt/bench" opt_bench
curl -fsSL https://raw.githubusercontent.com/sqlite/sqlite/version-3.53.2/test/speedtest1.c -o speedtest1.c
curl -fsSL https://zlib.net/fossils/zlib-1.3.1.tar.gz -o zl.tar.gz
curl -fsSL https://sourceware.org/pub/bzip2/bzip2-1.0.8.tar.gz -o bz.tar.gz
sha256sum -c "$T/checks/pinned"
tar -xzf zl.tar.gz
tar -xzf bz.tar.gz
```

Extract [the Debian packages](checks/packages) into `apt/root` with `dpkg-deb -x`. The pinned files include SQLite 3.53.2, Lua 5.4.8 and RAD `5b0d5f67a46af5fffa52322e95a116dabf393103`. See the [complete source hashes](checks/source). Use the same input directory for every variant. In a reproduction, file paths affect debug info and clock macros affect the linker binary. Keep and compare the hashes from the same run.

### Dynamic executables

The first four programs target x86-64-v3. RAD uses x86-64, CX16, `-fno-strict-aliasing`, and the same four assembly files for the linker. The [build procedure](../wavefront-frame-places-6292-2026-12-26/kit/build) compiles each C translation unit separately and links all variants with the same Clang driver, libraries and linker. It changes both padding and link order at each layout. The padding step is 528 bytes. For layout `k` and `n` objects, link position `i` takes object `(7k + i) mod n` for even `k` and `(7k + n − 1 − i) mod n` for odd `k`. The layouts are paired by these choices. Code addresses need not coincide across compilers.

```sh
mkdir -p inputs/raddebugger/build
for p in 0 528 1056 1584 2112 2640 3168 3696; do
    clang -DWF_PAD_BYTES=$p -c "$B/src/buster/tools/dev/pad.c" -o common/pad$p.o
done
for s in $(find inputs/raddebugger/src -name 'blake3*unix.S'|sort); do
    clang -c "$s" -o common/$(basename "$s" .S).o
done
head -c 1572864 inputs/corpus/sqlite/sqlite3.c > common/book
head -c 4194304 inputs/corpus/sqlite/sqlite3.c > common/long
clang -g -O0 -no-pie -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION inputs/corpus/sqlite/{sqlite3,shell}.c -o common/debug -lm -ldl
clang -std=c17 -O2 kit/watch.c -o watch -lm
(cd coff
 python3 "$inline/scripts/coff-objects.py" 240
 printf '%s\n' *.c | xargs -P2 -n10 clang --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector
 printf '%s\n' *.o > objs.rsp
 test "$(wc -l <objs.rsp)" = 241
 sha256sum *.o|sha256sum)
for a in main clang2 gcc2 clang3 gcc3; do
    kit/build "$a" st lua bz zl rad link >"checks/$a.build"
done
bash <(sed 's/"$root\/$a.opt" -O2 --opt-strict --opt-verify /"$root\/$a.opt" -O0 /;s/-ffp-contract=off //g' kit/build) \
    o0 st lua bz zl rad link >checks/o0.build
mkdir fma
(cd fma
 for x in common speedtest1.c inputs zlib-1.3.1 bzip2-1.0.8 main.opt; do ln -s "../$x" "$x"; done
 for a in main clang2 clang3 gcc2 gcc3; do
     bash <(sed 's/-ffp-contract=off //g' ../kit/build) "$a" st lua bz zl >"../checks/d$a.build"
 done)
for a in clang2 clang3 gcc2 gcc3; do
    for f in fma/bin/$a.* bin/$a.{rad,link}.*; do ln "$f" "bin/d${f##*/}"; done
done
```

The `d` variants use each reference compiler's default contraction policy on the four x86-64-v3 programs. No build uses fast math. On Buster the default gave [identical executables](checks/dmain.compare) in all 32 cases. The `-O0` driver has no contraction option. The two RAD binaries have no FMA target feature. I ran a second copy of each reference there as a control, identified by the same `d` prefix. The primary table uses only the first copy. [Per-binary hashes](checks/play) identify every timed executable.

### Object and static builds

The tools are built as follows.

```sh
for x in compile stamp; do
    clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic "$T/tools/$x.c" -o tools/$x
done
for x in rollup compare; do
    clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic "$T/tools/$x.c" -lm -o tools/$x
done
clang -std=c17 -O2 kit/whole-report.c -lm -o tools/whole-report
```

The host normally has other compiler versions. I staged a relocatable `kitroot` containing **the same compiler binaries and headers** used above. [Toolchain packages](checks/toolchain.packages) and [the SHA-256 list](checks/kitroot) identify the files. Use the Clang binary from `clang-23` and its resource include tree, Debian's `gcc-14`, `cc1`, assembler, static libraries, startup objects and linker. Preserve the paths under `kitroot/usr` in the list. The GNU tools' extra shared libraries are in `kitroot/libdep`. The Arch host supplies the runtime loader and shared libc. See the complete [staging commands](STAGING.md).

For FTLC, verify [the source commit](checks/ftlc-version) in [the upstream repository](https://github.com/rysana-os/ftlc/commit/2233c5577e30965c7735b2ea15bb3e5c34c0a0a5). Export that tree into a clean directory, with no imported compiler source in Buster. Run the existing [bootstrap](../ftlc-comparison-2026-12-26/scripts/build-ftlc.sh) with g++-14 and `bc` in a private sandbox with networking disabled. Compare stages 2 and 3 byte for byte, and verify stage 2 against the `ftlc-x64-linux` entry in `checksums.txt` before copying it to `ftlc`. [The bootstrap hashes](checks/bootstrap) record both stages. Use `FTLC_NOCACHE=1`. The official build includes its runtime image.

[compile.c](tools/compile.c) constructs a plan for each program. The `objects` job is source to individual objects, with no link or assembly input time. The `static` job is source to one static executable. For Clang, GCC and Buster this includes every compile and a common Clang-driven static link against Debian glibc. FTLC takes the sources in one invocation with `-j1` and its own runtime. The [FTLC command guide](https://github.com/rysana-os/ftlc/blob/2233c5577e30965c7735b2ea15bb3e5c34c0a0a5/docs/command-line.md) explains what its intermediate object contains. All four programs target baseline x86-64. FTLC accepts `-ffp-contract=off` for compatibility.

I [counted fused instructions](checks/fma.tsv) in the disassembly. There were none in the application objects for either the common contraction-off builds or the static builds. At static order zero the FTLC executables had none. Buster, Clang and GCC all pulled in the same [21 FMA and FMA4 variants](checks/libm-fma) from the prebuilt math library for Lua. These 850 instructions are present in each of those six binaries. Static instruction counts establish what was linked. They do not establish which runtime implementations ran. The comparison includes each toolchain's runtime library.

Each static program starts with the source order in `compile.c`. The second order reverses it. For the third order Lua uses `(10i+5) mod 33`. The compression programs use `(3i+5) mod n`. SQLite has only two units. Clang, GCC and Buster reuse their objects for additional link orders. FTLC receives the corresponding permutation of sources on each build. Fresh builds for timing always start with order zero.

```sh
arms='main o0 clang2 gcc2 clang3 gcc3'
static_arms="$arms f3 f0"
export LD_LIBRARY_PATH=$PWD/kitroot/libdep
export PATH=$PWD/kitroot/usr/bin:$PATH
for p in st lua bz zl rad link; do tools/compile build objects "$p" 0 1 $arms; done
for p in st lua bz zl; do
    n=3
    if [ "$p" = st ]; then n=2; fi
    tools/compile build static "$p" 0 "$n" $static_arms
done
```

Run the static builds and their output checks in the sandbox. The compiler used for the dynamic correctness build performs `--opt-verify`. Timing omits this checking pass. In the staging check, 360 objects matched the original [366](checks/local-objects) exactly. For `link.o` from each of the six compilers, the [code](checks/text) was identical. The only differing bytes were in the build clock string. [stamp.c](tools/stamp.c) requires exactly one adjacent time and date pair, reports the offset and values, and replaces that pair only in its output stream for a [second hash](checks/link-normal). The original objects are unchanged. See [the offsets](checks/stamps).

## Timing the executables

I used the Ryzen 7 9700X on Benchpress, pinned to CPU 2 (sibling CPU 10 offline), performance governor, Linux 6.18.50-2-lts, glibc 2.44. The compiler builds are single threaded. Each turn in the shared queue has a descriptive owner, title and issue link. No two turns from this experiment were outstanding at once. All timings run under `~/buster-fast-bench/exclusive.sh timeout -k 4 114 taskset -c 2` followed by a shell with `set -eo pipefail`. The output logs retain the requested work, lock settling messages, UTC start and end times, load, the CPU, utilization and elapsed columns of the eight busiest tasks, and completion checks. Other sessions' wait descriptions are omitted. `ROOT` replaces the campaign directory in filenames. Queue time, upload, unpacking, preflight, verification, report generation and the cost of the timer process itself are outside the measured interval.

[watch.c](../wavefront-frame-places-6292-2026-12-26/kit/watch.c) sets up inherited counters for a child waiting on a pipe and starts its `CLOCK_MONOTONIC_RAW` interval just before releasing that child to execute the program. It stops after `wait4`. The seventeen raw fields after the sample label are elapsed ns, user and system µs, voluntary and involuntary context switches, then four groups of three integers. Each group is count, time enabled and time running. The events are user cycles, instructions, branches and branch misses, in that order. The minimum running fraction is 99.5%. There is no extrapolation of counts. The reported CPU durations are in milliseconds. One process invocation is one sample.

Copy the [checked files](checks/play) to the same relative paths on Benchpress. Use [the sandbox](../ftlc-comparison-2026-12-26/scripts/sandbox.sh) as `sandbox` in the campaign root. Copy `out/static/bin` to `static-run/bin`, `watch`, `kit/{runner,whole}`, `common/{book,long}` and `lua` to their corresponding paths under `static-run`. Make empty `data` directories for each campaign. Verify the SHA-256 manifests [play](checks/play) and [portable](checks/portable) on the receiving side before timing. Use the hashes from the actual staging run for path- and time-dependent files.

The following are the commands **inside separate locked turns**. The first takes one layout number from 0 to 7, the second one order from 0 to 2. `k` is the index. The checked-in [whole](../wavefront-frame-places-6292-2026-12-26/kit/whole) and [runner](../wavefront-frame-places-6292-2026-12-26/kit/runner) are unchanged.

```sh
all='main o0 clang2 gcc2 clang3 gcc3 dclang2 dgcc2 dclang3 dgcc3'
kit/whole "regular-$k" "$all" "$k" 4 st arithmetic calls closures strings tables bz zl rad link
```

```sh
st=st
if [ "$k" = 2 ]; then st=; fi
./sandbox "$PWD" bash -ec "cd static-run
kit/whole static-$k 'main o0 clang2 gcc2 clang3 gcc3 f3 f0' $k 8 $st arithmetic calls closures strings tables bz zl"
```

At the start of each turn, Clang -O2 at layout or order zero creates a reference for each workload. The harness checks every output against the reference before adding its row. The first four fields are compiler, workload, layout or order and zero-based repetition. For workload index `j`, repetition `r` and compiler index `i` in a list of length `n`, the executed compiler is at `(k + j + floor(r/2) + (r odd ? n-1-i : i)) mod n`. This reverses every other round and rotates each pair. The static campaign omits SQLite entirely at order two.

### Reconstructing the runtime tables

From the campaign root after collecting all the TSVs, with `all` as above, run

```sh
cat data/regular-{0..7}.tsv | tools/whole-report regular $all
tools/compare $all <regular.layouts.tsv >ratios.tsv
cat static-run/data/static-{0..2}.tsv | tools/rollup run >programs.tsv
```

Check against [runtime](runtime) and [static](static). The reports take the median of each field separately, averaging the two central values for even sample counts. The Lua total is the sum of the five script medians in a layout. For each program I take the geometric mean across layouts or orders. The primary score is the geometric mean over six programs, or four for the static comparison. The earlier SQLite plus five scripts score is separate, with one vote for each of those six rows. The [comparison reader](tools/compare.c) pairs the layouts, checks that the Lua sums agree and shows the minimum and maximum, number of Buster wins and range of means after omitting any one layout. Those ranges describe sensitivity to layout. They are not confidence intervals. The inherited `regular.relative.tsv` has speedups relative to its first compiler. Use [ratios.tsv](runtime/ratios.tsv) for Buster divided by each peer in every metric. Ratios above one mean Buster used more of that quantity.

## Timing the builds

Each step of the [build plan](checks/build.plan) starts a new process. No compiler daemon or precompiled header is used. Directory creation and SHA-256 checks are outside the measured interval. Filesystem caches are warm. Each invocation writes real output files in the campaign's work tree. The 9700X's shared clock, processor and software environment are the same as for the runtime tests. The compiler runs on CPU 2. `watch` also counts work inherited by its subprocesses, including the GCC assembler and the static linker's children.

Use the [source](checks/source), [compiler and timer](checks/bench), [sysroot](checks/kitroot) and [program](checks/portable) hashes from the staging checks. My three original [transfer hashes](checks/transport) identify temporary archives. These include binary timestamps, so use the file manifests to check a fresh run. I made the archives in the campaign directory using

```sh
tar cf - kitroot checks/{bench,kitroot,source} tools/wf_bench base-bin/buster-{cc,opt} inputs/corpus/sqlite inputs/lua/src inputs/raddebugger/{build,src} speedtest1.c bzip2-1.0.8 zlib-1.3.1 apt/root/usr/include |zstd -q -T2 -4 -o source.tar.zst
tar -cf - bin kit watch lua common coff/*.o coff/objs.rsp checks/play |zstd -q -4 -T2 -o play.tar.zst
tar -cf - tools/{compile,stamp} ftlc sandbox checks/{objects-*,static-*,build.plan,link-normal,portable} static-run|zstd -q -4 -T2 -o static.tar.zst
```

The two study names are `objects` and `static`. The latter runs through the sandbox including the hash checks. Use `p` from `st lua bz zl rad link` for `objects`, or the first four names for `static`. Each log in [builds](builds) gives the measured program, first full round `i`, number of full rounds `n` and the actual commands for one turn. Use each range once. For matched rounds 0 through 4 every compiler participates. The additional rounds 5 through 14 refine Buster and FTLC times. I interleaved them in groups of twice the full-round count, after the corresponding full group in the same turn.

```sh
export LD_LIBRARY_PATH="$PWD/kitroot/libdep"
export PATH="$PWD/kitroot/usr/bin:$PATH"
arms='main o0 clang2 gcc2 clang3 gcc3'
extra='main o0'
if [ "$kind" = static ]; then arms="$arms f3 f0"; extra="$extra f3 f0"; fi
tag=$kind-$p-$i
tools/compile measure "$kind" "$p" "$i" "$n" $arms >"data/$tag.tsv"
tools/compile measure "$kind" "$p" "$((5+2*i))" "$((2*n))" $extra >>"data/$tag.tsv"
if [ "$p" != link ]; then
    sha256sum --quiet -c "checks/$kind-$p"
else
    for a in $arms; do
        h=$(tools/stamp "out/objects/obj/$a/link.o" | sha256sum | cut -c1-64)
        grep -Fqx "$h  $a" checks/link-normal
    done
fi
```

The order rotates forward by one position every two rounds and reverses in odd rounds. Build sample labels are kind, program, compiler, round and step. `@link` is the static link and `@all` is FTLC's combined invocation. The remaining fields are the same seventeen as for runs. Every turn checks the last outputs of all compilers in it. The [staging checks](STAGING.md) cover every distinct program before timing. A new copy of the object or executable can overwrite a previous one in its own compiler directory. The numbers cover only successful invocations.

To recalculate from the collected rows, run

```sh
cat data/objects-*.tsv data/static-?*-*.tsv | tools/rollup build checks/build.plan >times.tsv
```

The [reader](tools/rollup.c) requires each input step, result and round exactly once. It sums all steps **within** a build before taking the median. Rows labeled `total` use all available rounds. Rows labeled `matched` use rounds 0 to 4. Other rows give per-step medians and the complete series of round totals. An individual source-to-object time such as `sqlite3` covers one translation unit. `st` covers two. The object comparison omits all links, even though the same compiler's outputs were linked and exercised to check results. No compiler is credited with another compiler's link time.

## Reproducing the SQLite budget and profile

Start with the driver binaries from the local preparation. Copy the checked `buster-wf` and `tools/wf_bench` from there alongside the `base-bin` drivers. The exact commands in [budget.log](budget/budget.log) through the move of the working directory correspond to one turn. Recreate that run inside the same lock wrapper with fresh output paths. The original host's Clang driver under the shared cache was pinned by SHA-256. The token census and the compilation use the same local `sqlite3.c`. The two untimed Clang and Buster objects are linked one at a time with the Buster-compiled harness and checked against the SQLite hash. `wf_bench` measures an initial call separately, then records 31 Buster calls or five Clang calls. Its core event group and the following cache group count separate invocations.

To obtain the link map, relink the verified `wf_opt.o` with the same flags and check the whole executable for equality. The historical classifier identifies the compiler's input object by a path starting with `/tmp`. The address files contain counts and hexadecimal addresses. For each event I combined the out-of-range observations into one row at `800000000000` after checking their totals against `[unknown]` in the corresponding symbol file. No in-binary IP changed. The raw `perf.data` file is unnecessary.

```sh
stage=$M/wavefront-opt-stage0-5520-2026-12-22
m=$(mktemp -d /tmp/whole-6092-XXXXX)
cp base-bin/wf_opt.o "$m/"
read -r -a link < <(sed -n "s/^buster-opt link //p" "$B/src/buster/app/drivers.flags")
clang "$m/wf_opt.o" -o linked -Wl,-Map,link.map "${link[@]}"
cmp linked base-bin/buster-opt
for pair in cycles/171071 instructions/433111 branch-misses/2903; do
    ev=${pair%/*}
    count=${pair#*/}
    echo "# event $ev user period $count runs 20"
    awk -v ev="$ev" '{print ev,$2,$1}' "$T/budget/$ev.ips"
done >samples
python3 -I "$stage/tool/stages.py" base-bin/buster-opt link.map samples | cmp - "$T/budget/stages"
objdump -t base-bin/wf_opt.o | grep ' wf_inl_'
for ev in cycles instructions branch-misses; do
    awk '$2~/^wf_inl_/ {n+=$1} {t+=$1} END{print n,t}' "$T/budget/$ev.syms"
done
```
