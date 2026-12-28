# Reproducing it

The base is buster `e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f`. `prepare` refuses another `b2_soa.c`, since it takes parts of that file by line
number. Nothing in the checkout changes: the experiment puts its own include directory in front.

```sh
export B=/path/to/buster W=/path/to/scratch R=$PWD   # this record
export KIT=$R/../wavefront-frame-places-6292-2026-12-26/kit
mkdir -p "$W/bin"
(cd "$B" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags) > "$W/ci.flags"   # with CI's clang 23.1.4 on PATH
bash kit/prepare
bash kit/build-opt main && bash kit/build-opt joint && bash kit/build-opt blind -DBUSTER_JOINT_BLIND
```

- **Census:** `bash kit/build-probe check -DBUSTER_JOINT_STATS`, then `$W/bin/check FILE.wfir > FILE.tsv`. It lowers each function with both
  backends from the same IR in memory, runs B2's checker on both, encodes both and writes a line for each. The IR files come from
  `wavefront-opt-5520-handoff-2026-12-26/kit/b2kit/ir.sh`; their hashes are in `results/inputs.sha256`.
- **Earlier variants:** apply `kit/stages/1-hinted.patch` to the final headers, then the next ones in order (`patch -p1`). `local`, the first
  version, is the `hinted` source with `-DBUSTER_JOINT_LOCAL`. The probe needs `-I` of that directory instead of the kit's.
- **Checks:** `bash kit/build-test test`, then `$W/bin/test --exec --every-fault`, `--self-test` and `--dump FILE.wfir --faults`.
- **Same input for both backends:** `build-opt auditmain -DBUSTER_JOINT_AUDIT -DBUSTER_JOINT_MAIN`, `build-opt auditjoint -DBUSTER_JOINT_AUDIT`,
  `audit-link` for each, then `audit-run auditmain auditjoint`.
- **Programs:** `layout-build main joint blind clang2` needs the inputs of
  [wavefront-opt-whole-6092](../wavefront-opt-whole-6092-2026-12-27/REPRODUCE.md) in `$W`. `check-answers main joint blind` compares outputs with
  Clang's. On Ubuntu 24.04 the build also needed `-isystem /usr/include/x86_64-linux-gnu -isystem /usr/include` behind Clang's own headers.
- **Compile time:** `sweep-tree`, a commit in that disposable clone, `sweep-build`, then `./wf_bench --sweep run .` on benchpress.
- **Run time:** on benchpress, `bash layouts` in a directory with `bin`, `coff`, `common`, `lua`, `watch` and `kit` (`hold`, `runner`, `whole`).
  `cat data/layout?.tsv > layouts.tsv; python3 results/layouts.py layouts.tsv` prints the table.
- **Raw data:** `results/census.tar.xz` has a line for each function and variant, and `results/sweep-raw.tar.xz` each sample of the compile
  times. Both are off main's tree; [ARCHIVED.tsv](ARCHIVED.tsv) says how to get them.
