# Long definitions, inputs from pipes and trigraphs (buster#6625)

Timings of [buster#6625](https://github.com/buster14a/buster/pull/6625) (#6575, #6517, #6535, #6541) on the Ryzen 7 9700X, 28 December 2026.

**Result:** the final head, `8307a938c`, is over the 1% gate at one of eight placements: musl's batch 1.0141 (mean 1.0066) and Lua 1.0101
(mean 1.0015). The cause is the read that confirms the end of each small source, which is #6517's fix. David accepted it for that pull request.
`buster-opt -O2` was timed later, at the same head: c-testsuite reads 1.0189 at one placement (p1584), mean 1.0021, and all other
corpora are within the gate. David's acceptance was given before that and doesn't cover it. Its cause has not been looked for.

| sweep | head | base | slowest | what it led to |
| --- | --- | --- | --- | --- |
| `sweep1` | `abd26646f` | `9c1d795e1` | musl 1.0117 | musl has two `clone.c`; the second object's other length made the driver ask all 1,337 inputs. Fixed. |
| `sweep2` | `4a4ff8826` | `9c1d795e1` | 1.0098 | within the gate |
| `sweep3` | `94f6e1b40` | `1bdb438aa` | musl 1.0127 | after #6583. Two ways to pay for the read were tried and taken out again. |
| `sweep4` | `8307a938c` | `1c4e6c05d` | musl 1.0141 | the reviewed head |
| `sweep5-opt` | `8307a938c` | `1c4e6c05d` | c-testsuite 1.0189 | `buster-opt -O2`, the reviewed head |

Each sweep is `wf_bench --sweep` of `buster-cc` (`sweep5-opt`: `buster-opt`) over sqlite3, shell, lua33, musl1336 and ctest220. `report.md` is its output, `manifest` has
the hashes of what was compared, and `raw-*.tar.xz` its samples, by placement.

**Counters**, `perf stat` interleaved, user and kernel cycles and instructions of musl's batch and of c-testsuite:

- `counters-1-with-script.txt`: arms M (base), H (`abd26646f`), S (one trigraph scan, faster), C (S and sources that were read ahead
  closed in groups), and the script behind the samples. It showed 3,400 kernel instructions a file more for musl, which led to `clone.c`.
- `counters-2.txt`, `counters-2.sh`, `counters-2-summary.txt`: M (base), H (without) and K (with) sources closed 64 at a time. K gained
  nothing for musl: +1.55% cycles against +1.24%.

musl's list in the counter runs has 1,337 files, one more than the pinned corpus.
