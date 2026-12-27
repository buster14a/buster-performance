# Shared text stage for [step 3](https://github.com/buster14a/buster/issues/6433)

**Pass. Use `scan6` for all three compilers.** On the 9700X its four
fresh medians are 13.19–13.28 cycles/token versus a limit of 14 and an
estimate of 7. The largest upper endpoint for an individual fresh median
is 13.46 rounded up. On a per-token basis it takes 35.20 instructions,
0.062–0.063 branch misses, 2.65–2.67 IPC and 2.55–2.60 ns. This isolates
the text stage. The language's compilation advantage over C still
requires timing the whole program through object output.

| Second comparison, fresh median cycles/token | Pad 0 | 1056 | 2112 | 3168 |
| --- | ---: | ---: | ---: | ---: |
| `scan3`, dense stream, repeated control | 14.60 | 14.38 | 14.48 | 14.53 |
| `scan4`, specialized comment and quote handling | 13.69 | 13.64 | 13.70 | 13.68 |
| `scan5`, batch repairs on 4 | 14.66 | 14.63 | 14.69 | 14.67 |
| **`scan6`, alignment and decimal pairs on 4** | **13.19** | **13.28** | **13.19** | **13.21** |
| `scan7`, batch repairs on 6 | 14.22 | 14.23 | 14.13 | 14.19 |

Batching repairs cut branch misses, but the extra instructions cost more.
The chosen build's other states give 13.23–13.38 cycles/token after light
work and 13.05–13.11 in steady operation. The SHA-256 of [scan.c](scan.c)
is `8c180e435646fae1aaa0f0e8c08fead54b506d798c7913b3223f58cbac7e892f`.

## What is timed

Read all 94 `all/*.bbb` files before the interval, in bytewise sort order.
The [pinned set](../programs/results/inputs.lock) has 10,207,316 bytes and
2,265,184 tokens. Start with empty token columns and an empty name table.
Initialize the keywords and scan each file once with the same name table,
reusing the columns for the next file. Check 47,541 distinct non-keyword
spellings and the token total. There is no pre-tokenized input or saved
dictionary. Each front end pays for local dictionaries and type lookup
during compilation. The text stage includes global interning.

* `scan1` classifies 64 bytes with a two-register table. Carry generation
  and propagation mark comments and detect a second semicolon. Prefix XOR
  finds strings after excluding comments. The scanner checks escapes,
  characters, integer overflow, number syntax and long names. It resolves
  operators across blocks by longest match. It compacts starts and first
  bytes after words. Lengths use byte differences, with absolute ends
  for words covering a full block. A 32-byte zero-masked load supplies
  the probe key. The full spelling decides equality even on a collision.
* `scan2` adds a direct-mapped cache for nonempty words up to 27 bytes.
  Their zero-padded spelling, kind and 32-bit ID fit in 32 bytes. Longer
  words still pass through the full table. Both revisions compact token
  indices from each group of 64 tokens before the lookups.
* `scan3` also extracts word positions from the token-start mask, producing
  one dense stream of 16-bit indices in each 8 KiB tile. Carry at most one
  unfinished word to the next tile. The sparse long-word path marks the
  affected lengths before lookup. Different spellings remain distinct
  when a cache line is replaced or the table grows.
* `scan4` moves quote, comment and bad-byte handling into blocks with a
  relevant byte or incoming carry. `scan5` additionally probes up to 128
  words before resolving misses in order. A hit always has a stable ID.
* `scan6` applies 64-byte cache alignment and a packed decimal conversion
  to `scan4`. `scan7` does the same for `scan5`. For one to sixteen
  decimal digits, reuse the loaded spelling, subtract '0', right-align
  the digits and combine pairs into groups of four and then eight.
  Every other case goes through the full number grammar.

[The interface](text.h) requires a readable interval of exactly the input
length, no terminator or alignment. Keep input alive while its name table
is in use. The caller supplies zero-initialized `Tokens` and calls `t_init`
on a fresh `TNames`. `t_scan` grows the three columns, with 64 private
spare entries for overlapping vector stores. It returns the token count
and an EOF entry at the file length. Read ID only for a word or literal.
Keywords have their kind as a fixed ID. Names and literal spellings get
successive IDs at first use. Integers and character values use u64,
reals have the bits of a binary64 conversion and strings retain their
spelling. A failing scan exposes the valid token prefix and the earliest
fault byte and class. Discard its table after a failure. Release the two
allocations with `t_free` and `t_release`. This interface is for files
smaller than 4 GiB minus 256 bytes.

## Checking it

`plain.c` is a separate, byte-at-a-time test oracle with a different
interner and numeric parser. It shares the public vocabulary and memory
management. It is absent from the meter and compiler executables. Compare
positions, kinds, IDs, every spelling and value, and on error the prefix,
first byte and reason. [Checks](results/checks.txt) include the 94 files,
every category, arithmetic limits and sanity programs, all 25 refusal
inputs (one lexical refusal), ASan + UBSan, and a mutation that removes
compound operator recognition. The last line requires that mismatch.

The synthetic suite puts each planted case at all 64 starting offsets.
It tests every pair of punctuation spellings, all lengths from 0 to 4,224
against an inaccessible page, and ±65 bytes around each of 15 multiples
of 8,192. Additional random cases alternate between the two guard pages.
A separate test interns 120,000 names including long common prefixes,
then checks them in reverse order in another file.

