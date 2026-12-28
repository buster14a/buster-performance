# Replaying the compiler censuses

These are throwaway data collectors from the development work. Each
patch applies directly to the pinned Buster tree. They intentionally
write native binary records and can be very slow. Use the ordinary
release compiler to measure throughput.

The [build script](../build-variant) accepts the names in
[trees.tsv](trees.tsv) as well as ordinary variant names. It checks
the full source tree for each probe. `instr-ledger1` includes the
entire `ledger1` design. The `chrono-` and `resident-` probes instrument
the builds named after their prefixes. The other probes describe the pin.
The readers here use relative includes. For instance, for `probek`
build into `$R/probek` and compile `hk.c` with `-I"$R"`.

| Probe | File descriptor | Records or reader |
|---|---:|---|
| probe | 1 | Stage and operation counters, `report.c` |
| probek | 1 | Operator and name histograms, `hk.c` |
| probeflat | 1 | Initializer counts, `viewflat.c` |
| probeinit | 1 | Initializer counts, `viewi.c` |
| probemac | 1 | Macro counters |
| probepp | 1 | Preprocessor counters, `ppview.c` |
| probemem | 1 | Allocation sizes |
| condprobe | 3 | Condition length, status, Boolean value and bytes |
| defprobe | 3 | Definition counts |
| ep | 1 | Expression counters |
| ifprobe | 3 | Conditional token samples |
| kin | 1 | Statement tokens, bindings and field metadata |
| instr-ledger1 | 9 | Definition registrations, reservations, publications, identifier and macro totals |
| chrono-main | 9 | Entry time, phase durations and event counts, read with `analysis/phase.c` |
| chrono-harbor2 | 9 | Same markers on the integrated design |
| resident-harbor2 | 9 | General slab residency after producing the object |
| resident-wake6 | 9 | Same census after removing four masks |
| resident-shelf2 | 9 | Same census with four short columns and two masks |
| resident-shelf3 | 9 | Same census with all six columns on one page |
| resident-shelf4 | 9 | Same census with queues and indexes sharing the medium header mapping |
| resident-shelf5 | 9 | Medium header mapping also holds short raw input windows |
| resident-shelf6 | 9 | Remove redundant and speculative page population |
| resident-shelf7 | 9 | Move the first 20 KiB of payloads onto the header page |
| resident-shelf8 | 9 | Reduce the raw window and index footprint |
| resident-shelf9 | 9 | Reuse the constant-expression stack for the raw payload |
| resident-shelf10 | 9 | Also use the empty micro-op ring for interning |

## Resident pages

The eleven `resident-` builds mark allocation ranges at initialization and
call `mincore` on the general slab before exiting. Each report holds
2,048 native 32-bit words. `pages.c` uses that build's instrumented
`unit.c` for line numbers. It checks every tally and reports only
columns that are present. Here is a cloud replay.

```bash
v=resident-shelf3
"$E/build-variant" "$BUSTER" "$v" "$R/$v"
clang -std=c17 -O2 -Wall -Wextra -Werror "$E/probes/pages.c" -o "$R/pages"
cd "$R"
taskset -c 2 ./cold2 "$INPUTS" time 1 all "$R/base/main" "$R/$v/$v" "$RES" "$GUI" 9>slab.bin
./pages "$R/$v/src/buster/compiler/unit.c" <slab.bin >pages.tsv
awk 'NR==1 {for(i=1;i<=NF;i++)if($i~/_lazy_tile$/)l=i} $2==0{a[$1]+=$22;t[$1]+=$l} END{for(g in a) print g,a[g],t[g]}' pages.tsv
```

In the recorded runs the two-arm runner was `cold`. The updated
`cold2` has the same two-arm traversal. Use the zero pass to count
each input once. Each page with multiple owners goes to the last
overlapping allocation in the log. Interior columns registered on the
primary tile take precedence. Later growth outside the initialization
log is under `misc`. `resident` counts 4 KiB pages in that one slab
including artificial population by the driver. This excludes the
header slab, stack, executable and other mappings. It is not a
fault count. Mappings can vary between launches. The `tier` column
identifies dynamic (0), small static (1) and medium static (2) fronts.
Do not use the probe timings for throughput.

## Driver and compiler phases

The two chrono binaries write one 352-byte record per successful
compilation after the final time stamp. Descriptor 9 stays open over
exec. The first clock reading precedes BSS advice, the second is just
before the report and exit. Interior markers switch exclusive TSC
bins, including the transitions into and out of nested work. Each
record uses its own ratio of elapsed raw monotonic time to TSC ticks.
The reader checks the records against the order and unit counts of
the four-arm run. It sums the children of each project before taking
medians over the nonzero rounds. Columns are medians independently.

The outside interval is the parent time less that child interval. It
includes process launch, early startup, writing the report, teardown
and reaping. The inside interval includes instrumentation, system
calls, page faults and interruptions. Measure the perturbation against
the corresponding ordinary binary in the same round. The include bin
counts work in the cold include handler outside nested events. Later
processing of header contents accumulates in the ordinary stages.

The builds can be checked against the archived SHA-256 values with
these commands from the reproduction directory.

```bash
"$E/build-variant" "$BUSTER" chrono-main "$R/probe-main"
"$E/build-variant" "$BUSTER" chrono-harbor2 "$R/probe-harbor2"
clang -std=c17 -O2 "$E/analysis/phase.c" -o "$R/phase"
"$R/phase" "$E/queries/profile-chrono.txt" > "$R/phases.tsv"
cmp "$R/phases.tsv" "$E/analysis/phases.tsv"
```

For a fresh measurement use [the recorded command](../queries/profile-chrono.cmd)
in a scratch directory with executable copies of `main`, `harbor2`,
`cold2` and the probe builds as `t-main` and `t-harbor2`. Set up
`inputs` as for the ordinary runs. Send stdout to a new file.
Use that file as the sole argument of `phase`. The two additional
arms make this a perturbation experiment. Do not mix these samples
into the main tables.

## Macro census

Use the variables, reference compiler and cold runner built in the
[reproduction instructions](../README.md). `RES` and `GUI` hold
the Clang resource include directory and the GUI include directory
on the cloud. The compiler writes one 20-byte record for each input.
One timing round visits each project twice including round zero. The
timings collected during this replay have no performance meaning.

```bash
"$E/build-variant" "$BUSTER" instr-ledger1 "$R/census"
taskset -c 2 "$R/cold2" "$INPUTS" time 1 all "$R/base/main" \
  "$R/census/instr-ledger1" "$RES" "$GUI" 9>"$R/records.bin" >"$R/discard"
od -v -A n -t u4 -w20 "$R/records.bin" | awk '{$1=$1;print}' >"$R/measured"
awk 'NR>1 {print $4,$5,$6,$7,$8}' "$E/cloud/ledger1.tsv" >"$R/expected"
cmp "$R/expected" "$R/measured"
```

The 3,186 records in the original cloud run matched a second run from
the archived compiler patch byte for byte. The first generation of the
cold runner supplied that traversal. Both generations use the same
source order and compiler arguments.
