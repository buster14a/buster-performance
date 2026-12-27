# How to repeat the overload experiment

The experiment uses the five template units from [X0](../cxx-rust-x0-6135-2026-12-23), the C++ standard and
include path of each unit, and Clang 23.1.8. The timed program is C. Only the Clang plugin and the C++ test input
need C++. Nothing links into Buster.

## Build the inputs

Run from this directory. Use an x86-64 Linux host with a C++ build toolchain, the shared library dependencies
of Ubuntu's Clang 23 packages, bash, curl, dpkg-deb, Python 3 and the usual build tools. Use paths without spaces
as in X0. The downloads stay in a private build directory.

```sh
set -euo pipefail
D=$PWD/../../../build/overload
bash corpus.sh "$D"
export X0="$D/corpus"
export LD_LIBRARY_PATH="$D/root/usr/lib/x86_64-linux-gnu"
export LLVM_INCLUDE="$D/root/usr/lib/llvm-23/include"
export CXX="$D/root/usr/bin/clang++-23" CC="$D/root/usr/bin/clang-23"
bash inputs.sh "$D/data"
bash plants.sh "$D/data" > "$D/plants.log"
cmp "$D/plants.log" plants.log
cmp "$D/data/checked.sha256" checked.sha256
cmp "$D/data/oracle.sha256" oracle.sha256
```

