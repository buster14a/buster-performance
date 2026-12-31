# Rotation query measurements on the integrated compiler

[Buster #6789](https://github.com/buster14a/buster/pull/6789) has source head `a975291aa148234577fe2793a3c6efcc61d3974a`. The [measured join](https://github.com/buster14a/buster/commit/6dd584a07328c6736b5c893ef412c331713b8564) has parents `80efe20b3aab917333f03b6f495e8d8fa99ead6d` and that source head. Its tree is `62a4153d79650ea7b9721f19dc77ef219b692123`. There were no manual resolutions.

## Documentation change after the build

[The next main revision](https://github.com/buster14a/buster/commit/df5f9084b87fc7902b5ab1eef1be62fb80ed79df) merged #6749. The [new join](https://github.com/buster14a/buster/commit/e0a4f14a3d9e6af2cf1cf234addfeafee3c84aca) has tree `62343fbd105a5642e27855c0fca05af3da19d488`. The only files changed on either side were README.md, docs/c-compatibility.md and docs/commands/wavefront-checks.md.

The [base comparison](docs-check/same-docs-base.log) and [PR-side comparison](docs-check/same-docs-head.log) passed `same-code revisions --file` for all three drivers with Clang 23.1.4. The [full release hashes](docs-check/sha256.txt) match file for file across the documentation change. These hashes are for the standard release builds. The placement executables in each timed manifest have their own hashes.

```sh
build/same-code revisions --file build/same-docs-base 80efe20b3 df5f9084b buster-cc buster-opt buster-cxx
build/same-code revisions --file build/same-docs-head 6dd584a07 e0a4f14a3 buster-cc buster-opt buster-cxx
```

## Optimizer and generated programs

The [optimizer report](opt-6489bc6c05d54a29/report.md) covers all five preprocessing corpora at eight placements. All 40 cells passed, with a slowest ratio of 1.0052. The [object comparison](runtime/same-objects.txt) found 74 identical pairs. The [p0 hashes](runtime/sha256.txt) match the [manifest](opt-6489bc6c05d54a29/manifest). The two invocations use 37 inputs each, including SQLite 3.53.2 with the matching speed test, Lua and RAD radbin. The script and pinned inputs are described in the [original record](../README.md).

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220 \
  build/wf_bench --sweep build build/join4-6789-opt "$INPUTS" 6dd584a07
s=build/join4-6789-opt
bash samerun.sh "$s/base/p0/buster-cc" "$s/head/p0/buster-cc" "$INPUTS" "$SPEEDTEST1"
```

## C and C++ drivers

The [C report](cc-e539ddb4da3ed59b/report.md) covers all 40 cells of the text profile on the joined revision, with a slowest ratio of 1.0057. The [C++ report](cxx-3d36739bcc875e2f/report.md) covers all eight header placements. Its slowest ratio was 1.0030. Both comparisons passed. The [C manifest](cc-e539ddb4da3ed59b/manifest) and [C++ manifest](cxx-3d36739bcc875e2f/manifest) identify the exact pair and executables. Each comparison includes its own results/raw and results/machine.

Build all three driver sets with Clang 23.1.4. The C and optimizer profiles cover the query in the common preprocessor. The C++ builds were byte-identical between revisions at every placement.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220 \
  build/wf_bench --sweep build build/join4-6789-cc "$INPUTS" 6dd584a07
BUSTER_SWEEP_DRIVER=buster-cxx build/wf_bench --sweep build build/join4-6789-cxx "$INPUTS" 6dd584a07
```
