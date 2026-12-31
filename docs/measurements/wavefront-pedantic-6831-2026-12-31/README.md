# Wavefront pedantic diagnostics, PR [#6831](https://github.com/buster14a/buster/pull/6831)

The comparison uses the [reviewed head](https://github.com/buster14a/buster/pull/6831#issuecomment-8248920919) and its merge base with main. The PR adds an opt-in diagnostic for sizeof on void. The preprocessor records header occurrences, so both C drivers use the five-corpus text profile. The change leaves the compiler flags, build structure and linker alone.

| Revision | Commit | Tree |
| --- | --- | --- |
| Merge base | `656b6944d83a206bc11fa592f68f3c77a927a0eb` | `8a3c6b1951be13371e55a6f385f84924114c869f` |
| PR head | `3ac0a3a22567da3e601326539ffbd043a49c73f1` | `fe8e54aa81832ffaefe48c7067d21126ac8054e8` |

## Module checks

I built the unchanged checker with the pinned Clang and libclang 23.1.4 and ran `build/modules check` in four trees. [Base](modules/base.log), [head](modules/head.log), [main](modules/main.log) at `f76995792952c7bd3fd0cc9cb8de23e4b2696b4f` and the [prospective merge](modules/merge.log) at tree `c5d02aeb7387690d8fd46483ee6d57e16a11ffb3` each report nine problems. The diagnostic lines before the summary are byte-identical in all four logs. They cover one member-cache access, five initializer and store-check calls, two unused capture hooks and one stale field pattern. The old findings from #6818 and #6855 are gone.

The [CI check on the prospective merge](modules/merge-ci.log) reported zero problems across 26 programs. It runs `build/modules check --area base --builds src/buster/tools/ci/modules-builds.txt`. The current CI scope is described in [the module guide](https://github.com/buster14a/buster/blob/3ac0a3a22567da3e601326539ffbd043a49c73f1/docs/modules.md#the-check).

## Generated code

[All 74 object pairs matched](runtime/samerun.log) with both compilers exiting successfully. The two p0 optimizer binaries compiled SQLite and speedtest1, Lua, and radbin with `-O2` and with `-O2 --wf-opt`. The [comparison script](runtime/samerun.sh) comes from [#5573](../wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh). The first attempt found no Clang resource headers in the system location. This copy passes the staged Clang 23 headers to both drivers with `-isystem` and prints diagnostics on failure. [SQLite 3.53.2 speedtest1.c](https://raw.githubusercontent.com/sqlite/sqlite/version-3.53.2/test/speedtest1.c) has SHA-256 `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`.

```sh
export BUSTER_CLANG_RESOURCE_DIR=$(clang -print-resource-dir)
bash samerun.sh build/sweep-opt/{base,head}/p0/buster-cc "$PWD/build/inputs" "$PWD/build/speedtest1.c"
```

## Timings

I fetched inputs with `build/fetch-pinned wavefront "$PWD/build/inputs"` and used the repository's `wf_bench --sweep build`, `send` and `report` commands. Each driver was built at all eight placements with the pinned 23.1.4 toolchain. Benchpress ran the comparisons through the shared line and exclusive lock. Each directory includes the manifest, machine name, samples, log and report.

## Documentation update after timing

Commit [3d153441e7](https://github.com/buster14a/buster/commit/3d153441e7bef98fe05b8dab8e503249860b802e) changes only `docs/commands/wavefront-checks.md`. Both commits have the same `src` tree, `06142b60a0692fc8faa45f3ec5efbd2d7830c184`, and the same merge base. With main at `fa5cb26a998d27c72ec11fb10936f587dca1f214` including #7206, the merged guide would have reached 60,169 bytes. The [size check](guide-size.log) on the revised merge tree `5f8f5a727fcf22eedb9e17cf223806e77cf75be8` passes at 59,776 bytes.

I [rebuilt](recheck.sh) each p0 driver from the updated head using the sweep flags and pinned compiler. All three are byte-identical to their respective timed head binaries. The [SHA-256 log](recheck.log) groups the unchanged base, timed head and rebuilt head for each program. The original reports and manifests below retain the commits that ran on Benchpress.

| Driver | Workloads | Placements | Slowest head/base | Result |
| --- | --- | --- | --- | --- |
| [buster-cc](cc/report.md) | SQLite, shell, Lua, musl, c-testsuite | 40 | 1.0076 on Lua | Pass |
| [buster-opt -O2](opt/report.md) | SQLite, shell, Lua, musl, c-testsuite | 40 | 1.0080 on musl | Pass |
| [buster-cxx](cxx/report.md) | headers | 8 | 1.0038 | Pass |
