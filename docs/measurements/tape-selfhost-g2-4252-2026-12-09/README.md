# G2 for buster#4252's first part: sqlite3.c's plain -c count

[buster#4252](https://github.com/buster14a/buster/issues/4252) (the compiler's own source by the tape path) is held to
G2: the plain `sqlite3.c` compile's user instructions, stated. The bootstrap's constructs are rare in `sqlite3.c`,
so a family that costs it is behind a branch that isn't rare enough.

Host: the Ryzen 7 9700X (`benchpress`), each reading inside one `exclusive.sh` hold, `taskset -c 2`. Corpus:
`/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c` (SHA-256 `0a409f16…5e23d`, checked by
each script), options `-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5
-DSQLITE_ENABLE_RTREE -I$sqlite`. Each number is `measure-compile --runs 3`'s median of user instructions, every
binary read forward and then in reverse order. Compilers: znver5 Release with the zen5 bundle's settings
(`zen5-build.sh`: `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0`), built
in a cloud session and copied; `binaries.sha256` has their hashes.

## Final reading (`g2v3.sh`, `g2v3.log`)

The pull request's merged head against the main it merged, both built fresh:

| build | commit | forward | reverse |
|---|---|---:|---:|
| base | main `e5cd1edc` | 174,749,383 | 174,749,401 |
| head | branch `db745b9a` | 174,779,191 | 174,779,201 |

Head is **+29,808 instructions (+0.017%)**. Each binary's plain `-c` of the same unit was then written by the tape
path (no bail), and the two objects are byte-identical (SHA-256 `c7095a6b…aa1b14e`).

## After merging main `3d3a636b` (`g2v12.sh`, `g2v12.log`)

Main's #4606 (a function's alignment gap filled by one 16-byte store) moved the base, so the pull request merged main
again (`a63d2964`: #4606's store kept for every function, a placed function's larger alignment filled first in
`tape_cc_function_place`) and both were built fresh:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `3d3a636b` | 174,598,904 | 174,598,916 |
| head | branch `a63d2964` | 174,623,996 | 174,624,040 |

Head is **+25,108 instructions (+0.014%)**; both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `c7095a6b…aa1b14e`, the same object as the first reading's).

## After merging main `a29a5e5a` (`g2v13.sh`, `g2v13.log`)

Main's #4599 (a lane's units through one cached tape compiler, and leaner arenas) conflicted with the branch, which
merged main again (`1bd1ef7f`: the cache's reset, preamble snapshot and declaration replay made aware of the branch's
state) and added test-tape's lane check (`db7ad37d`, the head measured). Both built fresh with the zen5 bundle's
settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `a29a5e5a` | 172,060,857 | 172,060,885 |
| head | branch `db7ad37d` | 172,127,204 | 172,127,251 |

