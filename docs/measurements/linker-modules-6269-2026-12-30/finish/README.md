# Finishing buster#7014

What is left of Mod 4b is the build times, the receipt and the merge. [The handoff comment](https://github.com/buster14a/buster/pull/7014) has the steps in
order. These two scripts do what the guides describe, and need nothing of the session that wrote them.

| Script | Does |
| --- | --- |
| `redo.sh TREE BASE` | Puts the pull request on a newer `main` that has changed the linker: the tool's move anew, and the handwork behind it by a three-way merge. 3 s |
| `reports.sh TREE BASE RECORD WORK INPUTS [PART...]` | Every report of [the receipt](https://github.com/buster14a/buster/blob/main/docs/commands/receipt.md) but the build times, then `make` and `check`. About 10 minutes on 4 CPUs |

**Tried on December 31** with `main` at `121f20e2c`. `redo.sh` gave the same tree as `git merge` (`5c1552788`). `reports.sh` gave `trial-2026-12-31.txt`: the same code in
five programs, 33 hot functions where they were, 30 linked files, 38 C++ results and 16 of the corpora the same. 124 of 131 results are there, and the seven missing ones are the build
times. That trial is no evidence for the merge, which has another `main`.

**`receipt check` can't pass yet,** whatever the change: [buster#7198](https://github.com/buster14a/buster/issues/7198). `same-code` and `wf_gates` build other files of the same drivers since buster#6997.
