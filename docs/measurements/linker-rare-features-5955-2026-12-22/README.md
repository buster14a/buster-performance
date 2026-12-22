# The linker's regression since #4871, recovered (buster#5955, PR buster#5984)

2026-12-22, Ryzen 7 9700X, every run under `exclusive.sh`. The harness, the inputs and the ten-input method are those of
[linker-matrix-5842-2026-12-22](../linker-matrix-5842-2026-12-22/README.md). Every timed link exited 0.

- [final.md](final.md): main `cbd9490c4` against the PR's `e4c7461a`, with #4871's build, bald and wild; ten inputs, two
  holds each (`results/time4`). On default lanes the PR takes 0.44 to 0.92 of main's time on the five large inputs,
  0.84 over all ten. It is still 1.11 of #4871's build (geometric means).
- [gate.md](gate.md): the four small inputs whose upper bound was over +1% there, main `cbd9490c4` against `f1f314d3`, both
  linked at four 16-byte offsets, 700 rounds (`results/time5`). Every upper bound is at most 1.008: the 3.8% that
  `final.md` has for SQLite `-O2 -g` is one placement of each build.
- [pads.md](pads.md): the same with an earlier head, `498a8ce8` against main `e80a9a6c3`, for six inputs on one lane and
  default lanes (`results/time3`), before the warning search changed.

`f1f314d3` differs from `e4c7461a` only in what a failed allocation in the warning search does.

The offsets need `objcopy --set-section-alignment .text=16` on the linker's object, and a pad object with both `.text` and
`.rodata`: padding that shifts the segment's start instead moves every function by one multiple of 64 bytes.

`results/perf2` and `results/perf3` have the profiles and `--time` reports behind what is left: on the RAD Debugger's link,
0.27 ms of `resolve.load`, where the shared libraries' references are checked against each other, which #4871's build
didn't do.

Built in a cloud container with clang 23.1.8 for `znver5`; SHA-256s in `results/bin*.sha256`.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnvoWbXHPfhHiGrrCn4)
Model: Anthropic / claude-opus-5-6
