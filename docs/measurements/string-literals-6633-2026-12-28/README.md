# String literals and block externs (buster#6633), 28 December 2026

One sweep of each driver on the Ryzen 7 9700X with `wf_bench --sweep`, for
[buster#6633](https://github.com/buster14a/buster/pull/6633) (#6167, #5917, #6154). **Both are within the 1% gate.**

| driver | corpora | means | slowest placement |
| --- | --- | --- | --- |
| `buster-cc` | sqlite3, shell, lua33 | 1.0006 to 1.0019 | 1.0052 |
| `buster-opt -O2` | sqlite3, shell | 0.9997, 1.0016 | 1.0043 |

`buster-cc/` and `buster-opt/` have each sweep's `report.md` (the tables and the hashes of the programs), `manifest`,
`revisions` and `raw.tar.xz` (the raw results).

## What was compared

| | base | head |
| --- | --- | --- |
| `buster-cc` | `ae2a72ab9` | `59dc099d9`: `e15088107` and `shim.diff` |
| `buster-opt` | `ae2a72ab9` | `e15088107` |

`shim.diff` puts 64 bytes before the head's text at pad 1584 only. Without it, that placement had the same page offset as
pad 0, and `wf_bench` refuses such a set. The shim was never pushed; the base has none.

## Why it counts for the head that merges

The pull request's final head is `0176863cf`: `e15088107`, two merges of `main` (up to `56ac2836f`) and a test. The lines
that the pull request adds to and removes from `src/buster/compiler` are the same 277 at both heads. Each of these prints
`6d8e833daa894b2ebe1edf58c2e37c63239e3259361666a453c33bb3b71e1014`:

```sh
changed() { git diff -U0 $1 $2 -- src/buster/compiler | grep '^[-+]' | grep -v '^+++ \|^--- ' | sha256sum; }
changed ae2a72ab9 e15088107
changed 56ac2836f 0176863cf
```

What `main` brought in between is other pull requests' work and wasn't timed again here.
