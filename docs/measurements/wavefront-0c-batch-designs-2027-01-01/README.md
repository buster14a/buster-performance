# Designs for strict 0C throughput from the Batch API, for buster#4961

A way to spend a fixed budget of API credits on ideas for [buster#4961](https://github.com/buster14a/buster/issues/4961): many
independent designs, reviews that try to refute the best of them, and only then experiments on the 9700X. **Nothing has been sent
yet, so there are no results here**, but for the replay in [`replay/RESULTS.md`](replay/RESULTS.md). The scripts were run against a local imitation of the API, not the real one.

**The design of the max session has been tested and ended with NO-GO:** [`design/whole.md`](design/whole.md), [`design/RESULT-1.md`](design/RESULT-1.md) (passed) and [`design/RESULT-2.md`](design/RESULT-2.md) (failed). A follow-up offline analysis ([`design/RESULT-3-revised-batch-nogo.md`](design/RESULT-3-revised-batch-nogo.md), [`design/verify_revised_batch.py`](design/verify_revised_batch.py)) also refutes revising it to batch calls and braced initializers (NO-GO — STOP). A second offline analysis pinned to `704a076f6e` ([`design/RESULT-4-frontend-pass-elimination-nogo.md`](design/RESULT-4-frontend-pass-elimination-nogo.md), [`design/verify_frontend_budget.py`](design/verify_frontend_budget.py)) refutes eliminating front-end passes and materializations against the `-10%` dual-corpus target (NO-GO — STOP). A third offline analysis pinned to `2b8f858eda` ([`design/RESULT-5-strict-0c-design-space-nogo.md`](design/RESULT-5-strict-0c-design-space-nogo.md), [`design/verify_strict_0c_space.py`](design/verify_strict_0c_space.py)) audits all five remaining strict-`0C` design families (decoupled syntax-walk + vector tape, statement/function/full-coverage batching, stackless+peephole, single-pass representation/interleaving/laziness, and a de-duplicated 9-stage whole-compiler composite) and refutes hitting `-10%` on both `sqlite3.c` and `raddbg_main.c` across the entire remaining strict-`0C` design space (NO-GO — STOP).

| File | What it is |
| --- | --- |
| [`RUNBOOK.md`](RUNBOOK.md) | the whole round, step by step |
| `go.sh`, `prompts/max-design.md` | the short way: one session at max effort that designs the whole compiler, on API credits |
| `agent.sh` | starts the agent sessions: the replay, the experiments and the build |
| `pack.sh` | builds the pack that every request starts with: records, notes and hot source from fixed commits, 380 KB. The pack itself isn't committed, since it holds notes of a private repository. SHA-256: `5b332713b644dae3e014100e29b77559aa222294d758aca2955778ddea619a67` |
| `batch.sh` | builds the requests, sends them, fetches answers and adds up their cost |
| `prompts/whole.md`, `whole.tsv`, `combine.md` | designs of the whole compiler with one budget, 12 ideas to build them around, and the step that makes one design of them |
| `prompts/angles.tsv` | 40 starting points for designs of one change |
| `prompts/design.md`, `refute.md`, `lenses.tsv` | the two batch rounds |
| `prompts/pick.md`, `replay.md`, `experiment.md`, `decide.md`, `build.md` | for the agent sessions |
| `prompts/helper*.md` | what a session may hand to DeepSeek, Neon or Astra, when `HELPERS` names them |
| `replay/` | the experiment that needed no batch, **with its result**: what whole functions cost once they are predicted |

## Running it

Needs `jq`, `curl`, clones of `buster` and `llm-memory` beside this repository, and a key of the Console organization that has the
credits (`ANTHROPIC_API_KEY`), or `ant auth login`.

```sh
./batch.sh count              # free: checks the key and counts the pack's tokens
./batch.sh whole 1-3 send     # a first look at length and cost
./batch.sh fetch              # when it has ended; mostly within an hour
./batch.sh whole 4-12 send    # after a fetch
./batch.sh table              # one line a design; prompts/combine.md makes one of them
./batch.sh refute 90,91 send  # three reviews of each
```

Answers are in `~/wf-batch/out`. Without `send` a round is only written and priced. `send` is refused when the worst case, every
request at its full output and nothing read from the cache, would pass `LIMIT_USD` (35) together with what was sent before. A batch counts
at its worst until it is fetched, so smaller rounds with a fetch between them fit under the limit. The API may go slightly over a
limit that is set in the Console.

An answer that was cut off or failed isn't counted as one: `fetch` names it, keeps what there is as `.partial`, and the same command asks
for it again. `RUN`, `LIMIT_USD`, `MAX_TOKENS` and `EFFORT` are read from the environment.
