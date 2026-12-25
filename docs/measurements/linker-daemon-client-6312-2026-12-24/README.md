# What a daemon's request has of its client (buster#6312), 2026-12-24

[buster#6383](https://github.com/buster14a/buster/pull/6383) sends `buster-ld`'s daemon the client's directory, its identity, `LD_RUN_PATH`,
`LD_LIBRARY_PATH` and umask with each request. Its last review asks for a matched run of the daemon and of ordinary links. Everything here is of the
pull request's head `c3d60e669` against its merge base, main `ce8d26ea8`.

## Result

- **Unchanged relinks:** the daemon takes 0.6 to 0.7 us more a request, the client's whole run 0.5 us less for the 543-argument line and 0.2 us more
  for one small object.
- **Ordinary links** (`wf_bench --linker`): five of six rows are within the 1% gate and every output is the same file. **One row is over it:** one small
  object on one lane, 1.016 [1.012, 1.020].
- **That row is the code's layout, not work.** The same executables run the same instructions, within 0.01%. With 20 random layouts of each build, the
  user cycles differ by 0.00% [-0.27, +0.26] and the time by +0.25% [-0.46, +0.96].
- **Edited relinks through the daemon:** every edit takes main's path, and none counts against the change.

| Unchanged relink | Timed | main, us | here, us | here - main, us, 95% | rounds |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects (543 arguments) | the daemon's answer | 71.7 | 72.4 | +0.7 [+0.7, +0.8] | 8000 |
| 512 C objects (543 arguments) | the client, start to exit | 168.0 | 167.6 | -0.5 [-0.7, -0.3] | 8000 |
| one small object | the daemon's answer | 12.6 | 13.1 | +0.6 [+0.5, +0.6] | 8000 |
| one small object | the client, start to exit | 73.7 | 73.9 | +0.2 [+0.1, +0.3] | 8000 |


The two holds alone are in `results/per-hold.md`: the daemon's difference was +0.5 and +1.0 us for the 543-argument line.

## The row over the gate

`results/gate/report.md` is the tool's whole report. The change adds nothing to a link without a daemon but two empty strings in `ForeignCommand` and a
test of them in a search that this link doesn't make. `foreign_driver_link` and `foreign_open_input` grew by 32 and 16 bytes, so the hot functions
behind them moved by 16 to 112 bytes against those before them. The tool's four placements move all of the code together, so all four have that same
change in them.

Four runs of one small object on one lane on CPU 2, each one hold with all arms once a round in a new order (`results/counts/holds.txt`):

| Run | Executables | Time, here / main | User cycles | User instructions |
| --- | --- | ---: | ---: | ---: |
| `page2` | eight offsets over a page, links back to back | +0.35% | +0.40% | +0.02% |
| `cold4` | the tool's own, 4 ms idle before each link, another link line | +0.28%, -0.39% | -0.29%, -0.16% | -0.02% |
| `cold4` | four of `page2`'s offsets, in the same hold | -0.40%, +1.09% | +1.17%, +0.97% | +0.02% |
| `exact6` | the tool's own, its link line and its way to start a link | +0.68% | +1.97% | -0.01% |
| `lay` | 20 random layouts of each build, as `exact6` | +0.25% [-0.46, +0.96] | 0.00% [-0.27, +0.26] | -0.01% |

`cold4` has two values where both of its sets of counters have the measure. In `exact6`, a second copy of main's executables took 0.11% less time than
main and 0.19% more user cycles. One layout is worth about 1% of this link's time: the standard deviation over main's 20 layouts is 1.2%.

## What was run

- **Host:** the Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, each hold under two minutes.
- **Builds:** `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release --target buster-ld` with CI's toolchain in a container.
- **Unchanged relinks:** the scripts of [linker-daemon-beside-6107-2026-12-24](../linker-daemon-beside-6107-2026-12-24/README.md), with a request of the new
  form for the head's daemons (`scripts/relink.c`, `warm.sh`, `queue.sh`, `setup.sh`, `pads.sh`); two holds of four sets of eight fresh daemons. Its README has
  the inputs. `scripts/stats.py results` and `scripts/perhold.py results` make the tables.
- **The gate:** `wf_bench --linker` of [buster#6322](https://github.com/buster14a/buster/pull/6322) at `0cc9e5ac6`, not merged yet, with
  `BUSTER_LINKER_ONLY=hello_pie,synth_o,synthcpp_g,daemon`. Its seven other inputs were not timed.
- **The counters:** `scripts/counts.c` and `run5.sh` as `exact6` and `lay` ran them; `page2` and `cold4` ran earlier forms of it, without `posix_spawn` (`page2`
  also without pauses and fresh copies). `scripts/page.sh` and `layouts.py` link the layouts. `an.py`, `an5.py` and `anl.py` make `results/counts/*.md`.

Two earlier tries of the counter runs ended within a second, since six counters don't fit at once and one sample shared its counters. They have no results here.

`ARCHIVED.tsv` says how to get the raw samples back, and `sha256.txt` has the executables' hashes.
