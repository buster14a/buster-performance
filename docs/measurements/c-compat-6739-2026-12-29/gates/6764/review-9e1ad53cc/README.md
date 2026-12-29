# Follow-up on C23 keyword review

[Revision 9e1ad53cc](https://github.com/buster14a/buster/commit/9e1ad53cc6c55bfb77852156cba1dc21af91a0be)
· [16 gates](wf_gates.log) · [binary hashes](binary-sha256.txt)
· [original candidate](../README.md) · [before the fix](../review/README.md).

The same source and mode pairs reproduce the reviewer’s edge cases.
With the new revision all configurations, including strict optimization,
agree on these controls. Negative cases are compiled only.

| Source | Evidence | Outcome across five configurations |
| --- | --- | --- |
| [ISO types](booliso/booliso.c) | [45](booliso/results.tsv) | Pass |
| [GNU types and pointer offsets](boolreview/boolreview.c) | [65](boolreview/results.tsv) | Pass, including all three previously wrong offsets |
| [Invalid void returns](boolneg/boolneg.c) | [60](boolneg/results.tsv) | All diagnosed, no object produced |
| [Keyword cases](ckey/ckey.c) | [160](ckey/results.tsv) | Pass |
| [Assertion cases](cstatic/cstatic.c) | [160](cstatic/results.tsv) | Pass |
| [Bit utility cases](cstdbit/cstdbit.c) | [160](cstdbit/results.tsv) | Pass |
| [Edition sample](edition/edition.c) | [240](edition/results.tsv) | Buster remains 12/24 in C23 and 13/24 in GNU23 |

The constant reader and ordinary lowering now distinguish a qualified
void pointer from the unqualified null pointer constant form. An evaluated
comma expression ending in false does not give a null pointer constant.
Unary plus on immediate booleans promotes to int.

[Preprocessing, cc](pptok/buster-cc.log) · [preprocessing, opt](pptok/buster-opt.log).
All 10,170 cells per driver still run. There are 9,863 matching responses,
263 agreements with one vendor where they differ, 44 known failures and
zero unexpected changes.

[Bit API](stdbit/api.tsv) · [20 builds](stdbit/builds.tsv)
· [1,400 rows](stdbit/calls.tsv). All six checks on every row pass.
The call table is byte-identical to the one at b3af29a8f. This covers
hosted and freestanding compilation in both C23 modes.

Use the [original procedure](../README.md) and [review controls](../review/README.md)
with the new gate binaries. The added assertion set uses the same positive
loop with `SRC=cstatic.c`, `LAST=16` and `MODES="c23 gnu23"`.
For the API table, use the [header procedure](../../../controls/headers/README.md).
The full local run used `wf_gates --require-qemu --arch vector --inputs "$INPUTS"`.
