# Test programs for [step 2](https://github.com/buster14a/buster/issues/6432)

Two clean generations of all sources, harnesses and manifests gave
`815009fd513bdd44f88de88b386eed980ec96c999a0309dbe11baa1ae71321ec`
for [inputs.lock](results/inputs.lock). This pins the ordered file lists,
all four forms of every module, the preprocessor output and the selection.
Use these files unchanged for the three compilers. The [contract](../spec/grammar.md)
also fixes the required output. The official C driver at `e03e5b4b8`
([build and placements](../control/build.txt)) is called `buster-cc` at
this revision. It uses the wavefront engine.

## How much came through

| All 8,118 functions | Original C | Buster | Generated C, plain | Generated C, checked |
| --- | ---: | ---: | ---: | ---: |
| Body tokens | 1,514,188 | 1,660,554 | 1,877,947 | 3,201,591 |
| Tokens actually fed in | 1,982,151 | 2,265,184 | 2,350,349 | 3,673,993 |
| Bytes | 10,007,193 | 10,207,316 | 8,797,759 | 12,476,226 |

Buster grew 9.67% in the bodies and 14.28% in the full inputs relative to
the original C. The 33,431 windows hold 77.61% of capacity. The step's
minimums are half the functions, 1.5 M tokens and 70% fill, with at most
15% growth. All pass, including the growth test with declarations counted.
The practical control takes the faster over the whole workload of original
and plain C. Use checked C for the matched comparison. Plain C omits
bounds tests. Integer arithmetic, division and shift semantics remain.

* [All counts](results/tokens.tsv) come from `count.c` reading the actual
  files, including necessary declarations. It cross-checks the generator's
  [body counts and windows](results/translation.tsv). For C only,
  `over64` is the number of unplaceable statements and `skipped` their
  token total. C is under no width limit. Definition totals in
  `translation.tsv` use the original AST extents before linkage changes.
* The four size groups use original body tokens. The four overlapping
  features come from Clang's AST. They test for a pointer-typed member
  access, explicit cast to or from a pointer, vector-typed expression or
  declaration, and a reference to a nonconstant global or a local with
  global storage. The last category marks exposure to changeable state,
  even from a read. `none` is the complement of the union. `bank64`,
  `bank128` and `bank256` partition by the largest of the three dictionaries.
* [Units](results/units.tsv) enumerate 96 preprocessed roots (an empty
  third column is elided here). Deduplicate by path and function name.
  Conditional compilation, macros and the selection of entry points give
  10,801 AST definitions, compared with 10,729 in the unexpanded census.
  94 roots have retained functions. [First exclusions](results/reasons.tsv)
  give functions, reason, original definition and body tokens and translated
  body tokens where available. [Limits](results/limits.txt) found 1,110
  functions with a statement over 64, five over a bank limit, two over
  both. Earlier translation failures do not have a full bank count. The
  remaining lines give bank (names, fields, literals), upper bound of
  disjoint bin, retained functions and their body tokens.

## What is compared

The [interpreter](reference.c) was written first. It lexes and parses
independently, adapts literals using operand types, builds a statement tape
and executes with a separate value stack and checked storage. Later
extensions implement real integer calls and hand the native caller a copy
of each input. Neither translator includes its parser or execution logic.

1. `from.c` visits libclang trees, emits `b_` functions, handles and table
   parameters, extracts flat records for referenced fields, separates
   writes, converts conditions and numeric types, and lowers loops and
   switch arms. The general translation preserves shape. For example, it
   can represent an address by an index, collapse a value to a 32-bit word,
   fold an initializer into one expression, or model a foreign call as
   a pure import. This cannot measure the runtime of the original engine.
   `pack.c` selects the same definitions per module and category with
   their imports. `facts.tsv` in a generation gives each source location.
2. `original.c` retains the original preprocessed bodies and their
   transitive declarations. It removes line markers, normalizes linkage,
   prefixes definitions and references consistently, strips conflicting
   attributes and restates the fixed u8 base of `WfDeclMode` in C17.
   The original and generated inputs have matching exported function sets.
