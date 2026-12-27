# Reproducing the comparison

## Check the saved evidence

Keep this directory next to [the #4961 record](../wavefront-4961-strict-10x-2026-12-26/). From here, `bash verify.sh` needs Clang, GNU userland and those local headers. It builds [report.c](report.c) and [account.c](account.c) in scratch, checks the raw rows, recomputes all five tables, compares the results and verifies the record hashes. No benchmark machine or compiler checkout is needed to do that.

The source pin is in [pin](pin). The historical lab files come from [buster-performance 564d0fa5df18](https://github.com/buster14a/buster-performance/tree/564d0fa5df183349ce5dafee7962e0eb1111f76e/docs/measurements/wavefront-4961-strict-10x-2026-12-26). The experiment reuses `lab/align.c`, `lab/sample.c`, `lab/read.h`, `lab/events.h` and `patches/strict.diff` from there. [The four-arm timing driver](quad.c) uses the current compiler pin's `wf_bench.c` and corpus definitions through the earlier sampler.

## Build in a private directory

Use the repository's pinned Clang 23.1.4 and its linker on x86-64 Linux. The build host must support the requested ISA to run the local checks. Set `ROOT` to an absolute, clean buster checkout at the exact pin. With this record as the working directory and the environment's CI toolchain staged, run

```sh
export REC="$PWD" ROOT=/absolute/path/to/buster
export RUN=$(mktemp -d /path/with/space/wf6519.XXXXXXXX)
export PATH=$(BUSTER_SOURCE_ROOT="$ROOT" ~/.cache/buster/ci-tools/session-toolchain stage):$PATH
for step in prepare tools inputs drivers census check inspect; do
    bash "$REC/rebuild.sh" "$step" || exit 1
done
```

[rebuild.sh](rebuild.sh) reconstructs the eight source overlays, leaving the source checkout unchanged. `od` is unpatched. The `i` prefix applies the separate strict control to each build. [build-one.sh](build-one.sh) uses `BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags` and the pin's `tools/wavefront/drivers.flags`. It links the normal baseline first, then matches low addresses using the earlier lab's assembly padding outside functions. [Shifts](data/shifts.tsv) record driver, symbol, observed address, target address and added bytes. [The primary](data/layout-0.log) and [independent](data/independent-layout-0.log) placement checks each require 7/7 symbols at offsets 0, 528, 1,584 and 3,232, giving four distinct low 12 bits per symbol. Other functions can move. See [tool hashes](data/tools.log) and the executable hashes in the hold logs. The archived results contain no binaries or corpus source.

`check` runs [members](check-members.sh), [include and replay](include.sh) and [fragmented driver input](io.sh) locally. Their receipts are in [tests](tests/). The FIFO writer's short-write status can vary with scheduling. [count.sh](count.sh) and [tokens.sh](tokens.sh) instrument separate disposable builds. Never use these for timing.

## Run on the 9700X

Follow the pinned repository's [benchpress rules](https://github.com/buster14a/buster/blob/26024aa7ff434c8013c06b9e750b89f694c0c2c9/docs/commands/benchpress.md). Transfer `bin/{wf_bench,wf_gates,quad,dense,sample,tokens,count-??}`, `zen5`, `pin`, `pads/`, `wavefront-inputs/` and `fixtures.tar` from `RUN`, plus `hold.sh`, `check.sh`, `fixtures.sh` and `campaign.sh` from this record into a new private benchmark directory. Set the two scripts' owner strings to the replay session. Use the same headers as [host.log](data/host.log) and the pinned fixture toolchain as in [siblings.log](data/siblings.log). From the private directory run

```sh
set -eu
tar xf fixtures.tar
mkdir -p data raw wavefront-inputs/raddebugger/build
bash hold.sh host >data/host.log 2>&1
bash check.sh siblings >data/siblings.log 2>&1
bash campaign.sh default >campaign.log
bash hold.sh census >data/census.log 2>&1
bash fixtures.sh >validation.tsv
bash campaign.sh independent >independent.log
bash hold.sh dense >data/dense.log 2>&1
bash hold.sh cache >data/cache.log 2>&1
```

The scripts take the shared lock for each bounded hold. In the recorded run validation and census holds were interleaved with the campaign. Each timed hold used CPU 2 alone with its sibling offline, Linux 6.18.50-2-lts, performance governor and transparent huge pages set to `always`. Fixtures can use multiple cores under their own separate holds. [campaign.log](campaign.log), [independent.log](independent.log), [data](data/) and [validation](validation/) record order, load, status, hashes and output. Copy the text evidence back before cleaning the private directory.

## Sampling and reduction

- Eight pinned projects total 1,594 units. Each placement and project uses two fresh executable copies per arm with equal-length paths. Every copy is invoked twice at a time. One warmup round is excluded. The balanced order `0 1 3 2 2 3 1 0` rotates the arm IDs modulo four each round, using the other copies in the mirror half. Arms are `od of cd cf`. Timed `run` columns are mode, project, executable, round, position, copy ID, repeat, child count, wall ns, faults and max child RSS in KiB.
- `fresh` uses eight rounds with existing object destinations. `new` unlinks the destinations before each launch group, outside the timer, for four rounds. Both use a fresh process for every unit. `dense` uses eight rounds and fresh destinations. `native` and `independent` each use eight rounds, one process per list. Their `all` rows include the five singletons from `fresh`. The three-list sums stand alone. The campaigns ran 816,128 and 408,064 timed fresh-process compiler launches respectively, plus 512 dense and 1,536 per batch mode.
- Each launch measures `posix_spawnp` through `wait4`. The driver validates full object-list SHA-256 digests on fresh destinations for all four arms before timing and once on the final outputs after timing. This is a preflight and final check, with no digest work inside timed launches. Only lnk has `__TIME__` fixed to `12:34:56` for all arms and rounds. Both independent and native output hashes must also match fresh. Corpus and header hashes appear in the host log.
- Use the median time per copy over rounds for the second execution in each pair, average the two copies and sum project times within a placement. Report the ratio of equal-weight average times across placements. `first_speed` repeats this using first executions. `max_AA` and `max_BB` give the largest absolute deviation of the copy time ratio from one across placements. Faults and peak child RSS are means over second executions. Aggregate RSS is left at zero as it cannot be summed. The percentile columns enumerate all 256 ordered length-four resamples of the four paired placements, retaining the projects and copies together. Percentiles use linear interpolation at `q × (n − 1)`.
- [PMU](raw/pmu.tsv) and [cache](raw/cache.tsv) runs use five observations per group per build at pad zero. Sampler group masks 6 and 88 select core/cost and fetch/fill/L2, respectively. `WHOLE=1` counts the entire CPU during the launch loop, including harness and kernel. The groups are pinned and required to run for their full enabled time. The last three sample columns are wall ns, combined page faults and peak child KiB. [Musl](musl.tsv) divides event medians by the sum of [consumed tokens](raw/tokens.tsv) from the separately instrumented ordinary-direct run.
- [Census rows](raw/census.tsv) follow the exact project, arm and child counts in [the output index](raw/census-out.tsv). After `count` come flags, enabled, assigned, dirty count, queries, first-level misses, indexed probes, directory reads, empty reads, insertion probes, directory reads during insertion, initial/final resident store bytes, initial/final resident directory bytes, initial/final anonymous bytes, field count and object bytes. [account.c](account.c) checks per-unit flags, counts and object sizes against the ordinary-direct control, plus project digests against the timed preflights. [memory.tsv](memory.tsv) sums the footprints across children. They are never simultaneously live.
