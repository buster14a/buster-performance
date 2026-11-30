# Tier 1: an unsigned 64-bit load folded into vcvtusi2ss/vcvtusi2sd (buster#3767), 2026-11-30

Evidence for [buster#3767](https://github.com/buster14a/buster/issues/3767): on a target with AVX-512's unsigned
qword conversions, Tier 1 folds an unsigned I64's single-use load into `vcvtusi2ss` or `vcvtusi2sd`, after the
dependency-breaking zero. The plan takes the output target's two bits, so other targets keep their code.

## Revisions and binaries

- Base: buster `main` at `df6b139e70215bc270dd0c7ac7c85f28822fdf39`.
- Head: buster `8337a297d5c7950aebf34c0c20793f192bf66b81` (tree `d020b3fd26e45d941fa0f1dfd0bbb15c5ca8b96b`), the
  change squashed into one commit on `claude/zealous-feynman-swyhvi`.
- Earlier states of the same branch, measured below and identified by their trees (their commits were squashed):
  - `d54d4649da02ec0e3addbbacaf171414e767af96`: the head with the four new Zen 5 rows still unmeasured (`U`) and
    the classifier reading the target's bits before its loop. Built for the Zen 5 measurement.
  - `9388c83131c24a977c86756d442bee925708c656` ("head1"): the measured rows; the classifier as above.
  - `d020b3fd26e45d941fa0f1dfd0bbb15c5ca8b96b` ("head2"): the head, the classifier reading the bits in its
    conversion branch.
- 9700X binaries: `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release` in a cloud container (CI's
  staged LLVM 23.1.4). That container's Xeon can't run a `znver5` build (its bake step died with SIGILL), so each
  `compiler.link` was shipped (zstd, sha256 checked at both ends) and baked on the 9700X with `compiler.link
  bake-tables compiler` inside the measurement's own hold. The logs print both files' sha256.
- Cloud comparisons: native Release builds (`BUSTER_DEBUG_INFO=0`) of base and head in a cloud container (an Intel
  Xeon with AVX-512); `cloud/objects.txt` has their sha256.
- Inputs (`cloud/inputs.sha256`): the frozen corpus's `sqlite3.c` (`tools/ci/fetch-corpus.sh`), SQLite 3.53.2's
  `test/speedtest1.c` and Lua 5.4.8, by the hashes the 9700X workflow pins, and `speedtest1-unity.c`, the unit
  `measure-tier1-programs` builds.

Every 9700X run is pinned to CPU 2 under the host's lock (`exclusive.sh`), one hold a script. The logs keep only the
lines the scripts print: the lock's waiting messages, which name other sessions' work, are left out.

## Zen 5 rows (`9700x/zen5-rows.sh`)

One `measure-x86-zen5 --missing --table` process of the `d54d4649` build measured the four rows without values,
`VCVTUSI2SS_X_X_RM64` and `VCVTUSI2SD_X_X_RM64` at `MEMORY` and `MEMORY_INDEX`: each is
`1920, 128, 256, U, 1152, 256, 32, 0x66, 0x11, 0x08` (`MEMORY_INDEX`: latency 2176, load extra 1408), the signed
`vcvtsi2ss`/`vcvtsi2sd` memory rows' values. The same process printed every other row as committed
(`zen5-missing-table.txt`; its last row differs only by the table's trailing backslash). `zen5-run.log` has the
binaries' sha256 and the exit status.

## Generated code (`cloud/objects.sh`, `cloud/objects.txt`)

speedtest1's unit and Lua's 33 sources by `--tier1 -fno-asynchronous-unwind-tables -c` at `znver5`, `x86-64-v4`,
`x86-64-v3` and `x86-64`, by base and head: at `x86-64-v3` and `x86-64` all 34 objects are identical, and at the two
AVX-512 targets all but speedtest1's. Its one changed function of 1,420 is `jsonReturnFromBlob`, whose
`mov 0x38(%rsp),%rax` and `vcvtusi2sd %rax,%xmm0,%xmm0` become `vcvtusi2sdq 0x38(%rsp),%xmm0,%xmm0` (the three
`int3` are its alignment padding). No run-time measurement was made: one instruction in one function of a JSON
helper is far below what the programs' timings resolve.

## Compile time (`9700x/compile-ab.sh`, `9700x/compile-ab2.sh`)

`--tier1 --lanes 1 -fno-asynchronous-unwind-tables -c` of speedtest1's unit and of Lua's 33 sources, user
instructions and cycles by `perf stat -r 5`, at the default output target (no `-march`). There nothing folds: each
build's objects are identical to base's (the logs' `cmp` lines). Medians over 4 rounds (`compile-ab`) and 3 rounds
(`compile-ab2`), each round every build in a balanced order:

| | base | head1 | head2 (the head) |
| --- | ---: | ---: | ---: |
| speedtest1 instructions (`compile-ab2`) | 7,110.07 M | +0.90 M (+0.013%) | +0.86 M (+0.012%) |
| speedtest1 cycles (`compile-ab2`) | 3,224.2 M | −0.08% | +0.10% |
| Lua instructions (`compile-ab2`) | 1,749.32 M | +0.15 M (+0.009%) | +0.14 M (+0.008%) |
| Lua cycles (`compile-ab2`) | 826.6 M | −0.22% | +0.00% |

The cycle differences are inside each build's spread over the rounds (speedtest1's base 3,215.1–3,237.8 M, head2
3,223.0–3,241.9 M; `compile-ab2.log`); `compile-ab` gave head1 the same instruction counts and cycles of +0.12%
(speedtest1) and −0.09% (Lua), also inside the spread.

Where the 0.86 M instructions are was not found. Reading the target's bits before the BURS classifier's 16-node loop
moved that loop's register allocation (head1); reading them in its conversion branch (head2) saved 0.04 M of them.
`9700x/attribute2.sh` sampled retired user instructions every 250,007 (under the host's 63,300 samples/s cap) over 10
compiles of each build: the per-function counts spread by several million instructions between identical runs
(`9700x/attribute2/`), far more than the difference. A first try (`9700x/attribute.sh`, every 10,007) was throttled
by the kernel and isn't used. The functions the change touches grew by register allocation alone where no fold
applies: `tier1_select_build_burs_pattern` (+911 bytes in the checker unit's copy), `tier1_select_plan_checked`
(about +300) and `tier1_select_expand` (+74).

## Limitations

- The compile-time rows are the default target's; at `-march=znver5` the plan folds, which changes the IR's
  selection as well as the work.
- The objects were compared in the cloud with native builds; the 9700X's own builds of base and head2 gave identical
  objects at the default target (the logs' `cmp` lines) but weren't compared at `-march=znver5`.