Head is **+66,357 instructions (+0.039%)**, against +25,108 over the previous main; #4599 took main down by 2.54 M.
The extra 41K is in the range where two builds of different code differ by where clang's inlining and layout land
(a build that only added unreached code read 62.6K fewer instructions in this record's history); no variant here
attributes it. Both plain `-c` objects were written by the tape path (no bail)
and are byte-identical (SHA-256 `b4fb1ea7…9feab246`; #4599's arenas changed it from the previous readings').

## After merging main `42ad418c` (`g2v14.sh`, `g2v14.log`)

Seven more pull requests reached main while the previous merge was checked (#4607, #4573, #4564, #4563, #4566, #4559
and #4574); they conflicted with the branch only in test-tape's tables and the floors, and the branch merged main
again (`8947aebe`, the head measured; amended to `562c9a2d` with the guide's and pins' text alone, no compiled source changed). Both built fresh with the zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `42ad418c` | 172,072,630 | 172,072,638 |
| head | branch `8947aebe` | 172,159,961 | 172,159,991 |

Head is **+87,331 instructions (+0.051%)**. Main moved by +11,773 from `a29a5e5a` and the branch by +32,757 from
`db7ad37d`, whose compiler code the merge left as it was (it combined test-tape's tables, which compile into
`c_tape.c`'s unit); no variant here attributes the difference. Both plain `-c` objects were
written by the tape path (no bail) and are byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous reading's).

## After merging main `f851f72c` (`g2v15.sh`, `g2v15.log`)

Main gained #4572 (inline assembly on the tape path), #4565 (`typeof` and `__auto_type`), #4558 and #4575 before the
branch was pushed, and the branch merged it (`8cc517b0`, the head measured; the step-0 floors left as main has them).
Both built fresh with the zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `f851f72c` | 172,144,310 | 172,144,356 |
| head | branch `8cc517b0` | 172,209,931 | 172,209,971 |

Head is **+65,621 instructions (+0.038%)**. Both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous readings').

## After merging main `9952fd75` (`g2v16.sh`, `g2v16.log`)

Main gained #4579 (`__float128`, and 128-bit integers across calls, divisions, run-time shifts and float conversions),
#4571 (weakref and musttail) and #4568 before the branch was pushed, and the branch merged it (`50c38e90`, the head
measured). #4579's 128-bit code replaced the branch's own for the same shapes (parameters, arguments, results,
division, variable shifts), so run 1's `v1-wide` reshape below is no longer in the branch. Both built fresh with the
zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `9952fd75` | 172,154,241 | 172,154,240 |
| head | branch `50c38e90` | 172,222,214 | 172,222,246 |

Head is **+67,973 instructions (+0.039%)**. Both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous readings').

## After merging main `0f4fd1cc` (`g2v17.sh`, `g2v17.log`)

Main then gained #4567 (library builtins, the quiet comparisons, frame and return addresses and the thread pointer on
the tape path), and the branch merged it (`062ae4b9`, the head measured). #4567's library builtins took the numbers
the branch's x86 rows began at, which the merge moved below them. Both built fresh with the zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `0f4fd1cc` | 172,383,213 | 172,383,191 |
| head | branch `062ae4b9` | 172,430,189 | 172,430,210 |

Head is **+46,976 instructions (+0.027%)**. Both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous readings').

## After merging main `f537d638` (`g2v18.sh`, `g2v18.log`)

Main then gained #4583 (#4251's options on the tape path: `-fcommon`, `-fvisibility=`, `-fcf-protection`'s note,
`-fpatchable-function-entry`'s table, the stack protector and the rest), #4621 (asm labels that join a unit's symbols)
and #4643 (the foreign linker alone), and the branch merged them (`3b3d590f`, the head measured). #4583's optional
fixed sections took the places the branch's named sections began at, which the merge moved past them. Both built
fresh with the zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `f537d638` | 172,458,277 | 172,458,293 |
| head | branch `3b3d590f` | 172,504,638 | 172,504,658 |

Head is **+46,361 instructions (+0.027%)**. Both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `b4fb1ea7…9feab246`, the previous readings').

## After merging main `5edd8062` (`g2v20.sh`, `g2v20.log`, `variants20/`)

