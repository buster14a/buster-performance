# Recovering the measured source

The [prototype](https://github.com/buster14a/buster/tree/e1ac7d45ca1ba73c56f0ffa3cfbf064d7848eb41) is on [`codex/6546-frontend`](https://github.com/buster14a/buster/tree/codex/6546-frontend). The [measurement](../frontend/README.md) compares its fourth commit with the merge of [#6786](https://github.com/buster14a/buster/pull/6786). The [production reader](../frontend/main/README.md) took a separate route.

There are two ways to get the measured source. From a Buster checkout that has the branch, use the [local Git replay](../frontend/README.md#source-and-reproduction) directly. To recover the history including older experiments, use [restore.sh](restore.sh) from the root of this measurement. It needs Git, Bash, GNU core utilities and the two public base commits with their trees and blobs.

* [`614ae0361`](https://github.com/buster14a/buster/commit/614ae0361648b2f23b0db3a6a6ce954d65cc0d50) precedes the original five-commit experiment.
* [`96f196fa2`](https://github.com/buster14a/buster/commit/96f196fa2bb077c881eb0ba32e10f01ab003cb7b) is the merged baseline. Older history is optional.

```bash
sha256sum --quiet -c SHA256SUMS
work=$(mktemp -d)
bash sources/restore.sh "$REPO" "$work/prototypes.git" > "$work/log"
cmp "$work/log" sources/verified.log
git -C "$work/prototypes.git" log --oneline -4 HEAD
bash merged/replay.sh "$work/prototypes.git" - "$work/replay"
```

The new bare repository borrows unchanged objects from `REPO`. Keep that local repository available. This procedure leaves its branches, working tree and index untouched. The [test log](verified.log) came from a seed repository with only the two base commits and their trees. It had none of the twelve new commits.

[objects.tsv](objects.tsv) gives each commit, parent and expected tree in application order. The `.patch` files are zero-context full-index diffs against the named parent. Apply only to that tree. Each `.commit` is the corresponding Git commit payload. The script applies each diff in a scratch index, checks the tree, hashes the commit payload, checks its parent and tree and regenerates all thirteen combined patch hashes in the original receipts. The bundle names in the earlier notes identify local transfers used during verification. The Git objects recovered here also work without those files.

| Tip | Parent for this comparison | What it measures | Replay selector |
| --- | --- | --- | --- |
| [`d65ca5dab`](../README.md#initial-prototype-on-614ae0361) | `614ae0361` | First prototype, before #6786 | [Initial method](../METHOD.md) |
| [`7b0e12388`](../merged/prerequisite/) | `96f196fa2` | Old-style parameter qualifier correction in isolation | Built by the merged replay |
| [`891dbdcff`](../merged/README.md) | `7b0e12388` | Replacement of the declaration reader | `891dbdcff` |
| [`86a243a03`](../merged/final/README.md) | `891dbdcff` | Inferred and atomic alias cases | `86a243a03` |
| [`e1ac7d45c`](../frontend/README.md) | `86a243a03` | Multiple alias layers, final measured tip | `-` |
| [`ac2959606`](../members/) · [`cea477221`](../merged/members/) · [`a0b92745e`](../merged/final/members/) | Three earlier tips | Separate experiments on record completion | Excluded from the comparisons above |

The selector is argument two of `merged/replay.sh`. I rebuilt from the recovered commits in the seed test and checked all three selectors. See [the first rewrite](891dbdcff.log), [the inference fix](86a243a03.log) and [the final prototype](e1ac7d45c.log). Give each replay a new directory. Each recovered commit is available as `refs/heads/reconstructed/<nine-character-id>`. The later [member test](../frontend/members/README.md) has its own tree hash and does not change the measured branch.

For example, to recreate the full final patch from the recovered source, run these commands from the record root.

```bash
git -C "$work/prototypes.git" diff --binary --full-index HEAD~4 HEAD > "$work/6546-frontend.patch"
tail -1 frontend/checks/frontend-patch.txt | (cd "$work" && sha256sum -c -)
```

## Provenance

The diffs and derived test code follow Buster's Apache-2.0 WITH LLVM-exception license and retain upstream notices. [The six C controls](../controls/) are the only contribution from DeepSeek Flash. They were reviewed and exercised against independent compilers. The corpus [names](../corpora.txt), [paths](../inputs.tsv) and digests identify external inputs. The record contains no compiler executables or copies of the benchmark corpora. Reported workloads and the dated [main snapshot](../frontend/main/revision.txt) stay pinned even if newer revisions appear on GitHub.
