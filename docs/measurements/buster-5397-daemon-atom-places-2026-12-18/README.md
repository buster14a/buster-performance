# buster#5397: slot sizes and section maps that follow the writer's atom order

[buster#5397](https://github.com/buster14a/buster/issues/5397). Base: buster `main` at `d4486ac3`; head: `c59685d8`
(branch `claude/dazzling-bardeen-kq722i`). Both `buster-ld`, built in a cloud container with
`BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release --target buster-ld`
(static), shipped to benchpress (Ryzen 7 9700X). SHA-256:

- base `0179a3b9c665a747562f154ef1e49ac45ff63b048ddb55caed677a2c84682ae6`
- head `84bf41ce20a56a6f70203b03427e7c5a12105c0fb3cb8225de7086b1a27424de`

Inputs: the issue's own census objects and response files on benchpress,
`~/buster-fast-bench/census-5253-5255-5292/work/{obj_stock,rsp}` (from the record
`wavefront-5253-5255-5292-link-jit-census-2026-12-17`).

## Cause

`executable_bound_sections` reorders a link's atoms in place (every foreign link, which asks for link order) and remaps
the symbols' atoms, but not `ExecutableOptions.slot_sizes` nor the importers' section maps. `--incremental` gave
`.text` atoms' slack to `.init`/`.fini`/`.init_array` atoms, and the daemon's patches found atoms through stale section
maps. The issue's section-name diagnosis is not the cause (the class test already excludes those sections; foreign
atoms carry no section name).

## Daemon edit parity (`check.sh`, one lock hold; `check.log`)

Seed link through `buster-ld --daemon`, one equal-size byte edit in a string of the program's object, the daemon's
link again, then a fresh link of the same objects; `differing_bytes` is `cmp -l` of the two outputs.

| program | base plain | base `--incremental` | head plain | head `--incremental` |
|---|---|---|---|---|
| sqlite3_shell | 61,320 bytes, runs SIGSEGV | 60,592, SIGSEGV | 0, `select 21+21` = 42 | 0, 42 |
| radbin (TLS) | 29,934 | 29,914 | 0 | 0 |
| lnk (TLS) | 40,824 | 40,715 | 0 | 0 |
| raddbg (TLS) | 1,928,217 | 1,963,709 | 0 | 0 |

## Timing (`time.sh`, one lock hold; `time.log`)

Whole-process `buster-ld @rsp` into `/dev/shm`, 15 alternating rounds after a warm-up; daemon edit = one client call
after a byte edit, 8 edits after a seed. Medians (ms):

| | base | head |
|---|---|---|
| plain link, sqlite3_shell | 1.805 | 1.794 |
| plain link, raddbg | 2.422 | 2.428 |
| daemon edit, sqlite3_shell | 0.420 | 0.428 |
| daemon edit, raddbg | 2.891 | 1.156 |

Plain links are unchanged within noise (the writer only adds a not-taken test per swap when no slot sizes are given).
The edits stay on the daemon's patch path (0.43 ms against a 1.8 ms fresh link); base's raddbg edits alternated between
patches and full relinks, as the issue reported.

## Container checks

`container-gen.sh` / `container-run.sh`: small C programs (TLS, no external symbols, constructors/destructors with
data pointers), seed + equal-size edit through the daemon, `-no-pie`/`-pie`, plain/`--incremental`: base crashed or
printed wrong output in 4 of the 6 plain cases, and every `--incremental` seed crashed; head matched fresh links byte for byte in
all 12, each edit served by the patch path. `test-foreign-corpus`'s new `--incremental` arm fails every link on base and
passes on head (with ld.lld; mold isn't in the container).
