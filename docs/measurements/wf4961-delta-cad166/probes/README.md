# Replaying the compiler censuses

These are throwaway data collectors from the development work. Each
patch applies directly to the pinned Buster tree. They intentionally
write native binary records and can be very slow. Use the ordinary
release compiler to measure throughput.

The [build script](../build-variant) accepts the names in
[trees.tsv](trees.tsv) as well as ordinary variant names. It checks
the full source tree for each probe. `instr-ledger1` includes the
entire `ledger1` design. The other probes describe the reference.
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
