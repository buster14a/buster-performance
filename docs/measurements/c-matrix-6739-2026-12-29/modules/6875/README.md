# Statement walk and discarded expression values

[Change](https://github.com/buster14a/buster/commit/2b35bf747dc9fab6f9b336c103041deb9b89980c)
· [Parent and earlier checks](../README.md)
· [Selector integration](https://github.com/buster14a/buster/commit/0bbee437848108b0f3b250adde99035ecbfb3c15).

The shared statement walk invokes B1's discard helper to preserve required
reads of an expression whose result is discarded. The table now names this
exact helper for buster-opt and wf_opt_b1_test, with its own reason. It drops
the previous inline and two direct field accesses that disappeared in #6852.
No compiler or checker logic changed.

| Check | Result |
| --- | --- |
| [Parent](../5752ce0ab.log) | Four problems |
| [First comparison](6875-without-reason.log) | The checker rejects the new hook without its own reason |
| [Final comparison](6875-exact.log) | Zero problems, new reason recorded |
| [Final plain check](6875-check.log) | 80 modules, 10 programs, 19,774 uses, zero problems |
| [Checker self-tests](6875-self.log) | 306 cases, zero failures |
| [Selector alone](0bbee4378-exact.log) | The four parent problems remain |
| [Combined table](0bbee4378-combined.log) | 19,795 uses, zero problems |

The comparison with the selector is separate. Its table is byte identical
to the parent and the table of the clean local merge matches the corrected
table byte for byte. The selector still needs integration on main.

## Reproduction

Use fresh clean trees for each revision. Build the module checker as in the
[earlier verification](https://github.com/buster14a/buster-performance/tree/33ace45b54/docs/measurements/c-compat-6739-2026-12-29/gates/6855).
Set OUT to a writable temporary directory and run from the corrected tree.

```bash
set -eu
fp=src/buster/tools/ci/modules.txt
git show 5752ce0ab:"$fp" > "$OUT/before"
cp "$fp" "$OUT/corrected"
build/modules --self-test src/tests/tools/ci/modules
build/modules check --before "$OUT/before"
build/modules check
```

In a separate checkout at 0bbee4378, use the same OUT.

```bash
set -eu
fp=src/buster/tools/ci/modules.txt
cmp "$OUT/before" "$fp"
git show "$(git merge-tree --write-tree HEAD 2b35bf747):$fp" | cmp - "$OUT/corrected"
rc=0
build/modules check || rc=$?
test "$rc" = 1
build/modules --table "$OUT/corrected" check --before "$fp"
```