[corpus.sh](corpus.sh) extracts the five-unit subset of X0, including the LLVM C headers beside the C++ headers.
It takes libstdc++ 13.3, glibc 2.39, Linux 6.8 headers, LLVM and Clang 23.1.8 at 8bd1f7f0e771 and nlohmann/json 3.11.3
from the versions in [X0's corpus](../cxx-rust-x0-6135-2026-12-23/corpus).
[packages.sha256](packages.sha256) and [sources.sha256](sources.sha256) identify the exact inputs. If an archive
moves, put the named package with that digest in `$D` before running the script. With an existing full X0 tree and
matching compiler, set the variables above to those installations and run from `inputs.sh` onward.

[inputs.sh](inputs.sh) runs two independent traversals. The original [X0 counter](../cxx-rust-x0-6135-2026-12-23/budget/calls.cpp)
must reproduce [calls.tsv](../cxx-rust-x0-6135-2026-12-23/budget/calls.tsv) exactly. The new traversal must see the
same number of candidates on every row in order. A macro prefix map reproduces the original extraction path.
Otherwise changing the path length changes the types of `__FILE__` arrays and shifts numeric type IDs on llvm.
The original counter, its Python tabulator and X0's budget functions
run from their own directories in this repository. The source for this experiment was based on
`59c3f46de23dbc87cc343736746559345f09fe6d` of buster-performance.

## What Clang supplies

[extract.cpp](extract.cpp) adapts the traversal and lookup of X0's counter. It visits function bodies, constructor
initializers and template instantiations and counts the same direct calls, operators and constructions as X0.
It discards the implicit object of an operator from its ordinary arguments and strips default arguments.
Builtins, destructors, conversion-function calls, type-dependent calls, elidable and implicit trivial constructions
and empty lookup sets stay outside that census.

This is a measurement **after name lookup**. The resolved callee identifies a name and a class or namespace.
The plugin takes all underlying canonical functions and primary function templates found there by that name.
Like X0 this misses other namespaces found by argument-dependent lookup and can see declarations from later in
the translation unit. It does not reconstruct the complete overload set at the point of use. No filtering by
arity, viability, template arguments deduced by Clang or overload rank happens here.

For ordinary arguments the plugin removes implicit casts, temporary wrappers and implicit copies, retaining
the source type and value category. It recognizes the named automatic object in a return, including a return
through another converting constructor, to try the implicit move. It records cv and reference qualifiers,
array decay types, pointer targets, template identities, null pointer constants and explicit template arguments.
These facts, parameters, arities and other declaration properties form the native binary input described by
[tape.h](tape.h). Signatures are laid out in call order. This favors locality compared with chasing scattered
declarations, but repeats signatures used at multiple sites. The experiment excludes the cost of producing that layout.

Only once the binary tape is closed does the plugin write the oracle. The `.ref` file pairs each 1-based call ID
with Clang's canonical declaration ID. For a specialization this is its primary's ID, and `.types` gives the
specialization's template arguments in order. These IDs are local to a translation unit. The separate `.trace`
is for investigating differences. The resolver has no access to the trace.

## The prototype

1. **Deduction includes arity.** Reject candidates outside their parameter count after defaults. Bind type
   parameters from direct, pointer, reference, forwarding-reference and simple unary class-template patterns.
   Require repeated occurrences to agree. Preserve explicit bindings, decay arrays for by-value parameters,
   collapse references and substitute the parameters needed for the call.
2. **Conversions** test the implicit object, reference binding and qualifications. Grade identity, qualification,
   arithmetic promotions and conversions, null pointer, pointer-to-void, pointer-to-bool and ellipsis conversions.
   A possible user conversion can lose to a standard sequence. A choice requiring it to win is declined.
3. **Ranking** compares the sequences argument by argument, including the object. A winner must be no worse
   anywhere and better somewhere, or win an implemented tie-break such as ordinary function over template.
   A second scan checks the provisional best against every rival. A tie or incomparable pair with no winner
   declines the call. A dependent return type that could remove a winning template in competition needs
   substitution and is also declined.

This is a subset for valid input. It has no general partial ordering, SFINAE, template packs, arbitrary
non-deduced contexts, inheritance search, list-initialization phases, full user-defined conversions or concept
checking. It does not implement a general diagnostic or retry a failed implicit move as an lvalue.
[unsupported.tsv](unsupported.tsv) records one reason per declined call by unit and call kind.
A reason names the first blocking rule in this prototype. Another unimplemented rule can apply as well.
The size limit covers eight arguments, 128 candidates and four template type variables. Only the first two
limits are checked before the attempt pass. The last is checked during deduction.

## Checks and receipts

`resolve check UNIT` runs the three stages both together and separately, checks their agreement, emits the decisions
and selection masks, then compares every decision and every winning type argument with Clang. A wrong answer fails
the run. It cannot remove a call from the sample. [audit.c](audit.c) independently reads Clang's declaration IDs
and the emitted decisions. Empty, all-skipped, malformed, missing, extra or reordered receipts fail. The same
result must hold for every measured run. Even when timing one stage, the verifier finishes the other stages
outside the counters and compares both paths against Clang.

[fixtures.cpp](fixtures.cpp) supplies 22 additional calls, all required to resolve. [plants.sh](plants.sh) builds
three intentionally broken resolvers, changing a type binding, the target of an integral promotion and the
ordinary-function tie-break. It requires the expected error diagnostic, then corrupts declaration receipts
for all five real units and tries malformed and incomplete rows. See [plants.log](plants.log).
The fixture and the independent receipt checker were prepared by DeepSeek V4.1 Flash at max effort. The
resolver, measurement design, integration and decisions are Astra's.

To regenerate [coverage.tsv](coverage.tsv), [unsupported.tsv](unsupported.tsv) and the [per-call receipts](calls),
run `bash receipts.sh "$D/data"`. The kind codes 0 through 3 mean function, member, operator and constructor.
`fit` counts candidates left by arity. `try_deduction` counts arity survivors with a supported template parameter
list and variables left to infer. `viable` counts candidates with complete sequences excluding possible user
conversions. `conversions` counts promotion through pointer-to-bool grades among candidates, including losing ones.
`bindings` and `inferred` count winning type arguments, respectively all and those beyond the explicit prefix.
Viability, conversion and binding counts are reported only on answered calls. A zero chosen ID means unsupported.
The final column records the actual attempt mask. The numeric records retain no library source or headers.

The C checks also ran in the Cloud workspace under Clang 22.1.8 with
`-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -Wall -Wextra -Werror`. Build
`resolve.c` as GNU C17 and `audit.c` as C17 with those flags and run their `check` and audit commands on each
prefix. The measured Release builds have no instrumentation.

## Run on the 9700X

Copy `bench.sh build6247.sh perf6247.h resolve.c tape.h audit.c` into a private directory on benchpress.
Under it make `data/` containing the six sets of `.bin`, `.ref` and `.types` files from `$D/data`, and the two
manifests `oracle.sha256` and `checked.sha256`. Run `bash bench.sh run` there. It takes the machine lock
separately for the build, the checks and each placement. It pins measurements to CPU 2. The launcher writes
`raw/host.log`, including load and the busiest processes on both sides of each hold. Queue notices about
other sessions are removed from the published log.

[build6247.sh](build6247.sh) compiles one Release object with the 9700X's Clang 23.1.4 and X0's Zen 5 flags,
then links it statically eight times behind 0 to 3,696 bytes of padding in 528-byte steps. It checks the shift
of every text symbol. [perf6247.h](perf6247.h) opens a pinned group of hardware events for user cycles, retired
instructions and branch misses for one thread. The group must run for its entire enabled interval. No scaling
or counter subtraction is used. Each primary observation is one whole traversal in a fresh process. The
driver reads and validates the input and touches the scratch pages before timing. The code and predictor
have no warm-up traversal of the measured stage. The input is already resident, with no attempt to flush
the hardware caches. Loading, Clang, input preparation, output and checking are outside the counts.

Each row in `raw/GROUP-PAD.tsv` has the tag `pmu`, unit, pad, round, stage, number of rows, repetitions,
cycles, instructions, branch misses, enabled ns, running ns, CPU and callback address. There are nine rounds
per placement, rotating the unit and stage order. The stage inputs and the direct pass use identical call IDs.

| Group | Which calls | Measurement |
| --- | --- | --- |
| mask | all answered | each stage alone and all three together |
| multi | answered with at least two arity survivors | together |
| deduction | answered with at least one candidate needing inference | together |
| attempt | all except list initialization and calls over the argument or candidate limit | together, including work before a refusal |
| warm | all answered | all four measurements, after one warm-up per sample and repeating until at least 8,192 choices |

For the isolated measurements, a preceding stage populates an array before the counter starts. Ranking
therefore reads stored grades and deduction reads the original types. The combined pass reuses local
scratch immediately for each call. The same kernels run in both cases. Their separate times need not add
to the combined time because the memory traffic, code locality and branch histories differ.

Copy back `raw/` and run the following from the record directory.

```sh
cc -std=c17 -O2 -Wall -Wextra -Werror summarize.c -o "$D/summarize"
"$D/summarize" > summary.tsv 2> projection.tsv
python3 budget.py > budget.md
```

[summarize.c](summarize.c) checks the expected unit, stage, placement and round grid, denominators, event
uptime, CPU and code addresses. It divides each counter by calls times repetitions, takes the median of
nine observations for each placement, then reports the median and extremes of the eight placement medians.
The range describes code placement sensitivity. It is not a confidence interval. [budget.py](budget.py)
runs the existing X1 and X0 Python budget functions, checks that the original X1 output still reproduces
and replaces only the overload row. [budget.md](budget.md) gives the arithmetic including the header-image
and unchecked scalings.
