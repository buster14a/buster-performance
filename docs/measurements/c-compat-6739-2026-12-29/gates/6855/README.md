# Module ownership of macro validation

[Issue #6855](https://github.com/buster14a/buster/issues/6855) ·
[Commit d2502e987](https://github.com/buster14a/buster/commit/d2502e9871ea276222ff5db608af0d9eae5d0c16) ·
[306 self-tests](6855-self.log).

| Source | Ownership table | Problems |
| --- | --- | ---: |
| Before #6795 at ac38143ea | unchanged | [2](ac38143ea-full.log) |
| Main 03f38a67a | unchanged | [4](03f38a67a-full.log) |
| d2502e987 | assign three macro helpers to pp | [2](6855-exact.log) |
| d2502e987 | with #6821 | [0](6855-both.log) |
| #6831 integration 616d11911 | unchanged | [4](616d11911-original.log) |
| #6831 integration 616d11911 | only #6821 | [2](616d11911-trial.log) |
| #6831 integration 616d11911 | both ownership edits | [0](616d11911-both.log) |

The two remaining findings on d2502e987 are the inherited lazy-struct
accessor references tracked by [#6818](../6818/README.md).
`wf_pp_va_args_check_cold` checks the placement of the variadic parameter.
`wf_pp_redef_raw_same_cold` compares the two macro definitions and calls
`wf_pp_redef_tok_over_cold` on each token. All three live in lex.c with
the existing preprocessor parameter and replacement-list validators.
The correction adds only these exact names to the existing pp ownership
row. No change to checker behavior, module order, ties, hooks or generated
code. The combined comparison cannot qualify either standalone head.

## Reproduction

Use the [module checker build](https://github.com/buster14a/buster/blob/d2502e987/docs/modules.md#the-check)
with Clang and libclang 23.1.4 from the Buster repository. Set OUT to
a fresh absolute directory. Use Bash. The two comparisons with a combined
table use Git's clean table merge, without changing either candidate.

```bash
set -euo pipefail
checker="$PWD/build/modules"
fp=src/buster/tools/ci/modules.txt
"$checker" --self-test src/tests/tools/ci/modules
git show "03f38a67a:$fp" > "$OUT/before"
git show "$(git merge-tree --write-tree d2502e987 e72af4a1b):$fp" > "$OUT/both"
git show "$(git merge-tree --write-tree 616d11911 e72af4a1b):$fp" > "$OUT/type"
for rev in ac38143ea 03f38a67a d2502e987 616d11911; do
    mkdir "$OUT/$rev"
    git archive "$rev" | tar xf - -C "$OUT/$rev"
    (
        cd "$OUT/$rev"
        rc=0
        if [[ $rev == d2502e987 ]]; then
            "$checker" check --before "$OUT/before" || rc=$?
        else
            "$checker" check || rc=$?
        fi
        test "$rc" = 1
        if [[ $rev == 616d11911 ]]; then
            rc=0
            "$checker" --table "$OUT/type" check --before "$fp" || rc=$?
            test "$rc" = 1
        fi
        if [[ $rev == d2502e987 || $rev == 616d11911 ]]; then
            "$checker" --table "$OUT/both" check --before "$OUT/before"
        fi
    )
done
```
