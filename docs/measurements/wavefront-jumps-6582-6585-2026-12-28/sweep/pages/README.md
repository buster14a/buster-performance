# Which tables the eight corpora use

This is an observation build of 2702e2b9a6bc, run on Cloud. The probe
reports once at successful process exit. The separate object check
compiled the 1,841 units of the gate inventory in both modes. All
3,682 objects matched the uninstrumented build byte for byte. The
hash of that sorted SHA-256 list is in receipt.txt. The probe never
runs on the timing machine.

Each row in counts.tsv is one fresh process on the standard input
for the named corpus. `readers` counts calls to start a body, `fresh`
counts the first request for facts on a new body and `reused` counts
subsequent reads of an already indexed capture. A body can finish
without asking for any facts. Origin scans count walks, windows count
64-token chunks of those walks and candidates count set bits before
checking the next token. Address hits include possible label addresses
after &&, including ordinary Boolean operations on identifiers. `current_rows`
counts initializations of name rows across generations. `lists` counts
crossing tests. `copies` counts positive decisions after the initializer
test. See the [stress tables](../../verified/) for the
other work counters.

The last four columns give distinct 4 KiB pages per table covered by
the ranges of rows used during the process. The probe keeps the real
page offset of each table. These are counts of the pages spanned by
rows. They can include the unused part of a row and a page can belong
to two tables. They are separate from the process's minor faults and
peak RSS. A read of a fresh anonymous page followed by a write can
cause two minor faults. Other data, code and placement also affect
these process totals.

* In cc, SQLite makes 2,544 reader starts and asks for facts 115
  times. There is no origin or label walk. The 158 name initializations
  span 35 pages. In opt they span 41 pages.
* RAD Debugger makes 285 list queries in cc and 474 in opt. The two
  runs make 13 and 19 origin walks respectively, with no grammar walk
  and no positive copy decision. Its name rows span 105 and 116
  pages. Only musl and c-testsuite need any target, scope or repeat
  pages in this run.
* The [uninstrumented Cloud runs](../../verified/recovery/peak-medians.tsv)
  saw 63 and 84 additional minor faults on SQLite, 204 and 240 on
  RAD Debugger. The direction and size are consistent with sparse
  first touches. These observations cannot assign an elapsed time
  cost to the table.

## Reproduce

Use the [vector driver build](../../) in a fresh source tree, with
the patch and header below. RECORD is the absolute directory holding
this note. Build both drivers into DRIVERS. Use peak.c for one
invocation per mode and input, keeping its stderr. The two paths are
the same since only the first arm runs. The first two columns of
stdout identify each corresponding jump-rows line on stderr.

```sh
git apply "$RECORD/probe.patch"
cp "$RECORD/touched.h" src/buster/compiler/
# Build cc and opt with drivers.flags and BUSTER_HOST_ARCH=vector.
sed 's/i < 6u/i < 1u/' "$RECORD/../../peak.c" > "$WORK/once.c"
clang -O2 -Wall -Wextra -Werror -I. "$WORK/once.c" -o "$WORK/once"
"$WORK/once" "$INPUTS" "$SCRATCH" "$DRIVERS" "$DRIVERS" $(pkg-config --cflags freetype2) \
    -isystem "$(clang -print-resource-dir)/include" \
    -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include \
    > "$WORK/order.tsv" 2> "$WORK/rows.tsv"
paste <(tail -n+2 "$WORK/order.tsv" | cut -f1,2) <(grep '^jump-rows' "$WORK/rows.tsv" | cut -f2-)
clang -O2 -I. "$RECORD/../../corpus.c" -o "$WORK/inventory"
"$WORK/inventory" "$WORK/out" "$INPUTS" "$DRIVERS/buster-cc" "$DRIVERS/buster-opt"
(cd "$WORK/out/objcheck" && sha256sum -c --quiet "$REFERENCE")
```

Generate REFERENCE in the uninstrumented inventory's objcheck
directory with `LC_ALL=C find O0 O2 -type f -name '*.o' | LC_ALL=C sort | xargs sha256sum`.
