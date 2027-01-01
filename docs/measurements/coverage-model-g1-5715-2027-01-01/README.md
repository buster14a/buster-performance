# Coverage model G1 pre-merge verification (`buster#5715`, 2027-01-01)

Pre-merge verification record for **G1** of [buster14a/buster#5715](https://github.com/buster14a/buster/issues/5715)
(version-0 hosted compiler search with reproducible non-zero seeds, `#7187`-compatible per-mode commands, independent
cause-and-message known-failure classification, optimizing `wf_fuzz` with retained corpus, and exactly-once issue
reporting).

## Scope and provenance

- **Branch / commit:** `agy/g1-hosted-5715` at `3f35508fb7d03dd55365e9d77203c66a59753e87`
  (tree `17993d3b0ffee36624c28733591d84be38e1d32a`; merges cleanly with `origin/main` `c6cc2f342d72ae9e5c1fef4cd97b92b709d64843`).
- **Version-0 hash:** `7d2229b9dba5461b06f314b984c21aa30be010655ffcc1950258faf0f6ae1a8b`
  (`SHA-256("buster-search-version-0\n" || modes.tsv || known.tsv)`).
- **Environment:** Google Antigravity cloud Linux x86-64-v3 VM (Clang 23.1.4 staged via `session-toolchain`, Csmith
  2.3.0, `gcc`, `actionlint 1.7.12`). No Benchpress / Ryzen 7 9700X runs were performed.
- **Live cohort note:** These records verify the pre-merge G1 implementation (planted-fault proof, policy enforcement,
  and a 16-batch live version-0 smoke across all five tools and all four `v3` profiles). The 14-day operational cohort
  (7 days defect entry + 7 days detection under `docs/measurements/coverage-model-2026-12-31/PROTOCOL.md`) begins only
  after G1 merges to `main` and `.github/workflows/search.yml` runs on its hourly schedule.

## Verification results

| Check | Command | Result |
|---|---|---|
| `wf_gen` (modes, seeds, events, ref crashes, all-refused, `#7186` wide tokens) | `build/wf_gen self-test --jobs 4` | PASS |
| `wf_calls` (modes, seeds, independent obs, fallback/wrong separation) | `build/wf_calls self-test --cc build/v3/buster-cc --opt build/v3/buster-opt --jobs 4` | PASS |
| `wf_tokfuzz` (modes, events, `#7187` multi-word stub) | `build/wf_tokfuzz self-test --cc build/v3/buster-cc --opt build/v3/buster-opt` | PASS |
| `wf_opt_diff` (modes, events, `#7187` multi-word stub) | `build/wf_opt_diff self-test --wf-opt build/v3/buster-opt --jobs 4` | PASS (48 checks) |
| `wf_fuzz` opt build (`-DBUSTER_WF_FUZZ_OPT=1`) | `BUSTER_WF_FUZZ_OPT_PROBE=1 build/wf_fuzz_opt_v3 -runs=0` | PASS (`direct=1784B opt=1544B verified_a=2 verified_b=1 warm_reset=byte-identical`) |
| `wf_fuzz` opt crash-replay probe | `BUSTER_WF_FUZZ_PROBE=1 build/wf_fuzz_opt_v3 <trigger>` | PASS (symbolized `src/tests/compiler/fuzz.c:`) |
| `wf_fuzz` plain build negative control | `BUSTER_WF_FUZZ_OPT_PROBE=1 build/wf_fuzz_plain_v3 -runs=0` | PASS (exits non-zero as required) |
| `search --self-test` (Release and ASan+UBSan) | `build/search --self-test`, `build/search-san --self-test` | PASS |
| `search-modes` (`search.h` + `modes.tsv` + `#7187` 16-arg bounds) | `build/search-modes` | PASS |
| `search-policy` (`known.tsv` policy, `plan` matrix/seeds, `cohort` Wilson 95%) | `build/search-policy build/search` (Release and ASan+UBSan) | PASS |
| Planted-fault-reported-once E2E proof (loopback HTTP mock + real `wf_gen`) | `build/test-search --search build/search --wf-gen build/wf_gen` (Release and ASan+UBSan) | PASS |
| Repository CI policy gates | `style`, `single_return`, `inventory`, `guide-size`, `changes`, `restructure`, `actionlint`, `timings --classify`, `queue-conflicts` | PASS (0 failures, 0 unclassified) |

## Planted-fault-reported-once proof (`src/tests/tools/ci/search.c`)

`build/test-search` spawns a loopback POSIX TCP HTTP mock of GitHub's GraphQL and REST APIs and verifies under both
`-O2` and `ASan+UBSan+LSan`:

1. **GraphQL merge-queue planning:** empty queue (`totalCount=0`) yields 8 slots (2 guaranteed + 6 spare), busy queue
   (`totalCount=3`) yields 2 guaranteed slots, HTTP 500 outage fails safe to 2 guaranteed slots (`queue_state=unknown`).
2. **Co-occurring known refusal does not hide a wrong result:** a case emitting both a known refusal (`-fPIC`) and a
   planted `wrong` observation filters the refusal (`known_gap=2`) while preserving the wrong result.
3. **Reference crash isolation:** a `kind=reference` observation and a `SIGSEGV`-crashing `clang` during `wf_tokfuzz`
   split confirmation each cost one case (`reference_crash`) without aborting the batch (`incomplete_batches=0`).
4. **Exactly-once issue filing across hits, slots, seeds, and hourly runs:** 8 raw hits across 2 slots (different seeds,
   different byte offsets/values) behind a `#7187` multi-word `buster-unified cc --host-tier=v3 -O0..-O3` command
   shrink via `replay --shrink` and open **1** issue (`#1`) with embedded `<!-- buster-search-key: ... -->`. A second
   hourly run with a fresh seed while `#1` is open records `already_open #1` and posts **0** duplicate issues. A
   distinct second defect opens `#2`.
5. **Real `wf_gen` planted fault:** `wf_gen fault character clang` behind a `#7187` multi-word `stub cc` command runs
   across two fresh seeds (`50501`, `60602`), shrinks, opens **1** issue on run 1, and **0** duplicates on run 2.

## Live 16-batch version-0 multi-profile smoke (`smoke/`)

Captured on the identical tree committed as `3f35508fb7` (`version_hash=7d2229b9dba5...`, seed `571527`, 4 CPUs,
all 4 `v3` profiles `v3/base/plain`, `v3/base/pie`, `v3/base/pic`, `v3/v3/plain`, all 5 tools `wf_gen`, `wf_calls`,
`wf_tokfuzz`, `wf_opt_diff csmith`, `wf_fuzz_opt_v3`):

- Wall time: `57.78s` (`0.0642` CPU hours)
- Batches: `16` completed, **`0` incomplete**
- Cases: `30,580` total (`30,492` compared, `30,288` optimizing `wf_fuzz` executions with persistent corpus)
- Observations: `258` total — `207` `known_gap`, `49` `known_fallback`, `2` `oracle_split`, `0` `new_refused`,
  `0` `new_fallback`, `0` `new_reportable_hits`

See [smoke/run.tsv](smoke/run.tsv), [smoke/observations-by-tool.tsv](smoke/observations-by-tool.tsv), and
[smoke/report-summary.md](smoke/report-summary.md).
