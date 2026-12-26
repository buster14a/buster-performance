# Wavefront wide correctness (#6475): checked arithmetic and atomic compound assignments

[Issue #6475](https://github.com/buster14a/buster/issues/6475). Measured head `8039b239980a572f4e408f1ac7a9e529c2f0af4f`, merge base `7b7c81d0a91fcd162c4428dadeed119c34592afe`. The record covers these two correctness slices, not macro capacity or further 64-bit multiplication optimization.

## Correctness

- Checked add/subtract/multiply with a 128-bit operand or destination now compute the exact mathematical value as a sign-extended 256-bit bit pattern. Truncation is tested against the destination's sign/zero extension, not against an intermediate wrapped operand. The regular and optimizing paths have explicit regression fixtures.
- Narrow atomic objects with wider integer or floating operands now use the usual arithmetic conversions within the compare-exchange retry; the RHS is evaluated once and the result is converted back to the object type. Optimizing functions not yet handled natively use the existing correct unoptimized fallback, explicitly reported in the [atomic log](proof/dot-atomic-opt.log).
- The independent checked-arithmetic matrix in [matrix/](matrix/) compared 1,346,400 operations for each driver against the host GCC builtins (signed/unsigned operand and destination combinations, edge values and deterministic random data). `buster-wf-opt --opt-strict` compiled the optimizing operations. Both executions passed. The ordinary and concurrent atomic fixtures passed, including wider integer and floating cases.
- [Default gates](proof/dot-full-gates-v2.log): 13 of 14 passed, including ASan/UBSan, object, C++ and optimized execution checks. The calls gate marks six host GCC 16.2.1 cases unexpectedly right (v3 150; v4 53, 76, 113, 219, 346). [Unmodified base run](proof/dot-base-calls.log) reproduces the same six stale expectations, with identical normalized wf_calls summaries and stale rows. No changes were made to those unrelated expectations. This is not a claim that the full local gate was green.
- [Generator and equivalence](proof/dot-gen-equiv.log) passed. For each driver, 11,935 comparable generator cases (1,937 initializer, 6,000 expression, 3,998 wide) were correct; no wrong, crashed or refused case. The generator's existing noncomparable oracle exclusions remain listed where applicable. 44 stale failure entries for the newly supported cases were removed. Style and single-return checks passed.

## Compile-time measurements on Ryzen 7 9700X

Both are the project's official `wf_bench --sweep`, comparing the exact head/base above, with pinned Clang 23.1.4 and LLD on both arms. One isolated core, shared `exclusive.sh` lock, 25 rounds, four fresh copies per build, eight corpora and eight placements. The initial GNU linker build repeated a placement; both arms were rebuilt with pinned LLD, yielding passing placement checks. The raw samples and validation manifests are included; no timing threshold was modified.

| Driver | Comparisons | Worst ratio | Verdict |
| --- | ---: | ---: | --- |
| `buster-wf-cc` | 64/64 | 1.0071 | Pass |
| `buster-wf-opt -O2` | 64/64 | 1.0069 | Pass |

- [0C table](cc/report.log), [manifest](cc/manifest), [raw](cc/raw), [build/placement check](cc/build.log), [run](cc/run.log).
- [O2 table](opt/report.log), [manifest](opt/manifest), [raw](opt/raw), [build/placement check](opt/build.log), [run](opt/run.log).

SQLite mean time ratios are 0.9999 in both modes. The slowest individual placements are below the 1% gate. These are exact-pair measurements, not measurements of a later integrated main tree.

## Reproduction

Use the source revisions above, the project's pinned corpus and Clang 23.1.4, and set PATH so `clang` and `ld` resolve to the pinned clang and LLD (the original run used an `ld` symlink to `ld.lld`). See [driver build](proof/dot-build-drivers.sh) and [sweep build](proof/dot-sweep-build.sh). From the exact head checkout, build the test runner with `clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates`. Run `build/wf_gates --inputs build/wf-inputs --arch zen5 --rad-system-headers --require-qemu`, and `build/wf_gates --only build,equiv,gen --inputs build/wf-inputs --arch zen5 --rad-system-headers --require-qemu`. Repeat `--only build,calls` on the exact base for the stale-row control, with the same oracle toolchain. The matrix is reproduced by compiling `matrix/ops.c` with the respective Buster driver (`-O0 -c` or `-O2 --opt-strict -c`), then compiling and linking `matrix/main.c` with host GCC and that object, and executing the result; [binary hashes](matrix/binaries.sha256) record the originals.

Run the sweep build script from the head with the pinned inputs, then `build/wf_bench --sweep send build/sweep-cc OWNER TITLE LINK` and the corresponding opt directory. After each run, `build/wf_bench --sweep report build/sweep-cc` and `build/wf_bench --sweep report build/sweep-opt` validate the results. The saved raw files can be inspected with the same tool on the measured revision (no hardware rerun needed).
