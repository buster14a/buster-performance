# Label resolution after token pasting

On Cloud and minipc-1 I checked the main changes in #6669 and the
queue candidate for #6633. This is a separate trial. The tested
pair is the following.

| Input | Commit or tree |
| --- | --- |
| Queue candidate for #6633 on top of #6669 | d343670e4e2f303cfeea5de0b8e92e1179e5e28a |
| PR #6688 | 214e4f725e7b9532b7b05caefb4d1026b072fa18 |
| Tree from merging them | d6aac99d4ceb72e75e21e70e47a22e396f4caa76 |

[Pasted names](paste8.sh) make back and forward edges alternate. Each
neighboring pair of files includes the same macros and uses the same
tokens `SELECT_JUMP(K)`. Expanding DEST_K leads to top_here or end_here.
The first target repeats a list with an alias to the old array. The
second cannot repeat it. Returning 409 and 4 respectively also checks
the size of a string literal reached through its address. Across 64
positions I cycled between direct jumps, indirect jumps and direct
jumps in the presence of a VLA. For each file in the invalid group a
pasted target enters the scope of a VLA.

Both machines passed the following tests with the vector flags and
Clang 23.1.4. The merged candidate passed the self-tests and errors
fixture with 2,820 refused units and 626 accepted.

* [Batch results](paste8.tsv) compare 128 accepted units in forward
  order, reverse order and with tile target 16 per driver. All 768
  object pairs were identical, including across orders and tile
  settings within each driver. All twelve linked suites passed. A
  separate Clang build agreed. Optimization reports matched within
  each pair. The 64 bad inputs in each driver gave status 1, the VLA
  entry diagnostic and no object. The complete messages matched the
  control byte for byte.
* [Value tests](new8-values.tsv) cover the existing init_again and
  vla_scope cases and block_extern, str_address and stringize_escape.
  Each driver matched the paired control in object and report. The
  programs matched the Clang reference. Both TSVs, including the
  hashes of the outputs, are identical across the two machines.

To repeat, use [drivers.sh](../joins/run/drivers.sh) on each tree.
Export J as the absolute directory holding new8-parent and
new8-candidate with the binaries for those revisions and
new8-candidate-src with the above merge tree. Run these commands
from the directory with this note.

```bash
set -eu -o pipefail
bash paste8.sh | cmp paste8.tsv -
bash ../joins/run/joins-values.sh new8 block_extern str_address stringize_escape | cmp new8-values.tsv -
```

The digests for a batch are SHA-256 over `sha256sum u*.o` in the C
locale. The negative group uses `sha256sum *.log` under the same
conditions. See [the earlier trial](../joins/) for the value columns.
