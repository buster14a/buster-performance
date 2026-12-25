# Register allocation in `buster-wf-opt`: what better rules would save, and loop depth without dominators (buster#5620)

2026-12-25. Timings are from the Ryzen 7 9700X, under its lock.

**Step 1, finding loops without dominators, makes `sqlite3.c -O2` and `shell.c -O2` compile in 2.0% less time.** In cycles, user and kernel together, `sqlite3.c` goes from 212.4 M to 208.8 M (-1.7%). The objects stay the same.

**Step 0, prototypes of steps 2 to 5, says that three of them would save 2% to 3% of Lua's cycles and 4% to 5% of speedtest1's.** It also found that on Zen 5 the time of a small program moves by up to 8% with the number of stores in its loop, so versions of generated code have to be compared over many builds.

## Step 1: loop depth in one sweep

- **The head that lands,** `ea9f513c5` with `main` at `597acf929` merged in, over that `main`: [step1/table-final.md](step1/table-final.md), from `wf_bench --sweep` with the default corpora, 0.9795 and 0.9800. The binaries' hashes are in `step1/manifest-final`, its gates in [step1/gates-final.txt](step1/gates-final.txt).
- **Cycles of the head before that merge,** `2c9addc06` over `main` at `3b28b8d3`: [step1/cycles-final.md](step1/cycles-final.md), from [step1/cycles-final.txt](step1/cycles-final.txt). `scripts/stat.sh` runs `perf stat` on `sqlite3.c -O2` in the order main, head, head, main, 10 rounds at each of eight placements. `scripts/step1-cycles.py` prints the table.
- **The first commit over its base,** `5fc270f3a` over `bf4e2bed8`, read -2.3% in the same way ([step1/cycles.md](step1/cycles.md), from [step1/cycles.txt](step1/cycles.txt)). The instructions saved are the same, 4.5 M, so the rest is code placement. The commits in between merge `main`, change a comment and clear one more table before the sweep.
- **The sweep over six corpora,** for that first pair: [step1/table.md](step1/table.md), from `wf_bench --sweep`. The means go from 0.979 (`sqlite3`) to 0.996 (`lua33`), and the slowest placement reads 1.0018. The binaries' hashes are in `step1/manifest`, the raw samples in `ARCHIVED.tsv`.
- **`wf_gates`** on `2c9addc06`: [step1/gates.txt](step1/gates.txt).
- **Same objects:** `scripts/same-objects.py` compares 1,622 units from both drivers at `-O1`, `-O2`, `-O3`, `-Os` and `-Oz`. None differs.
- **Every graph of five blocks:** `scripts/step1-all5.c` runs the self-test's comparison on all 28,629,151 of them. The self-test itself has all graphs of up to four blocks and 60,000 random ones.
- **Planted faults:** `scripts/mutants.py` changes the sweep in nine ways. The self-test catches eight. The ninth, leaving out B1's flag, changes nothing, since the sweep then refuses those functions itself.

## Step 0: what steps 2 to 5 would save

**Steps 4, 2 and 3 together save 2.9% ±0.3 of Lua's cycles and 4.2% ±0.2 of speedtest1's over builds with other numbers of stores, and 1.9% ±0.4 and 5.0% ±0.2 in plain ones. `radbin` and `radlink` stay as they are. Step 5 was dropped.** The design that follows from this is `docs/wavefront-registers.md` in buster.

All versions are complete prototypes ([prototype.patch](prototype.patch), on `main` at `bf4e2bed8`), and each was really run. They are slow and scalar, so their compile time means nothing. `WF_PROTO` and its companions choose the steps:

