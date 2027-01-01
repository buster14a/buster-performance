# Review of the disposable builds

**The early K and W layouts are superseded.** Gemini 4 Neon at xhigh led the performance investigation and reviewed the link rules. Codex owns the independent comparison, disposition of each finding, hardware verdict and publication. The selected candidate is Trial 4 at pad-zero SHA-256 `bc933f95d19a227081b6022b6e48ab276334435b28360221f685b482ae11a23d`. Its private control is `3104532d586b9d008d6d2e680918eb6dfff78160c571c6ae036700eed1dcacad`. Neon cleared this design for measurement. The speed decision requires the measured results.

### What changed after review

* **Unstable ties.** The early symbol lists ranked unprofiled include helpers equally. In the first W pair the order of `wf_vfs_ht_grow_cold`, `wf_pp_cur_dir_grow_cold` and `wf_vfs_find_guard_cold` differed between the [two lists](build/early). The generator now breaks rank ties by symbol name. The [release lists](build/release) share the same 2,574-line direct prefix with SHA-256 `8e3fea53b659462d9d244d9b9e0bba25918f1071054565174986ecd23fd6c336`. The Makefile compares the actual prefixes. W with its original ordering stays diagnostic. The [second link with fixed ties](build/stable.log) retains the W data placement so those two changes can be distinguished.
* **Unrelated data in the direct region.** The optimizer wildcard in [K](build/alternatives/k.ld) and [W](build/alternatives/ws.ld) included backend tables such as `wf_op_lut32`. The shared optimizer did not define a lexer but still contributed constants to `.cc_ro`. In Trial 4, explicit relocation-based section lists replace that wildcard. The two `.cc_ro` sections now take only direct-object inputs. The earlier order's overlap between the table sets has been removed.
* **Where to put the second copy.** Group named tables reached by compiled lexer entry points in `.lexer_ro`. The [shared link](build/release/cand.ld) has no optimizer contributions there. The [control](build/release/pair.ld) includes the private scanner's named constants. In each optimizer's `.dormant_ro`, the constants referenced from startup and the first 75 trained names precede the other constants and strings. Tables already assigned to the lexer are omitted. No code-page alignment between the two translation units absorbs the offset pad.
* **What a fair comparison establishes.** Both arms use the same rule for grouping active scanners and identical direct compiler objects. With the private scanner's tables present, some direct-mode data move to a later 64 KiB region. An isolated layout can leave the private scanner's data with the rest of the optimizer instead. The [third diagnostic series](tables/screen.tsv) includes this sensitivity case as `x`. We make no claim that removing a scanner intrinsically accelerates direct compilation or dominates every possible private-scanner layout. The [frozen controls](REPRODUCTION.md) keep the earlier packages independently visible.
* **Strict decisions.** Tiny positive deltas are reported as misses. A tie in an exploratory, fixed-address child census is insufficient. The regular timed comparisons retain ASLR and use both orders. Their recorded time rule alone triggers retests. No replay or re-link is a retry of the same programs for a more favorable result.

### Ownership and safety

The C change is exactly the [previously reviewed patch](../shared-lexer-7187-2027-01-01/review/REVIEW.md). Its inline helpers, hidden imports, direct late-libc call, separate jump-name column, installed-header path and standalone guards are retained. The [IR check](checks/static/ir-owners.txt) attributes 194 pre-optimization definitions from `lex.c` to the direct object and none to the optimizer. Both see 16 inline helpers. The [type report](checks/static/abi-final.txt) preserves all original plain offsets and checks 12 common records. A [relocation check for K](checks/static/ks/specialization.txt) found 1,428 functions referring to fixed storage and no overlap with the 504-function direct-call closure of the shared API. That closure excludes indirect transfers and the libc restart.

The source patches, linker scripts, block profiles and order files are experimental evidence. No changes were made to the compiler repository. The scripts use frozen symbol names and Linux/x86-64 ELF conventions. The effect of 64 KiB grouping is specific to the tested kernel, binary and workloads.

### Matched checkpoint review

