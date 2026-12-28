# Shared storage and names on updated neighboring branches

The comment clearing review of 2702e2b9a6bc on #6688 asked for the
combined controls at integration. This repeats the
[earlier comparison](../followup/) with the new #6665 and #6681
and adds a batch that makes both the string table and jump tables live
at once. It uses two local pairs. The PR and benchmark builds still
contain only the jump work.

| Pair | Base | With #6688 |
| --- | --- | --- |
| joint3 | main `369c217bbb90373dd9a0ae33de0f3042df2fb513` | tree `92412264d4a3c4f4950cca2f3e398654e32d40b8` |
| mix3 | tree `10cbae989d00fddd140bf289f9d12ad121530659` | tree `4147d32fa11ef66eebff8b040b5930aa73db182e` |

## Trees

Use git merge-tree --write-tree on this main and the PR head for
joint3. To make mix3 read main into a temporary index, then apply
each diff from the indicated branch's merge base with this main to
its head, using git apply --3way --cached. The order was

1. #6665 at `8716b16bd8ab793ce6feea9daa9a44ac917882f2`
2. #6681 at `af478767083ef960ba4c50d5b6abdcdc97b8982e`
3. #6687 at `32c8b30a717bb7230805c10680ab909e8c53ef35`

For known-opt.tsv keep all seven new #6202 redeclaration rows and
remove just the two #5564 row-element rows. Record the base tree
before applying #6688. On the candidate keep WfRoStrPool ro_str
followed by WfJumpFacts jumps at the engine tail, and lower_walk_body.c,
lower_jumps.c, lower_entity.h and lower_entity.c together in the
lower module. No changes were pushed to the other branches.

## Results on each host

* Both buster-wf --test runs passed, including jump work in both and
  the string pool's seven cases in mix3. The errors fixture accepted
  619 and refused 2,786 units in joint3. It accepted 717 and refused
  2,961 in mix3. There were no failures.
* The [two-driver comparison](mix3-cases.tsv) is identical to
  [the previous table](../followup/mix2-cases.tsv) including all
  20 exact diagnostic comparisons and 128 object rows. All four
  builds in each object row ran under a 256 KiB stack limit and
  matched Clang. Each optimized run had the same complete list of
  fallback decisions as before. The combined program in
  mix3-joint.c still passes. The values comparison adds redeclare
  to the seven mix2 fixtures and exercises the new cases in
  list_names. Objects and reports agree within each pair. The
  printed answers agree with Clang.
* [spill.tsv](spill.tsv) covers two drivers, each with and without
  the PR, three batches per driver and ten units in each batch. All
  120 executables per host returned zero under a 256 KiB stack.
  The objects and full diagnostic streams agree within each pair.
  For each driver all three batches yielded identical objects and
  reports. For every unit the optimizer uses the ordinary reader
  for both the inline assembly in late and the VLA in through.
  The byte-identical logs and tables on both hosts have the
  checksums in hashes.txt. The buster-wf logs show the local CPU
  version and are separate.

## Reproduce the new batch

Use spill.c beside mix3-joint.c. Generate two units per count, each
with two copies of every literal. The user of the literals checks
every digit of every entry. The count range crosses 3,072, where
#6681 moves the slot table out of the slab. The flag selects whether
the table appears before or after the functions. The functions mix
a jump out of a for with a VLA in its first clause, a backward jump
inside that scope and two aggregate initializations that run again.
A single process must serve both large and small units in either
order.

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror spill.c -o gen
for n in 9 3071 3072 3073 3200; do
    for v in 0 1; do
        ./gen "$n" "$v" > "case-$n-$v.c"
    done
done
```

With LC_ALL=C run the vector builds in separate directories. Pass
the ten source paths sorted by name, then in reverse, then sorted
with --tile-target 16. Use -w -std=gnu17 -c and add --wf-opt -O2
--opt-verify --opt-report on buster-opt. Compare every object and
both output streams, link each object separately with Clang, then
run the program. The combined hash in spill.tsv covers the output
of `sha256sum case-*.o`. Clang and GCC at -O2 also ran all ten
sources per host independently.
