# Floating environment across the module boundary

[Change](https://github.com/buster14a/buster/commit/36968f7399bf1c39d22ee853281618412f788723)
· [Statement expression fix](../6875/README.md)
· [Issue](https://github.com/buster14a/buster/issues/6892).

The unmodified checker reports four findings immediately before
[#6829](https://github.com/buster14a/buster/pull/6829)
and seven after. In `lower_always_inline.c`, deferred replay copies
`WfOptFnDesc.fenv_access` at line 120, sets the callee state at 1051 and
restores the saved state at 1118. The STDC pragma recognizer moved to
pp and its tag belongs to the shared engine. The pp hook for optimizer
macros remains. Only the exact table and its explanatory text change.

| Table and source | Module problems |
| --- | ---: |
| [e51cb95e3](e51cb95e3.log) | 4 |
| [09699f4fc](09699f4fc.log) | 7 |
| [7bceb3c6e](7bceb3c6e.log) | 7 |
| [36968f739](6892-only.log) | 4, all #6875 |
| [With #6883](6892-joined.log) | 0 |
| [With #6883, compared to the #6883 table](6892-before.log) | 0 |

All [306 self-tests](6892-self.log) pass. This does not resolve the four
independent #6875 findings in the standalone checkout. Recheck the exact
integrated source before qualification. The initial table edit came from
DeepSeek Flash job `261229-085057-7954`.

## Reproduction

Run `build/modules check` at each listed revision. A nonzero status is
expected if the listed count is positive. For the last two rows, at
36968f739 with #6883 available locally and OUT a fresh directory, use

```bash
set -eu
fp=src/buster/tools/ci/modules.txt
git show "2b35bf747:$fp" > "$OUT/before"
joined=$(git merge-tree --write-tree HEAD 2b35bf747)
git show "$joined:$fp" > "$OUT/combined"
build/modules --table "$OUT/combined" check
build/modules --table "$OUT/combined" check --before "$OUT/before"
build/modules --self-test src/tests/tools/ci/modules
```
