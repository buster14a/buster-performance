# buster-ld: FDEs that ld.lld -r orphans (buster#5987, PR buster#5998)

2026-12-22, Ryzen 7 9700X, every run under `exclusive.sh`. main `16318df` against the PR's `fec4580e`, both built for `znver5` with
CI's clang 23.1.4 in a cloud container and linked at four 16-byte offsets of `.text` and `.rodata`. Rounds of the eight
binaries, shuffled. Every link exited 0, and both builds' outputs were the same bytes.

- [gate.md](gate.md): four inputs, one lane and default lanes. [default-lanes.md](default-lanes.md): the synthetic inputs on
  default lanes over three holds.
- `buster_self` on one lane read 1.013 there, from `main` at two offsets. Each binary wrote a tmpfs file of its own, whose pages
  keep their places for a hold; user cycles were level. With one output file for all eight ([shared.txt](shared.txt), two
  holds), it is 0.9997 [0.9995, 1.0000].
- An earlier head looked through every `.eh_frame`'s relocations before the conversion. That took 0.08 ms of `synth_o`'s 17 ms on
  default lanes, all in `convert.sections`, and the wall time read 1.0090 [1.0046, 1.0147] over 1,271 rounds. The PR's head
  looks only when an import met an `R_X86_64_NONE`.

`results/final/count` has `perf stat`'s user instructions, cycles and mispredicts, and `buster_self`'s `--time` phases. The
sections phase has two modes 3 ms apart in both builds: the link before leaves its memory to a helper on the same CPU.
The scripts expect `xz -d` of the `.tsv.xz` files. The inputs are linker-comparison-2026-12-06's generators' and #4273's.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnswXxXE4qDhYKzuA6A)
Model: Anthropic / claude-opus-5-6
