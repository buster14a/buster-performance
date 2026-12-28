# CPU study handoff, 28 December 2026

The study paused by request after the first deliverable of
[step 4](https://github.com/buster14a/buster/issues/6434). The
[fast-mode rules](spec/code.md) are written. No L0 compiler has been
implemented or timed. The comparison with C, including the 10× question,
is open. The 13.19–13.28 cycles/token measured in [step 3](text)
cover only scanning and interning. The [window experiment](window-question)
counts instructions on prepared expressions.

## Reconstruct the starting point

1. Read the [tracker](https://github.com/buster14a/buster/issues/6430),
   its comments, the step issues and the [design](https://github.com/buster14a/buster/blob/e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f/docs/buster-language.md).
   When work resumes, claim #6434 with a plan before implementing it.
   Keep prototypes and evidence here. Post each result on its issue and
   the tracker before claiming the next step.
2. Follow [programs](programs#reproduce) from this record directory.
   The buster checkout needs corpus revision
   `affc7f112399a250a55beb29fded102f6749fa0c` in its history and
   control revision `e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f` checked out.
   Regenerate outside Git. Compare with [inputs.lock](programs/results/inputs.lock)
   before using any input. The two clean generations both gave SHA-256
   `815009fd513bdd44f88de88b386eed980ec96c999a0309dbe11baa1ae71321ec`.
3. Use this checkout's [scan.c](text/scan.c), the selected scan6 with SHA-256
   `8c180e435646fae1aaa0f0e8c08fead54b506d798c7913b3223f58cbac7e892f`.
   Earlier comparison directories may contain other scanners. Run
   [the text checks](text#reproduction). `bash text/record.sh "$scratch/recompute"`
   reproduces both summary tables from the committed samples without a
   new timing run. No private working directory is needed for recovery.

## First implementation and checks

* Start with a closed function through the actual wavefront back end.
  At the control revision see `src/buster/app/cxx.c` for including
  `buster/compiler/unit.c`. Under `src/buster/compiler/`, see `engine.h`
  for micro-ops, `lower.c` for the prologue and epilogue templates and
  `encode.c` for `wf_flush_and_patch_tile`. Keep function label ranges
  and symbol fixups consistent with the unwind writer. Check a caller,
  the object, the standalone executable and execution from memory.
* Use [text.h](text/text.h) in each compiler. Keep input bytes alive
  while the name table references them. Charge each arm for its own
  binding and local dictionaries. Index signatures, stream one statement
  at a time in the scalar arm and retain unpublished function output
  for error recovery and effect propagation. The other arms need to
  reach typed operands independently and emit identical objects.
* After [verify.sh](programs/verify.sh), the generated directory has
  `all/list` and `all/NNN.bbb`. For each module link the observing
  object with `tmp/NNN.driver.o` using `clang -no-pie`. Run with argument
  `16` and compare stdout with `tmp/NNN.ref`. See [the grammar](spec/grammar.md#step-2-executable-profile)
  for `l0_fail` ordinals and `l0_tick` fuel. Link the ordinary object
  with the same driver, run with `16 normal` reading `tmp/NNN.ref`
  and compare with `tmp/NNN.normal`. Audit with `./object FILE.o all/NNN.ids`.
  Reuse the `edges` and `sanity` drivers with arguments `edges` and `1`.
* Add the separate #6434 tests for rules outside that profile. Include
  omitted `mut` in all three variants, ordered claims, skipped and failing
  lanes, reductions and last values at widths 1, 4, 16 and 64, target
  selection, invalid programs, recovery and planted faults. Record spills,
  stage timings and remaining estimates before moving on.

## Remaining comparison

Use the locked 9700X and [control build](control/build.sh). Use
[hold.sh](control/hold.sh) per bounded build or complete interleaved run.
Keep fresh processes and pads 0, 1056, 2112 and 3168. Preserve receipts.

* [Step 5](https://github.com/buster14a/buster/issues/6435#issuecomment-8089533339)
  starts with nearest-weaker search versus mask folding. Count instructions
  before cycles, including packing, all three banks, binding, inference
  and type checks across the 64, 128 and 256 entry groups. The limits
  are 20 instructions and 12 cycles per body token. Check byte parity
  and diagnostic locations against the scalar compiler.
* [Step 6](https://github.com/buster14a/buster/issues/6436) adds tiled SoA.
  Interleave all three and the C controls with an A/A arm on identical
  function lists. Report whole-process time to objects, including kernel
  work. Divide the faster total of original and plain C by the best
  Buster total. Report the 2× gate and the separate 10× test. Show
  checked C, the 940-function native subset, categories, headers and
  executable comparisons separately. Much of the full corpus preserves
  structure only. It cannot establish original program runtime equivalence.
* [Step 7](https://github.com/buster14a/buster/issues/6437) tests the two
  lexer targets, real kernels and code size. Show David the three column
  spellings for a decision. [Step 8](https://github.com/buster14a/buster/issues/6438)
  checks deterministic scaling and claim costs, then reports on the
  tracker and here. The design update gets its own buster PR. Stop
  before any GPU work.
