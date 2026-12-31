# Rotation query builds after the documentation merge

For [Buster #6789](https://github.com/buster14a/buster/pull/6789), all 48 executable hashes match the [timed pairs](../README.md). Each row lists the driver, relative executable path, SHA-256 from the previous timing manifest and SHA-256 recomputed from the new local file. I verified the latter against its new manifest too. Each pair includes eight placements per arm. The sweep tool stages all three driver variants under the filename `buster-cc`.

| Driver | Timed manifest | Rebuilt manifest | Identical |
| --- | --- | --- | --- |
| C | [e539ddb4da3ed59b](../cc-e539ddb4da3ed59b/manifest) | [CC](cc/manifest) | [16 of 16](cc/equality.tsv) |
| Optimizer | [6489bc6c05d54a29](../opt-6489bc6c05d54a29/manifest) | [Opt](opt/manifest) | [16 of 16](opt/equality.tsv) |
| C++ | [3d36739bcc875e2f](../cxx-3d36739bcc875e2f/manifest) | [C++](cxx/manifest) | [16 of 16](cxx/equality.tsv) |

The reviewed PR head is `a975291aa148234577fe2793a3c6efcc61d3974a`. The timing run compared `80efe20b3aab917333f03b6f495e8d8fa99ead6d` with `6dd584a07328c6736b5c893ef412c331713b8564`. After #6749, only three Markdown files differed on either side. The [rebuilt base](https://github.com/buster14a/buster/commit/df5f9084b87fc7902b5ab1eef1be62fb80ed79df) has tree `b12789e0a91f08a5ab60ac1107169a44016deb17`. The [clean trial merge](https://github.com/buster14a/buster/commit/e0a4f14a3d9e6af2cf1cf234addfeafee3c84aca) has tree `62343fbd105a5642e27855c0fca05af3da19d488`. The manifests name these newer commits, so the file comparisons below use just the executable records.

## Reproduction

Use the same pinned inputs, Clang 23.1.4 and sweep tool as the timing run. This check is entirely local. It takes no new measurements.

```sh
export BUSTER_SWEEP_BASE=df5f9084b87fc7902b5ab1eef1be62fb80ed79df
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220
for driver in opt cc cxx
do
    if test "$driver" = cxx
    then
        unset BUSTER_SWEEP_CORPORA
    fi
    dir=build/docs-6789-$driver
    BUSTER_SWEEP_DRIVER=buster-$driver build/wf_bench --sweep build "$dir" "$INPUTS" e0a4f14a3d9e6af2cf1cf234addfeafee3c84aca
    (cd "$dir" && grep -E '  (base|head)/' manifest | sha256sum -c -)
    diff -u <(grep -E '  (base|head)/' "$RECORD"/"$driver"-*/manifest) <(grep -E '  (base|head)/' "$dir/manifest")
done
```

`RECORD` points to the parent directory of this record. The original measurements and runtime comparison remain unchanged.