| Arm | Settings |
| --- | --- |
| `T` | none: the code is today's, byte for byte |
| `U`, `U3` | `WF_PROTO=u`, `3u` |
| `U34`, `U34q` | `WF_PROTO=34u WF_PROTO_CALLS=0.25 WF_PROTO_LEAVE=nxm`, with `WF_PROTO_OPEN=0.5` and `0.25` |
| `U34f` | as `U34` without `WF_PROTO_LEAVE`: step 4 with its three refinements |
| `S2`, `S3` | `WF_PROTO=2`, `3` |
| `S34`, `S234` | `34` and `234` with `WF_PROTO_CALLS=0.25 WF_PROTO_LEAVE=nxm`: a push counts in full |
| `S34h`, `S234h`, `S24h` | the same with `WF_PROTO_LEAVE=nxmh`: a push is free |
| `S234o5`, `S234h1`, `S34uh`, `S234hw`, `F234h` | `S234h` with half a push, with calls weighing 1, with only `u` of step 2, with step 5's independent parts, and with step 4's refinements |
| `F234w` | `WF_PROTO=234w WF_PROTO_CALLS=0.25` |

### Cycles

[raw/9700x/gaps.txt](raw/9700x/gaps.txt), [gaps2.txt](raw/9700x/gaps2.txt) and [gaps3.txt](raw/9700x/gaps3.txt) have the user cycles of speedtest1 (`--size 25 --verify --testset main`), Lua's five scripts, `radbin --rdi` of a CodeView executable and `radlink` with 240 units, from `scripts/9700x/hold-gaps.sh`. Every version was built with twelve seeds (`scripts/gaps.sh`). A seed puts 0 to 48 bytes in front of each function and 0 to 3 stores without a purpose into its prologue, the same for every version. The numbers are means over the seeds with the standard error of that mean, against `T` of the same seed and the same hold (`scripts/9700x/gapstable.py`).

| User cycles, 12 seeds | Today, M | `U`: 2 | `U3`: 2, 3 | `U34q`: 2, 3, 4 | `U34` | `U34f` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| arithmetic | 231 | -5.4 ±0.4 | -5.6 ±0.5 | -7.9 ±0.4 | -7.9 ±0.3 | -7.2 ±0.5 |
| calls | 128 | +0.0 ±0.2 | -0.6 ±0.4 | -1.1 ±1.4 | -3.0 ±1.8 | -2.1 ±2.0 |
| closures | 399 | -1.2 ±0.7 | -1.8 ±1.1 | -4.4 ±0.9 | -4.1 ±0.9 | -4.6 ±0.6 |
| strings | 259 | +0.8 ±0.6 | +1.5 ±0.6 | +0.8 ±0.8 | +0.9 ±0.8 | -0.1 ±0.9 |
| tables | 303 | +0.2 ±0.5 | -0.5 ±0.5 | -1.2 ±0.5 | +0.9 ±0.5 | +0.4 ±0.4 |
| **Lua, all five** | 1321 | -1.1 ±0.3 | -1.4 ±0.4 | -2.9 ±0.4 | -2.6 ±0.4 | -2.8 ±0.3 |
| **speedtest1** | 1602 | +0.4 ±0.3 | +0.1 ±0.2 | -4.0 ±0.4 | -4.4 ±0.3 | -4.9 ±0.2 |
| `radbin` | 228 | +0.2 ±0.2 | +0.5 ±0.3 | +0.1 ±0.3 | +0.3 ±0.2 | +0.4 ±0.3 |
| `radlink` | 2439 | -0.4 ±0.5 | -0.6 ±0.7 | -0.6 ±0.7 | -0.4 ±0.6 | -0.4 ±0.7 |

What each choice is worth, as a paired difference in % of today:

| | Lua, 5 scripts | speedtest1 | `radbin` | `radlink` |
| --- | ---: | ---: | ---: | ---: |
| `U34q` against `T` | -2.9 ±0.4 | -4.0 ±0.4 | +0.1 ±0.3 | -0.6 ±0.7 |
| `U` against `T` | -1.1 ±0.3 | +0.4 ±0.3 | +0.2 ±0.2 | -0.4 ±0.5 |
| `U3` against `U` | -0.3 ±0.3 | -0.4 ±0.2 | +0.2 ±0.3 | -0.2 ±0.3 |
| `U34q` against `U3` | -1.5 ±0.3 | -4.1 ±0.3 | -0.4 ±0.4 | -0.0 ±0.3 |
| `U34q` against `U34` | -0.4 ±0.2 | +0.3 ±0.3 | -0.2 ±0.2 | -0.2 ±0.3 |
| `U34f` against `U34` | -0.3 ±0.3 | -0.6 ±0.1 | +0.2 ±0.3 | -0.0 ±0.4 |
| `S3` against `T` | -0.9 ±0.3 | -0.3 ±0.2 | +0.1 ±0.3 | -0.3 ±0.6 |
| `S34` against `S34h` | +1.2 ±0.2 | +1.0 ±0.2 | +0.6 ±0.3 | +1.3 ±0.3 |
| `S234` against `S234h` | +1.3 ±0.3 | +1.0 ±0.2 | -0.3 ±0.2 | +0.8 ±0.6 |
| `S234h` against `S34h` | -1.5 ±0.2 | +0.0 ±0.2 | +0.6 ±0.2 | +0.1 ±0.5 |
| `S24h` against `S234h` | +0.2 ±0.4 | +0.5 ±0.2 | +0.5 ±0.6 | -0.2 ±0.4 |
| `S234h1` against `S234h` | -0.7 ±0.5 | +1.1 ±0.2 | -0.3 ±0.4 | -0.1 ±0.6 |
| `S34uh` against `S234h` | +0.2 ±0.3 | +0.2 ±0.1 | -0.2 ±0.3 | +0.0 ±0.4 |
| `S234hw` against `S234h` | +1.4 ±0.4 | -1.1 ±0.3 | +0.0 ±0.4 | -0.0 ±0.3 |
| `S234o5` against `S234h` | -0.7 ±0.5 | -0.2 ±0.3 | +1.0 ±0.3 | +0.6 ±0.4 |
| `F234h` against `S234h` | -0.3 ±0.4 | -0.6 ±0.2 | -0.3 ±0.4 | -0.4 ±0.2 |

The first two sets in full:

| User cycles, 12 seeds | Today, M | `S2` | `S3` | `S34` | `S34h` | `S234` | `S234h` | `F234w` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| arithmetic | 231 | -7.1 ±0.6 | -0.2 ±0.3 | -2.4 ±0.4 | -1.3 ±1.0 | -7.7 ±0.6 | -8.3 ±0.4 | -8.2 ±0.3 |
| calls | 128 | -0.4 ±0.5 | -1.0 ±0.5 | +0.8 ±1.3 | +0.6 ±1.0 | +1.1 ±0.9 | -0.5 ±0.6 | +1.6 ±0.8 |
| closures | 399 | -0.7 ±1.1 | -2.4 ±0.8 | -3.8 ±0.4 | -3.1 ±0.9 | -4.8 ±0.7 | -3.7 ±1.1 | -3.5 ±1.0 |
| strings | 259 | +1.0 ±0.6 | +1.1 ±0.6 | -0.3 ±0.7 | +0.7 ±0.7 | -0.9 ±0.8 | +0.8 ±0.6 | +0.9 ±0.7 |
| tables | 304 | -0.5 ±0.4 | -1.2 ±0.5 | +7.1 ±0.5 | -0.6 ±0.4 | +6.8 ±0.5 | -0.8 ±0.7 | +6.5 ±0.6 |
| **Lua, all five** | 1322 | -1.4 ±0.3 | -0.9 ±0.3 | +0.1 ±0.2 | -1.1 ±0.4 | -1.3 ±0.3 | -2.7 ±0.4 | -0.7 ±0.4 |
| **speedtest1** | 1603 | +0.4 ±0.2 | -0.3 ±0.2 | -3.4 ±0.3 | -4.4 ±0.4 | -3.4 ±0.2 | -4.4 ±0.2 | -4.5 ±0.2 |
| `radbin` | 228 | +0.3 ±0.3 | +0.1 ±0.3 | +0.2 ±0.4 | -0.4 ±0.4 | -0.1 ±0.3 | +0.2 ±0.2 | -0.1 ±0.4 |
| `radlink` | 2430 | +0.2 ±0.5 | -0.3 ±0.6 | +0.5 ±0.5 | -0.8 ±0.5 | +0.1 ±0.4 | -0.8 ±0.7 | +0.2 ±0.5 |

