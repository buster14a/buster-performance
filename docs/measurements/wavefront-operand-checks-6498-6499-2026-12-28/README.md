# What operators take: compile time of the operand checks, and the tests' tools (buster#6498, #6499, #6687)

[buster14a/buster#6687](https://github.com/buster14a/buster/pull/6687) has both drivers refuse operands that C17 doesn't allow. Compile times
against its merge base on the Ryzen 7 9700X, `wf_bench --sweep`: eight code placements, four fresh copies a build, the order main, head, head,
main.

| head | driver | corpora | mean ratios | slowest placement |
| --- | --- | --- | --- | --- |
| `a1f6388da` | `buster-cc` | sqlite3, shell, lua33, musl1336, ctest220 | 0.9996 to 1.0037 | 1.0097 |
| `a1f6388da` | `buster-opt -O2` | sqlite3, shell | 1.0036 and 1.0039 | 1.0087 |
| `8e2668407` | `buster-cc` | sqlite3, shell, lua33, musl1336, ctest220 | 0.9999 to 1.0054 | **1.0100**, ctest220 |

- `sweep-*.md`: the reports, with every placement. `manifest-*`, `revisions-*`, `machine`: the inputs' hashes, the commits and trees, the processor.
- `raw-*.tar.xz`: every sample of `a1f6388da` (the larger one is in `ARCHIVED.tsv`). Those of `8e2668407` weren't kept.

## One unit was the whole difference

`8e2668407` was over the gate on c-testsuite alone. `tools/ctunits.py` counts each unit's instructions with a Pin tool that counts basic blocks:
122,550,716 to 122,767,301 for all 220 units, and 212,612 of the 216,585 more were in `00200.c`, which took 3.06% more. It asks for the type of a
thousand `(short)(1) << (int)1`, and the typer called the shared rules for each operator. With a look at the two type words before the call,
and with a number on the right typed on the spot, that unit takes 1.52% more, and all of them 0.09%.

## Tools of the tests

They ran in a cloud container and compare `buster-cc` and `buster-opt` with clang, some also with gcc. The paths in them are the container's.

- `errmat.py CC OPT`: 53,449 units, each kind of operand with each operator in each place. The drivers have to agree.
- `errclang.py A B`: which of those A refuses and B doesn't, and whether clang takes them.
- `lvfuzz.py DIR SEED N`: random functions with nested lvalues, some invalid, messages compared (buster#6496).
- `desfuzz.py DIR SEED N`: random initializers with nested designators for objects of every storage class, some invalid, and what the valid ones
  hold (buster#6495). After a value too many clang doesn't look at the rest of a list, so gcc is the second reference.
