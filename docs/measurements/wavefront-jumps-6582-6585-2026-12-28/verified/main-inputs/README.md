# Trial against main after #6625

The input-reader changes in #6625 reached main after the timing build.
They adjust the engine tail, pooled reads and the handling of pipes
and trigraphs. On Cloud and minipc-1 I checked the actual clean merge
against the corresponding parent, with no change to the PR head.

| Source | Commit or tree |
| --- | --- |
| Main | 56ac2836fea92926607b7264fd018eb81becce40 |
| PR #6688 | 214e4f725e7b9532b7b05caefb4d1026b072fa18 |
| Result of `git merge-tree --write-tree` | 06840ff7f70f144f6b52c2bccd623dd64a42462c |

Both candidates passed the self-tests and the errors, options and
driver fixtures. The existing note about a symbolic link to an earlier
output of the same length (#6541) is printed by the option fixture.
There was no failure. Batch runs in forward and reverse order and with
a tile target of 16 on 130 pairs of equal-length inputs produced
the same objects as their respective controls in both drivers. All six linked
suites ran successfully, with the [same manifests](../updated/batch-shared.log)
as the PR alone.

The differential runs use the [same eight groups](../updated/) and
all five tile settings as before. Each host matched all 3,840 refusal
statuses and complete diagnostics and all 5,050 accepted objects plus
their messages against main. The results include 260 executable runs
and match the previous matrix. Each row of [hashes](post7-hashes.tsv)
has both drivers for one input group and tile setting. Only filenames
in the digest lists omit the arm name. All program objects and compiler diagnostic bytes
were compared as produced. The lists are in C locale order, hashed with
SHA-256 over the usual `sha256sum` lines including the short names.
The five rows within each group have identical hashes. The hashes
also match across the two hosts. The two diagnostic harness summaries
print the three totals in different orders due to awk map iteration.
The compiler messages themselves agree byte for byte. See [the reduction](post7-hashes.sh).

The additional [standalone script](post7-stream.sh) compares a named
pipe with a regular file, both named test.c. A C17 source spells braces
and brackets with trigraphs. A command-line definition expands to
4,095, 4,096, 4,097 or 65,535 semicolons. The first case takes a real
back edge with a reference to the old array. It must return 0 after
forming the value 288. The second jumps into a VLA's scope. It must
return 1 from the compiler, with the expected message and no object.
For both drivers and both file types the objects, reports and entire
diagnostics matched across the pair. Every accepted program ran and
Clang at O2 independently agreed. The 16 rows of [receipts](post7-stream.tsv)
each cover four compiles. The digest covers the executable's object
for ok and the diagnostic stream for enter. The report is compared
separately. Both hosts produced the same table.

To repeat, use the [vector build](../joins/run/drivers.sh) on each side.
Use an absolute scratch directory J containing post7-parent and
post7-candidate with the respective buster-cc and buster-opt binaries.
Run `bash post7-stream.sh` with that J exported and the pinned
toolchain on PATH. The other scripts reference the scratch directory
layout of the earlier comparisons. In particular shared is the PR head,
the [earlier logs](../updated/diagnostics/) name the generated inputs,
post7-diag.sh reads them from their matching directories,
and batch is the output of [batch.c](../../batch.c). Copy the scripts
to J, including post7-candidate-diff.sh. The earlier logs for the five
tile settings are identical, so a replay can use the default-tile
references.

```bash
cd "$J"
bash post7-stream.sh > post7-stream.tsv
bash post7-batch.sh post7-candidate > post7-batch.log
for f in "$RECORD"/../updated/diagnostics/*-shared-default.log; do
    name=${f##*/}
    for t in default 16 31 64 257; do
        cp "$f" "${name%-default.log}-$t.log"
    done
done
bash post7-diag.sh
bash post7-hashes.sh > post7-hashes.tsv
cmp post7-stream.tsv "$RECORD/post7-stream.tsv"
cmp post7-batch.log "$RECORD/post7-batch.log"
cmp post7-hashes.tsv "$RECORD/post7-hashes.tsv"
```

Here RECORD names the absolute path of this directory in buster-performance.
This is an additional integration check. The official timing manifest
still compares the unchanged PR to its Git merge base.