| User cycles, 12 seeds | Today, M | `S234h` | `F234h` | `S24h` | `S234h1` | `S34uh` | `S234hw` | `S234o5` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| arithmetic | 232 | -8.4 ±0.5 | -8.5 ±0.5 | -6.8 ±0.5 | -8.7 ±0.5 | -7.9 ±0.6 | -6.1 ±0.4 | -8.4 ±0.5 |
| calls | 128 | +0.4 ±1.2 | -0.2 ±1.0 | +0.7 ±1.1 | -3.2 ±1.3 | -0.2 ±0.9 | +11.4 ±1.0 | +0.0 ±1.0 |
| closures | 400 | -3.9 ±1.0 | -3.9 ±1.4 | -2.9 ±0.9 | -3.9 ±0.9 | -2.4 ±1.1 | -3.1 ±0.7 | -4.7 ±0.8 |
| strings | 259 | +0.8 ±0.8 | +1.2 ±0.4 | +0.5 ±0.7 | +0.5 ±0.7 | +0.7 ±0.9 | +0.6 ±0.7 | -0.4 ±0.9 |
| tables | 304 | +1.3 ±1.3 | -0.1 ±0.5 | -0.4 ±0.4 | +0.0 ±0.5 | +0.1 ±0.5 | +0.2 ±0.6 | +0.4 ±0.6 |
| **Lua, all five** | 1323 | -2.2 ±0.3 | -2.5 ±0.4 | -2.0 ±0.4 | -2.9 ±0.4 | -2.0 ±0.3 | -0.8 ±0.3 | -2.9 ±0.4 |
| **speedtest1** | 1601 | -4.2 ±0.2 | -4.8 ±0.2 | -3.7 ±0.2 | -3.1 ±0.2 | -3.9 ±0.2 | -5.3 ±0.3 | -4.3 ±0.2 |
| `radbin` | 228 | -0.1 ±0.4 | -0.4 ±0.3 | +0.4 ±0.6 | -0.3 ±0.3 | -0.2 ±0.3 | -0.0 ±0.6 | +0.9 ±0.4 |
| `radlink` | 2420 | +0.1 ±0.4 | -0.3 ±0.3 | -0.2 ±0.5 | +0.0 ±0.4 | +0.1 ±0.5 | +0.1 ±0.4 | +0.6 ±0.3 |

### Plain builds, and step 4 without step 3

The review of the design asked for both. [raw/9700x/gaps4.txt](raw/9700x/gaps4.txt) has twelve more seeded builds, and [raw/9700x/plain.txt](raw/9700x/plain.txt) twelve that differ only in placement, without the stores that serve no purpose (`WF_PROTO_GAPS` without `WF_PROTO_STORES`). `U24q` is `U34q` without step 3 (`WF_PROTO=4u`). [gaps6.txt](raw/9700x/gaps6.txt) and [plain6.txt](raw/9700x/plain6.txt) are the same two comparisons for step 4 alone at that price, `Q4` (`WF_PROTO=4`). In % of today (`scripts/9700x/pairtable.py`):