3. `to.c` independently parses Buster by splitting at the weakest operator.
   It narrows where a wider result can escape, uses unsigned arithmetic for
   wrap and guards division and shifts. It sequences possibly failing
   operands, uses traps in timed builds and an observing caller in tests.
   No `-fwrapv`. Test mode adds loop fuel and a callback recording the
   first failed check. The uninstrumented plain and checked inputs are
   executed separately on every successful case.
4. The `native` subset preserves typed integers, calls and mapped storage.
   Generated adapters use Clang's field offsets, represent handles by
   offsets into real storage and translate results back. `compare.c` runs
   original C in a child with address and undefined-behavior sanitizers.
   A handle outside the mapping and a UBSan rejection are counted
   separately. A crash, ASan failure, differing result or a function with
   no matched case fails the run. The comparison is conditional on valid
   inputs and defined C behavior. Finite tests cannot prove equivalence.

## Checks

[Summary](results/checks.txt) · [transcript hashes](results/outcomes.sha256)
· [native coverage](results/native.tsv) · [object audits](results/objects.tsv)
· [negative diagnostics](results/refusals.txt)

Clang, GCC and wavefront all agree with the interpreter on 129,888
function/input pairs (16 per function). Seeds 0 and 1 are constant, 2
uses empty slices, other small seeds use low values and the rest use
full-range pseudorandom bits. Successful results include a checksum of
the argument storage. There are 76,406 returns, 51,098 matching check
locations and 2,384 fuel stops. The checked test build also passes with
Clang UBSan. Both compilers with warning flags passed the conversion,
sign, shift and overflow checks in `verify.sh`. Other warnings, for
tautological comparisons and XOR with literals, are counted in the log.

All 940 native functions agree on at least one defined original case.
Of 12,869 returning cases, 12,124 agree, 534 fall outside the mapping
and 211 trigger undefined C operations such as signed overflow or an
invalid shift. Each coverage column is a 16-bit mask with bit i for seed i.
The reference's traps and fuel stops were excluded before calling C.

The boundary suite calls 280 functions with 20 × 20 runtime bit patterns.
It covers all ten numeric types, applicable binary and unary operators,
compound assignments, intermediate narrowing and extreme division and
shift counts. All 112,000 outcomes agree, including 800 division traps.
There are also ten hand-computed cases and 25 single-error inputs.
`object.c` checks ELF64 relocatable files, global function names, sizes,
text relocations and an exact PC-relative unwind range for each function.
The 2,832 checks include all categories and thus count some functions
several times.

## Reproduce

Use two new directories and a buster checkout containing both revisions.
The [toolchain](results/toolchain.txt) here is for untimed correctness,
with Debian 13 headers, libclang 22 and Clang 22 on Linux x86-64.
The later measurements use the separately pinned 9700X build.
Set `CLANGINC` and `CLANGLIB` if the libclang development package is
outside the Makefile defaults. Run from the L0 record directory.

```sh
B=/path/to/buster
out=$(mktemp -d)
( cd programs && sha256sum --quiet -c results/programs.sha256 )
bash programs/corpus.sh "$out/a" "$B"
bash programs/corpus.sh "$out/b" "$B"
cmp "$out/a/inputs.lock" programs/results/inputs.lock
cmp "$out/a/inputs.lock" "$out/b/inputs.lock"
# With B at e03e5b4b8, use its driver flags for the local correctness build.
(
    cd "$B"
    export BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5
    mapfile -d '' -t cpu < <(./build.sh print-host-flags)
    read -r -a c < <(sed -n 's/^buster-cc compile //p' src/buster/app/drivers.flags)
    read -r -a l < <(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags)
    clang "${cpu[@]}" "${c[@]}" -Isrc src/buster/app/cc.c "${l[@]}" -o "$out/buster-cc"
)
bash programs/verify.sh "$out/a" "$out/buster-cc"
bash programs/record.sh "$out/a" "$out/b" "$out/checks"
for f in "$out"/checks/*; do cmp "$f" "programs/results/${f##*/}"; done
```

On benchpress use a private directory under `~/buster-fast-bench` with
the clean pinned `buster/` tree and `control/`. Copy the locked generated
inputs into `inputs/`, preserving relative paths. For the control run
`bash control/hold.sh bash control/build.sh`. The wrapper takes the shared
lock for one bounded run, records load on both sides and places temporary
files inside the study directory.
