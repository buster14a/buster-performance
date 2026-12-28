# Per-function jump facts for #6582 and #6585

* Parent 100934651f685136b7fdc3593431f3b2d56f5768
* Proposed head 2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0
* Tree a87fcec1193be05fef8b0074ba11ce994b17516f, identical to the tested
  checkpoint 33b82386908f210d28b9ebd8d7c60a5377f4dec6
* Cloud EPYC 9V74 and minipc Ryzen 9 7940HS, Clang 23.1.4.
  The work counters, object comparisons and memory checks here
  make no claim about throughput.

## What was counted

Let T be the tokens in the function, L the label definitions, D the
declarations checked and G the jumps queried. Each reader starts with
the complete interval, including during a clipped statement expression.
An ordinary tile is mutable. Only a stable, matching captured span can
reuse results across reads. Each read places its own labels.

* The first origin query visits at most ceil(T / 64) windows. Masks find
  the candidate tokens. Direct identifier rows, reset by generation,
  hold the two extrema of a name's origins. The furthest origin of a
  placed label changes only on placement and during this first scan.
  This makes the crossing decision O(1) per list. Only on a possible
  crossing does the reader search that list for a name.
* The label walk, when needed, emits L positions in order. The tree
  combines L leaves with L−1 internal nodes. An entry query locates
  two boundaries and considers at most two nodes per level. Malformed
  names with several definitions use two passes over the labels once.
  Their positions fit in the otherwise unused position column of the
  leaves, so they can be queried with the same binary searches.
* A reverse pass obtains the block ends and the next case outside
  nested switches. When classifying a for or switch it can jump over
  nested groups and already classified bodies. A jump out searches
  the open cleanup prefix of height C. Links skip adjacent array
  releases. Calls to cleanup functions still have to be emitted.
* B1's separate lexical restrictions on variable-sized allocations use
  a single bitmap pass. Previously visited local bindings are linked
  back to their mark. On leaving a statement expression the top binding
  can finish its initialization and require a new visit.

The shared scope and exit index therefore needs
O(T + L + (D + G) log(L + C + 2)) work plus the cleanup calls emitted,
with one range query per active level for a computed jump in a
statement expression. The compiler bounds nesting. This is a bound
on those passes. It excludes unrelated parsing, recovery recompiles,
the optimizer and the generated program itself.

## Reproduction and receipts

Use the generator and counter commands in the [original record](../../)
and [indexed readers](../../indexed/). Applying parent-counts.patch
to 100934651 on minipc reproduced all 70 data rows of parent.tsv,
including the eight source counters and the hashes of all the
unmodified objects. See hashes.txt. The new tables are
[precise-run.tsv](../precise-run.tsv), [precise-extended.tsv](../precise-extended.tsv),
[precise-marks.tsv](../precise-marks.tsv) and
[guarded-after.tsv](../expressions/guarded-after.tsv). Each of the 144
instrumented objects equalled its production counterpart. Every program
linked and ran on both hosts. The four complete tables including counts,
40 logs, batch result, optimized fixture and reference output matched
across the two machines with sha256sum --check on
[all 47 entries](../recovery/dups-receipt.txt).

The [five-target comparisons](../) and [five extra sources](../recovery/)
give 889 × 2 × 5 = 8,890 per host, of which 3,840 compared the exact exit
and whole refusal output and 5,050 compared accepted objects against
the unmodified driver. In the latter group 260 also ran. The x86-64-v3
build agreed at the default tile size on minipc and passed --test,
the 144 stress objects and the strict optimized fixture. The [merge
check](../recovery/) includes the later multi-error diagnostic code.

For the default gates use the checked inputs and set CC and OPT to
the [control drivers](../../controls/) at 100934651, with only the length
shortcut disabled. The two forms below cover every default gate.
Each gate used its own build and temporary directory. The minipc
also ran the three named supplemental gates. The Cloud build could
not run the optional QEMU startup check. The earlier Cloud sanitizer
timeouts and their isolated reruns are in [expressions](../expressions/)
and [reuse](../reuse/).

```sh
clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o build/wf_gates
build/wf_gates --arch vector --inputs "$INPUTS" --rad-system-headers --except san \
    --parent-cc "$CC" --parent-opt "$OPT" --tmp "$DIR" --keep-tmp
build/wf_gates --arch vector --inputs "$INPUTS" --rad-system-headers --only san
build/wf_gates --arch vector --inputs "$INPUTS" --rad-system-headers --only msan,tsan,equiv
```

The [inventory](../corpus.txt) is unchanged from the earlier work.
Relative to the unmodified parent 3,680 of 3,682 objects are identical.
Only raddbg_main.o changes at each level. All 3,682 match the full-scan
control. See [the two functions](../rad.txt) and [memory](../recovery/peak-medians.tsv).
The largest median peak increase is 504 KiB. Read the equivalence
report against its expected results, including undecided cases.
Its pass criterion is agreement with the expected results.
