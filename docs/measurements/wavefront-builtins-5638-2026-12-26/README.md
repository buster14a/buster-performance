# Overflow and bit builtins ([buster#5638](https://github.com/buster14a/buster/issues/5638)), Ryzen 7 9700X, 26 December 2026

Both drivers against their merge base with `wf_bench --sweep` (eight placements, `sqlite3` and `shell`), for the pull request that adds
`__builtin_{add,sub,mul}_overflow`, `ffs`, `parity`, `clzl` and `ctzl`.

| Driver | Head | Base | Slowest placement | Means |
| --- | --- | --- | ---: | --- |
| `buster-wf-cc` | `e0842f96a` | `ba27ff747` | 1.0083 | 1.0018, 1.0011 |
| `buster-wf-opt -O2` | `5ceedac41` | `64f3782a4` | 1.0039 | 0.9994, 1.0003 |

Within the 1% gate. `cc/` and `opt/` have the manifests, the raw samples and the tables. The optimizer's sweep has a later base because two of
the eight pads put `wf_warp_inactive_if` at one page offset at `ba27ff747`, which the tool refuses. The head after them changes `wf_gates` only.
