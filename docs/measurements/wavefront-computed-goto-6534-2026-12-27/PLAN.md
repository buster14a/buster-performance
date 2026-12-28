# Computed goto on the current whole programs

Plan set on December 27 before testing the candidate. Start with the generated programs on the post-move main, with the static Lua table, and the same inputs and layouts as [the fresh comparison](../wavefront-opt-whole-6092-2026-12-27/). The earlier estimate from December 26 used an interpreter that still rebuilt the table.

## Question

Does using the target at the end of each unconditional edge save time in the real Lua interpreter? Does the answer change when the shorter jumps move later code?

* Check the exact main first. Lua has 77 direct jumps to its one indirect jump at all eight layouts. It takes 48,713,483 of those branches over five scripts in the layout-zero Callgrind trace. A one-for-one replacement should remove those instructions. It could also affect branch prediction. The count alone gives no cycle prediction.
* In the control, use [the earlier patcher](../ftlc-comparison-2026-12-26/scripts/patchjmp.py) on the same main object. Preserve every instruction address and verify exactly which bytes changed. Check all layouts with Clang's outputs before timing. This estimates what dispatch can save on this particular code layout.
* In the compiler, change unconditional edges only after their moves. A single physical indirect jump can take the direct jump's place. A target that needs preparation keeps it. Place the original block for fallthrough and any independent reference. The indirect jump uses the same register or frame operand as the original after frame layout. Leave the address table, edge stubs and checkers alone.
* Count residual direct jumps to the indirect jump in every linked interpreter and compare instruction counts and the branch counters. Inspect all other object differences. A switch lowered into a jump table is a different case.

## Decisions

Use [#5520's checks](https://github.com/buster14a/buster/issues/5520). For each of layouts 0, 3 and 6, take medians of 25 interleaved pairs against the exact base. The maximum ratios are 1.01 for SQLite speedtest1 and radbin and 1.02 **for each** Lua script. Report elapsed time and user cycles separately. Include bzip2, zlib and radlink as whole-program controls. Use the other five layouts as sensitivity checks for Lua, and the same eight for the fixed-address comparison. Sum script medians before comparing the interpreter as one program. Look for agreement across placements. A control without address changes cannot qualify compiler code on its own.

Keep the 1% compile gate at all eight pads over all eight corpora, including repeats called for by the official sweep. Preserve the unoptimized compiler object and executable byte for byte. Run the existing full checker, randomized, sanitizer and integration gates for a candidate. A failing guard or a gain confined to a selected placement is a reason to hold the change back.
