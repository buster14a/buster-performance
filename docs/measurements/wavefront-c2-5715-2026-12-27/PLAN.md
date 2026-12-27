# Wavefront C2 sampling plan

This record covers [#5715 C2](https://github.com/buster14a/buster/issues/5715) alone.
The freeze follows a successful clean run and inspection of clean disassembly and precedes the seeded runs.
The compiler is [26024aa7ff434c8013c06b9e750b89f694c0c2c9](https://github.com/buster14a/buster/tree/26024aa7ff434c8013c06b9e750b89f694c0c2c9)
(tree `88f62c4c5838f55b4fb26499b9b5d36a74a40844`). It is the pre-move main, with the
O0 contract in [correctness-architecture.md](https://github.com/buster14a/buster/blob/26024aa7ff434c8013c06b9e750b89f694c0c2c9/docs/correctness-architecture.md#the--o0-compiler).
`sources.sha256` pins the key files. Use the revision's `fetch-pinned wavefront` inputs and
CI clang 23.1.4. No performance measurements, activation or CI changes.

## Paired observations

1. The baseline is the ordinary local Linux x86-64 vector run of
   `wf_gates --arch vector --inputs INPUTS --except objcheck --tmp DIR --keep-tmp --clang CAPTURE`.
   **Exclude wf_objcheck** from the baseline in every row, including clean. The default gates at this pin
   are build, self, tile, ctest, sqlite, lua, musl, rad, skip, opt, san, cxx and calls. Keep the existing
   checks in those gates, including the checked build's label tests. No opt-in extra gates. Use the normal
   stop on failure. Count a baseline detection only with a diagnostic attributable to the seed. A survivor
   needs all 13 passes. The host lacks optional QEMU startup tests.
2. The paired corpus is all 230 primary O0 link inputs in the self gate's `wf_vl_units` in
   `wf_gates_values.c`. See `units.tsv` (name, tile flag) and `clean.sha256` (WF, clang, main).
   Include every row regardless of tile flag. `capture.c` copies the link inputs before passing the
   original argument vector to clang. The other gate inputs remain in the baseline. They are outside
   the paired population. The actual edited producer builds the objects. No patching ELF bytes.
3. Independently run the **clean** `wf_objcheck --jobs 3 --mode O0 --producer PRODUCER --record RECORD @LIST`
   on the captured WF objects including after a gate rejection. Join the full object set, hashes, producer
   and tool. Check that the selected WF object alone changes and that the reference and harness inputs stay
   unchanged. Inspect first failures, follow counts and fallbacks. Treat missing checks separately.
4. Run `wf_gates --arch vector --inputs INPUTS --only objcheck` separately on pristine source. Report
   [#6015](https://github.com/buster14a/buster/pull/6015)'s existing rule controls in their own units.
   They contribute zero producer trials.

## Design and eligibility

`seeds.tsv` fixes the sample. In an independent fresh view per row, `seed.c` inserts `guard.h`
and substitutes one expression on a specified source line. A leading space can be part of the match.
The reach guard scopes the edit to an O0 C source basename and a particular lowering or encoding event.
It logs hits if an append destination exists. Replay that producer once on the selected source and
require a matching captured object. Check the actual effect independently. Selected offsets refer to
the pristine disassembly. There is no random sampling, no estimate of real fault frequencies and no
assumption that a second fault in the same fixture is a second independent statistical observation.

| ID | Mechanism | Required witness independent of the two verdicts |
| --- | --- | --- |
| B1 | rel32 base off by one | `r1(1)` converts -1 to ULONG_MAX |
| B2 | Exclusive upper bound | `cr_int(4)` returns 10 |
| B3 | Narrow case constant to a signed byte | `int_name_switch` returns 3 for 129 and 4 for -127 |
| B4 | Previous computed-label entry | Fresh `lt_changed(1,0)` returns 2 |
| B5 | Zero-extend a negative branch displacement through a byte | `int_name_switch(0)` returns 1 |
| S1 | One extra word of stack reservation | At the entry to the callee of `ap_unnamed_caller`, RSP mod 16 is 8 |
| S2 | Drop temporary cleanup before goto | Four turns of `sg_operand(4)` enter the observer at one depth, sum 11 with identity helpers |
| F1 | Scale an already byte-based spill offset | `cr_int(3)` returns 10 and the executed spill respects the reserved stack plus the 128-byte leaf red zone |
| F2 | Copy the next incoming argument word | `ra_locals` reports stack args 89 |
| F3 | Truncate the realigned frame size to a byte | `sl_realigned(6)` returns 6 even with an ordinary callee using its own stack |
| R1 | Extra element in a data addend | `ia_check(0)` returns 1 |
| R2 | Misplace a data relocation by one slot | `ia_check(0)` and `ia_check(1)` both return 1 |
| R3 | Label addend off by a byte | Fresh `lt_early(3)` returns 95 |
| R4 | PC16 on a 32-bit operand | Full disp32 width and successful link with data farther than 32 KiB away |
| Y1 | One past function extent | `cc_places` fits entirely in .text |
| Y2 | Array element count used as byte count | The defined `ac_arr` occupies 40 bytes |
| Y3 | Lose a weak binding | A strong definition overrides `ft_own_weak` |
| Y4 | Exclusive end shortened again | `cc_second` includes its reachable return in its symbol interval |
| X1 | Absent range | No producer hit |
| X2 | Equivalent width expression | Hit but identical output |
| X3 | Unknown enum constant | Intentional build rejection |

Count a changed, reached, independently demonstrated error once in baseline-only, checker-only, both
or neither. Keep executable observations distinct from ABI, link and object contracts. A hash change
or failure of a harness to run alone proves nothing. Separate build failures, absent hits, neutral
edits, unexecuted or unverified variants and infrastructure failures. Report any protocol repairs.
Use producer families for denominators and actual first failing rules for checker credit.

## Decision rule

Recommend a later cost measurement for a proposed narrow invariant only where a checker-only error is
independently witnessed and the proposed predicate itself would see the defect at the relevant point.
A stronger decoder finding does not prove that a cheaper, earlier predicate catches the fault.
All other cases remain no-go on this evidence. Production and CI stay unchanged.
