# One process with eight engines against Ninja and against eight processes (buster#6703)

Step 0 of [one-process builds](https://github.com/buster14a/buster/issues/6702): is one process that controls all threads and units
at least as fast as eight `buster-cc` processes, if it keeps every rule of the design? Measured on 2026-12-28 on the Ryzen 7 9700X,
eight cores, one lane each, with `main` at `d343670e4e`.

## Result

| Milliseconds, median of 45 runs (Ninja 9) in three holds | musl, fresh tree | Lua, fresh tree |
| --- | ---: | ---: |
| Stock Ninja 1.13.2 `-j8` with `buster-cc` | 151.6 | 10.8 |
| Ninja with a stub that copies ready objects | 98.8 | 3.7 |
| Eight `buster-cc` processes with fixed shares | 9.9 | 4.9 |
| **One process, eight engines, all rules** | **11.7** | **5.6** |
| The same, as first built | 24.2 | 7.2 |
| One process: from its start to the last object | 11.5 | 5.5 |
| One process: from its start to its end | 11.6 | 5.5 |

- **It isn't competitive as defined.** One process is 19% slower than eight processes with fixed shares for musl and 14% for
  Lua. It was slower in every hold, by 11% to 20%. So the owner decides. A fourth hold from this record's own scripts gave 11.6 against 10.2 ms
  for musl and 5.6 against 5.1 ms for Lua, 14% and 10%.
- **It misses both budgets,** 6.9 ms to the last object and 7.5 ms to the end. The eight processes take 9.9 ms and miss them too. The
  budgets came from a record without depfiles.
- **It's 13 times as fast as Ninja** for musl and 1.9 times for Lua. That is the baseline that people have today.
- **In a rebuild it's level** with the processes for musl: 9.6 against 9.7 ms.
- **The rule on directories costs 1.8 ms.** A new directory makes the lanes that use it start anew, 48 times in all instead of 8. A
  fresh start that only forgets what depends on files brings that down to 0.6 ms (`d.cheap`). It gave the same objects here,
  but nothing beyond that has been tested.

**Where the difference to the processes is,** for musl:

| | ms |
| --- | ---: |
| Until every lane has started its first unit: threads one after the other, then eight engines at once | 1.8 |
| Between the first lane's last object and the last lane's | 0.8 |
| 40 fresh starts for directories | 1.8 |
| Writing, reading, removing and recording depfiles. The processes only write them | 0.8 |

These overlap, and the processes have their own start and their own uneven end. I haven't tried to shorten the first two.

## Why the first version took twice as long

The candidate began at 23 to 29 ms. The profile of the second hold showed why: **threads share their memory, and the kernel interrupts every
core that runs one of them whenever it replaces or removes a page.** Eight processes never pay that.

| What caused it | Pages replaced in a build, traced in a container | What the candidate does now |
| --- | ---: | --- |
| An engine reads a new page before it writes it, mostly in its hash tables. The kernel first shows its shared page of zeroes and replaces it at the first write | 5,152 | It writes to the 711 pages in question first, with one store each. 108 are left |
| An engine that starts anew gives its memory back and gets new memory | 24,446 | It keeps the memory and zeroes the pages that were written |

Neither changes a rule of the design. An engine in its predecessor's zeroed memory can't tell the difference.

**What didn't help:** letting the kernel prepare the pages (`d.populate`), because it locks the whole address space while other lanes still
map memory. Huge pages (`.huge`) made everything slower, the processes too, so both sides run without them. Ninja runs as people run it, with
the machine's default.

**What made no difference:** a table of descriptors, a `cred` and open log files of its own for each lane (hold 2), and from which size on files
are mapped. One queue for all lanes was much slower, since it cuts directories apart (hold 1).

## All arms

### musl, 1,336 files in 43 directories

| Arm | Runs | ms | Holds | To the last object | To the end | Fresh starts | M cycles, user | kernel | Page faults | Memory, MB |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `1.ninja` | 9 | 151.57 | 151.4, 154.6, 152.1 |  |  |  | 2403 | 2229 | 294,109 | 12 |
| `2.stub` | 9 | 98.83 | 98.8, 99.7, 98.5 |  |  |  | 1431 | 1348 | 197,201 | 6 |
| `2.copying` | 45 | 2.13 | 2.1, 2.1, 2.3 |  |  |  | 2 | 61 | 188 | 46 |
| `3.processes` | 45 | 9.86 | 10.2, 9.8, 9.8 |  |  |  | 196 | 123 | 21,559 | 73 |
| `3.processes.any` | 45 | 9.95 | 10.1, 9.8, 9.9 |  |  |  | 194 | 123 | 21,560 | 73 |
| `3.processes.huge` | 45 | 12.20 | 12.4, 12.1, 12.0 |  |  |  | 197 | 223 | 6,381 | 138 |
| `4.candidate` | 45 | 11.72 | 11.7, 11.7, 11.8 | 11.46 | 11.57 | 48 | 257 | 163 | 18,000 | 70 |
| `4.candidate.pin` | 45 | 11.53 | 11.5, 11.7, 11.7 | 11.36 | 11.41 | 48 | 259 | 167 | 17,966 | 71 |
| `4.candidate.huge` | 45 | 14.71 | 14.4, 14.8, 14.8 | 14.34 | 14.41 | 49 | 318 | 184 | 11,664 | 99 |
| `4.by.list` | 45 | 14.29 | 14.3, 14.2, 14.3 | 14.09 | 14.18 | 50 | 344 | 180 | 16,144 | 63 |
| `4.by.includes` | 45 | 13.57 | 13.9, 13.5, 13.6 | 13.40 | 13.46 | 48 | 319 | 178 | 16,477 | 64 |
| `4.unmapping` | 45 | 24.16 | 23.7, 24.6, 24.0 | 23.93 | 24.00 | 51 | 315 | 579 | 68,386 | 53 |
| `d.cheap` | 45 | 10.50 | 10.8, 10.5, 10.6 | 10.30 | 10.38 | 48 | 224 | 154 | 17,411 | 68 |
| `d.dirs` | 45 | 9.89 | 9.9, 9.8, 10.0 | 9.62 | 9.73 | 8 | 208 | 150 | 17,763 | 69 |
| `d.nodeps` | 45 | 10.90 | 10.7, 10.9, 11.1 | 10.69 | 10.77 | 49 | 242 | 137 | 17,492 | 68 |
| `d.populate` | 45 | 13.41 | 13.4, 13.2, 13.5 | 13.21 | 13.28 | 48 | 254 | 156 | 12,284 | 70 |
| `d.noready` | 45 | 13.55 | 13.3, 13.8, 13.5 | 13.35 | 13.42 | 48 | 261 | 240 | 22,652 | 68 |
| `d.sets40` | 45 | 19.48 | 19.2, 19.6, 19.6 | 19.29 | 19.38 | 89 | 517 | 217 | 15,218 | 59 |
| `d.giveback` | 45 | 13.26 | 13.3, 13.3, 13.2 | 12.57 | 13.18 | 48 | 309 | 176 | 17,965 | 70 |
| `d.map16k` | 45 | 11.93 | 11.9, 12.3, 11.9 | 11.71 | 11.77 | 48 | 258 | 166 | 17,941 | 70 |
| `d.mapnone` | 45 | 11.70 | 11.7, 11.6, 11.9 | 11.51 | 11.55 | 48 | 260 | 166 | 17,983 | 70 |
| `o.ninja` | 9 | 151.88 | 149.0, 152.7, 152.2 |  |  |  | 2400 | 2243 | 294,165 | 12 |
| `o.processes` | 45 | 9.67 | 9.7, 9.6, 9.7 |  |  |  | 191 | 112 | 21,559 | 73 |
| `o.candidate` | 45 | 9.63 | 9.6, 9.6, 9.5 | 9.39 | 9.50 | 8 | 207 | 137 | 17,714 | 69 |
| `o.unmapping` | 45 | 11.66 | 11.9, 11.7, 11.5 | 11.44 | 11.52 | 8 | 222 | 212 | 22,322 | 67 |

Least work of one of the CPUs 0 to 7 in any run: 0.5 M cycles (`3.processes.any`). Most on one of 8 to 15: 61.8 M cycles in one run. Counters that did not run all the time: 0.

Against the best processes (`3.processes`), hold by hold: `4.candidate` +15%, +20%, +20%; `4.candidate.pin` +13%, +19%, +19%; `4.unmapping` +133%, +151%, +144%; `d.cheap` +6%, +7%, +8%; `d.dirs` -3%, -0%, +2%

### Lua, 33 files

| Arm | Runs | ms | Holds | To the last object | To the end | Fresh starts | M cycles, user | kernel | Page faults | Memory, MB |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `1.ninja` | 9 | 10.80 | 10.7, 10.5, 11.1 |  |  |  | 156 | 133 | 8,078 | 6 |
| `2.stub` | 9 | 3.70 | 3.5, 3.9, 3.7 |  |  |  | 37 | 38 | 5,096 | 4 |
| `2.copying` | 45 | 0.44 | 0.5, 0.4, 0.4 |  |  |  | 0 | 4 | 119 | 23 |
| `3.processes` | 45 | 4.91 | 4.9, 5.1, 4.8 |  |  |  | 97 | 54 | 16,983 | 56 |
| `3.processes.count` | 45 | 5.46 | 5.5, 5.2, 5.6 |  |  |  | 96 | 52 | 17,019 | 56 |
| `3.processes.any` | 45 | 4.92 | 4.9, 5.1, 5.0 |  |  |  | 98 | 56 | 16,984 | 56 |
| `3.processes.huge` | 45 | 7.46 | 7.3, 7.5, 7.5 |  |  |  | 103 | 165 | 2,393 | 115 |
| `4.candidate` | 45 | 5.58 | 5.5, 5.6, 5.6 | 5.46 | 5.49 | 8 | 104 | 72 | 13,320 | 52 |
| `4.candidate.pin` | 45 | 5.73 | 5.6, 5.9, 5.7 | 5.62 | 5.65 | 8 | 103 | 70 | 13,320 | 52 |
| `4.candidate.huge` | 45 | 6.78 | 6.8, 6.7, 6.8 | 6.66 | 6.69 | 8 | 100 | 73 | 7,951 | 81 |
| `4.unmapping` | 45 | 7.22 | 7.4, 7.1, 7.3 | 7.11 | 7.14 | 8 | 111 | 138 | 17,265 | 48 |
| `d.nodeps` | 45 | 5.42 | 5.3, 5.4, 5.5 | 5.30 | 5.33 | 8 | 97 | 72 | 13,013 | 51 |
| `d.giveback` | 45 | 6.01 | 5.9, 6.0, 6.1 | 5.61 | 5.93 | 8 | 117 | 76 | 13,329 | 52 |
| `o.ninja` | 9 | 10.66 | 10.8, 10.4, 10.6 |  |  |  | 155 | 130 | 8,077 | 6 |
| `o.processes` | 45 | 5.00 | 4.9, 5.1, 5.0 |  |  |  | 101 | 60 | 16,985 | 56 |
| `o.candidate` | 45 | 5.37 | 5.4, 5.1, 5.4 | 5.25 | 5.28 | 8 | 102 | 65 | 13,322 | 52 |

Least work of one of the CPUs 0 to 7 in any run: 0.3 M cycles (`2.copying`). Most on one of 8 to 15: 17.4 M cycles in one run. Counters that did not run all the time: 0.

Against the best processes (`3.processes`), hold by hold: `4.candidate` +14%, +11%, +16%; `4.candidate.pin` +15%, +16%, +19%; `4.unmapping` +53%, +41%, +51%

`1` to `4` are the arms of the plan, `d` are diagnostics, `o` is a rebuild over existing objects. `.any`: all of CPUs 0 to 7 instead of one each. `.pin`: one CPU for
each lane. `.huge`: transparent huge pages on, otherwise off. `4.candidate` gives each lane whole directories; `4.by.list` and `4.by.includes`
order by the list and by first includes. `4.unmapping` is the first version. `d.dirs`: the directories exist already. `d.nodeps`:
no depfiles. `d.noready`: memory is kept, but pages aren't written first. `d.giveback`: each lane unmaps its memory at the end. `d.map16k`
and `d.mapnone`: files from 16 KiB on are mapped, or none, instead of from 64 KiB on. `d.sets40`: 40 sets of options.

## What counts as checked

- **Same objects.** After every single run the timer compares every object with those of `buster-cc` under Ninja. One difference ends
  the hold.
- **Ninja accepts the logs.** After the candidate, fresh and over existing files, stock `ninja -n` says "no work to do", and `ninja -t deps` lists the
  same 20,741 lines for musl and 2,962 for Lua. No depfile is left.
- **CPUs.** A run apart shows the mask of every process and thread, Ninja's children included (`== proof` in the logs). Cycles for each CPU
  are in every row of the raw data. Processes without a CPU of their own sometimes shared one. CPUs 8 to 15 weren't quite idle: the timer and
  the machine's own work made 2 to 3% of all cycles, about the same in every arm. The runs with less than 5 M cycles there give the same medians
  within 2%.
- **Its rules are in:** a mark and a real line in `.ninja_log` for each unit, `.ninja_deps`, the list of unfinished outputs in
  `.buster_lock`, the first two locks, and a new engine whenever a directory is newer than the lane's cache. A `kill -9` in the middle left
  every unfinished unit in the list.

## Limits

- **The candidate gets a prepared list.** Reading `build.ninja`, the archive and the guard aren't in its time. Ninja's time includes the reading.
- **The 711 pages were found with musl** (`src/ready.pages`), in a container, and used for Lua as well.
- **The limit for mapping files hardly matters here:** one file of musl has 64 KiB or more, and none of Lua's.
- **One machine, one kernel** (6.18.50), one afternoon. The first three holds differ from the last ones in the candidate, not in the other arms.
- **The timer's first version lost the setting for page sizes** (hold 1), so hold 1 has small pages everywhere, whatever its arms are called.

## For steps 3 and 4

- **`.ninja_deps` gives a path one id.** Ninja 1.13.2 stops reading at a second one. Sources and headers need one table: musl compiles
  `malloc/calloc.c`, and another file includes it. An id may only be used once its record is in the file.
- **The table of descriptors has to be large before the first thread starts.** Later the kernel waits for all cores
  each time it grows, 24 of 128 ms in a container.
- **The depfile's writer has five static buffers** that have to belong to a lane (`src/make_probe.py` has them).

## Files

- `confirm/`: the three holds behind the tables, one row a run, the logs, and each lane's first and last unit (`.lanes.tsv.xz`). `again`
  is a fourth one, run from this record's own scripts. `earlier/`: the holds that led there, with their profiles.
- `scripts/`: `confirm.sh NAME` is one hold. It needs `repo/` beside it (an export of buster's `src/buster`, `build.sh`, `cmake`, `CMakeLists.txt` and `CMakePresets.json`, and a
  file `REVISION`), `lua/src` (Lua 5.4.8), and the paths at the top of `common.sh`. Run it as `lock.sh timeout 118 bash ./confirm.sh NAME`.
  `src/probe.c` is the candidate, `src/arms.c` the timer, `src/faults.py` finds pages that are read before they are written, `src/tables.py` makes the tables.
