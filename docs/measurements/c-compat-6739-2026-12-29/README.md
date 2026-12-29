# Buster C compatibility, 29 December 2026

[Tracker #6739](https://github.com/buster14a/buster/issues/6739) ·
[Buster source ddd68523f](https://github.com/buster14a/buster/tree/ddd68523f1a107bb9c0165df8c6057a97ecee179) ·
[Input hashes](baseline/input-sha256.txt) · [Local binary hashes](baseline/binary-sha256.txt)

- [C89 through C23 clause references and defect indexes](standards/README.md) with [experimental C2y](standards/experimental/README.md) separate
- [Pinned GCC and Clang manuals, pragmas and option tables](language/manual/README.md)
- [C23 spelling, preprocessing and bit utility checks](gates/6764/README.md)
- [Inferred-object review controls and outstanding failures](gates/6763/review/README.md)
- [GCC byte swap, macro saves, attribute and keyword probes](controls/selector/README.md)
- [Revised typed dword shifts and adjacent qword checks](gates/6787/review-d2b5f3ee1/README.md)
- [GNU comma substitution and diagnostics across C17 and C23](gates/6799/README.md)
- [Builtin declaration index and 8,491 feature queries](inventory/README.md)
- [Compiler runtime signatures, symbols and references from C expressions](runtime/README.md)
- [Local constant-evaluation and scalar-builtin integration](integration/bits/README.md)
- [Attribute spellings, restrictions and exact feature answers](language/attributes/README.md)
- [Clang diagnostic records and language queries](language/query/README.md)
- [Attribute effects and ELF symbols](language/attributes/cases/README.md)
- [GNU arithmetic assembly](controls/asm/README.md)
- [GNU variadic elision and replacement spaces](controls/pp/spacing/README.md)
- [Pragma behavior and weak aliases](controls/pragmas/README.md)
- [X86 header forms, signatures and targets](headers/README.md) and [SSE2 call evidence](headers/sse/README.md)
- [Pedantic policy and sizeof on void, with fresh and stale product checks](gates/6493/README.md)
- [Public unwind header and 100 cross-compiler calls](gates/6788/README.md)
- [Type-module attribution for the lazy structure accessor](gates/6818/README.md)
- [SSE2 packed dword shifts, constant counts and initializer differences](gates/6787/README.md)
- [Hosted and freestanding standard headers and C23 bit utilities](controls/headers/README.md)
- [System V AMD64 call and return controls](controls/abi/README.md)
- [SysV variadic calls, copies and register exhaustion](controls/va-copy/README.md)
- [X87, packed, vector, mixed-register, variadic and complex calls](controls/abi-more/README.md)
- [Scalar integer builtin type, folding and execution controls](controls/bits/README.md)
- [C11 atomic header controls and pointer-step disagreement](controls/atomic/README.md)
- [Translation limits, direct GNU operations and the public atomic API at 71b739ef7](controls/main-71b739ef7/README.md)
- [GNU language use and strict-mode diagnostics](controls/gnu/README.md)
- [Preprocessor value and vendor diagnostic controls](controls/pp/README.md)
- [Floating constants at file and block scope](controls/fpvalues/README.md)
- [Dialect selection and C23 controls at 3fb216ac2](gates/6740/README.md)
- [Selector review, checked integers and joint conditional directives at 5dbde77e6](gates/6740/review-5dbde77e6/README.md)
- [C23 auto inference, qualification checks and typedef disagreements](gates/6763/README.md)
- [128 independent C23 programs across eight feature groups](controls/c23/README.md)
- [Branch selection by elifdef and elifndef at 5b460ebbe](gates/6741/README.md)
- [Floating comparison builtins and quiet-NaN observations at 2717ed4dd](gates/6742/README.md)
- [Wide atomic and binary128 comparison review at 164e4e38a](gates/6742/review-164e4e38a/README.md)
- [Fixed-width bit reversal at c97f249f3](gates/6753/README.md)
- [Rotation feature queries at a975291aa](gates/6756/README.md)
- [Redundant sign bits at 0ce984e68](gates/6757/README.md)
- [Redundant sign bits after the vector argument correction](gates/6757/review-489b8a128/README.md)

## Existing suites run at the source pin

| Observation | buster-cc | buster-opt -O2 |
| --- | ---: | ---: |
| GNU17 semantic cases | [23,176](baseline/sema-buster-cc.log) | [23,176](baseline/sema-buster-opt.log) |
| Accepted with the expected result | 14,611 | 14,616 |
| Refused as expected | 1,962 | 1,987 |
| Wrong value | 25 | 24 |
| Expected a refusal and got acceptance | 5,687 | 5,662 |
| Refused a valid case | 888 | 887 |
| Abnormal end | 3 | 0 |
| New failures relative to the lists | 0 | 0 |
| Preprocessor cells | [10,170](baseline/pptok-buster-cc.log) | [10,170](baseline/pptok-opt2.log) |
| Matching the common reference answer | 9,861 | 9,861 |
| Matching one of two different reference answers | 263 | 263 |
| Known preprocessing failures | 46 | 46 |
| C17 pairs passing the diagnostic suite | [272](baseline/diag-buster-cc.log) | [272](baseline/diag-opt2.log) |

Each semantic driver has 5,152 missing refusals in T4 alone. These counts
measure cases, including repetitions of a rule in different contexts. A pass
can mean the expected diagnostic. It cannot certify a language feature. The
optimizer tests here allow fallback. The six cases with individual location
and output records are in [diag-buster-cc.tsv](baseline/diag-buster-cc.tsv)
and [diag-opt2.tsv](baseline/diag-opt2.tsv). The harness names its candidate
`buster-cc` in both reports. In the second one the argv points at
[opt2](opt2.c), which inserts `-O2` and runs `BUSTER_OPT`.

The first diagnostic runs failed valid controls because this host lacked
the system Clang resource path. See the [cc](baseline/missing-headers-buster-cc.txt)
and [opt](baseline/missing-headers-opt2.txt) excerpts. The reported results
use Clang 23.1.4's resource directory mounted read-only at
`/usr/lib/clang/23`, as the [build guide](https://github.com/buster14a/buster/blob/ddd68523f/docs/commands/wavefront.md)
requires. No test or compiler source changed between runs.

## Reproduce

On an AVX-512 Linux host, use the toolchain from Buster's
`src/buster/tools/ci/hosted-tools.lock` with that resource path. Set
`RECORD` to this directory's absolute path. From the Buster root, use Bash.

```sh
set -euo pipefail
sha256sum -c "$RECORD/baseline/input-sha256.txt"
OUT=$(mktemp -d)
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for app in cc opt; do
    read -ra cf <<<"$(awk -v d="buster-$app" '$1==d && $2=="compile"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    read -ra lf <<<"$(awk -v d="buster-$app" '$1==d && $2=="link"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    clang "${arch[@]}" "${cf[@]}" -Isrc -c "src/buster/app/$app.c" -o "$OUT/$app.o"
    clang "${arch[@]}" "$OUT/$app.o" "${lf[@]}" -o "$OUT/buster-$app"
done
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o "$OUT/wf_gates"
clang -std=c17 -O2 -Wall -Wextra -Werror "$RECORD/opt2.c" -o "$OUT/opt2"
export BUSTER_OPT="$OUT/buster-opt"
"$OUT/wf_gates" --fixture sema "$OUT/buster-cc" clang
"$OUT/wf_gates" --fixture sema "$BUSTER_OPT" clang -O2
for driver in buster-cc opt2; do
    "$OUT/wf_gates" --fixture pptok "$OUT/$driver" clang
    "$OUT/wf_gates" --fixture diag "$OUT/$driver" clang "$OUT/diag-$driver.tsv"
done
```

The `sema` and `pptok` fixtures retain the answers frozen in Buster from
Clang 23.1.8 and GCC 13.3.0. They were not refreshed. [sources.sha256](sources.sha256)
pins the separately retrieved GCC 16.2.0 and LLVM 23.1.4 source releases and
WG14 public drafts for the inventory. N3998 is experimental C2y. No performance
measurement or complete suite result is claimed here.