Main then gained #4589 (the `-Wall` stack's second front, `c_tape_w.c`), #4645 (the Zen 5 single-thread stack: the
expression loop's direct `operand_table` dispatch, the ELF writer's shared span and 8-wide relocation packing,
floating `_Complex`, huge-page promotions) and #4646 (floors only), and the branch merged them (`a8555987` with
#4589, `794ec978` with #4645, `fe4176ef` with #4646, the head measured; main `5edd8062`'s sources are #4645's
`1ad5913e`, #4646 changing only `docs/` and `tools/ci/`). Each row is the mean of every reading of that binary in
`g2v20.log` (2 to 18 readings, forward and reverse; each binary's spread is under 70 instructions). Every plain `-c`
object of the same pair is byte-identical (`939264a0…ae971d8` after #4645, `b4fb1ea7…9feab246` before), and no
build bailed.

| build | what | instructions | against main |
|---|---|---:|---:|
| main | `1ad5913e` (= main `5edd8062`'s sources) | 171,048,507 | |
| head | branch `fe4176ef` | 171,225,839 | **+177,332 (+0.104%)** |
| main4e30 | main `4e30f225`, before #4645 | 172,458,483 | |
| merge4e30 | branch `a8555987` (merged `4e30f225`), before #4645 | 172,504,740 | +46,257 against main4e30 |

So the branch's cost rose from +46,257 to +177,332 with #4645: #4645 cut main by 1,409,976 and the branch by
1,278,901. Variants of the head (`variants20/*.patch`, each applied to `fe4176ef`'s sources except `mainpad`, which
applies to `1ad5913e`'s; measurement builds only, not for the branch):

| build | change | instructions | against main |
|---|---|---:|---:|
| vbitcast | `__builtin_bit_cast`'s re-entry into the expression loop removed | 171,192,174 | +143,667 |
| vmainexpr | `tape_cc_expr`'s hunk as main has it | 171,189,924 | +141,417 |
| velfconst | the ELF writer's four section loops bounded by `TAPE_SECTION_COUNT` again | 171,235,858 | +187,351 |
| vcall | main's `tape_cc_call_general` | 171,214,763 | +166,256 |
| vcc | main's `c_tape_cc.c` | 171,189,883 | +141,376 |
| vcctypes | main's `c_tape_cc.c` and `c_tape_types.c` | 171,042,445 | −6,062 |
| vscope | `tape_cc_scope_close`'s new loop outlined, cold | 171,225,868 | +177,361 |
| voverlay | `TapeAttributes`' four new fields (section, constructor, destructor, no_builtin) overlaid on rare ones in unions: 48 bytes again, `TapeSpec` 64 | 171,176,172 | +127,665 |
| vhalf | voverlay, and the hot half of `c_tape_types.c`'s other hunks as main has them (the attribute chain's two new arms, the declarator's held attribute tokens, `tape_cc_argument_refused`, `tape_cc_simple_object_type`'s `TAPE_VALUE_IND_SLOT`, the specifiers' `BUSTER_TAPE_ATTR_PLACED` masks) | 171,078,370 | +29,863 |
| vac | voverlay, and only the attribute chain's two new arms (constructor/destructor, no_builtin, before `VISIBILITY`) and the declarator's held attribute tokens as main has them | 171,080,414 | +31,907 |
| vbde | voverlay, and only the other three hunks (`tape_cc_argument_refused`, `TAPE_VALUE_IND_SLOT`, the `BUSTER_TAPE_ATTR_PLACED` masks) as main has them | 171,174,084 | +125,577 |
| mainpad | **main** with 16 bytes added to `TapeAttributes` (48 → 64; `TapeSpec` 64 → 80) | 171,098,220 | +49,713 |

What pays: the four fields' 16 bytes, which take `TapeSpec` past 64 bytes (+49,713 on main alone, and voverlay
recovers 49,667 on the head), and two of `c_tape_types.c`'s hunks (98,000 more on top of voverlay): vac, which
takes back only the attribute chain's two new arms and the declarator's held tokens, reads within 2,100 of vhalf,
and vbde, which takes back the other three, within 2,100 of voverlay (the last run in `g2v20.log`). The
single-hunk variants are not additive: vbitcast, vmainexpr and vcc remove unrelated code and land within 2,300 of
each other (one code-generation change, not three costs), and vcctypes keeps the bit_cast re-entry yet reads below
main. vhalf's +29,863 is under the 60,000 that placement moves.

A per-symbol profile (`g2prof20.sh`, `g2prof20b.sh`: `perf record -e instructions:u` over 400 compiles each) could
not attribute it: the kernel's 63,300-samples-a-second cap throttled it (1,643 throttle events in the head's
recording), and functions the branch doesn't change (the `front_*` lexer, whose sizes in `c_tape.c.o` are identical
in both builds) moved by as much as the difference.

## The follow-up: #4585's attributes off the common paths (`g2v21.sh`, `g2v23.sh`, `variants22/`)

#4585 merged as `fe4176ef` above, +177,332 over its main. A follow-up pull request,
[buster#4665](https://github.com/buster14a/buster/pull/4665), one commit on main `67317246` (branch
`claude/intelligent-volta-zcj4y4`), takes most of it back. It was measured at `9e49a6b2` and opened at `fbeb60f5`,
which adds the tape guide's text and two tests (`befea5ce`: a unit past the record table's bound leaves;
`fbeb60f5`: `tape_test_rare_lane`, a lane of `placed.c` and `rare-records.c`).

### Final reading (`g2v23.sh`, `g2v23.log`)

The follow-up's head against the main it is based on, both built fresh with the zen5 bundle's settings:

| build | commit | forward | reverse |
|---|---|---:|---:|
| main | main `67317246` | 171,272,106 | 171,272,106 |
| head | branch `9e49a6b2` | 171,130,145 | 171,130,159 |

Head is **−141,954 instructions (−0.083%)**. Both plain `-c` objects were written by the tape path (no bail) and are
byte-identical (SHA-256 `939264a0…ae971d8`).

The pull request's head, read in two more holds (`g2v23b.log`, `g2v24.log`), with the same object and no bail:

