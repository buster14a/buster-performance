# The two AVX2 builds before Mod 2

The [frozen main](https://github.com/buster14a/buster/tree/26024aa7ff434c8013c06b9e750b89f694c0c2c9) was the candidate that landed #6462. [Base and input hashes](base.txt) pin this comparison for [#6507](https://github.com/buster14a/buster/issues/6507).

**All 12 v3-2 targets matched on the local export.** [The line index](matches.tsv) locates every secondary compile in the traces by slot. Compare the actual [w1 secondary argv](second.argv.tsv) and [v3-2 argv](v3-2.argv.tsv), then their [w1](second.inputs.tsv) and [v3-2](v3-2.inputs.tsv) fingerprints. The only argument difference for these compiles was the directory in the operand of `-o`. Across 3,798 dependency entries there were 437 distinct files, including 94 files from the repository, 144 from the Clang installation and 199 from `/usr/include`. In all 12 cases preprocessing, input order and bytes, and the complete unstripped executable agreed. The direct byte comparison also passed. The [expanded compiler and linker commands](effective.txt) agreed after accounting for the temporary object name and the output directory. Their [extra inputs](additional.txt) include the implicit ASan ignorelist and resolver library.

The invocations remain different. [w1](w1.gates.txt) runs the vector gates, excludes `opt,san` and keeps the directory. It links tests with its own `buster-ld`. [The second build](second.gates.txt) is build alone on v3, so it waits for all 24 compiles. [v3-2](v3-2.gates.txt) runs build, opt and san. The initial build gate finished in 5.62 s locally, long before all 12 compile results were collected. The users wait, then the runner reports the final table. A build-start line or the first green gate cannot stand in for that result.

## What had to match

- Both target `-march=x86-64-v3 -maes`. The compiler sees `BUSTER_WF_HOST_TIER=v3`. w1 inherits `BUSTER_HOST_ARCH=vector` with `BUSTER_SANITIZER` unset. v3-2 inherits `v3` and `none`. The explicit architecture selects the flags in the `build.sh print-host-flags` child. The replay used both original settings and checked their effects.
- Five normal `-O3` programs have five ASan+UBSan partners. In the latter group encoder and B2 use `-O1`, the other three `-O0`. The plain and B1 sanitizer tests define `BUSTER_WF_CHECK_LABELS`. Corpus and encoder omit `-lm`. The two `-O0 -g` sanitizer drivers `buster-wf-san` and `buster-wf-opt-san` have the label check, the optimizer also `BUSTER_WF_OPT_SMALL_TABLES=1`. Both remain live in v3-2's `san` gate. The three static comparison drivers are separate builds.
- v3-2 additionally queries the resource directory for RAD. Its preflight requires SQLite, musl, c-testsuite, Lua and RAD. Build alone does not read those corpora. The preflight probes for the two host versions and the three B2 isolation checks agree, including the [generated sources and dependency lists](probes.txt). These checks are outside the 12 compile rows.
- Comparing the [vector commands](w1.argv.tsv) with the second build by name would be unsafe. For example, `wf_cc.o` has the same dependency list but different preprocessed and object bytes. Of [26 cross-tier collisions](tier-overlap.tsv), 24 have identical dependency hashes. Just three have identical argument vectors and expansions, the GNU C17 `-O2` C++ checker and both number tests. Four have identical executable bytes. The extra match, `wf_opt_corpus_test_san`, has different host flags and a different expansion. No cross-tier match receives coverage credit.

## What remains unique

[v3-1](v3-1.argv.tsv) agreed with w1's second build on eight compile slots and three static link outputs. Its eight include the corpus test used by SQLite, also built by v3-2. The PR union is 8 + 12 − 1 = 19 distinct compiles. The five outside the union are `wf_equiv`, `wf_number_test`, `wf_number_test_ubsan`, `wf_cc_other.o` and `wf_opt_cc_other.o`. The two number tests omit host flags. The two objects append `-mlong-double-64 -O0` after driver flags that include `-O3`. Both examples explain why neither the source file nor one compiler flag identifies a compile.

The [source inventory](tests.tsv) covers 73 related IDs and all 89 of their `today` bindings. The [gate matrix](gates.tsv) maps 64 of these bindings for 63 IDs, including both `compiler/constant-values` invocations. Every gate ran on the same pair of tiers. The 17 `--fixture` suites belong to `self`. The other 25 bindings are [24 workflow steps](related.tsv) and the vector probe fixture. In the exact candidate the 24 step names account for 70 successes and 197 conditional skips across allocated jobs. For example, four of five AVX2 jobs ran the named gates step, with v3-5 running the distinct fuzzer. Each item must still show its own required steps.

[The full comparison](full.txt) ran on the local AVX-512 CPU with both entire driver sets. [Planted faults](faults.txt) exercised missing inputs, changed object content and a changed error message. The [existing coverage reader](readers.txt) and the [offline reader](job-faults.tsv) disagree on the deliberately altered attempt because the former never receives the attempt field.

## Which responsibilities stay local?

The [selector](targets.tsv) and all nine [observed build sets](baseline.tsv) agree, including the implicit build on fresh temporary directories for memory and thread jobs. [v3-3](v3-3.gates.txt) runs the MSan and equivalence gates. [v3-4](v3-4.gates.txt) runs TSan, Csmith, numbers and generation. They cover the five remaining outputs on candidates only. Their [memory](v3-3.detector.txt) and [thread](v3-4.detector.txt) detectors exited 86 as expected and their report audits were clean. [w2](w2.gates.txt), [m1](m1.gates.txt) and [t1](t1.gates.txt) passed their own vector builds and gates. A gate pass includes its own rules for listed exceptions, such as the allowed refusals of generated cases.

The [separate v3-5 command](v3-5.argv.tsv) uses `-O1 -g` and `-fsanitize=fuzzer,address,undefined`. Its [local build and option check](v3-5.build.txt) covered the detector policy and counted 812 seed files. The [candidate steps](steps.tsv) and [log extracts](hosted.txt) cover the real campaign with seed 133, 10,000 runs and an 8,192-byte limit, its planted crash, exact replay and preservation. Its compile is outside the 89 table entries.

In the [rehearsal](shadow.gates.txt), w1 retained [12 compiles and three static links](ownership.tsv). The [comparison](subset.txt) and every [case](cases.tsv) agreed with the original. The [layer test](w1.isa.txt) and [v3-1's audit](v3-1.isa.txt) each ran 4,087,520 checks on AVX-512. Even though the [three objects and executable](layer.txt) agreed, w1 explicitly requires AVX-512. Both invocations stay. The B1 hot section occupied 23,603 of 24,576 bytes without `vzeroupper`.

The [full](unique.txt) and [rehearsed](shadow-unique.txt) builds both stopped on a planted `wf_equiv` error. A [forbidden include](shadow-checker.txt) also stopped the rehearsal. Slot 13 would ordinarily control the check and had to be decoupled. Both comparisons rejected identical byte-zero faults in the object and diagnostic. See [the reproduction notes](../reproduce.md).

## What a successful result can establish

The [six missing-driver controls](driver-controls.txt) failed before the comparison, and a missing required `opt_exec` fixture also failed. The C++ cases are discovered from the checkout. Removing `text-long.cpp` still gave a successful comparison with 130 cases. Keeping the same input under a different name restored the count to 131. Comparing the complete case list to the expected inventory rejected both changes. This tests the isolated comparison and its independent inventory check. Other checks of a full change still apply.

The [unmodified page reader](worker.tsv) was exercised offline with the repository's fake GitHub CLI. A missing, failed, skipped or cancelled v3-2, an inconsistent job count, wrong run or duplicate ID rejected the coverage fixture and its seeded qualification. A wrong or absent attempt number and a simulated second attempt carrying v3-2 from the first each produced exactly the same facts as the good control. No stale evidence was observed in the real run.

The [step receipt](receipt.tsv) is advisory on this checkout's changed paths. Even in its enforcing mode for a map change, it accepted a skipped v3-2 gate with a green parent because another AVX2 job showed `hosts/v3-gates`. Skipping either layer step alone also left `hosts/vector-layer` shown. The receipt rejected the loss of all four gate steps, both layer steps, the sole comparison or an explicitly failed gate in enforcing mode. A partition needs **all required owners and steps**. The stricter [export check](job-faults.tsv) rejected 33 separate job, checkout, page and step mutations. Nine [checkouts](checkout.tsv) agreed with the candidate SHA.

## One hosted observation

[Candidate 52104975886](https://github.com/buster14a/buster/actions/runs/52104975886/attempts/1) has the same SHA. Both jobs report Ubuntu 26.04 image `20261214.36.1`. [w1](https://github.com/buster14a/buster/actions/runs/52104975886/job/161114811048) had an EPYC 9V45 and [v3-2](https://github.com/buster14a/buster/actions/runs/52104975886/job/161114810739) a 9V74. The logs supply flags, host and timing summaries, not full argv or dependency digests. The [local replay](environment.txt) used the pinned LLVM release on Debian 13.6, on one EPYC 9V74 with independent work directories. It establishes local equivalence only.

| Observation | Value | Evidence |
| --- | ---: | --- |
| Seconds from creation to storage policy / integration / later | 27 / 560 / 560 | [Run](run.tsv), [jobs](jobs.tsv) |
| Allocated jobs / skipped jobs / allocated seconds | 52 / 29 / 4,561 | [Demand](demand.txt) |
| Allocated runner minutes | 76.017 | Includes unused draws and the coverage record |
| w1 comparison step / second build wall seconds | 121 / 119.29 | [Steps](steps.tsv), [log extracts](hosted.txt) |
| w1 second build / matching 12 / their ten tests, compile CPU seconds | 423.95 / 269.16 / 210.25 | Matched by slot only after comparing inputs |
| v3-2 compile CPU seconds | 306.40 | Different runner, existing work |
| Sum of all nine Wavefront build tables, compile CPU seconds | 1,540.64 | [Eight items and w1's second table](cpu.tsv), 89 entries |

The [two required contexts](required.tsv) are bound to app 15368 in ruleset 25225502. v3-2 finished 34 seconds before the comparison step began. The build tables report `wait4` user plus system CPU of the compile processes and waited children. Their separate static links, tests, fuzzing and other jobs fall outside that total. The printed rows are rounded separately from the table sums. Busy intervals overlap. Never add waits to CPU, convert CPU directly to elapsed time, or interpret a change to the number of compiles as measured savings.

w1 ended 184 seconds after the last other Wavefront draw candidate. The Wavefront verdict ended 98 seconds after the last competing row, v3-1. The [handoff](https://github.com/buster14a/buster/issues/6269#issuecomment-8116738331) scenario on this one run gives `min(184, 98, max(0, 121 − 65)) = 56` seconds if 65 seconds remain and all other timings stay fixed. Neither the residual nor the saving was observed. This single successful candidate supplies no trial percentiles.