## Measurements

Each sample uses a fresh process pinned to CPU 2 under the 9700X lock,
with the official Clang and CPU flags from [the control](../control/build.txt).
The implementations, four pads and three preceding states rotate in
complete rounds. Each comparison first checks each participating
scanner against the oracle. The measurement programs link the same
scanner objects without that oracle. The primary condition `fresh` begins
after reading the inputs. `light` first runs 150 ms of integer arithmetic,
`steady` at least 150 ms of complete scanning passes with fresh tables.
Both end before the measured pass. A new process is used even in the
steady condition. The four events (cycles, instructions, branches and
branch misses) count user mode in one group, requiring at least 99.5%
running time. Wall time includes enabling and disabling that group.
`cycles_per_ns` is an effective rate over the measured interval.
Summaries are marginal medians per token with the 25th and 75th
percentile order statistics for cycles. Compare each placement to 14.
The cycle intervals use two binomial tails of at most 2.5% for an
individual median, assuming independent rounds. They do not account for
selecting among implementations or correlated clock changes. IPC divides
the median instruction count by the median cycle count.

The [five-round pilot](results/pilot.txt) used the first implementation
alone. The [first comparison](results/first.tsv) used 15 rounds for
`scan1` through `scan3`. The [second](results/second.tsv) used 13 for
`scan3` through `scan7` to stay within the lock budget. The shared arm
allows inspection of drift. [First](results/first.txt) and
[second](results/second.txt) receipts retain all samples. The lock
listed a zero-second gzip process before the build of `scan4` and
`scan5`. Both PID 3190068 and its parent 3190066 had exited by the
follow-up. That was a build only. Its settling check reported 0.03
busy CPUs.

## Reproduction

From this directory's parent with the step 2 inputs verified, a clean
buster checkout at the control revision and a new scratch directory, run

```sh
bash text/verify.sh "$inputs" "$scratch/check" "$buster"
bash text/versions.sh "$scratch/versions"
clang -O2 -Wall -Wextra -Werror control/summary.c -o "$scratch/summary"
bash text/record.sh "$scratch/recompute"
```

`record.sh` checks the round order, the four placements, participation,
token totals and counter validity, then recomputes both checked-in tables.
`versions.sh` reads the seven archived revisions from Git. Fetch their
listed commits first in a shallow clone. It checks the source hashes in
the build receipts. In the 9700X work directory described in
[step 2](../programs), keep the same `bin/` and `inputs/` for all arms.
Stage each revision's `text/` directory and its `control/` files in
turn. Retain the newest scripts for the comparison.

```sh
for v in scan{1..7}; do
    cp -R "$scratch/versions/$v/." .
    bash control/hold.sh bash text/build.sh "$v" >"$v.build" 2>&1
done
bash control/hold.sh bash text/paired.sh 15 scan1 scan2 scan3 >text-pair.log 2>&1
bash control/hold.sh bash text/paired.sh 13 scan3 scan4 scan5 scan6 scan7 >text-second.log 2>&1
```

Copy the logs back, run `bash control/receipt.sh text-pair.log` to omit
other holders' commands, and pipe that output to `"$scratch/summary" 15 36`.
For `text-second.log` use `13 60`. The receipts retain the load and
process samples and any busy or settling warnings. For `scan4`–`scan7`,
the two matched builds ran in parallel in separate source directories
sharing the same output directory, one hold per pair. The example runs
them separately. Inspect the linked pad-zero executables with
`bash text/code.sh bin/scan{1..7}0` for [static counts](results/code.tsv).
The measured builds' hashes are in the corresponding `*.build.txt`
receipts.

## What changed in the loop

On the first comparison's fresh samples, the largest placement median
went from 19.66 cycles/token with the original lookup to 16.88 with a
short spelling cache and 14.56 with dense word positions. Instructions
fell from 51.77 to 47.58 to 39.47 per token. Branch misses fell from
about 0.128 to 0.081 to 0.064. `scan3` retired 2.71–2.73 instructions
per cycle. At an idealized eight instructions per cycle for simple
one-op instructions, its instruction count alone would cost 4.93
cycles/token. Charging 25.6–35 cycles per miss suggests another
1.64–2.27 cycles if paid serially. Those are estimates. Adding a
misprediction penalty to the observed cycle count would double-count
it. The measured result already includes load dependencies, stalls and
branch effects.

The unpadded executable's `t_scan` uses `vpermt2b` on the input bytes
and four `vpcompressb` sites in `scan3` and later. `pext` selects
positions for the dense stream. Lookup uses a masked 32-byte read and
two `vaesenc` instructions as a mixing function before exact comparison.
The listed text routines total 8,085–9,184 bytes across builds, below
the 32 KiB L1 instruction cache. That does not establish residency or
fit in the op cache. The 512 KiB short-word cache, about 27 KiB of
tile scratch, 256 KiB of hash slots and more than a MiB of populated
entry data together exceed the 1 MiB L2. Locality and the frequency of
full probes therefore matter. The stage timer includes initialization
and cold output storage. Its PMU counts exclude kernel work and its
wall time includes page faults. It excludes process startup, file reads
and all of parsing, typing, generation and output. Only a complete
compilation can answer the speed question.