| | Builds | Lua, 5 scripts | speedtest1 | `radbin` | `radlink` |
| --- | --- | ---: | ---: | ---: | ---: |
| **Steps 4, 2 and 3** | seeded | **-2.9 ±0.3** | **-4.2 ±0.2** | -0.4 ±0.3 | +0.4 ±0.3 |
|  | plain | **-1.9 ±0.4** | **-5.0 ±0.2** | +0.6 ±0.4 | +0.6 ±0.4 |
| Step 4 alone | seeded | -1.6 ±0.4 | -3.8 ±0.2 | -0.6 ±0.4 | -0.8 ±0.6 |
|  | plain | -0.6 ±0.3 | -3.8 ±0.2 | -0.7 ±0.3 | +0.1 ±0.4 |
| Steps 4 and 2 | seeded | -2.5 ±0.3 | -3.6 ±0.2 | -0.8 ±0.3 | -0.1 ±0.4 |
|  | plain | -2.0 ±0.3 | -4.0 ±0.4 | -0.4 ±0.4 | +0.1 ±0.4 |
| Step 2 alone | seeded | -1.4 ±0.2 | +0.3 ±0.2 | -0.1 ±0.3 | +0.5 ±0.3 |
|  | plain | -1.5 ±0.4 | +1.3 ±0.3 | -0.2 ±0.3 | -0.2 ±0.4 |
| Step 2 on top of 4 | seeded | -0.9 ±0.3 | +0.2 ±0.2 | -0.2 ±0.2 | 0.0 ±0.6 |
|  | plain | -1.2 ±0.3 | -0.3 ±0.1 | +0.2 ±0.4 | -0.1 ±0.4 |
| Step 3 on top of both | seeded | -0.4 ±0.3 | -0.6 ±0.2 | +0.4 ±0.3 | +0.6 ±0.3 |
|  | plain | +0.1 ±0.3 | -1.0 ±0.3 | +1.0 ±0.4 | +0.5 ±0.5 |

Seeded:

| User cycles, 12 seeds | Today, M | `U`: 2 | `U24q`: 2, 4 | `U34q`: 2, 4, 3 |
| --- | ---: | ---: | ---: | ---: |
| arithmetic | 231 | -6.0 ±0.2 | -6.3 ±0.2 | -7.5 ±0.4 |
| calls | 128 | +0.1 ±0.3 | -2.5 ±1.3 | -0.7 ±1.2 |
| closures | 403 | -2.4 ±0.7 | -4.7 ±0.6 | -5.6 ±0.7 |
| strings | 260 | +0.8 ±0.6 | +0.2 ±0.9 | +0.7 ±0.6 |
| tables | 302 | +0.9 ±0.5 | +1.1 ±0.5 | +0.5 ±0.7 |
| **Lua, all five** | 1323 | -1.4 ±0.2 | -2.5 ±0.3 | -2.9 ±0.3 |
| **speedtest1** | 1602 | +0.3 ±0.2 | -3.6 ±0.2 | -4.2 ±0.2 |
| `radbin` | 229 | -0.1 ±0.3 | -0.8 ±0.3 | -0.4 ±0.3 |
| `radlink` | 2418 | +0.5 ±0.3 | -0.1 ±0.4 | +0.4 ±0.3 |

Plain:

| User cycles, 12 seeds | Today, M | `U`: 2 | `U3`: 2, 3 | `U24q`: 2, 4 | `U34q`: 2, 4, 3 |
| --- | ---: | ---: | ---: | ---: | ---: |
| arithmetic | 231 | -5.8 ±0.3 | -6.0 ±0.3 | -6.4 ±0.4 | -7.6 ±0.3 |
| calls | 120 | -0.1 ±0.5 | -0.9 ±0.5 | +7.4 ±0.6 | +6.8 ±0.6 |
| closures | 390 | -1.6 ±1.1 | -1.4 ±1.1 | -4.6 ±1.0 | -2.9 ±1.1 |
| strings | 259 | +0.2 ±0.7 | +1.0 ±0.8 | -0.6 ±0.5 | +0.3 ±0.5 |
| tables | 299 | +0.0 ±1.0 | -0.6 ±1.0 | -0.2 ±1.1 | -1.3 ±1.1 |
| **Lua, all five** | 1299 | -1.5 ±0.4 | -1.6 ±0.3 | -2.0 ±0.3 | -1.9 ±0.4 |
| **speedtest1** | 1588 | +1.3 ±0.3 | -0.2 ±0.3 | -4.0 ±0.4 | -5.0 ±0.2 |
| `radbin` | 224 | -0.2 ±0.3 | +0.8 ±0.3 | -0.4 ±0.4 | +0.6 ±0.4 |
| `radlink` | 2403 | -0.2 ±0.4 | +0.1 ±0.3 | +0.1 ±0.4 | +0.6 ±0.4 |

Step 4 alone, seeded and then plain:

| User cycles, 12 seeds | Today, M | `Q4`: 4 | `U24q`: 4, 2 |
| --- | ---: | ---: | ---: |
| arithmetic | 233 | -2.0 ±0.5 | -7.3 ±0.6 |
| calls | 128 | -1.2 ±1.4 | -2.3 ±1.1 |
| closures | 398 | -3.4 ±0.8 | -3.7 ±0.6 |
| strings | 259 | +0.1 ±0.5 | +0.6 ±1.0 |
| tables | 304 | -0.5 ±0.5 | +0.1 ±0.7 |
| **Lua, all five** | 1322 | -1.6 ±0.4 | -2.5 ±0.3 |
| **speedtest1** | 1602 | -3.8 ±0.2 | -3.7 ±0.2 |
| `radbin` | 229 | -0.6 ±0.4 | -0.8 ±0.3 |
| `radlink` | 2438 | -0.8 ±0.6 | -0.8 ±0.7 |

| User cycles, 12 seeds | Today, M | `Q4`: 4 | `U24q`: 4, 2 |
| --- | ---: | ---: | ---: |
| arithmetic | 231 | -0.9 ±0.3 | -6.0 ±0.4 |
| calls | 120 | +7.3 ±0.6 | +7.6 ±0.6 |
| closures | 387 | -3.3 ±0.8 | -3.8 ±0.7 |
| strings | 258 | -0.1 ±0.5 | -0.4 ±0.6 |
| tables | 297 | -0.2 ±0.7 | -0.5 ±0.9 |
| **Lua, all five** | 1294 | -0.6 ±0.3 | -1.7 ±0.2 |
| **speedtest1** | 1585 | -3.8 ±0.2 | -4.1 ±0.2 |
| `radbin` | 224 | -0.7 ±0.3 | -0.4 ±0.5 |
| `radlink` | 2395 | +0.1 ±0.4 | +0.1 ±0.4 |

In plain builds `calls` is slower with step 4, at every placement. That is the number of stores, as the next section shows. And step 2 alone makes speedtest1 1.3% slower there, which it doesn't on top of step 4. So step 4 comes first.

### Why one build says nothing

The first timings, with today's placement and three pads ([run.p0](raw/9700x/run.p0.txt), [p16](raw/9700x/run.p16.txt), [p32](raw/9700x/run.p32.txt)) and with five link orders ([orders.txt](raw/9700x/orders.txt)), read 7% to 9% slower for step 4 on `calls` and `tables`.

- **`tables` was real.** One function carries it, `lua_pushvalue` ([mix3.txt](raw/9700x/mix3.txt), arm `f_push`: +4.2%). With pushes counted in full it gives up two pushed registers for two slots.
- **`calls` was luck.** `luaD_precall` carries it ([mix1.txt](raw/9700x/mix1.txt)). Its code was then linked in by hand with changes (`scripts/asmfun.py`, [mix2.txt](raw/9700x/mix2.txt), [mix3.txt](raw/9700x/mix3.txt)): four stores without a purpose anywhere in it win everything back, while four loads, four fillers and refreshed registers do nothing. By the number of extra stores:

| Extra stores | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 8 | 12 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Step 4's code | +8.0% | +8.3% | +4.9% | -1.4% | -1.5% | +7.6% | +6.7% | +7.5% | +10.9% |
| Today's code | -1.1% | | +6.7% | | +7.2% | | | +10.7% | |

Today's code has as many stores as step 4's with four more. So it sits in a narrow best place, and any change would leave it.

- **What the counters say** ([pmc3.txt](raw/9700x/pmc3.txt)): the slow case loses 3.9 cycles per call in `ex_no_retire.other`. Loads, divisions and mispredicts are the same.
- **The microbenchmarks** ([micro.txt](raw/9700x/micro.txt), [micro2.txt](raw/9700x/micro2.txt), from `scripts/micro/`): a store, K other stores and a load of the first one's value, in a chain. Up to K = 15 the value passes for free, and from 16 on it takes about 8 cycles. With a `call` in between the limit is one lower, and with a frame's two pushes three. A distance that changes from turn to turn costs nothing. So why fewer stores can be slower is still open.

### Instructions

[raw/today.txt](raw/today.txt) has what K-RA's own operations cost today, by cause, in % of all instructions with their loads and stores. [raw/runs.txt](raw/runs.txt) has every version's instructions, loads and stores against today's. Both are from callgrind (`scripts/cg.sh`: `--dump-instr=yes --collect-jumps=yes --cache-sim=yes --skip-plt=no`).

**Controls** ([raw/controls.txt](raw/controls.txt)):

- **Flow:** in every block that ran, the edges in and out add up. None is off, in any program.
- **Entries:** `scripts/once.c` enters a loop once for ten turns, and twice for five. Both come out.
- **Today's code:** the driver's count of it equals callgrind's in every covered function.
- **Coverage:** 99.97% to 76.7% of the instructions, by program. The rest is glibc and BLAKE3's assembly.
- **Not needed:** the plan had controls for prices of code that doesn't run: a planted load, and a `switch` in both forms. Since every version ran, no price was used. [raw/switches.txt](raw/switches.txt) shows that each large `switch` kept its jump table in every version.

**The bound for step 5's one-loop registers:** [raw/loops.txt](raw/loops.txt), at most 0.23% of the instructions even if a register were always free.

**The work of a price pass on `sqlite3.c`:** [raw/work-sqlite3.txt](raw/work-sqlite3.txt).

### Correctness of the prototypes

Every version passes B2's checker (`--opt-verify`) and c-testsuite's 220 programs, and gives today's output on all programs. Of Csmith's programs 1,024 were compared with clang's at `-O1`, `-O2` and `-O3`: seeds 1 to 150 (full step 4 with step 5), 401 to 700 (`S34`, `S234` and with step 5), 701 to 860 (`S34h`, step 4 alone), 861 to 1000 (`S234h`), 1001 to 1300 (`U34`) and 1301 to 1450 (`U34q`). **What B2's checker finds:** `scripts/faults.py` plants one fault at a time into `U34q`, at random places of `sqlite3.c` and `lvm.c` ([raw/faults.txt](raw/faults.txt)): a store left out at a block's start or behind a definition, a register taken for full behind a call, a load left out at a block's end, and a copy kept when its register is written. Of 839 faults 654 made wrong code, and the checker refused every one of them. 180 changed nothing in the object, and 5 only picked another scratch register for one load (their code was compared by hand).

An early version put two values into `rbx`, which Csmith found: a variable's move that needs no instruction still makes its register busy.

`radlink`'s objects come from `coff-objects.py 240` of the record `wavefront-inline-programs-6090-2026-12-24`, `radbin`'s input from the 9700X's `6315-agy` directory (SHA-256 `dd446b93…`), and speedtest1.c from SQLite 3.53.2.
