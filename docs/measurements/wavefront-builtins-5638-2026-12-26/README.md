# Overflow and bit builtins ([buster#5638](https://github.com/buster14a/buster/issues/5638)), Ryzen 7 9700X, 26 December 2026

Both drivers against their merge base with `wf_bench --sweep` (eight placements, `sqlite3` and `shell`), for the pull request that adds
`__builtin_{add,sub,mul}_overflow`, `ffs`, `parity`, `clzl` and `ctzl`.

| Driver | Head | Base | Slowest placement | Means (sqlite3, shell) |
| --- | --- | --- | ---: | --- |
| `buster-wf-cc` | `f298b6fef` | `64f3782a4` | 1.0099 | 1.0004, 1.0005 |
| `buster-wf-opt -O2` | `f298b6fef` | `64f3782a4` | 1.0053 | 1.0005, 1.0010 |

Within the 1% gate. `cc/` and `opt/` have the manifests, the raw samples and the tables. The head after them changes a test only. In the
slowest cell, sqlite3 at pad 0, main's own copies spread by 4.51% over the sweep.

`first/` has the sweeps of an earlier state of the pull request, before a review's changes to the overflow builtins' destination: `e0842f96a`
over `ba27ff747` (slowest 1.0083) and `5ceedac41` over `64f3782a4` (1.0039).
