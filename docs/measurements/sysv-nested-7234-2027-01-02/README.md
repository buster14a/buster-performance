# SysV wide unions with nested aggregates

[Diagnosis PR #7242](https://github.com/buster14a/buster/pull/7242) provides the test cases for [#7234](https://github.com/buster14a/buster/issues/7234), #7235, #7236, #7237, #7240 and #7241.
The baseline is its merge commit `aaa67368e87d18788a44061aef8bbfd421d63b2f`.
The correctness tests ran on Linux x86-64 with AVX2 and AVX-512, using Clang 23.1.4 (LLVM `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`) and GCC 14.2.0.

## Baseline

The two original v3 replays each have eight wrong Buster-to-reference or reference-to-Buster pairings.
Replay A loses the upper half of the 32-byte value with either optimizing reference caller.
Replay B puts the 18th argument in the wrong location and shifts the 19th.
Its optimized callee also reports the separate #6352 fallback. The active-member tests compile under `--opt-strict` at `-O2`.

| Observations | v3 | v4 | Combined |
| --- | ---: | ---: | ---: |
| Affected defined-C cases passing | 0/768 | 0/896 | 0/1,664 |
| Register, padding and spill controls passing | 448/448 | 576/576 | 1,024/1,024 |
| GNU unnamed-only diagnostic passing | 0/64 | 0/64 | 0/128 |

Of the 1,664 affected observations, 1,480 reported a mismatch and 184 a SIGSEGV. Each line in `base/matrix.tsv` names both translation units and the actual caller and callee. The programs read only the active member. The unnamed-only GNU extension runs separately.
In the unchanged gate, PASS in `base/focused.log` means that the failures matched the diagnosis. Inspect `base/locations.txt` for the register and memory observations.
Indices 0, 1, 2 and 3 in `assembly.txt` are Clang, GCC, Buster at `-O0` and Buster at `-O2`. Set 0 is v3 and set 1 is v4.
The Clang and GCC assembly shown there comes from the gate's `-O0` builds.

## How to reproduce

Use the repository's `docs/commands/wavefront.md` build commands for `buster-opt`, once with the flags from `BUSTER_HOST_ARCH=v3 ./build.sh print-host-flags` and once with `BUSTER_HOST_ARCH=vector`. Put the drivers at `build/v3/buster-opt` and `build/vector/buster-opt`. Use Clang 23 on PATH and its resource headers at `/usr/lib/clang/23/include`.
Run the following from the buster root with `E` set to the absolute path of this directory and `D` set to a new absolute scratch directory.

```sh
mkdir -p "$D/matrix" "$D/focused"
clang -std=c17 -O2 -Wall -Wextra -Werror "$E/run-matrix.c" -o "$D/run-matrix"
"$D/run-matrix" "$D/matrix" --baseline > "$D/matrix.tsv" 2> "$D/matrix.log"
clang -O2 -Wall -Wextra -Werror -I. "$E/wide_gate.c" -o "$D/wide_gate"
"$D/wide_gate" "$PWD/build/v3/buster-opt" "$D/focused"
clang -O2 -Wall -Wextra -Werror src/tests/compiler/calls.c -o build/wf_calls
build/wf_calls replay v3:01001531b0001000b10001 --modes src/samples/compiler/search/modes.tsv --profile v3/v3/plain --dir "$D/01"
build/wf_calls replay v3:05247010015500470111561b01176047b1025137b231211061107b7g5O3012 --modes src/samples/compiler/search/modes.tsv --profile v3/v3/plain --dir "$D/05"
```

Omit `--baseline` on a fixed compiler. Both Buster host versions target both v3 and v4. For each host and target, cross Buster `-O0` and `-O2` with Clang and GCC at both `-O0` and `-O2`, swap the sides, and run both caller directions. Each target has 32 executable pairings for the main regression, then 32 more for the GNU test. Each observation must occur exactly once for each expected case and direction. An unexpected child launch failure, truncated output, failure to compile or link, or missing case stops the harness.

The additional `exact-links.tsv` recompiles each original v3 replay's generated `caller.0.c` and `callee.0.c` with either target ISA. This keeps the original signature fixed. Redrawing the same token digits with a v4 prefix changes the vector widths. The vector host's Buster driver uses `--host-tier=zen5` and `--opt-report --opt-verify` at `-O2`. Reference compilers use `-std=gnu17 -fno-strict-aliasing -fno-pie -w`. Link each pair with its replay's `around.o` using `clang -no-pie -fuse-ld=lld` and require row 0 to report `ok` followed by `end`. The two identifiers 01 and 05 denote the first and second token above. Of the 64 baseline links, four with a GCC `-O0` caller for 01 happen to pass, which is why the active-member matrix and the independent location probes matter.

The `seed-1424587-*.tsv` tables preserve the first four fields of `wf_calls run --config TARGET --cases 1..80 --seed 1424587 --modes src/samples/compiler/search/modes.tsv --profile PROFILE --no-shrink --events FILE`. Use `v3/v3/plain` for v3 and `vector/v4/plain` for v4. Separate the raw `wrong` events from `split` (the reference compilers disagree) and `fallback` (optimizer coverage). The search exits nonzero for any of these.

The separate `stress.c` checks the same ABI across member orders, two array layers, nested unions, and shared types behind 48 wrappers. Build once as a caller and once with `-DCALLEE` at `-march=x86-64-v3 -DWIDTH=32` or `-march=x86-64-v4 -DWIDTH=64`. Link with `clang -no-pie -fuse-ld=lld`. Each line in `stress-output.log` under a binary name is output from that binary. Reference-to-reference links passed at both levels and widths. The affected cases on the baseline can also fault before printing, so use the forked matrix for precise mismatch and signal counts.

## Repaired head

The first commit, `b4947748b9b731817989ad9b7b80841c690447be`, supports aligned hidden result buffers.
The second, `ee169e2be203729eae7a989ca58ec4841bc5cf0f`, adds the per-aggregate cleanup and makes the diagnosis cases require PASS.
The first commit starts at the #7242 merge. Attribution metadata changed after the runs. All test inputs and sources match the published tree `fc5a61f02ab2d021e0a71fb58785a4d24afbd9f9` byte for byte. `checks/revisions.txt` identifies both commits and their trees.

| Directed observations on the repaired compiler | v3 | v4 |
| --- | ---: | ---: |
| Defined-C regressions | 768/768 | 896/896 |
| Register, spill and padding controls | 448/448 | 576/576 |
| Unnamed-only GNU extension | 64/64 | 64/64 |
| Cross-links using the exact two original signatures | 32/32 | 32/32 |
| Pointers reported by the assembly callee | 384/384 | 384/384 |

The primary matrix used GCC 14.2.0 and Clang 23.1.4. Replacing GCC with 13.3.0 produced byte-identical
observation tables on both revisions (`checks/matrix-digests.txt`). The 32 compiler pairings per target each exercise both directions.
No active-member test or GNU diagnostic needed an optimizer fallback. The original C caller and callee from each v3 token
also built with `--opt-strict --opt-list --opt-verify` at both target widths with both Buster host versions. See
`head/exact-strict.txt` for the sixteen verified functions.

`head/locations.txt` has 800 assembly observations. The only changes from `base/locations.txt` are 80
`FAIL` to `PASS` transitions from a vector register to memory. Of these, 32 are for the double struct,
32 for the 16-byte vector struct, and 16 for the 32-byte vector struct inside a 64-byte union.
All 720 unaffected entries, including the aligned-16 register control, match the originals.
`checks/references-O2.log` adds both reference compilers at `-O2` to the gate's `-O0` reference probes.
All 400 pass in their respective modes. The separate `wide-probe-opt-report.log` files also list unrelated
local-attribute fallbacks in the larger `wide_abi.c` program. No probe wrapper takes such a fallback on the head.

`head/replays.log` records both v3 tokens as `right` under the v3 and vector hosts. The v4 redraw of 05
uses a 32-byte vector in a 32-byte struct and a different ninth argument. It retains its original
`a parameter is read after other code` fallback without a wrong result. The v4 links of the **original** 05
signature exercise optimized code on both sides. For seed 1424587, the eight v3 `wrong` events went away,
as did ten v3 fallbacks and eight v4 fallbacks. No new `wrong` event occurred. The existing six v3 and
twelve v4 reference disagreements kept the same callers and callees.

### Accounting for the change in known optimizer refusals

The 2,700 standard generated signatures ran through 43,200 compiler pairings. Comparing the per-token
events found no previously optimized function that started falling back. `head/optimized-callers.tsv` has one
row per original `an aggregate result aligned to more than 16 bytes` caller, compiled separately from its
own replay token on both revisions. The two remaining cases are empty GNU structs aligned to 32 bytes.
They use no hidden pointer. The five complex-value refusals are the next unsupported operation in functions
that already took unoptimized code. These five still count as refusals.

| Configuration | Previous alignment refusals | Now optimized and verified | Still alignment refusals | Now complex refusals |
| --- | ---: | ---: | ---: | ---: |
| base | 53 | 50 | 1 | 2 |
| v3 | 63 | 61 | 1 | 1 |
| v4 | 76 | 74 | 0 | 2 |

Run `build/wf_calls run --config CONFIG --cases 1..N --no-shrink --events FILE` with `N` equal to 1,500 for base
and 600 for v3 and v4. Pass `--cc build/vector/buster-cc --opt build/vector/buster-opt`.
For each token on an original alignment refusal, build `extract.c` with `clang -O2 -I.` from the buster root,
run it with the token to print the caller source, and compile with `buster-opt -O2 --opt-list --opt-report --opt-verify -c`
and `-march=x86-64`, `-march=x86-64-v3` or `-march=x86-64-v4` as appropriate.
`head/caller-audit.log` includes the checks on other functions in those units. The per-token search coalesces
identical reasons within a unit. The ordinary `--known src/samples/compiler/calls/known.tsv` run counts each individual
refusal. It retains every split and case row. Two base `O2>clang` pairs in the existing wide-result disagreement
happened to agree on the head. This does not establish a general fix for that disagreement.

### Hidden pointer alignment and additional controls

Build `alignment.c` with `clang -O2 -DPEER` for the peer and separately with the compiler under test for the caller.
Use `-std=gnu17 -c` with either `-DWIDTH=32 -march=x86-64-v3` or `-DWIDTH=64 -march=x86-64-v4`.
Define `CHECK_UNION` on both files for the nested unions or `CHECK_STRUCT` for structs twice as large as their alignment.
Run with and without `-DVLA` on the caller, at both optimization levels. Link with `clang -no-pie -fuse-ld=lld`.
The assembly peer saves the incoming hidden pointer before accessing the result. A direct call, an indirect call
and a discarded result run eight times at all four 16-byte stack offsets modulo 64. Every Buster caller reports
24 aligned buffers with the expected values and unchanged surrounding data. The reference builds serve as the
control (`base/align-reference.log`). Alignment requests of 128 and 4,096 bytes still fail strict optimization.

`b1case.c` exercises nested direct and indirect returns with both memory classes. Save it as `00001.c` in
a fresh test directory with an empty `00001.c.expected` and use
`wf_opt_b1_test --ctest DIR --only-test 00001.c --run-b2 --dump-ir --log-refusals`.

In an extra check of `src/samples/compiler/values/aligned_results_*.c`, every pairing at its documented
`-march=x86-64` target passed. Extending this fixture to v3 and v4 exposed an existing Clang 23.1.4
`-O0` caller fault even with a Clang callee. In `ar_beside_array`, an aligned YMM store uses a stack address
16 bytes off a 32-byte boundary. The other 30 pairings per extended target agreed with the original reference.
`head/aligned-results-extra.log` covers the 20 pairings per target with at least one Buster side. It records
the same two Clang caller faults on each extended target and no new differences. The #7242 programs passed
with both Clang levels on both targets.

## Additional checks

- `head/hidden-returns.txt` shows how the v3 and v4 callers form the pointer and read the returned object.
  The two added fields in each classifier frame take bytes 13 and 14 of the existing 16-byte layout (see both `layout.txt` files).
- `head/sanitized.log` runs the focused gate and optimizer with ASan and UBSan using the gate's sanitizer build.
  The driver and test logs have no sanitizer findings. `head/haswell.log` exercises the runtime guard with
  `qemu-x86_64 -cpu Haswell` on the test runner. `head/no-gcc.log` restricts the runner's PATH to the LLVM bin directory.
- `checks/mutations/` shows that missing a repeated member or failing to round a hidden pointer breaks the checks.
- `head/b2-exec-every-fault.log` is the extended `wf_opt_b2_test --exec --every-fault` run. I compared the executable
  used there with the final gate build byte for byte. Its SHA-256 is `8855aa57420d54d0fa2893bdad52906759467538c7595f9b882b52b1b64195ba`.
- `checks/policy.log`, `checks/dco.log` and `checks/call-graph.log` record the policy, sign-off and recursion checks.
  The two CI module areas pass. The optional unrestricted `modules check` reports the same 33 findings on
  both commits. Only the total number of name uses in its final summary changed.
- `checks/changes.txt` and `checks/deps-*.txt` give the source diff and Clang `-MM` dependencies with each driver's
  release flags. The lexical include walk also follows the `#if BUSTER_WF_OPT` around `capture.c` in
  `src/buster/compiler/unit.c`. Only `buster-opt` actually compiles the changed code.
  `same-code revisions DIR BASE HEAD buster-cc buster-cxx --file --strict` found both linked programs
  byte-identical (`checks/same-code.log`).
- The runtime profile used `runtime/samerun.sh` from the existing
  [#5573 record](https://github.com/buster14a/buster-performance/tree/2b8f858eda/docs/measurements/wavefront-vector-size-places-5573-2026-12-28/runtime).
  With the vector builds at both revisions, all 74 objects were byte-identical (`runtime/objects.txt`).
  The inputs were `fetch-pinned wavefront` and SQLite 3.53.2's `test/speedtest1.c`.
  Run `bash samerun.sh BASE_DRIVER HEAD_DRIVER INPUTS SPEEDTEST1.C`.
  `runtime/inputs.sha256` records the two driver hashes and the input files.

## Full Wavefront gate

All 16 default gates passed. The build used the repository toolchain, the vector host flags, the default
linker, `fetch-pinned wavefront` inputs and `--require-qemu`. The first run passed the build and
stopped in the driver fixture because the isolated environment had a read-only `/var/tmp`.
I supplied a writable temporary filesystem there, copied the verified executables to a fresh directory
and ran `wf_gates --except build` on those binaries. The driver fixture passed and all 15 remaining
gates completed successfully. See `checks/gate-build.log`, `checks/gate-rest.log`, `checks/self-driver.log`
and `checks/gate-binaries.txt`. Local prefixes in the gate logs are shortened.

The built-in calls gate used Clang 23.1.4 and GCC 14.2.0. I also ran the same 2,700 known signatures with
GCC 13.3.0 and the v3 build of `buster-opt` (`checks/calls-gcc13.log`). Each run executed 43,200 pairings
and reported zero unexpected outcomes. The raw `wrong` counter in this summary includes the listed ABI
differences between the references.

## Ryzen 7 9700X qualification after review

[PR #7258](https://github.com/buster14a/buster/pull/7258) received
[source clearance](https://github.com/buster14a/buster/pull/7258#issuecomment-8305834222) for
`ee169e2be203729eae7a989ca58ec4841bc5cf0f`. Both required checks in
[hosted CI](https://github.com/buster14a/buster/actions/runs/53291058896) passed.

**The 1% gate passed.** The table shows ratios of head to the merge of #7242 (`aaa67368e87d`) for
`buster-opt -O2`. This is the default `sqlite3,shell` profile for a compiler change outside the lexer and
preprocessor. The manifest is `eba1ad0f8ead7daf`.

| Input | Mean | Slowest placement | Base repeat | Spread of base copies |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | 0.9996 | 1.0038 | 0.9995 | 0.94% |
| shell | 1.0010 | 1.0026 | 1.0001 | 0.66% |

The normal `wf_bench` queue took two holds of the shared lock, 92.15 s for 14 cells and 13.28 s for two.
All 16 receipts use alternating sets. Fifteen cells ran 15 rounds and one ran 17. The reporter verified the
early-stop bounds. No retest was needed. The 3,872 timed samples include 1,936 second runs, with 128 first runs
and 256 warm-ups counted separately. In `opt/counts.txt` each line is the placement and input, the number of
timed samples and the number of second runs.

The three B1 functions `wf_sink_walk_expr`, `wf_sink_walk_body` and `wf_opt_ssa_finalize` moved within
their pages at each placement. Two preprocessor functions also moved at p0. See `opt/placements.txt`.
The conclusion uses all placements and the slowest ratio. Neither mean is evidence of a speedup.

[Full report](opt/report.md) · [Manifest](opt/manifest) · [Revisions](opt/revisions) · [Run log](opt/run.log) · [Raw receipts](opt/raw)

```sh
clang -O2 -Wall -Wextra -Werror src/buster/tools/dev/bench.c -o build/wf_bench -lm
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_CORPORA=sqlite3,shell build/wf_bench --sweep build "$D" "$INPUTS"
build/wf_bench --sweep send "$D" codex-7258 "SysV nested aggregates and hidden results, PR 7258" https://github.com/buster14a/buster/pull/7258
build/wf_bench --sweep report "$D"
```
