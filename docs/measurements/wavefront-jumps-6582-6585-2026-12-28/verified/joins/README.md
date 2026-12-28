# Keeping the shared scan when the declaration readers change

I tested the [integration notes on PR #6688](https://github.com/buster14a/buster/pull/6688#issuecomment-8159667021)
on Cloud and minipc-1. These are local trials only. None of the other
branches was merged into #6688. The control in each pair starts with
0800396d67240272638ae0c0e5b7d95c96e309ba. The candidate starts with
214e4f725e7b9532b7b05caefb4d1026b072fa18. The same neighboring
changes are added on both sides. The [tree IDs](trial-trees.tsv) were
reproduced from the listed commits with [trial-trees.sh](run/trial-trees.sh).

| Pair | Other inputs | Refusals / accepted units in errors | Paired value objects |
| --- | --- | ---: | ---: |
| add6656 | #6656 7a0b63d01910 | 2,962 / 630 | 12 |
| add6694 | #6694 2c0228d682dc | 2,857 / 652 | 12 |
| add6696 | #6696 9748f1792d4f | 2,828 / 621 | 6 |
| mix6 | #6665 061352c98439, #6681 af478767083e, #6687 8e266840767d, address change of #6697 f1c4238c375d | 2,971 / 718 | 18 |

These four trials isolate the interfaces changed by the PR. The first
three are separate. They do not predict how the other PRs will resolve
overlaps with each other.

## Resolution and checks

* In B1 the captured body has depths and masks when the prescan has
  finished. Keep the new arguments of the other readers. Drop the
  obsolete `io_structured`, `sink->structured` and
  `wf_b1d_ensure_structured`. Preserve the grouped vector attributes in
  #6656, the T2 declarator walk and refusal in #6694, and the T3
  specifier context in #6696. For #6694 the two changes both remove
  the need for the old saved_code block.
* Keep T4's entity files, module owners and function-scope bindings.
  Keep both engine fields and the module entries for string pooling,
  jumps and entities. Apply #6697's keyword test in the full and tail
  paths in lower.c. This reaches the ordinary reader and the B1
  specialization, including a keyword after a word boundary. The other
  change in #6697 concerns header search and is outside this trial.
* The four candidate self-tests and the four errors gates passed on
  both machines. Only the random path in the depfile allocation test
  differs in the self-test logs. The error summaries, **all** paired
  TSV files, joint log and keyword reference output agree across hosts.
  See [Cloud hashes](sha256.txt) and [minipc hashes](minipc/sha256.txt).
  Identical outputs are stored once. No timing is inferred here.

Each control.tsv contains 20 refusal pairs and 128 object pairs. The
first three fields are check, driver and input or pad. The last two
are the SHA-256 digests of the two complete diagnostic streams or
objects. Both refused with status 1 and no object on the ten negatives
using each driver. For the VLA and fallback program, vary the position
of each function body by 0 to 63 semicolons. Each executable returned
zero with 256 KiB of stack, and its output matched the Clang reference.
Both arms’ optimizing reports matched the expected B1 choices.

Each structure.tsv covers 16 to 512 declarations by doubling, with and
without explicit alignment, with generic selection and with forced
fallback. The columns are declaration count, mode, driver, object hash
and report line count. All 48 pairs per trial matched objects and full
reports and both executables passed with a 256 KiB stack in every pair.
The values.tsv files give the fixture, driver, object and output hashes,
and report line count. Both arms use the candidate fixture sources and
a shared Clang caller. Objects and reports matched within each pair
and the output matched Clang.

The combined [joint source](../updated/review/mix4-joint.c) tests a
parameter-scope enum, inlining, a back edge and alias, a skipped static
initializer, and ordinary-reader fallback. Both arms produced the same
objects and reports and executed successfully. Clang and GCC at O0 and
O2 also passed. The [keyword test](mix6-check/out.tsv) moves each
pa_word_* body through all 64 positions, adding another 128 paired
objects. All executed correctly in both arms. The reference ends in
`words: 544 8046 3 822`. Keep this check when rebasing the keyword
change onto the shared body scan.

## Reproduction

Use a buster checkout containing the named Git objects (Git 2.52,
Clang 23.1.4) and an empty scratch directory J. RECORD is the absolute
path of this directory in buster-performance. Use the project's pinned
headers and host toolchain. On a shared owner host, run the following under
`cores -n 3 -- bash`. The tree replay writes a temporary index and
leaves the checkout alone. Conflict messages are expected. Exact tree
IDs are required before continuing.

```bash
set -eu -o pipefail
export J RECORD BUSTER_HOST_ARCH=vector
root=$PWD
bash "$RECORD/run/trial-trees.sh" >"$J/trial-trees.tsv"
cmp "$J/trial-trees.tsv" "$RECORD/trial-trees.tsv"
cp "$RECORD"/run/*.sh "$J/"
while read -r v tree; do
    mkdir "$J/$v-src" "$J/$v"
    git -C "$root" archive "$tree" | tar -xf - -C "$J/$v-src"
    cd "$J/$v-src"
    if [[ $v == *-parent ]]; then
        bash "$J/drivers.sh" "$J/$v" cc opt
    else
        bash "$J/drivers.sh" "$J/$v" cc opt wf
        clang -std=c17 -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o "$J/$v/wf_gates"
        name=${v%-candidate}
        "$J/$v/buster-wf" --test > "$J/$name-wf.log" 2>&1
        "$J/$v/wf_gates" --fixture errors "$J/$v/buster-cc" clang "$J/$v/buster-opt" > "$J/$name-errors.log" 2>&1
    fi
done < "$J/trial-trees.tsv"
cd "$J"
cp "$RECORD"/../review/review-{main,select,multi,edited}.c .
cp -r "$RECORD/../focused" .
cp "$RECORD/../updated/work/structgen.c" .
cp "$RECORD/../updated/review/mix4-joint.c" mix6-joint.c
mkdir review4-out
cp "$RECORD"/../updated/review/{fallbacks,clang-0}.txt review4-out/
clang -std=gnu17 -O0 -c review-main.c -o review4-out/caller.o
bash joins-run.sh
bash mix6-run.sh
sha256sum -c "$RECORD/sha256.txt"
```
