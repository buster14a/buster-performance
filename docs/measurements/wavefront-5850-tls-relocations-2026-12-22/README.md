# Wavefront: relocations against .tdata (buster#5850, PR #5918)

What the default compile path pays for the separate relocation table of thread-local objects.

- **Base:** buster `fc7aeebe5` (`main`). **Head:** buster `0820c5a3` (that `main` merged into the PR's branch).
- **Host:** Ryzen 7 9700X (benchpress), 2026-12-22, CPU 2, one `exclusive.sh` hold.
- **Method:** `run.sh`: after one uncounted run per arm, 25 pairs per input, the order alternating, a fresh process each,
  under `perf stat`. Objects go to `/dev/shm`. Base's and head's objects are identical.
- **Inputs:** `sqlite3.c`, and Lua 5.4.8's 33 units in one process (`inputs.sha256`).
- **Build:** Ubuntu clang 23.1.8 in a cloud container, with the `buster-wf-cc` line of buster's
  `docs/commands/wavefront.md`.

Medians (`samples.txt` holds every run: arm, input, event, count):

| Input | Event | Base | Head | Change |
| --- | --- | ---: | ---: | ---: |
| sqlite3.c | instructions:u | 104,003,892 | 104,004,745 | +0.001% |
| sqlite3.c | cycles:u | 46,872,630 | 46,892,135 | +0.042% |
| sqlite3.c | cycles | 50,726,165 | 50,838,512 | +0.221% |
| Lua | instructions:u | 93,585,612 | 93,588,205 | +0.003% |
| Lua | cycles:u | 38,831,533 | 38,811,240 | -0.052% |
| Lua | cycles | 43,808,764 | 43,698,597 | -0.251% |

Each arm is one link and one copy, so code placement alone could account for cycle changes of this size. The instruction
counts are the result to rely on.

## Again after #5889 (label differences) was merged

Head `c0c5a66a3` against base `9246f3133` (the `main` it merges): same script, inputs, build line and pairs, one hold.
Objects are identical. `samples-c0c5a66a.txt`, `binaries-c0c5a66a.sha256`.

| Input | Event | Base | Head | Change |
| --- | --- | ---: | ---: | ---: |
| sqlite3.c | instructions:u | 104,068,533 | 104,068,535 | +0.000% |
| sqlite3.c | cycles:u | 46,577,394 | 46,566,245 | -0.024% |
| sqlite3.c | cycles | 50,418,628 | 50,315,916 | -0.204% |
| Lua | instructions:u | 93,748,355 | 93,749,752 | +0.001% |
| Lua | cycles:u | 38,706,839 | 38,685,485 | -0.055% |
| Lua | cycles | 43,581,908 | 43,550,486 | -0.072% |
