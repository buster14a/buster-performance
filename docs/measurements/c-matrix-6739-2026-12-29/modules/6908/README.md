# Variable-size fields after T2

[Change](https://github.com/buster14a/buster/commit/0ed051c73083b7c98ea3e11de31dc15706986f96)
· [Issue](https://github.com/buster14a/buster/issues/6908)
· [Earlier statement hooks](../6875/README.md)
· [Earlier floating environment hook](../6892/README.md).

[#6694](https://github.com/buster14a/buster/pull/6694) removed the last
five matching fields from WfEngine. The ownership selector
`WfEngine.vm_*` had no matches. The neighboring sizeof_vla, cleanup and
tag_undo selectors remain. The module checker and all its tests are
unchanged. DeepSeek Flash job `261229-094217-245c` supplied the
single-token deletion.

| Source and table | Findings |
| --- | ---: |
| [714e26d18 exact](714e26d18-exact.log) | 8 |
| [714e26d18 with #6883 and #6894](714e26d18-combined.log) | 1 |
| [0ed051c73 exact](6908-only.log) | 7, all inherited |
| [0ed051c73 with both earlier fixes](6908-all.log) | 0 |
| [Same, compared against the main table](6908-all-before.log) | 0 |
| [Refreshed selector b42ba9848](b42ba9848-exact.log) | 8 |
| [Selector and all three fixes c79797ab1](6908-selector.log) | 0 |
| [Integrated comparison against the main table](6908-selector-before.log) | 0 |

All [306 self-tests](6908-self.log) pass. The integrated selector
[c79797ab1](https://github.com/buster14a/buster/commit/c79797ab14445e158f1379e29a707ae0b9cd7d08)
differs from [b42ba9848](https://github.com/buster14a/buster/commit/b42ba9848ec26a7eb366af3eaec2702ee474122c)
only in the module table. The `--before` output records the two earlier
hooks with their reasons. The removal adds no hooks.

## Reproduction

Run `build/modules check` at each exact revision. Nonzero exit status
is expected for positive finding counts. With 714e26d18, f0441bb81,
0ed051c73 and c79797ab1 available, run this from 0ed051c73 with OUT
a fresh directory. The combined table comes from the actual integration.

```bash
set -eu
fp=src/buster/tools/ci/modules.txt
git show "714e26d18:$fp" > "$OUT/before"
git show "f0441bb81:$fp" > "$OUT/earlier"
git show "c79797ab1:$fp" > "$OUT/joint"
joined=$(git merge-tree --write-tree HEAD f0441bb81)
git show "$joined:$fp" | cmp - "$OUT/joint"
build/modules --table "$OUT/joint" check
build/modules --table "$OUT/joint" check --before "$OUT/before"
build/modules --self-test src/tests/tools/ci/modules
```

At 714e26d18, check the earlier table with `--table "$OUT/earlier"`
and compare with `--before "$OUT/before"`. For the last two rows run
the plain and comparison checks on c79797ab1 without any table override.
