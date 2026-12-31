# Finishing buster#7014

These scripts reproduce the move and the local reports described in the [Mod 4b handoff](https://github.com/buster14a/buster/pull/7014#issuecomment-8254529098).
The [record](../README.md) distinguishes the earlier trial from the evidence for the merge.

| Script | Does |
| --- | --- |
| `redo.sh TREE BASE` | Puts the pull request on a newer `main` that has changed the linker: the tool's move anew, and the handwork behind it by a three-way merge. 3 s |
| `reports.sh TREE BASE RECORD WORK INPUTS [PART...]` | Every report of [the receipt](https://github.com/buster14a/buster/blob/main/docs/commands/receipt.md) but the build times, then `make` and `check`. About 10 minutes on 4 CPUs |

**Tried on December 31** with `main` at `121f20e2c`. `redo.sh` gave the same tree as `git merge` (`5c1552788`). `reports.sh` gave `trial-2026-12-31.txt`: the same code in
five programs, 33 hot functions where they were, 30 linked files, 38 C++ results and 16 of the corpora the same. 124 of 131 results are there, and the seven missing ones are the build
times. That trial is no evidence for the merge, which has another `main`.

**Driver identity.** [buster#7198](https://github.com/buster14a/buster/issues/7198) blocked the trial because the driver files built by `wf_gates` differed from those built by `same-code`.
With the fixes in [buster#7202](https://github.com/buster14a/buster/pull/7202) and [buster#7206](https://github.com/buster14a/buster/pull/7206), the `objects` step now passes all four paths from the `hot` step to `wf_gates`.
This lets the receipt check the hashes of both pairs of drivers against `hot.report`.
