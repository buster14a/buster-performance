# Wavefront function typedef dereference (#5598), 2026-12-21

[buster#5598](https://github.com/buster14a/buster/issues/5598): with `typedef int F(int); F* p`, `(*p)(x)`
loaded from the function's code. The fix binds a function typedef to a function type, so `F*` is the direct
function pointer.

- Base: buster `e5323c4bbd6ec59f2962a53df7563e0db8234e18` (main). Head: branch `claude/upbeat-gauss-i2r501`,
  commit `edef65d1e14fe1b3b3559b73adc0ae589bf7d571`.
- Drivers: `buster-wf-cc` built in a cloud container with clang 23.1.8, the guide's flags at `-march=znver5`
  (base SHA-256 `430d8f77d43ab3098b53146574f982cdb2c3874409069c0b77323d044f09a250`, head
  `e8a69f5864f2348413b02f086e14b1a666e361f4cd0e36853c0ba3c0e283773b`).
- [run.sh](run.sh), run on the 9700X under `exclusive.sh`: `sqlite3.o` is byte-identical between base and head,
  and `wf_bench --pair` (21 rounds after warm-up) on the pinned `sqlite3.c` reads head/base **0.9990** after itself
  (8.813 ms against 8.822 ms), 1.0064 after the other arm. [run.log](run.log), [sqlite.raw](sqlite.raw).
- In the container, base and head objects of `sqlite3.c`, `shell.c` and Lua 5.4.8's 34 units are byte-identical,
  and `wf_gates --arch native` passes all nine gates on head.

## At the PR head after merging main

- Base: buster main `2f984f11673aa54055d4bb2e9d4b9d42fbac3691` (built from a separate worktree), head: PR head
  `90c6629b84fb`, which merges that main. Base SHA-256 `a7e8de680cda39e8f3c4816dd97a9ca4926d98059936b5c58645f0b793ae8209`,
  head `922119dbec0173613535fb1d814c5b77c3c60da2b7c9d0e7b1340bbeee406eec`, same flags.
- [head-90c6629/run.sh](head-90c6629/run.sh) on the 9700X under `exclusive.sh`: `sqlite3.o` byte-identical; `wf_bench
  --pair` (21 rounds) head/base **0.9977** after itself (8.805 ms against 8.826 ms), 1.0016 after the other arm.
  [run.log](head-90c6629/run.log), [sqlite.raw](head-90c6629/sqlite.raw).
