# Error order at a jump and during recovery

These runs compare buster at 100934651f685136b7fdc3593431f3b2d56f5768 with
tree a87fcec1193be05fef8b0074ba11ce994b17516f, tested at
33b82386908f210d28b9ebd8d7c60a5377f4dec6 before cleaning up the checkpoints.
Both hosts use the vector flags and Clang 23.1.4 as in ../README.md.

## Repeated names

The first index retained just the first definition for a direct jump.
That is what a cleanup check wants. A stack adjustment in a statement
expression has a different rule. Even on a direct jump it checks all
definitions of the name. The ordinary driver can report different
stack depths before the reader reaches the second definition.
The optimizing driver reports the redefinition. Keep the two original
messages, including the line each driver identifies.

Run build/wf_gates --fixture errors CC clang OPT on the checkout with
the two new rows of src/samples/compiler/diag/errors.txt. Substitute
the two binaries from each of the following revisions in order.

* main-duplicates.log uses the parent.
* before-duplicates.log uses 443a7ad4bf883331f9c612eca8ef458e40fb7415.
  This intermediate design fails exactly label_twice_live.
  proof-gates.txt records the default gates before adding the two rows.
* after-duplicates.log uses the corrected tree. Only malformed input
  needs grouping. The unused position fields at the leaves have room
  for every definition of a repeated name. The positions of all labels
  and of one repeated name are both sorted. The same binary searches
  check both sets without rescanning tokens.

The five inputs in repeated/ include two live expression depths,
equal depths, mixed depths and three repeated names in the same body.
repeated.txt has stderr from both drivers with embedded path and line.
Use the diagnostic comparison in ../README.md. At the default target
and --tile-target 16, 31, 64 and 257, all 50 results agreed with the
unmodified driver on each host. The 47 entries in dups-receipt.txt
add these five logs to the 42 comparisons of ../reuse. The counter
tables are the same four files described there. The minipc v3 runs
in dupsv3-receipt.txt use the six object fields without counters.

## With #6678

Main added recovery of later errors during this work, in
cbd94919bc6c3c879a959bff64c38403e7db37e9. git merge-tree --write-tree HEAD
origin/main produced 84814ae1ea82df8e524094357aea51c122074b9b. On minipc,
build both vector drivers in each tree and the merged wf_gates.
Run its --fixture errors as above. merge-errors.log includes the
recovery checks. In addition compare the same 889 programs as above
and five more in multijump/ against that main, two drivers at all five
targets. For each run compare the return code and the whole stderr
stream with cmp, then the whole object on success.

The 8,940 comparisons had 3,890 matching refusals, 4,790 matching
accepted objects and 260 further identical objects that also linked
and ran. merge-receipt.txt has one digest per group and target.
multijump.txt shows the actual messages for the five extra inputs
at the default target. Recovery is best effort. In particular
neg_limited.c contains 25 similar errors and both builds stop at
the first one. neg_siblings.c produces two lines per driver.

## Memory

Repeat the peak.c commands in ../reuse. peak-dups.tsv and
peak-medians.tsv compare the final layout with 100934651 on Cloud.
Of the 16 pairs of medians the largest increase is 504 KiB
(raddbg with the optimizing driver). These are resident pages of
fresh processes, measured three times per arm. See the raw page
fault counts too. There is no throughput inference here.

supplement.txt records the additional ASan and UBSan run on minipc
at tile target 31. Both sanitized drivers gave every expected exit
status. The 60 programs mentioned in ../expressions ran again. This
supplements the regular gate with leak detection enabled.