| build | commit | hold | forward | reverse |
|---|---|---|---:|---:|
| main | main `67317246` | `g2v23b` | 171,272,111 | 171,272,098 |
| head | branch `9e49a6b2` | `g2v23b` | 171,130,156 | 171,130,165 |
| head | branch `befea5ce` | `g2v23b` | 171,130,197 | 171,130,196 |
| main | main `67317246` | `g2v24` | 171,272,104 | 171,272,112 |
| head | branch `befea5ce` | `g2v24` | 171,130,176 | 171,130,225 |
| head | branch `fbeb60f5`, the pull request's | `g2v24` | 171,130,245 | 171,130,254 |

`fbeb60f5` is **−141,858 (−0.083%)** against main in the same hold. Its tests compile into `c_tape.c`'s unit and
moved the count by 50 at most.

`same.sh` compiled sqlite3.c, musl's 1,524 `src/` units, `tests/`' 5,887 C files and the bootstrap's 47 units with
main's and `9e49a6b2`'s Develop compilers and compared each unit's object, exit status, diagnostics and tape bail
reasons (`same23.log`). All
are the same but `tests/checker/function-name-objects/0018.c`, whose tape bail reason (which neither compiler prints)
is now `nonnull`'s and not -Wgcc-compat's.

`faults22.py` planted 11 faults, one at a time, in the follow-up's new code (over `6c1f88af` with
`variants22/vH-final.patch`, the follow-up's source change to the line), and `test-tape` caught each (`faults22.log`).
`faults23.py` planted 5 in the attributes record over `befea5ce` (`faults23.log`): its index from 1 (R1), its bound
(R2) and two declarations sharing an index (R5) were caught; the per-unit reset (R3) and a new record's zeroing
(R4) survived. A lane of `placed.c` and a unit of 4,090 records, `fbeb60f5`'s `tape_test_rare_lane`, then caught R3
(`faults23b.log`, the same script over `fbeb60f5`): with `placed.c` first, the second unit leaves on the bound. R4 is
equivalent: a table is always zeroed memory, a new span or a lane's spans zeroed at a unit's end, and a unit uses
each index once.

### How (`g2v21.log`, `g2v21b.log`, `g2v21c.log`, `g2v22.log`)

Each row is the mean of every reading of that binary in the four logs (2 to 8 readings, forward and reverse; each
binary's spread is under 70 instructions), against main `1ad5913e` (171,048,503, 8 readings), the main
`fe4176ef` merged. Every plain `-c` object is byte-identical (`939264a0…ae971d8`) and no build bailed.

The trial branch's commits on `fe4176ef` (`variants21.sh`; the follow-up squashes them, with vH's form below):

| build | commit | change | instructions | against main |
|---|---|---|---:|---:|
| head | `fe4176ef` | #4585 as merged | 171,225,841 | +177,338 |
| vS | `d1f2f7cb` | `TapeAttributes` at 48 bytes again: section, constructor, destructor, no_builtin and the string parameters move to a per-unit record (`TapeRareAttributes`) an attributes' index names, made on first use | 171,176,131 | +127,628 |
| vSH | `d5f178a5` | the declarator's held attribute tokens gone: a definition's trailing attributes are read back from the header tokens `tape_cc_header_take` keeps | 171,163,983 | +115,480 |
| vSHC | `61be53a2` | the attribute chain's constructor, destructor and no_builtin arms as one range test | 171,161,398 | +112,895 |

Measurement variants of vSHC (`variants21b.sh`, `variants21c.sh`; they drop checks, so they are not shippable):

| build | change | instructions | against main |
|---|---|---:|---:|
| vNA | without the chain's new arm | 171,135,211 | +86,708 |
| vNAk | vNA with the arm's function kept (`used`) but never called | 171,135,244 | +86,741 |
| vNH | without `tape_cc_header_take`'s -Wgcc-compat test | 171,106,596 | +58,093 |
| vNHk | vNH with the test's function kept (`used`) but never called | 171,106,591 | +58,088 |
| vNAH | without both | 171,080,446 | +31,943 |

So the chain's arm cost 26,187 and the header's test 54,802, and both are the call sites' instructions, not where
the code landed: a build that keeps the function but never calls it reads within 33 of the one without it. The
header's test is a dozen instructions on the path through `tape_cc_header_take` (`decldiff.sh`'s diff of
`tape_cc_declaration`, which inlines it: the count, the `)` before the body and the body's opening token). **This corrects run 2's statement below** that a difference
under about 60,000 between builds of different code is placement: before calling one placement, build the variant
that keeps the code but doesn't run it.

