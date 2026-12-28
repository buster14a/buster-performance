# Indexed readers, first Cloud pass

Production checkpoint c0ab60319 and the trace hooks added in the following
step. Rebuild the drivers from the PR, applying observe.patch and putting
show-counts.h on the include path only for the counting copies. Add -lm.
The columns in counts.tsv are driver, source, object bytes, SHA-256, frame
reservation, static copies, then the eight fields in show-counts.h order.
Every production object matched its trace copy, linked and ran.

The counters cover each lowering attempt separately. A B1 retry can make
the first three exit inputs cost two walks. The counts measure work and
make no elapsed-time claim.

* Windows count groups of up to 64 tokens in the origin pass.
* Origins count candidates examined (goto or &&).
* Names count accesses to an identifier's row, including ordinary label
  allocation, placement and the labels found by the grammar.
* Grammar counts tokens covered by the label walk for scope and push checks.
* Scope tokens count block, visible case and B1 repetition passes.
* Steps include each binary search and range loop iteration, internal tree
  node, open-scope search iteration, cleanup emission step and B1 local
  binding considered at a label.
* Lists count crossing queries, and copies count their positive decisions
  after requiring a name in the list. Static copy instructions in the
  object are a separate measurement.

Compile ../diagnostics.c with Clang 23.1.4 and run it inside an empty
directory named diagnostics. For each file and driver use the same path
with the parent and change, -std=gnu17 -w -c, adding --wf-opt -O2 to opt.
Check that both exit statuses and complete diagnostics match, and compare
accepted object bytes. Do this at default and --tile-target 16, 31, 64
and 257. All 1,820 comparisons passed. diagnostics.txt gives one row per
input and driver. All five settings yielded that file byte for byte.

The two ccneg inputs are a deliberate reader difference in the parent,
discovered on the first matrix run. Both versions refuse these computed
gotos with values pushed around a statement expression in cc. B1 does
not need to pop those values and accepts both. Each driver also preserves
its own diagnostic for all other cases.

## Reusing an immutable capture

retry.tsv lists just the changed count rows when a second read of the
same captured span reused the static facts. Only the exit family in
the optimizing driver changed. At 4,096 jumps that halves the candidate
count to 4,096 and the grammar tokens to 36,885. Placement state is
fresh on each read. All object bytes and diagnostics were unchanged.
