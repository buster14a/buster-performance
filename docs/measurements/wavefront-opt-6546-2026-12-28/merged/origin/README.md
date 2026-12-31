# Which declarations to construct before first use

[The shell review](https://github.com/buster14a/buster/pull/6786#issuecomment-8173420132) suggested delaying declarations only in includes. I kept the projection code fixed and varied which bindings to request immediately before lowering stored functions. Requesting every main-file type early cost **107,735 more instructions on shell** and **643,943 more on SQLite**, averaged over five estimates. The cost includes any saving from having those types ready later. All 90 objects and 18 binary O2 dumps matched the merged parent.

## Where the names come from

The unit of observation is the last file-scope binding write per identifier at the end of capture. Expansion runs are labelled by include depth. The trace records where that write occurred, including writes by the fast phrase reader. A declaration that leaves an existing binding alone need not generate a write. The source of a macro definition can therefore also be different from the recorded origin.

| Input | Last write | Bindings | Full type | Result alone | Neither | Lists read |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Shell | Main, ready | 635 | 201 | 324 | 110 | — |
| Shell | Main, list pending | 0 | 0 | 0 | 0 | 0 |
| Shell | Include, ready | 320 | 37 | 0 | 283 | — |
| Shell | Include, list pending | 1,183 | 17 | 187 | 979 | 204 |
| SQLite | Main, ready | 2,891 | 489 | 1,996 | 406 | — |
| SQLite | Main, list pending | 35 | 0 | 1 | 34 | 1 |
| SQLite | Include, ready | 315 | 10 | 0 | 305 | — |
| SQLite | Include, list pending | 1,916 | 1 | 25 | 1,890 | 26 |

[Four predefined names per input](units.tsv) have no declaration site. One received a full request on SQLite. These account for the remaining bindings in the [end-of-capture census](../reuse/names.tsv). Most main-file bindings are used, but the result alone suffices for 324 of 525 queried names in shell and 1,997 of 2,486 in SQLite.

I also compared both sets of identifiers with the [earlier trace](../../origin/README.md). Four [rows changed](different-sites.tsv) among 7,303 bindings. Each row gives the group bit, the bitmask of write sites, a full-type request, any result request and a pending-list read, in that order. The three shell names are `popen`, `pclose` and `isatty`. They also appear in shell.c around lines 252–258, but the last binding write on this revision is in the header. SQLite's `getline` is ready at the snapshot. The demand indicators on all four agree. The two revisions have different parents, so each trace is compared to its own object manifest.

## Fixed code with a one-byte choice

[The request loop](../../origin/start.inc) runs in every arm, including zero. The mask selects groups to construct on that walk. A pending group additionally asks the frontend to complete the parameter list. [The executable hashes](drivers.sha256) include the code sections, which match within each family. Each variant differs from zero by [one byte](differences.txt) in the data word. No part of the experiment is in the regular compiler.

The columns give extra estimated instructions relative to zero in the same pass. Each row gives the mean and observed range, rounded to whole instructions. [All five passes](repeats.tsv) alternate ascending and descending mask order. [The first pass](counts.tsv) includes the object and IR hashes. The ordinary counts in the [main report](../README.md) omit the origin labels and walk.

| Mask | Requested early | Shell | SQLite |
| ---: | --- | ---: | ---: |
| 1 | Ready main | 107,732 (107,715–107,743) | 583,419 (583,413–583,427) |
| 2 | Ready includes | 70,340 (70,323–70,351) | 77,047 (77,041–77,055) |
| 3 | All ready | 177,496 (177,482–177,510) | 665,147 (665,144–665,158) |
| 4 | Pending main | 0 (0–0) | 60,811 (60,797–60,825) |
| 5 | All main | 107,735 (107,729–107,743) | 643,943 (643,929–643,957) |
| 8 | Pending includes | 1,433,034 (1,433,031–1,433,045) | 2,589,095 (2,589,078–2,589,106) |
| 10 | All includes | 1,504,055 (1,503,529–1,504,197) | 2,656,789 (2,655,966–2,657,012) |
| 15 | All four groups | 1,610,377 (1,609,862–1,610,516) | 3,296,985 (3,296,159–3,297,205) |

## Reproduction

Start from a disposable copy of `891dbdcff` with the [merged build settings](../METHOD.md#source-and-build). Apply [instrument.patch](instrument.patch) with `patch -p1` at its root. Use [the common origin procedure](../../origin/README.md#how-to-repeat) and its `origin.h`, `start.inc`, `finish.inc` and `mask.c`. Skip the earlier instrumentation patch. Use the helper binaries built for this revision and [the new object and IR manifests](../hashes/). The trace stops if spill or replay paths it cannot label are reached. It is limited to these two inputs, one per process.

For [the four changed rows](different-sites.tsv), in the `trial_state[id] == bit` block of [finish.inc](../../origin/finish.inc) print the identifier spelling and those five quantities using `bit`, `trial_both[id]`, `trial_full[id]`, `trial_result[id]` and `trial_prototype[id] != 0u && trial_read[trial_prototype[id]]`. Sort the per-name rows separately for each file. Compare the two revisions using the appropriate instrumentation patch for each.
