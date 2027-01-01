# Which functions are shared

The [patch](build/helpers.patch) applies **after** the [Trial 4 lexer patch](../shared-lexer-readiness-7187-2027-01-01/build/lexer.patch). It changes only disposable sources. The lexer implementation, inline leaves, driver code, statement and expression walks, link flags, scripts, symbol orders and block profiles all keep their Trial 4 versions. There is no new runtime selection in the hot path.

The optimizer imports [15 additional hidden functions](build/shared.txt) from the direct object. Six handle defining, installing, claiming or removing macros. Nine handle opening, finding, recording, entering or leaving includes. The former optimizer-side implementations of their private support code drop out at preprocessing or by dead-code elimination. The loader for the installed SPMD header retains its single optimizer-side cache. Of the original 56 lexer exports, 45 still have optimized callers. [The other 11](build/retired.txt) remain defined. This keeps removal of unused API wrappers out of the comparison.

| Static property | Evidence on the rebuilt candidate |
|---|---|
| One scanner | [194 definitions from lex.c in cc, zero in opt](checks/ir-owners.txt). All [132 linked scanner functions](../shared-lexer-readiness-7187-2027-01-01/checks/static/t4s/linked.expected) occur once per image. [Both compilation units call the same entry](checks/symbols.log), which calls one core. |
| Direct specialization | All [1,428 function names and 20,044 references](checks/specialization.log) to `wf_cc_front` agree with Trial 4 in each object phase, down to the count per function. |
| Shared code and storage | All 15 new imports are already in Trial 4's [set of directly reachable functions](../shared-lexer-readiness-7187-2027-01-01/checks/static/t4s/closure). That set still has the same 504 names and no overlap with the fixed-storage list. The check follows direct calls and tail branches, stopping at libc startup. |
| Calling convention | [All 15 IR signatures](checks/signatures.txt) agree, including integer extension attributes. [The original 12 types](checks/abi.log) and [three further layouts](checks/owner.added) agree between units, including `WfMacro`, `WfHdrIncPoint` and `WfHdrOpened`. |
| Separate walkers | The [symbol counts](build/counts.tsv) and [per-image addresses](checks/functions.tsv) keep separate expression and statement code, macro expansion and identifier lookup. |
| Same direct object | [Build log](build/build.log) and [object manifest](build/unstripped.sha256). The new pair uses the very same `t5s/pPAD/cc.o`. The two private programs also use the same `t4p/pPAD/optimizer.o`. |

Three inline lexer leaves no longer have an optimizer-side IR definition. They are `wf_cr_finish`, `wf_newline_before_backslash` and `wf_skip_events`. Their callers moved with the directive helpers. All original lexer definitions in the direct unit remain. This is static evidence. It does not establish emitted object or diagnostic equivalence.

The [linked branches](checks/calls.tsv) confirm real callers for every new import. Each placement has 29 direct calls and one tail jump to the 15 helpers. For example, at pad 1584 the optimizer’s private `wf_pp_define_cstr_line_cold` calls `wf_register_define` at `0x6ce630`. Its private `wf_opt_seed_predefs_cold` calls `wf_pp_undef_id` at `0x6a1290`. These targets are in different 64 KiB regions. Whether the process has already reached either region depends on the path through the program.

At pad zero the [section sizes](checks/sections.tsv) show 77,280 fewer bytes in `.text_opt` and 352 fewer in `.text` than t4s. The file shrank from 7,116,024 to 6,973,888 bytes. The file delta also reflects alignment, data, symbols and metadata. No file-size or section-size comparison decides the fault test.

A [new checkout of the published build](checks/rebuild.log) reproduced all 32 linked images, the alternate CRT image and the 11 static audit files in a different build directory.

## What review changed before measurement

Neon’s first version removed three lexer wrappers, made other unused exports local and moved the SPMD directory cache. The integrated version retains these as they were in Trial 4. We also retained the frozen symbol orders. A proposed alternative moved other code, including number parsing, token and lookup routines, enough to affect the first accesses to several 64 KiB regions. That would change a second variable. Addresses suggest where faults may occur. Only the child counts decide.

The first integration then failed the [fixed storage check](review/eleven.log). Three of its eleven exports had direct callers specialized to fixed storage. Exposing them as general entry points dropped those functions from the list. We kept these three callers private and shared the seven functions immediately below them instead. No image from that attempt was executed. The [static reproducer](review/eleven.mk) independently confirmed the same three losses.

| Private caller | Fixed references in Trial 4 | Shared callees |
|---|---:|---|
| `wf_pp_define_cstr_line_cold` | 9 | `wf_register_define`, `wf_register_define_empty`, `wf_pp_define_full_cold` |
| `wf_pp_handle_include_ip_cold` | 9 | `wf_hdr_rec_note_include_cold`, `wf_pp_handle_include_impl_cold` |
| `wf_pp_push_file_by_path_cold` | 3 | `wf_pp_header_fd`, `wf_pp_push_fd_cold` |

This put every new shared entry inside the previously checked set and restored the full direct specialization. The [eleven-entry patch](review/eleven.patch) is kept only for static reproduction. Its hash is recorded separately from [the candidate](build/helpers.patch).
