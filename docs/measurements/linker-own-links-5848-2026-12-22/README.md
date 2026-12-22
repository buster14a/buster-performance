# buster's own links and the small linker options: probe and cost (buster#5848, 2026-12-22)

PRs buster14a/buster#5870, #5904, #5905 and #5906 (which contains #5907).

## Probe

The probe of [linker-comparison-2026-12-06](../linker-comparison-2026-12-06), run on `main` after #5906 (`cb7c99d9`): buster links **40** of the 46
cases LLD links, 33 before (`bff26432`). Left: `--icf=all`, `--gdb-index`, `--compress-debug-sections=zlib` and `=zstd`, ThinLTO, `-m32`
([probe.tsv](results/probe.tsv)).

## Cost to ordinary links

Host: `benchpress`, Ryzen 7 9700X, under `exclusive.sh`. Release `buster-ld`, `BUSTER_HOST_ARCH=znver5`, Clang and lld 23.1.4, built in an Ubuntu 24.04
container. `g0` is `main` at `c1090073`, `g1` is #5906 at `f4edb69b`, which has it merged. Ten inputs of buster#4273's matrix, 8 or 16 fresh copies of each build, shuffled
rounds (`scripts/linkbench.c`, `fg.sh`), output on tmpfs and warm.

- [final.md](results/final.md): the binaries as built. All outputs are the same bytes ([final-same-bytes.txt](results/final-same-bytes.txt)).
- [final-four-placements.md](results/final-four-placements.md): both with their code shifted by 0, 16, 32 and 48 bytes (`fs.sh`).

19 of the 20 rows are faster than `main` or within 1% in both. `buster self` on the default lanes reads +1.03% and +1.74% there, +0.3% ± 0.5 in
[the phases](results/phases-buster-self.txt), none of which stands out, and +0.42% ± 0.5 as whole processes ([outer-buster-self.md](results/outer-buster-self.md)):
about +0.7% ± 0.3 weighted.

## What was found on the way

| Cost | Cause | Fix |
| --- | --- | --- |
| hello PIE, one lane, +1.0% | `foreign_place`, 21 KB, inlined into `foreign_driver_link` | `3ffa6622`, noinline |
| `synth_o`, 8 lanes, +1.2 to 1.4% | the `--start-lib` case in `foreign_synthesize_index`, inlined into `foreign_lane_main`: symbols, exchange and resolve 10 to 17% slower ([start-lib-phases.txt](results/start-lib-phases.txt)) | `5dec317f`, noinline |
| `synth_o`, 8 lanes, +1.7% | placement of `foreign_link_symver_scan`, 4.07 or 4.33 ms by its offset in a line, in `main` too ([phases-by-shift.txt](results/phases-by-shift.txt)) | #5984 skips the scan |
| small links, +5 µs | five more page faults: new code between the functions a small link runs | `f4edb69b`, a symbol order for `buster-ld`: 15 faults fewer |

## Limits

- `stack-heads.md` compares hand-linked binaries (`-march=znver5`), not the product's.
- `f8878af1-against-main.md` and `order-prototype.md` are Release builds linked by the container's `ld.lld`, which the build doesn't take for lld, so without its `-O0`.
- The table scripts name the two builds by their file names; the raw rounds aren't kept, `queue18.sh` and `queue19.sh` make them.
