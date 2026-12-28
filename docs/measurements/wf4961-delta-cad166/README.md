# Wavefront 0C throughput experiment for #4961

Independent development results from the [compiler branch](https://github.com/buster14a/buster/tree/codex/wf4961-delta-cad166).
All comparisons use Buster commit `1c4e6c05de1031a2c9f0b822fff075fa416a6d90`
as the reference. The [design notebook](https://github.com/buster14a/buster/blob/codex/wf4961-delta-cad166/docs/wavefront-delta.md)
explains the cost model, failures, coverage and tradeoffs. These are exploratory
comparisons. Selection and qualification remain with the owner.

The selected compiler is **`shelf10`**. The first example builds that
release driver and the fixed reference. For its seven project medians,
two timing comparisons, four counter comparisons and the conditional
cost floor, see [the combined measurements](analysis/whole/).
The [four supplemental lexer trials](edges/) start from `shelf10`.
They are separate from the 235 entries in the main index.

## Find a result

* [variants.tsv](variants.tsv) lists each compiler experiment by name,
  the full Git tree obtained by applying only its compiler source changes
  to the reference, the executable digest and the number of source files
  that passed the ordinary differential run. The patches under
  [variants](variants/) are **independent**. Applying one never requires
  a previous experiment. Some deliberately preserve unsuccessful ideas
  and known failures for investigation. In particular `tide2` did not
  pass a full comparison. Even a full project match can miss edge cases.
* [arms.tsv](arms.tsv) identifies compiler slots in [runs](runs/).
  Each TSV there is unaggregated by round and compiler. Its same-stem
  command file gives setup, command arguments, compiler order and cleanup.
  The command files were run individually through the machine's shared
  exclusive lock with CPU affinity set to core 2. They omit the unrelated
  before/after process listings. The archive excludes host credentials,
  other sessions' activity, third-party inputs and generated executables.
* [queries](queries/) holds the input and system header identities,
  separate stage runs and reference sampling output. [cloud](cloud/)
  holds development traces, fault controls and the fresh-definition census.
  The latter has two identical project traversals. Sum either traversal.
  The cloud timings are noisy. Only the 9700X development runs in
  `runs/` enter the hardware tables.
* [checks](checks/) has the project object and diagnostic comparison
  receipts and a differential C generator. [oracle](oracle/) contains
  independent finite enumerations and bit-level checks.
  [probes](probes/) has 34 independent instrumentation patches, native
  record readers and a replay of the macro census. [pin](pin/) contains
  the diagnostic Pin tools. [analysis](analysis/)
  includes the statistics code, the four-copy pooling filter and the
  null-launch control builder.

## Reproduce the compiler

Run the following from this evidence directory. Set `BUSTER` to an
absolute path to a Buster checkout containing the reference and the
experiment branch. Set `INPUTS` to the input root from the project's
`fetch-pinned wavefront` recipe. Use an x86-64 Linux system with
the instructions in [host.flags](host.flags), Clang 23.1.4 and
static libc development files. The release compile and link flags come
from the pinned tree. The original host and tool digests are recorded in
[tools.sha256](tools.sha256) and [clang-version.txt](clang-version.txt).

```bash
E=$PWD
R=$(mktemp -d)
"$E/build-variant" "$BUSTER" main "$R/base"
"$E/build-variant" "$BUSTER" shelf10 "$R/test"
git -C "$BUSTER" show 5f09f8cfd8d8a82b5c6d3edf483d4d29740b6ac5:src/buster/tools/dev/cold.c > "$R/cold.c"
clang -std=c17 -O2 -Wall -Wextra -Werror -I"$R/base/src/buster/tools/dev" "$R/cold.c" -o "$R/cold2"
clang -O2 "$E/analysis/stats.c" -lm -o "$R/stats"
clang -O2 "$E/checks/edge.c" -o "$R/diff-test"
cd "$R"
cp --reflink=never base/main a0
cp --reflink=never test/shelf10 a1
taskset -c 2 ./cold2 "$INPUTS" verify 1 all ./a0 ./a1
taskset -c 2 ./diff-test "$R/a0" "$R/a1" names 1024
taskset -c 2 ./diff-test "$R/a0" "$R/a1" wake 16384
taskset -c 2 ./diff-test "$R/a0" "$R/a1" amp 16384
taskset -c 2 ./diff-test "$R/a0" "$R/a1" eddy 16384
taskset -c 2 ./diff-test "$R/a0" "$R/a1" shelf 12288
taskset -c 2 ./diff-test "$R/a0" "$R/a1" raw 3072
taskset -c 2 ./diff-test "$R/a0" "$R/a1" rawbig 1008
taskset -c 2 ./diff-test "$R/a0" "$R/a1" overflow 1512
taskset -c 2 ./diff-test "$R/a0" "$R/a1" live 1024
taskset -c 2 ./diff-test "$R/a0" "$R/a1" args 24576
taskset -c 2 ./diff-test "$R/a0" "$R/a1" hull 8192
taskset -c 2 ./diff-test "$R/a0" "$R/a1" links 12288
taskset -c 2 ./diff-test "$R/a0" "$R/a1" head 8192
taskset -c 2 ./diff-test "$R/a0" "$R/a1" truth 32768
taskset -c 2 ./diff-test "$R/a0" "$R/a1" edge 16384
clang -O2 "$E/checks/vfsroll.c" -o vfsroll
taskset -c 2 ./vfsroll "$R/a0" "$R/a1" 1088
```

The build script uses a private Git index and checks the tree hash before
extracting source. A link against a different libc can yield a different
executable. The three early two-arm commands naming `cold` use the
runner at `1eddae7ba975f71f28a484f3c1b50c15f3e3ea03` instead.
On the cloud, pass the Clang resource include directory and the local
GUI include root as the two optional arguments after the binary paths
for the object comparisons. On the measurement host those headers were
available directly. `verify` fixes the dynamic date and time for the RAD
sources and compares all bytes of the native object and of stderr.

The declaration and expression readers also serve the optimizing compiler.
For the extra checks in [opt.tsv](checks/opt.tsv), build the indicated
variants with the fourth argument `buster-opt`. Here is one example.

```bash
"$E/build-variant" "$BUSTER" main "$R/opt-base" buster-opt
"$E/build-variant" "$BUSTER" eddy6 "$R/opt-test" buster-opt
clang -O2 "$E/checks/xopt.c" -o "$R/diff-opt"
cd "$R"
taskset -c 2 ./diff-opt "$R/opt-base/main-buster-opt" "$R/opt-test/eddy6-buster-opt" eddy 2048
clang -O2 -D_GNU_SOURCE -march=native -Wno-undefined-internal -I"$R/base/src" "$E/oracle/actiontest.c" -o actiontest
./actiontest
clang -O2 -D_GNU_SOURCE -march=native -Wno-undefined-internal -I"$R/base/src" "$E/oracle/beamtest.c" -o beamtest
./beamtest
```

`xoptshelf.c` also covers `shelf` and uses the same invocation.
`xopt` adds `-O1` to the same differential tests. No optimization
timings enter the 0C comparisons. [drivers.sha256](checks/drivers.sha256)
also records the additional `buster-wf` builds. The action test
enumerates the 256 token kinds, 256 relative depth values and both
comma modes and compares operator payloads, thresholds and restart
decisions. Both tables come from the compiler sources.

`beamtest` tests the projected expression rules and both comma modes.
Its alphabet includes one member of each class identical to both the
independent parser and the vector lookup at that position. The
classifier checks every token in the matched span. The `beam` series
uses the `shelf10` layout. `spindle1` through `spindle3` keep an
operand or eight operands in local state between reductions.

### Sanitized compiler checks

The [sanitizer receipts](checks/sanitized.tsv) were collected separately
in the cloud. The compiler source is the corresponding trial. The local
driver links with the system C runtime so AddressSanitizer can intercept
memory operations. The checked build also enables UndefinedBehaviorSanitizer,
bounds checks, nonrecovering errors and label consistency checks. It is
excluded from performance comparisons. For example, after building the
ordinary test tools as above, use a fresh destination.

```bash
"$E/build-variant" "$BUSTER" shelf8 "$R/checked"
cd "$R/checked"
"$E/checks/sanitize"
export ASAN_OPTIONS=detect_leaks=0:abort_on_error=1
export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
taskset -c 2 "$R/cold2" "$INPUTS" verify 1 all "$R/base/main" "$PWD/sanitizer/cc"
taskset -c 2 "$R/diff-test" "$R/base/main" "$PWD/sanitizer/cc" rawbig 56
```

The `raw` and `rawbig` modes feed macro and token windows through
includes, including expansions across the full indexing capacity.
`overflow` varies the locations of header text, deferred functions
and type declarations around the payload boundary. Use an empty
scratch directory for the generators, which rewrite their own input
and object files. `xoptrawbig.c` exercises the same inputs through
the optimizing compiler at `-O1`.

The `live` cases alternate the owners of the storage reused in
`shelf10`. Use `xoptlive.c` for all the `shelf10` optimization tests.
The [ordinary](checks/runs.tsv), [optimized](checks/opt.tsv) and
[sanitized](checks/san-generated.tsv) tables give the case counts
per generator. The three `lap` trials also start from `shelf10` and
forward a right primary into a binary reduction. See the [local
trace](pin/trace.tsv) before drawing conclusions from the stack stores.

The `beam-count` run compares the expression representations and
`quiver-count` compares the call encoders. In both, arm 0 is the
pin and arm 1 is the working `shelf10` control. All 16 measured
rounds cover all seven projects. The `args` generator exercises
register placement, signed extension, indirect arguments, invalid
calls and side effects alongside the preexisting expression cases.

`hull1` separates a tile's active view from its full storage and
has a [page census](cloud/resident-hull1.tsv). `hull2` and `hull3`
are intentionally archived failures. The comparison stops after
the first two projects when they diagnose musl `src/math/exp.c`
at line 41. They restore a pointer after lowering even though a
deferred inline definition can read the original brace depths
later. `hull4` keeps those depths at their original location.
`hull5` fails too because an empty refill still happens after EOF.
The `hull` generator reproduces the error at index 1. `hull6`
retains the final tile through late emission. `hull7` gives included
files a 64-entry prefix. `vfsroll.c` exercises crossing it, including
aliases, guards, dependency generation and failed lookups. `hull8`
also holds lengths for direct lexing. The `resident-hull8x` probe
breaks the type table down further. Its columns `line_92` through
`line_96` correspond to heads, slots, linkage log, name linkage
and redeclarations. `links` tests weak symbols, visibility, assembler
names and growing identifier tables for `hull9`. `head` targets
text, sections, symbols and name overflow in `hull10`.

### Returning parser state

The `courier` series starts with `shelf10` and successively removes
the six-word shared exchange area from the native expression walker.
`courier1` returns the direct call result. `courier2` also returns
the atom and postfix results. **Reject `courier3`.** It loses the
answer of the constant short-circuit evaluator. Compare the first
two `truth` cases to reproduce a pair of different objects with
successful status in case 1. `courier4` fixes the reduction result.
`courier5` adds a parenthesis result and `courier6` returns the
branch continuation as well. `courier7` and `courier8` change the
private calling convention. The first has an identical compiler
digest to `courier6`. `courier9` uses Clang's preserve_most for
frequently called helpers. See [the generator](checks/truth.inc)
for the constants, side effects, nested conditionals and errors.

`post1` and `post2` are working private tail-call interpreters on
top of `courier6`. The two- and three-stage versions return through
an end handler. Each stage has the same preserve_none signature.
`post3` retains one loop and uses regcall on the warm helper calls.
The host compiler must implement these private calling conventions.
The generated object's calling convention stays the same.

### Include resolution

The `port` series is based on `shelf8`. The unmodified handoff
between lexing and the filesystem is the control for this series.
**Reject `port3`.** It crashed on the first input in the ordinary
driver because its libc error path needed thread-local storage before
startup. The archive retains that failed experiment for comparison.
`port4` uses the project's raw system call. `port5` probes existence.
All measurements use successful, fully compared drivers.

[dirs.c](checks/dirs.c) generates a fresh tree with 64 include
directories. It varies missing directories, search order, quotes,
`-iquote`, `-isystem`, `-idirafter`, dot components, directory
collisions, symlinks, repeated `#pragma once`, header queries and
`#include_next`. It compares the status, diagnostics, object and
dependency file at the same path. Use absolute paths to both binaries.

```bash
cd "$R"
"$E/build-variant" "$BUSTER" port1 "$R/port1"
clang -O2 "$E/checks/dirs.c" -o dirs
taskset -c 2 ./dirs "$R/base/main" "$R/port1/port1" 1088
clang -O2 "$E/analysis/lookup.c" -o lookup
taskset -c 2 strace -f -qq -o trace.txt -s 0 \
  -e trace=execve,open,openat,stat,fstat,newfstatat,statx,getdents64,close,read,faccessat,faccessat2,access \
  ./cold2 "$INPUTS" verify 1 all "$R/base/main" "$R/port1/port1"
./lookup < trace.txt > lookup.tsv
```

Files named `cloud/lookup-*.tsv` are one such cloud traversal per
experiment. Each child starts a new compiler. Slot 0 is the pin.
The reader records calls after exec, excluding the parent. It counts
all read-only file opens separately from directory opens. An anchored
open uses a directory descriptor. The two miss columns for these opens
count ENOENT and the subset containing a slash. An access or status
query can come from the driver or the compiler. Directory entry
counts include dot entries. The byte counts cover read calls only.
Different filesystem layouts can move these counts. No duration from
these traces enters a performance table.

## Reproduce and inspect the measurements

On a machine you control, the minimal two-arm form is below. On shared
hardware take the owner's exclusive lock for each comparison. Do not
start a qualification campaign to reproduce these results.

```bash
taskset -c 2 ./cold2 "$INPUTS" time 24 all ./a0 ./a1 > time.tsv
taskset -c 2 ./cold2 "$INPUTS" count 16 all ./a0 ./a1 > count.tsv
./stats time.tsv
./stats count.tsv
```

For direct replay of a particular multi-compiler run, invoke its
`.cmd` file with Bash in a directory containing the named compiler
executables, the runner and a directory or link called `inputs`.
For example, `harbor-time` used four compilers and `harbor-count` used eight.
To read the original round data without benchmarking anything, use
the following with `E` and `R` as above.

```bash
ARM0=0 ARM1=3 "$R/stats" "$E/runs/harbor-time.tsv"
ARM0=0 ARM1=7 "$R/stats" "$E/runs/harbor-count.tsv"
```

Time runs use the parent's monotonic raw clock from launch to child exit.
Each unit starts a fresh, single-thread compiler and writes an ELF
relocatable object to a fresh regular file on tmpfs. Validation and
unlinking are outside the interval. Cold describes the compiler process.
The operating system file cache is allowed to be warm. The counter runs
measure the child from exec with grouped user instructions, user cycles,
user branch misses and kernel cycles. They require a running fraction
of at least 0.995. No counter setup enters the time runs.

The statistics program skips round zero, divides baseline by candidate,
takes the geometric mean of each consecutive pair of opposite orders,
then takes the median of those blocks. The baseline and candidate values
are separate medians. Intervals for wall time with at least five blocks
are the 2.5% and 97.5% quantiles of 4,096 resampled block medians.
For other counters the identical endpoints are placeholders. Different
placements are a separate uncertainty. Do not combine time and count
files in a single statistics invocation. The derived
`weftcpy-pool.tsv` comes from applying `analysis/pool8` to
`weftcpy-count.tsv`. The two non-compiler arms in `launch.tsv` are
deliberate process controls with no object output.

## Trace and test details

The diagnostic tools used Intel Pin 4.5 on an AMD EPYC cloud VM.
`pin/bb/bb.cpp` counts executed basic blocks. REP instructions count
once in that trace. Use `nm -nS` for the text map and compile `p.c`
with `-lm`. `minority` counts the less frequent edge at each static
branch. Hardware mispredictions can differ. The hot-expression probe
contains addresses for the exact reference image and must be retargeted
if the build differs. The diagnostic runner under `pin/bb` records the
original scratch paths. Adjust the tool and output paths when replaying.
No Pin data or probe instrumentation enters native timings.

For example, use the paths from the reproduction above, with exported
`INPUTS`, `GUI` and `PIN_ROOT` pointing to the project inputs, the
local graphics include directory and the extracted Pin 4.5 kit.

```bash
export LAB="$R/trace"
cp -r "$E/pin" "$LAB"
cd "$LAB"
cp env.sample env
cp "$R/base/main" main
cp "$R/test/shelf10" shelf10
ln -s "$PIN_ROOT" pin
mkdir out bb/units
make -C bb COMPILER=clang CXX=clang++ obj-intel64/bb.so
clang -O2 bb/p.c -o bb/p -lm
clang -O2 bb/merge.c -o bb/merge
for side in main shelf10; do
  taskset -c 2 bash ./collect "$side" sql raddbg radbin lnk
done
(cd bb && ./p shelf10 sql)
```

For a whole project, create a new `bb/units` directory per compiler.
In this example the first side is a native reference object comparison,
the second runs under Pin. Replace `lua33` with `musl1336` or `ctest220`
for the other multi-file projects. Merge only traces from the same
executable.

```bash
source ./env
sed "s@/workspace/lab4961@$LAB@g" bb/capture.c > bb/local.c
clang -std=c17 -O2 -I"$R/base/src/buster/tools/dev" bb/local.c -o bb/capture
taskset -c 2 bb/capture "$IN" verify 1 lua33 ./main ./shelf10 "$RES" "$GUI" >bb/units/lua33.txt
cd bb
./merge units/lua33.*.bins >shelf10.lua33.bins 2>shelf10.lua33.per-unit
./p shelf10 lua33
```

Changing the scratch path and environment can affect alignment and
startup counts. The replay above matched all 33 Lua objects and
diagnostic streams. Its 176,851,082 executed instructions differed by
1,524 from the archived count. The differences were in `memchr`,
`strlen`, `strrchr` and `wf_cc_start_engine`. The SQLite replay
differed by 292 instructions in startup, string and output routines.

The case names `lua`, `musl` and `ctest` in the diagnostic traces are
single files. The names ending in 33, 1336 and 220 are whole-project
sums. `mu18` and `mu1285` refer to zero-based indices in the sorted
musl list. All generators use fresh inputs, including negative tests.
Run them from an empty scratch directory as they write `probe.c`,
`probe.h` and temporary objects. Checkpoint-specific generators are
preserved for repeatability. They compare with the pin, which is not
an independent C conformance oracle.

Original tools and changes to Buster sources are copyright 2026 David
Gonzalez Martin under Apache-2.0 WITH LLVM-exception. The source patches
derive from the revision above. The Pin SDK, toolchain, input sources,
libraries and system headers are external dependencies. Their licenses
and notices remain with their distributions.
