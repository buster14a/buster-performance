# Prototype lookup after the parameter declaration change

[Issue #6923](https://github.com/buster14a/buster/issues/6923)
· [Table change](https://github.com/buster14a/buster/commit/aa0d1fdd9e2b34e6f1afc257a6505bd4ed6fe8d2)
· [Statement hooks](../6875/README.md)
· [Floating environment](../6892/README.md)
· [T2 fields](../6908/README.md)

After [#6866](https://github.com/buster14a/buster/pull/6866), the checker
attributes the access to `WfEngine.lazy_proto_count` at engine.h line
4773 to engine. The field belongs to lower. The two inline accessors
are defined in that shared header and used only from lower.c and
lower_decl_phrase.c. The new table places their exact names with
WfLazyProto. No field moves, new hooks, checker edits or executable changes.

DeepSeek Flash job `261229-120219-d7fe` prepared the one-line table
change. The coordinator checked the call sites, the parent and joint
tables and the unchanged [307 self-tests](6923-self.log).

| Source | Table | Cross-module uses | Findings |
| --- | --- | ---: | ---: |
| 0c6c3389b | [Original](0c6c3389b-exact.log) | 19,066 | 9 |
| 0c6c3389b | [#6883, #6894, #6909](0c6c3389b-triplet.log) | 19,066 | 1 |
| aa0d1fdd9 | [Only this change](6923-only.log) | 19,063 | 8 |
| aa0d1fdd9 | [All four](6923-all.log) | 19,063 | 0 |
| aa0d1fdd9 | [All four against the original](6923-all-before.log) | 19,063 | 0 |

All rows cover the same compiler sources, 79 modules and 10 programs.
The existing checker reports the earlier statement and floating-environment hooks during
comparison. The standalone eight remain open until the three earlier
table changes land.

## Reproduction

Build the module checker as documented in the project on 0c6c3389b.
Run the plain check on the parent and the head, keeping nonzero
statuses with positive findings. At aa0d1fdd9, use a fresh OUT and
the published [three-change integration](https://github.com/buster14a/buster/commit/6ffe9d8d0e1119d35a9a47b7423d6c7bd08dac53).

```bash
set -eu
fp=src/buster/tools/ci/modules.txt
git show "0c6c3389b:$fp" > "$OUT/before"
git show "6ffe9d8d0:$fp" > "$OUT/three"
tree=$(git merge-tree --write-tree HEAD 6ffe9d8d0)
test "$tree" = d5ef8014bef2abd57d57df786eeeceba23bfb509
git show "$tree:$fp" > "$OUT/all"
git grep -n -w -e wf_protos_known -e wf_proto_is_known -- src/buster/compiler
build/modules --self-test src/tests/tools/ci/modules
build/modules --table "$OUT/all" check
build/modules --table "$OUT/all" check --before "$OUT/before"
```

On the parent, run `build/modules --table "$OUT/three" check --before "$fp"`.
Only the table is drawn from the integration in this comparison.
