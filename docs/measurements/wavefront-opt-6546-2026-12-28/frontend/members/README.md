# Late record completion as a negative control

The [measurement](../README.md) uses `e1ac7d45c` without this change. If B1 has already taken its first snapshot when an inner record becomes complete, a later read can lose its volatile flag. The [earlier object comparison](../../merged/final/members/README.md) isolates this pre-existing bug. [#6940](https://github.com/buster14a/buster/pull/6940) and [#7005](https://github.com/buster14a/buster/pull/7005) addressed member qualifiers. The [main checks](../main/members.tsv) now cover all 16 combinations of completion order, alias mode, optimization and tile size.

[control.patch](control.patch) adapts the earlier experiment to the final prototype. It is an isolated test fixture. [check.sh](check.sh) builds the same assertions against two different source trees. On the unmodified prototype the [negative run](negative.log) reports twelve failures, including the late member. With the [control tree](tree.txt), [the test](head.log) passes its expectations and still lists six known wrong cases. The control did not undergo a new full corpus comparison and is outside all performance figures.

With the [local source](../../sources/README.md) available, run the following from the record root.

```bash
tmp=$(mktemp -d)
bash frontend/members/check.sh "$REPO" "$tmp/members" > "$tmp/members.log"
cmp "$tmp/members.log" frontend/members/replay.log
```

The [capture test](capture.log), [operation families](op-fam.log) and [module check](modules.txt) give the additional local checks on this control.