**REVIEW CLEAR for [1876eff39a](https://github.com/buster14a/buster-performance/commit/1876eff39ac14b0acac5eb1c35da194d1d4430be)** on the scope of the reconstructed linker inputs, clean build and matched startup calculations. Neon replayed 201 attempts and 28,160 individual children in a separate directory and obtained the same tables. The release executables, alternate CRT program, 32 saved intermediate-object hashes, both generated linker scripts and both symbol orders matched. This review preceded the remaining controls, new child distribution and corpus qualification.

All four minor findings were addressed. The layout checker now counts all sections matched by each read-only selector. The three sections named `.rodata.wf_eh` contribute 16, 703 and 8 bytes to the optimizer group. Counting only the last would understate it by 719 bytes. There are no duplicate names in the frozen lexer selection, so this consistency change leaves all four outputs unchanged. The checker uses standard headers for integer and boolean types, removes duplicate handler names and refuses truncated lines. The Makefile defines the CRT entry flag before its use. The [post-review comparison](checks/static/review-regenerate.log) verified unchanged build commands and byte-identical linker inputs under ASan and UBSan.

### Independent checks of Trial 4

The [symbol report](checks/static/t4s/symbols.log) finds one copy of each required API name and direct calls from both compilation units into the same lexer at all eight positions. [The linked-name check](checks/static/t4s/audit.log) accounts for [132 separate functions](checks/static/t4s/linked.expected) at every position. The optimizer imports all 56 exposed names. The [fixed-front check](checks/static/t4s/specialization.txt) preserves the same 1,428 referring functions as Embed, with [20,044 versus 20,041 relocations](checks/static/t4s/refs.tsv). None of the 504 functions reached on direct edges from the exposed interface refers to that storage. The [program headers](checks/static/t4s/segments.txt) show separate R, RX and RW mappings and a non-executable stack. The original `cc.ld` assertions on the protected pages are still active.

[The independent generator](tools/layout.c) recovered both symbol orders and both linker scripts byte for byte. It counts 505 directly reached names in the relocatable plain object, versus 504 labels in the linked disassembly. There is no missing branch in this difference. The object counts `memcmp` and `memmove` as relocation targets. After linking, one pair of aliases shares the address of `bcmp`, the other that of `memcpy`. The latter was already counted. [The receipt](checks/static/regenerate.log) includes the four symbol addresses. The control's optimizer contributes 63 named sections totaling 14,070 bytes to the lexer region. The shared optimizer contributes none.

### Failure controls for the receipt readers

The [adversarial checks](tools/negative.patch) adapt the original record's corruption tests. The [run](checks/negative.log) accepts the original and restored evidence and rejects all 27 changes for the expected reason. It exercises the reader after archival and checksum verification, so the top-level digest is not the reason for rejection. The harness changes only a separate temporary copy.

* The tests break scanner ownership, the runtime entry, fixed-storage specialization and separation from the shared call closure.
* A changed object hash and a changed error-stream hash each fail the release comparison. Changing the byte count of the executable or deleting a passing gate also fails. Rewriting the initial failed Arch status as a success is detected.
* The tests alter the PMU events, stack length, output state and copy index, a source trace length and a child major-fault count.
* A wrong compiler mode, predecessor or missing placement fails the speed replay. Removing a required startup retest fails even when its ledger row is also removed. Changing the order of the raw startup schedule with a matching new digest fails the schedule check. Both the pointer and byte dimensions of argument padding are checked independently. The final control backdates the first release comparison to precede startup postflight and verifies that the reader rejects it. A falsified fault decision fails.

Run `make replay NEGATIVE=1` from the record root. This is slower than the ordinary offline calculation because it repeatedly parses full raw data. The [qualification reader](tools/decide.c) also checks the exact 101/100 boundary on every invocation and rejects duplicate or partially covered comparisons.

### Matched release and data review

**REVIEW CLEAR for [55e261f02e6346c5e94e1c92f4a487c7690f1895](https://github.com/buster14a/buster-performance/commit/55e261f02e6346c5e94e1c92f4a487c7690f1895)** for the shared program and its matched private scanner. Neon checked the 2,647 retained and 531 archived files, rebuilt the tables independently with `make read`, and confirmed that `--require-pass` rejected that incomplete campaign. The review covered the 176 startup decisions, 128 matched sweep cells, counters, child measurements, profiles, release and diagnostic checks. The remaining comparisons were pending at that revision.

Two evidence gaps were confirmed and corrected.

1. The original sanitizer receipt recorded statuses and stderr digests. The [object table](checks/gates/paste/objects.tsv) now records all 12 sizes and SHA-256 values from the six retained reference and control pairs. We compared the files again, byte for byte. The offline reader also checks them against both columns of the original release matrix for the same route, warning flags and libpng unit.
2. The Debian calls receipt recorded the compiler and test sources but omitted the optimizer adapter. [The two-line script](checks/gates/buster-opt14.in) now shows the only added argument and the unchanged argument list. The [digest file](checks/gates/buster-opt14.sha256) identifies both the original file used by the gate and this copy with its absolute temporary prefix abbreviated. The reader checks the normalized contents and digest. The new negative controls reject an adapter that loses `--wf-opt` and an altered sanitizer-control object digest.

The reviewer attributed the isolated small direct increases to variation in address randomization. The [copy study](FAULTS.md#does-the-result-repeat-across-copies) finds substantial within-image variation, and no direct input was higher in all 28 comparisons. It cannot establish the cause of every increase. We keep all positives. Likewise, the extra [S8a and S8b measurements](successor/README.md) show that changing the grouping policy affects the control as well. They cannot retroactively qualify the earlier build against an untested alternative.

### Ranking sections that hold several functions

Neon's later layout work exposed a limitation in the offline reconstruction. A section such as `.text.wf_opt_b1_cold` has 211 member functions. Using its name as if it were the name of a single ranked function misses their profile ranks. Also, `.wf_opt_agg` has 39 members and lacks the `.text.` prefix. The [C reader](tools/layout.c) now computes the earliest positive member rank for every executable section by ELF section index and checks the startup list across its members. Only the data-selection pass uses those ranks. It still uses named function sections to reproduce the original direct-edge walk.

**No measured input changed.** The earliest grouped optimizer ranks in the two frozen objects were 113 and 117, outside the 75-function priority group. No grouped optimizer section had a startup-list member. The corrected generator produced the same two orders and two linker scripts byte for byte with Clang 23.1.4 and under GCC ASan and UBSan. [The build-host replay](checks/static/section-replay.log) confirmed the [section and rank report](checks/static/section-ranks.log) again on the independent rebuild.

The [eight boundary tests](build/ranks.mk) move one member of each of those two groups to rank 75 and then 76 in **temporary** profile lists for each arm. At 75 the groups add 32 and 6 section selectors, respectively. At 76 the [resulting hashes](build/rank-probes.sha256) match the unchanged release scripts. These altered profiles were never linked or timed.

---
Agent session: 6b37965b-b60c-83eb-a08a-69fae63b607b (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6

Agent session: [private session](https://app.t3.codes/threads/b3daff85-79c6-4426-92d5-e5f035648cec/mcp%3Ae3d43258-001e-41db-8e2f-f64397e78ad6)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
