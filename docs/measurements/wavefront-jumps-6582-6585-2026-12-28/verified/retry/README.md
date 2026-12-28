# A B1 retry after the last draft slot

Main 369c217bbb90373dd9a0ae33de0f3042df2fb513 includes #6606.
It allows B1 to retry when an address cannot be materialized
because its instruction draft is full. Applying #6688 at
2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0 to this main without
conflicts gives tree 92412264d4a3c4f4950cca2f3e398654e32d40b8.
This is an integration check. Neither the PR head nor the timing
pair changed.

The [operator suite](b1.log) on this tree passed on Cloud, including
the new load_after_full_draft case. The generator here moves that
boundary into a function where a jump crosses the second initializer
and no jump crosses the first. The second initializer must see the
previous value of its own second member via an alias. It always sets
that member to 7, so the read has the same value in either order. The
caller exercises three paths and checks both the sum and the count of
increments. The optional prefix uses seven volatile stores to put the
load right on the boundary.

| `++*p` operations | B1 reads of retry | Missing address at 8,192 | Origin scans | Copy decisions on each read |
| ---: | ---: | ---: | ---: | --- |
| 1,011 | 1 | 0 | 1 | no, yes |
| 1,012 | 2 | 1 | 1 | no, yes |
| 1,013 | 2 | 1 | 1 | no, yes |

All three rows held at each of 64 starting offsets, on Cloud and
minipc. Each of the 192 cases per host compiled with strict optimization
and verification, with empty diagnostics on both production builds.
Both object files and the instrumented build's object were identical.
Both production executables ran with a 256 KiB stack. Clang and GCC at
-O2 independently passed the first and last offset of each row. The
table and six example traces from minipc matched Cloud exactly.
The trace includes the reader of main after the reader or readers
of retry. No case fell back to the ordinary reader.

## Reproduce

Use the [vector drivers](../../) at main and at the merged tree.
To build the third driver in another copy of that merged tree,
apply [the earlier trace patch](../review/observe-v-candidate.patch)
with patch -p1, then apply address.patch with git apply. Compile
the generator with `clang -std=c17 -O2 room.c -o room`. Run each
case in a fresh process. For N of 1011 through 1013 and PAD of 0
through 63, use these commands with each driver.

```sh
./room "$N" 7 "$PAD" > check.c
"$DRIVER" -std=c17 --wf-opt -O2 --opt-verify --opt-report --opt-strict -c check.c -o check.o
clang check.o -o check
(ulimit -s 256 && ./check)
```

The columns in room-matrix.tsv give the input settings, the number
of reads of retry, missing addresses at the limit, origin scans and
how often the first list skips the copy and the second keeps it. The last column is
the SHA-256 of check.o. For b1.log, use the standard vector gate
build of wf_opt_b1_test with `--op-families --run-b2`.
