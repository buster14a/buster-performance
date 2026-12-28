# Registration in the lower module and integration of PR #6688

The [source decision](https://github.com/buster14a/buster/pull/6688#issuecomment-8162666950)
covers `40c6434634ff8c741930a237330bf9f2edb9ed0e`. Its only change from
`214e4f725e7b9532b7b05caefb4d1026b072fa18` moves the
`lower_jumps.c` entry in the lower module beside its including file.
This resolves a conflict with #6649, which ends the list differently.
Both entries are present once in the merge. The [diff](catalog.patch)
keeps the same names, members, owner rules and hooks.

## What ran on the 9700X

The official [reports, manifests and raw samples](../../sweep-final/)
compare **214e4f725e7b** to **0800396d6724**, the common merge base
with main. The later catalog edit changed no compiler, build, test
or timing input. [The default builds](../../sweep-final/same-code.txt)
matched with `same-code --strict --file` and direct comparison.

On Cloud I also rebuilt both drivers at every pad from **40c6434634ff**
with the same merge base, inputs, Clang and flags. These builds were
used only for file comparisons. [The comparison](reg-compare.tsv) tests
the full manifests, rehashes the inputs with the command in
`wfs_hashes` and compares the executable files byte for byte. All 32
driver files, both copies of wf_bench and both input hashes agree.
Only the head commit on the settings line differs between each new
manifest and the corresponding timed one. The harness names every
driver file `buster-cc`, including those used for `buster-opt -O2`.
See [the script](run/reg-compare.sh) and the [new cc](cc/manifest)
and [new opt](opt/manifest) manifests.

To reproduce the comparisons, keep the same input directory as in the
[sweep checks](../../sweep-final/checks/) and the same merge base.
From the buster checkout with `build/wf_bench` built, use absolute
paths for J, INPUTS and RECORD. In this example J is empty and RECORD
is the directory containing this note.

```bash
export J BUSTER_HOST_ARCH=vector
export BUSTER_SWEEP_BASE=0800396d67240272638ae0c0e5b7d95c96e309ba
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
for d in cc opt; do
    export BUSTER_SWEEP_DRIVER=buster-$d
    for rev in 214e4f725e7b9532b7b05caefb4d1026b072fa18 40c6434634ff8c741930a237330bf9f2edb9ed0e; do
        suffix=''
        if [[ $rev = 40c6434634* ]]; then suffix=-proof; fi
        build/wf_bench --sweep build "$J/sweep-$d-${rev:0:10}$suffix" "$INPUTS" "$rev"
    done
done
bash "$RECORD/run/reg-compare.sh" | cmp "$RECORD/reg-compare.tsv" -
```

## What integrates with main

I compared each main commit with its clean merge with **40c6434634ff**
on Cloud and minipc-1, in the vector tier. These are integration tests,
separate from the measurements. The [tree IDs](reg-blobs.tsv) come
from Git. I checked every extracted file against its Git blob on Cloud
and [matched all file hashes](reg-hashes.tsv) on the other host.

| Pair | Main commit | Merged tree | Refusals / accepted in errors | Paired value objects |
| --- | --- | --- | ---: | ---: |
| reg9 | 9662e1a3854b including #6649 | 76ae526bebc8 | 2,843 / 629 | 10 |
| reg10 | 73bf657fabba including #6647 | 3a042a44df05 | 2,884 / 655 | 10 |

Both merged trees passed the compiler self-tests and errors fixture
on both hosts. Every pair on each host matched 20 full diagnostic
streams, 128 VLA object and execution checks at 64 positions with
the expected fallback reports, and 48 declaration structure objects,
reports and executions. The [earlier paired controls](../joins/)
describe the generators. Value cases include init_again and vla_scope.
For reg9 I added atomic_members, atomic_objects and atomic_exact.
The last uses the exact output from the gate because Clang cannot
serve as its reference. For reg10 I added attr_place, own_align and
request_align. All paired object bytes, reports and outputs agreed.

[One combined program](run/reg10-combo.c) re-enters an aligned array's
initializer, reads the previous array through an alias and increments
an atomic object. The direct jump can leave a nested VLA. Both drivers
run all three supported variants under a 256 KiB stack and agree with
GCC and Clang at O0 and O2. GCC and Clang also run the fourth variant.
On that one Wavefront preserves its existing [computed exit refusal](refusal.log),
including the complete message, source line, status 1 and no object.
The [eight pairs](reg10-combo.tsv) match on both hosts.

Run [reg-replay.sh](run/reg-replay.sh) with Bash from a buster checkout
that has the listed commits, with pinned Clang 23.1.4 and the matching
headers on PATH. Set J to a fresh absolute scratch directory and RECORD
to this directory. The script recreates both pairs and checks their
receipts. The [hash list](sha256.txt) covers the common files. Cloud
and minipc logs for self and the errors fixture are separate.

## Module checker

The reviewed branch and its merge base have the same two earlier
pp-to-lex findings. They were resolved on main. The real reg9 merge
[passes](modules-merged.log) with no module problems. On reg10,
`modules check --before` reports the same four [main](modules-main10.log)
and [merged](modules-merged10.log) uses in engine.h from #6647.
The two object alignment helpers use the identifier link bits.
A scratch assignment of both helpers to intern next to wf_note_ident_vis
gives zero problems on [main](modules-reg10-parent-proposed.log) and
[the merge](modules-reg10-candidate-proposed.log). This assignment
is outside #6688 and belongs to the module work in #6269.
