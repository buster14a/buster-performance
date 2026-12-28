# Jump targets from headers on the queue candidate for #6688

The [merge group](https://github.com/buster14a/buster/actions/runs/52377011781)
paired #6688 with the change to `../` lookup in #6708. I checked the
actual commits on Cloud and minipc-1, in the vector tier. The candidate
tree equals the tree from merging the two parents locally.

| Role | Commit |
| --- | --- |
| First parent, including #6708 | 95391ae9d9564b3be594812eec630d8ca9f939c8 |
| Second parent, PR #6688 | 40c6434634ff8c741930a237330bf9f2edb9ed0e |
| Merge group | 02fd8c2d154d92bb54c266b34091fea46ef7d20b |

[The test](que11.sh) takes the [pasted destinations](../pasted/)
from one of two headers. The include search visits an empty directory
first and a populated one second. Eight ordinary headers come from the
second directory. Both have a parent containing the requested header,
but the names in the second header would reverse the edge. The test
also asks for a header found only above the empty directory. Before
#6708, cc at `73bf657fabba` hit the [line 4 control](que11-before.txt).
That is the `#error` following `__has_include`. Both sides of the
tested pair now take the expected headers.

Each driver compiled 128 units in forward and reverse order and with
a tile target of 16. The [768 object pairs](que11.tsv) per host are
byte-identical, including agreement with the earlier successful
batch at the same positions. Every linked batch ran. A genuine
back edge returns 409 and a forward edge returns 4. GCC and Clang
also passed. Both arms selected the first directory for the jump
destinations. I compared the [dependency files and reports](que11-extra.tsv)
as well. The 64 invalid units per driver refused with exit status 1,
no object and exactly the expected file and message at line 4.
Both hosts gave the same receipts.

## Replay

From buster with the above commits, use Bash with the pinned Clang
23.1.4 and its headers. Set J to a new absolute scratch directory
and RECORD to the directory containing this file.

```bash
set -eu -o pipefail
export BUSTER_HOST_ARCH=vector J
mkdir -p "$J"; root=$PWD
for arm in parent candidate; do
    rev=95391ae9d9564b3be594812eec630d8ca9f939c8
    if [[ $arm = candidate ]]; then rev=02fd8c2d154d92bb54c266b34091fea46ef7d20b; fi
    mkdir "$J/que11-$arm-src"
    git -C "$root" archive "$rev" | tar -xf - -C "$J/que11-$arm-src"
    cd "$J/que11-$arm-src"
    bash "$RECORD/../joins/run/drivers.sh" "$J/que11-$arm" cc opt
done
cd "$J"
bash "$RECORD/que11.sh" >que11.tsv 2>que11-status.log
bash "$RECORD/read.sh"
cmp que11.tsv "$RECORD/que11.tsv"
cmp que11-extra.tsv "$RECORD/que11-extra.tsv"
```
