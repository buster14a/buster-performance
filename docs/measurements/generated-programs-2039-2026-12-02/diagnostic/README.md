# Functional capture and replay

The producer was pinned at `72f97e966723f5ef22318144344dee9619e603a3`.
The [consumer revision](https://github.com/buster14a/buster/commit/f66d757d1f8471a6cc9ef966381a1ff91137c249)
replayed both datasets. The Buster binary came from the
[plain vector product of run 46926665662](https://github.com/buster14a/buster/actions/runs/46926665662/artifacts/15632356986)
at revision `7d7620708c8d1553f5a73e8bb85c86c091609029`. The product
manifest and extracted binary both give SHA-256
`d74061e91b301439512a0caceed731391dd727a8802928b7d10990e69d08a833`.
The diagnostic executor was an AMD EPYC cloud machine with Clang 22.1.8.

- **Targeted control** used that Buster binary on both sides and forced
  `--helper-forms=atomic-access` for the candidate helper workload.
  All five cases passed their independent Clang checks and replayed across
  four relative layouts each. Generated helper calls went from 0 to 2 and
  generated text from 46 to 99 bytes. The reader classified the quality
  change as a regression. The capture took 11.986 seconds.
- **Nightly profile** completed six of seven cases in 32.605 seconds. Lua's
  `ldo.c` completed 27 of 28 requested Tier 1 functions and reported one
  unsupported function and fallback. Lua produced no runtime evidence.
  SQLite produced one verified fixed layout. The portfolio verdict was
  `invalid_incomplete`.

Both captures used `--diagnostic` and are ineligible to qualify a revision.
The elapsed times describe these functional attempts. Benchpress completion
and budget calibration remain outstanding.

Unpack `targeted-capture.tar.zst` and pass `capture/manifest.bmf.json` to
`build/performance/programs report` with the consumer's
`tools/performance/plans/program-quality-v1.json`. The archive retains the
link orders, objects, ELF executables, hashes, semantic outputs and timing
observations. The nightly files retain the portfolio disposition and the
compiler report for the unsupported function.
