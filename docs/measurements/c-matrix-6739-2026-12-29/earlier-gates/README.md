# Earlier local gate runs

These runs predate the integration work on the live pull requests.
Each run used its own source. [Commit and program digests](hashes.tsv)
list exit status 0 for pass and 1 for failure. The [keyword record](../keywords-94cdd1281/README.md)
describes the unchanged gate command. Check [the handoff](https://github.com/buster14a/buster/issues/6739#issuecomment-8253651846)
for the later PRs and maintainers.

| Revision | PR | Local verdict |
| --- | --- | --- |
| [22ec01d0f](22ec01d0f.log) | [#6859](https://github.com/buster14a/buster/pull/6859) | Failed the optimized semantic comparison |
| [9ac1e50e8](9ac1e50e8.log) | [#6837](https://github.com/buster14a/buster/pull/6837) | Failed the token comparison |
| [b718f8df7](b718f8df7.log) | [#6831](https://github.com/buster14a/buster/pull/6831) | All required gates passed |
| [03a5524eb](03a5524eb.log) | [#6831](https://github.com/buster14a/buster/pull/6831) | All required gates passed |
| [e02ed670f](e02ed670f.log) | [#6859](https://github.com/buster14a/buster/pull/6859) | All required gates passed |
| [e190bdb71](e190bdb71.log) | [#6828](https://github.com/buster14a/buster/pull/6828) | The additional two-core mini PC run stopped during self-tests. Reference Clang did not resolve LONG_MIN and INT_MAX in two fixtures |

The [mini PC revision](https://github.com/buster14a/buster/commit/e190bdb7164f2bdc29d885db08e08a8a3385e784)
used the pinned Clang 23.1.4 and seven matching source input trees.
This job did not establish the cause of the header failure. Its
original output SHA-256 was
`55ac41057703f61a95485782d1e3b3ba70c08e7277e26fee467836e4907bab3f`.
The saved copy replaces the private absolute work directory with
`$PILOT` in the linker path.

## Variable bounds under typeof_unqual

On [e02ed670f](https://github.com/buster14a/buster/commit/e02ed670ffc140beaed2c82a4cb38afe0b8573ce),
the ten [cases](tyrows/tyrows.c) use matching live objects and check the
evaluated bound and the resulting size. See [100 observations](tyrows/results.tsv).
Run the [ordinary runner](../recheck-121f20e2c/README.md) for cases
1 through 10 with c23 and gnu23, omitting `-lm`. GCC and the two
regular Buster drivers pass ten per mode. Clang rejects the atomic
pointer compound literal in case 3. Strict Buster optimization refuses
all ten for a variably modified type. The regular result cannot be
credited as strict support.
