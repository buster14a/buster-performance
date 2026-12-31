# Volatile members resolved during B1

This optional change fixes a pre-existing problem related to [#6229](https://github.com/buster14a/buster/issues/6229). Apply `6546-merged-member-qualifiers.patch` to `891dbdcff` to obtain the tree of `cea477221` on `codex/6546-merged-member-qualifiers`. The [tree check](patch.txt) includes the full revision and patch digest. It is separate from the [measurements of #6546](../README.md) because it changes four of the pinned O1 objects.

The frontend can complete a deferred record body, an inner record or a local record after B1 takes its initial snapshot of member information. When a lookup discovers such a member the old logic can treat it as unqualified. It then discards required reads whose values are unused. The follow-up asks the frontend about the resolved physical member, checks the qualifier on the relevant object or pointer layer, and skips that work on records the frontend already knows have no qualified fields.

## Can the optimizer delete an unused read?

[The six-function input](../../members/unused.c) needs one access apiece for a direct volatile member, a nested volatile member and a volatile pointer. The ordinary control needs zero, and the last two functions need two accesses each. [The disassembly counts](objects.tsv) cover O1 and O2, default and disabled strict aliasing, with and without an earlier `sizeof` forcing the layout. Buster also uses two tile settings. [The IR counts](flags.tsv) check the volatile bits themselves. Two unmarked reads or stores can survive optimization by accident.

| Build | Direct reads lost | Nested reads lost | Pointer reads lost |
| --- | ---: | ---: | ---: |
| Merge `96f196fa2` | 6 of 16 | 16 of 16 | 16 of 16 |
| Resolved `891dbdcff` | 6 of 16 | 16 of 16 | 16 of 16 |
| With this patch | 0 of 16 | 0 of 16 | 0 of 16 |
| GCC and Clang together | 0 of 16 | 0 of 16 | 0 of 16 |

Compare the [IR before](demand.ir) and [after](follow.ir) with their [disassembly before](demand.s) and [after](follow.s). The same assertions [fail in twelve cases](negative.log) on the unpatched tree, including seven recorded defects and five new regression tests. The changed compiler passes the [qualifier test](head.log), [MemorySanitizer run](msan-qualifiers.log), [capture suite](capture.log) and [B1 operation families](op-fam.log). A [separate negative run](alias-negative.log) shows that the added alias assertion detects the earlier behavior.

Of 158 qualifier cases, six still have explicit known-wrong expectations. They concern volatile arrays reached through a volatile aggregate, a local array, a compound literal, a whole-aggregate copy and an atomic builtin. The follow-up does not change those tests.

## Effect on object files and IR

These comparisons start at the resolved compiler. Each main manifest covers 1,594 units. The additional set has 273 objects and 270 readable IR dumps.

| Level | Main IR files changed | Volatile loads added | Volatile stores added | Main objects changed | Additional objects changed |
| --- | ---: | ---: | ---: | ---: | ---: |
| O0 | — | — | — | 0 | 0 |
| [O1](ir-O1.changes) | 86 | 217 | 75 | 4 | 0 |
| [O2](ir-O2.changes) | 22 | 105 | 38 | 0 | 0 |
| O3 | — | — | — | 0 | 0 |

For these main IR changes, restoring the 435 volatile flags reproduces every earlier byte, checksum included. [The four O1 objects](obj-main-O1.delta) have [eight changed functions](changed-functions.tsv). Six are in musl's cancellation routines and two are in SQLite's write-ahead log. Each changed function has a corresponding volatile access in the IR comparison. The object comparison strips nothing. To identify the changed code, disassemble with `objdump -dr --no-show-raw-insn --no-addresses`, group by function, omit padding traps and compare instructions by name.

In the additional cases, [one O1 read](extra-O1.changes) gains a volatile flag in `nw_vol_field`. At O2, [three pointer loads](extra-O2.changes) in `tq_deep_levels` change alias class from pointer (13) to universal (0). The volatile query now avoids making an additional alias promise anywhere in the chain. In [a reduced example](indirect.c), the same [three changed loads](indirect.delta) arise when taking the type of `&b`. The final integer load stays volatile and the explicitly spelled function stays identical. Compare [the original](indirect-resolved.txt), [the change](indirect-members.txt) and [the hashes](indirect.sha256). The O1 IR and all six objects in that control agree between revisions at their respective levels.

Use the [merged method](../METHOD.md) to build the drivers and readers, then the [targeted procedure](../../members/README.md#repeat-the-targeted-check) with `parent`, `demand` and `follow` set to the three revisions here. The compiler checks also include [source policy](policy.txt), [module dependencies](modules.txt) and [sign-off](dco.txt).
