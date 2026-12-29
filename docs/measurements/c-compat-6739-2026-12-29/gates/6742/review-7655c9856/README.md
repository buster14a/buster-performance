# Floating comparison verification after integration

[Commit 7655c9856](https://github.com/buster14a/buster/commit/7655c9856cdea3bfc8ce666679d8cd8fbed4b75e)
· [16 gates](wf_gates.log) · [Artifact hashes](binary-sha256.txt)
· [Change summary](delta.txt) · [Prior review controls](../review-164e4e38a).

The [original gate procedure](../README.md) passed for this exact revision.
The two diagnostic rows files compare equal after sorting, including duplicates.
Only the row order and fixture documentation changed. Both gate-built drivers
are byte-identical to their counterparts at 164e4e38a. The same holds for
all 16 driver hashes in each of the cc and opt placement manifests.
The old performance receipts remain specific to 164e4e38a.

To verify from the compiler repository with both checkouts rebuilt, set NEW
and OLD to the directories with the driver binaries for 7655c9856 and
164e4e38a respectively, then use Bash.

```bash
set -euo pipefail
git diff --stat 164e4e38a 7655c9856
for x in buster-cc buster-opt; do cmp "$OLD/$x" "$NEW/$x"; done
f=src/samples/compiler/diag/errors.txt
git show "164e4e38a:$f" | LC_ALL=C sort | cmp - <(git show "7655c9856:$f" | LC_ALL=C sort)
```