Redesigns of both (`variants22.sh`, `variants22/*.patch`, each applied to `6c1f88af`, vSHC with fixtures). The chain's
last four actions (constructor, destructor, no_builtin, weakref) move to the end of the enum and share the test main
already makes for weakref (`action >= CONSTRUCTOR`, one cold dispatcher), and the -Wgcc-compat check moves behind
the test a definition already makes, `local || !declarator.function_params` (a block's or a typedef's definition is
refused there), on a cold path:

| build | how a declarator records attributes after its own suffix | instructions | against main |
|---|---|---:|---:|
| vD | `function_params` a `uint8_t` with a second bit, tested `!= 1u` | 171,095,628 | +47,125 |
| vE | vD, the test against a per-declaration expected value: not measured, its `tape_cc_declaration` had 4 more instructions on every declaration | | |
| vF | vD tested `& 1u`: not measured, clang branched on `local` first and masked the byte | | |
| vG | vD tested `((uint32_t)!local & function_params) == 0` | 171,098,291 | +49,788 |
| vH | `function_params` a `bool` again, cleared where attributes end a declarator after its own suffix, and a separate `attributes_after` byte only the refused path reads: **the follow-up** | 171,094,899 | +46,396 |
| vI | vH with the chain's test a range over the enum's old order | 171,097,514 | +49,011 |

vH keeps main's code for the definition's test (clang merges the two bools into one `test` and `je`, which a wider
byte breaks); its 14,453 over vNAH is mostly the four instructions a declarator ending in attributes runs. vNAH's +31,943
is spread over #4585's other changes (`tape_cc_compile` 4.2 KB larger, `tape_cc_finish_unit` 3.4 KB,
`tape_cc_call_general` 1.3 KB, `tape_cc_declaration` 0.7 KB, 43 new functions) and no variant here attributes it.

## How it got there

Run 1 (`g2v.sh`, `g2v.log`, 2026-12-08), base main `001d5514`, head the branch at `bfee7715` (+316,616, +0.181%).
Each `variants/` patch but `v1-wide` deletes one of the branch's hunks, to attribute the count (they are not
shippable): `v1-wide` moves a 128-bit integer's argument and return tests behind the rare test of a class that
isn't a scalar's.

| build | forward | head less it |
|---|---:|---:|
| base | 174,753,295 | |
| head | 175,069,919 | |
| v1-wide (the reshape) | 175,019,529 | 50,390 |
| v2-attributes (TapeAttributes' five new fields as one) | 175,011,745 | 58,174 |
| v3-initializer (a vector declaration's known value) | 175,043,218 | 26,701 |
| v4-library (the leaf builtins' declared names) | 175,042,574 | 27,345 |
| v5-function (function placement and no_builtin's end) | 175,043,995 | 25,924 |
| v6-expr (bit_cast's opening, a jump back to the operand dispatch) | 174,727,852 | 342,067 |
| v7-colon (the conditional's format arm) | 175,056,134 | 13,785 |
| v8-call-align (calls' stack and result alignment past 16) | 175,057,404 | 12,515 |

Run 2 (`g2v2.sh`, `g2v2.log`), the same base. `fix` is the branch with two wrong accepts fixed (`1fc6b94e`); `s1`
and `s2` are two shapes of bit_cast's opening over `v1` (`s1.patch`: through the expression loop's special state;
`s2.patch`: a computed jump to the operand's own case).

| build | forward | reverse |
|---|---:|---:|
| base | 174,753,295 | 174,753,299 |
| fix | 175,007,296 | 175,007,286 |
| v1 | 174,956,830 | 174,956,837 |
| s1 | 174,952,423 | 174,952,427 |
| s2 | 174,783,002 | 174,783,014 |

The branch keeps `v1` and `s2` (`514e3bd4`). `fix` reads 62,600 below `head` though it only adds code, so a
difference under about 60,000 between two builds of different code is placement, not the hunk: run 1's deletions
other than v6 are single readings within that, and only v6's 342,000 (and s2's 174,000 recovered from it) stand
above it. (The follow-up's kept-but-uncalled builds above showed 55,000 and 26,000 that were a call site's
instructions, not placement: this rule of thumb is not a test.)

G1 (the bootstrap's compile by tape against the full pipeline) has no reading yet: the stage-2 build by tape waits
on [buster#4247](https://github.com/buster14a/buster/issues/4247)'s inline assembly.
