# Follow-up integration with #6652, #6671 and the updated #6687

The review on 2702e2b9a6bc asked to keep the combined controls at
integration. After the two changes on main and the new revision of
#6687, both Cloud and minipc-1 built the following four trees. The PR
head, its merge base and its timing manifests are unchanged.

| Pair | Parent | With this PR |
| --- | --- | --- |
| joint2 | 11907de06b18233ce97454e9927ddd8596f7d9a1 | tree f729bcf5959bd3fb483f6d1bd38b1451c4a9770b |
| mix2 | tree 94a60d3f257732a3c85c195aeff9d7b0e92f3d09 | tree 85ed6f11edff64d7aedc732cf7a215f6d514f546 |

Use the [previous recipe](../review/README.md) for the adjacent work,
starting on 11907de06 with the same #6665 and #6681, then #6687 at
32c8b30a717bb7230805c10680ab909e8c53ef35, then this PR. Keep the same
resolutions in known-opt.tsv, modules.txt and engine.h. None of these
locally integrated trees is a push to another branch.

## Results

* Both candidates pass buster-wf --test, including the jump-work bounds.
  The errors fixture has zero failures across 2,786 negative and 619
  positive cases on joint2 and 2,956 negative and 717 positive on mix2.
* The 20 diagnostic comparisons in mix2-cases.tsv (10 per driver,
  interleaved by driver with the runtime rows) cover the eight negative
  inputs of ../focused and review-multi.c and review-edited.c from
  ../review. Require exit 1, no object, and the same complete error stream
  in each pair. The two hashes give the streams with this change on
  joint2 and mix2.
* The 128 object+run rows cover both drivers and 64 offsets of
  review-select.c, four builds per row. Each pair produced identical
  objects. The last two columns give their SHA-256 sums in the same
  order. All 512 programs per host returned the Clang result under a
  256 KiB stack limit. These runs used -std=gnu17 -w, adding
  -O2 --opt-verify --opt-report on the optimizing driver. Every opt
  run reported exactly the fallback names and reasons in
  ../review/fallbacks.txt. The joint and adjacent trees also agree
  with one another in all 148 rows.
* The fixture files use the columns in ../review/review-fixtures.tsv.
  The comparison includes #6687's updated sizeof_operand.c on mix2
  and #6652's library_builtins.c on both. Link with -lm for the math
  functions. The first reference link omitted it and failed to resolve
  sqrt and the other math symbols. Re-linking with -lm fixed the
  harness. All program output matched Clang, all objects and fallback
  logs matched within each pair, and review-joint.c still returned 0
  with both compilers on the adjacent pair. The full TSVs match
  between Cloud and minipc.

`hashes.txt` and `minipc/hashes.txt` give independent receipts for the
common files. The host-specific self-test logs are separate.
