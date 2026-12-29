# Type ownership of the lazy structure accessor

[One-name change](https://github.com/buster14a/buster/commit/e72af4a1b76c678a6599fedde9be7b8aad588d56) ·
[Self-test log](self.log) · [Parent-table verification](after.log)

The accessor `wf_si_is_lazy` in the shared header reads a type-owned
field and mask. Both reported uses disappear when the accessor belongs
to the type module. The correction moves no executable code. There
is no change to checking logic, module order, circles, hooks or limits.
The comparison with the parent table gives zero problems in 80 modules
and 10 programs. All 306 module self-tests pass.

| Checked revision | Original table | Table with accessor |
| --- | --- | --- |
| main `a37a2cb1e` | [2](a37a2cb1e-original.log) | [0](a37a2cb1e-trial.log) |
| #6798 `78f35d07d` | [2](78f35d07d-original.log) | [0](78f35d07d-trial.log) |
| #6799 `ad6fa6382` | [2](ad6fa6382-original.log) | [0](ad6fa6382-trial.log) |

Use the [module checker build instructions](https://github.com/buster14a/buster/blob/e72af4a1b7/docs/modules.md#the-check)
with Clang and libclang 23.1.4. In a checkout at the one-name correction
set OUT to a fresh absolute directory. Use a separate source export of
each named tree as the working directory for its comparison.

```bash
set -euo pipefail
file=src/buster/tools/ci/modules.txt
git show e72af4a1b^:"$file" > "$OUT/before"
git show e72af4a1b:"$file" > "$OUT/after"
checker=$PWD/build/modules
"$checker" --self-test src/tests/tools/ci/modules
"$checker" check --before "$OUT/before"
for rev in a37a2cb1e 78f35d07d ad6fa6382; do
    mkdir "$OUT/$rev"
    git archive "$rev" | tar xf - -C "$OUT/$rev"
    (
        cd "$OUT/$rev"
        cmp "$file" "$OUT/before"
        rc=0
        "$checker" check --before "$file" || rc=$?
        test "$rc" = 1
        "$checker" --table "$OUT/after" check --before "$file"
    )
done
```
