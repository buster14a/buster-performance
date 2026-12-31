# Historical C23 keyword return diagnostics

[Earlier ac26c4c29](https://github.com/buster14a/buster/commit/ac26c4c29e0c6711c6c83c1e9708628ffbf4b956)
· [Revised 94cdd1281](https://github.com/buster14a/buster/commit/94cdd12812f655e6e89f2918543a023c680363e2)
· [Live PR #6837](https://github.com/buster14a/buster/pull/6837)

The [earlier required self-test](prior/wf_gates.log) failed in both
drivers. For stmt_expr_struct_return, the diagnostic reported use of
a void expression when the test expected an incompatible aggregate return.
The [revised required run](wf_gates.log) passed all 16 gates. The project
diagnostic expectation stayed in place. [Earlier hashes](prior/binary-sha256.txt)
and [revised hashes](binary-sha256.txt) distinguish the two builds.

| Control | Earlier results | Revised results | Cases and observation |
| --- | --- | --- | --- |
| [ISO selection](revised/booliso/booliso.c) | [45](prior/booliso/results.tsv) | [45](revised/booliso/results.tsv) | C23 cases 1–9, all pass |
| [GNU selection](revised/boolreview/boolreview.c) | [65](prior/boolreview/results.tsv) | [65](revised/boolreview/results.tsv) | GNU23 cases 1–13 including void-pointer arithmetic, all pass |
| [Invalid dereferences](revised/boolneg/boolneg.c) | [60](prior/boolneg/results.tsv) | [60](revised/boolneg/results.tsv) | 6 cases in both modes, all diagnosed |
| [Invalid returns](revised/voidret/voidret.c) | [160](prior/voidret/results.tsv) | [160](revised/voidret/results.tsv) | 16 cases in both modes, all diagnosed |
| [Edition controls](revised/edition/edition.c) | — | [240](revised/edition/results.tsv) | 24 in both modes. Each Buster configuration passes 12 in ISO and 13 in GNU |

Each of the three Buster configurations originally gave 32 generic
void-expression diagnostics for invalid returns. After the fix, cases
12–14 give six aggregate diagnostics across the two modes. The other
26 keep the generic diagnostic. This is diagnostic evidence. The first
version of the supplemental return file had an extra closing brace.
I discarded that invalid measurement, fixed the file and reran both
heads with byte-identical input. Only those reruns appear here.

## Reproduction

Use the [pinned tools and inputs](../../c-compat-6739-2026-12-29/README.md)
and [selector setup](../selector-1b5372a66/README.md).
From each exact checkout in a fresh directory, compile
`src/tests/compiler/gates.c` using Clang 23.1.4 with
`-O2 -Wall -Wextra -Werror`. Run the resulting wf_gates with
`--require-qemu --arch vector --inputs "$INPUTS" --tmp "$NEW" --keep-tmp`.
Use the [five configurations](../recheck-121f20e2c/README.md) with the
source basename and case ranges above, dropping `-lm`. For boolneg
and voidret, compile only and keep the exit status and diagnostics.
There are 900 supplemental rows. No result or timing transfers to a
later commit.
