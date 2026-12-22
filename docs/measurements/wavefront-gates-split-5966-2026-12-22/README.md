# Splitting the Wavefront gates' hosted item (buster#5966, PR #5985)

Base `30dc4588f`; change `ab9d7b1a7`. 4-CPU cloud container (Intel Xeon 2.30 GHz), clang 23.1.8, one run each.

| Run | gates |
| --- | ---: |
| one item, base | 192.8 s |
| `w1` (`--except opt,san`) | 114.8 s |
| `w2` (`--only build,opt,san`) | 68.5 s |

Hosted, run [51019006971](https://github.com/buster14a/buster/actions/runs/51019006971) on `bed81683` (EPYC 9V45 for both items): `w1` 93.6 s,
`w2` 63.0 s, required check at 249 s. The 79 passing pull request runs of 22 December from 04:00 UTC before it had medians of 129 s
for the gate step and 296 s for the required check.

- `profile.tsv`: the base's full run, each process's start, end and CPU seconds (`wait4`), read by `profile-summary.py`.
- `w1.log`, `w2.log`: the two halves' output.
- `instr.py`, `cmp.sh`: log every command a full run spawns, arguments and environment. Base and change gave the same
  1,138 lines, both lists sorted the same multiset; unsorted SHA-256: base `289844fb94330675`, change `5353567b67d7fbf2`.
- `fork-fault.c`: an `LD_PRELOAD` that fails the `FAIL_FORK`th `fork` of `wf_gates`. Set it with `env` directly on the
  runner: it unsets itself for children, `timeout` included.
