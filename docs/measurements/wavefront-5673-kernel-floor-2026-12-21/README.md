# Every kernel entry and page fault of a wavefront compile, and the cold and warm floors

[buster#5673](https://github.com/buster14a/buster/issues/5673), part of
[buster#4961](https://github.com/buster14a/buster/issues/4961). Measured 2026-12-21 on the Ryzen 7 9700X
(`benchpress`, CPU 2, its sibling offline, under the host lock) with `buster-wf-cc` and `buster-wf` built from
`buster` `611c17495aafbdc0ec5219985fb8a48e609147db` (`znver5`, Release, CI's clang 23.1.4). No engine change:
this is a census, a price list, a design and the floors that follow from them. `provenance.txt` has the host's
settings and every binary's SHA-256.

## Result

All cycles of one compile, user and kernel, on CPU 2 (`floors-all.md`). Cold is a fresh process with its inputs in
the page cache; warm is one more compile in a process that has already compiled the unit.

| M cycles a compile | cold today | cold floor A | cold floor B | warm today | warm floor |
|---|---:|---:|---:|---:|---:|
| `int x;` | 0.341 | 0.287 | 0.287 | | |
| hello (`<stdio.h>`) | 1.396 | 1.072 | 0.931 | 0.403 | 0.402 |
| Lua `lvm.c` | 9.258 | 8.410 | 8.074 | 6.521 | 6.491 |
| sqlite `shell.c` | 17.815 | 17.329 | 16.877 | 15.407 | 15.251 |
| `sqlite3.c` | 48.500 | 47.930 | 47.314 | 45.759 | 45.526 |
| raddebugger `radbin_main.c` | 49.407 | 48.229 | 45.879 | 42.903 | 42.642 |
| raddebugger `lnk.c` | 63.504 | 62.362 | 59.707 | 55.608 | 55.116 |
| raddebugger `raddbg_main.c` | 178.451 | 174.147 | 166.935 | 153.447 | 151.183 |
| Lua, 33 units, one process | 41.362 | 39.758 | 39.196 | | |
| musl, 1,336 units, one process | 133.524 | 130.773 | 128.750 | | |

- **Cold today**: 0.30 M to 25 M kernel cycles a compile, 88% of all cycles for `int x;`, 62% for hello, 21% for
  `lvm.c`, 7.6% to 19% for the large units. The task's own counters miss part of it (see Method).
- **Cold floor A** needs no state outside the process: the memory the compile writes is packed into
  `ceil(touched / 2 MiB)` huge pages, the per-header `fstat` goes, and so do the late libc start-up calls.
  It is worth 16% to 23% on the smallest units, 9% on `lvm.c`, 1.2% to 3.9% on the others.
- **Cold floor B** adds a header snapshot ([buster#5254](https://github.com/buster14a/buster/issues/5254)) checked by
  one `fstatat` a header: 33% on hello, 13% on `lvm.c`, 2.4% to 7.1% on the large units.
- **Measured, not in A or B**: the compiler's code and constants as one file-backed 2 MiB page take a further
  32 K cycles off `int x;` (−10.2%), 44 K off hello (−3.2%), 71 K off `lvm.c` (−0.8%) and 187 K off `sqlite3.c`
  (−0.4%), with identical objects.
- **Warm today** already has no page fault for the units read with `read` and 7 to 21 system calls a compile. What is
  left is the object's write (up to 3.5 M) and, for a source of 64 KiB or more, mapping it again (0.17 M to 1.0 M).
  The **warm floor** is 5.8 K kernel cycles a compile plus 372 cycles for each 4 KiB page of a changed input: 0.2% to
  1.5% below today.
- The cold floors are sums of measured rows and measured prices, not measured end to end; only the 2 MiB text page is.

## Method

**Whole core, not the task** (as the [kernel census of buster#2873](../kernel-census-2873-2026-11-16/README.md)
found for the earlier compiler). A task's perf counters and samples stop in `perf_event_exit_task`, before `exit_mm`
unmaps its address space and before its files are closed. A profile of the task shows one `do_exit` chain where the
whole CPU shows 167, and over the same ten `sqlite3.c` compiles the task's counters read 3.64 M kernel cycles a
compile where the CPU spent 4.32 M (`raw/exitprobe.log`). `perf stat` of the task reads 2.87 M for `sqlite3.c` and
19.35 M for `raddbg_main.c` (`raw/*/stat_ow.csv`); the core spends 3.67 M and 24.62 M, the launcher's 0.21 M and
0.45 M included. So everything here is counted on the core:

```sh
perf stat -a -C 2 -e cycles:u,cycles:k,instructions:u,instructions:k,page-faults -- taskset -c 2 spawnn2 N CC ARGS
perf record -B -N --no-buildid-mmap -a -C 2 -e cycles -c 100003 -g -- taskset -c 2 spawnn2 N CC ARGS
```

`spawnn2` (`scripts/spawnn.c`) runs the compile N times with `posix_spawn` and `waitpid`, one after another. CPU 2 does
nothing else; its sibling CPU 10 is offline. The counters give the cycles; the profile gives each row's share, scaled
to the counted kernel and user cycles (the profile's own total is 4% above the counters', 12% in the kernel). `scripts/kbucket.c` puts every sample in one bucket by its call chain: the launcher, `exec`, each system
call, each kind of fault, `exit` (address space, files, the rest), interrupts and deferred work, and perf's own events
(left out). An exiting process appears as `:<pid>`; it is counted as the compiler. An idle CPU 2 spends 8.3 M kernel
cycles a second, 0.15% of the cycles a busy second has. No profile has a throttled or lost sample. Rounds agree
to 0.01% to 0.7%.

Other tools: `strace -f -k` (every call with its stack), `perf record -e page-faults -c 1 -d` (every fault with its
address), `/proc/PID/smaps` with THP on and with `PR_SET_THP_DISABLE` (what is touched, in 4 KiB pages), and
`scripts/kprice.c` and `kprice2.c` (the price of each kernel operation alone, 3 to 8 rounds each).

**Two output modes.** Objects go to `/dev/shm` (tmpfs). *Written over* is the edit-compile loop: the object exists and
the compiler writes into it. *New* is a clean build: every run creates its object. Inputs are in the page cache in
both; nothing here reads a disk.

**Corpora** (`scripts/corp.sh`): `int x;`; hello (`#include <stdio.h>`, one `printf`); Lua 5.4 `lvm.c`; sqlite's
`shell.c` and `sqlite3.c`; raddebugger's `radbin_main.c`, `lnk.c` and `raddbg_main.c` (unity units); Lua's 33 units
and musl's 1,336 units as one command each (the driver's batch mode, one process).

**Warm** is `buster-wf --bench-warm N` (N timed compiles after one warm-up, one process); a warm compile is
(21 compiles − 1 compile) / 20. Its object is byte-identical to the cold one (`raw/*/warm_object.txt`). The warm
driver is a different executable from `buster-wf-cc`, so its user cycles differ by layout as well as by state.

## Census: why the kernel runs

K cycles a compile, objects written over (`census-cold-over.md`; new objects: `census-cold-new.md`).

| K cycles a compile | intx | hello | lvm | shell | sqlite | radbin | lnk | raddbg | lua | musl |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| user: the compiler | 32.2 | 529 | 7307 | 15445 | 44825 | 41928 | 55438 | 153807 | 37565 | 108117 |
| launcher: spawn, wait, exec before the new image | 58.4 | 84.5 | 149 | 184 | 214 | 261 | 283 | 450 | 213 | 648 |
| exec: the new image | 30.0 | 35.9 | 58.2 | 68.5 | 66.5 | 75.0 | 88.8 | 115 | 78.0 | 177 |
| exit: tear down the address space | 44.1 | 109 | 183 | 231 | 519 | 478 | 557 | 2844 | 260 | 491 |
| exit: close files | 0.6 | 17.7 | 65.6 | 96.9 | 102 | 346 | 364 | 1474 | 12.4 | 23.3 |
| exit: the rest | 9.3 | 22.5 | 47.8 | 73.6 | 58.9 | 133 | 122 | 399 | 39.4 | 76.8 |
| deferred frees (RCU), timer ticks, other tasks | 13.8 | 15.3 | 33.5 | 51.7 | 131 | 187 | 194 | 536 | 118 | 352 |
| fault: anonymous 2 MiB page | 0.0 | 78.4 | 161 | 343 | 492 | 949 | 953 | 3330 | 493 | 2689 |
| fault: anonymous 4 KiB page | 49.4 | 64.6 | 193 | 92.3 | 157 | 269 | 256 | 1208 | 479 | 1015 |
| fault: file pages mapped | 21.6 | 39.6 | 38.0 | 117 | 420 | 268 | 308 | 1696 | 34.0 | 44.2 |
| fault: copy on write | 2.7 | 0.0 | 25.5 | 4.7 | 7.6 | 19.9 | 27.3 | 26.3 | 23.2 | 23.3 |
| fault: entry, VMA lookup, other | 46.9 | 67.5 | 205 | 155 | 275 | 361 | 315 | 1043 | 437 | 682 |
| openat | 6.3 | 74.4 | 281 | 351 | 364 | 1338 | 1489 | 3715 | 547 | 9498 |
| read | 3.5 | 29.2 | 110 | 148 | 225 | 1303 | 1500 | 3112 | 305 | 2083 |
| fstat, fstatat, statx, fstatfs | 0.3 | 12.4 | 57.9 | 69.4 | 81.8 | 219 | 274 | 593 | 88.8 | 1073 |
| getdents64 | 0.0 | 71.9 | 89.0 | 109 | 172 | 362 | 362 | 643 | 103 | 622 |
| access, faccessat | 0.0 | 2.7 | 8.3 | 9.8 | 17.6 | 21.8 | 25.4 | 31.1 | 6.2 | 0.0 |
| close | 0.9 | 1.9 | 4.7 | 1.9 | 4.6 | 11.4 | 26.4 | 170 | 135 | 2046 |
| write, writev | 1.2 | 2.9 | 14.2 | 0.0 | 0.0 | 0.0 | 0.0 | 0.0 | 137 | 2447 |
| mmap (with populate) | 12.9 | 3.1 | 15.1 | 129 | 183 | 420 | 480 | 1352 | 52.5 | 107 |
| madvise, process_madvise (with populate) | 5.0 | 120 | 157 | 51.7 | 54.3 | 179 | 165 | 1483 | 57.9 | 81.5 |
| munmap, brk, mprotect | 0.0 | 0.0 | 0.0 | 0.0 | 42.8 | 30.4 | 24.4 | 43.1 | 39.4 | 27.9 |
| other calls and entry stubs | 1.6 | 13.9 | 54.9 | 83.0 | 87.9 | 249 | 250 | 380 | 137 | 1201 |
| **kernel, all** | **301** | **863** | **1948** | **2366** | **3670** | **7468** | **8053** | **24622** | **3791** | **25385** |
| kernel share of all cycles | 88.2% | 61.8% | 21.0% | 13.3% | 7.6% | 15.1% | 12.7% | 13.8% | 9.2% | 19.0% |

With new objects the kernel total is 312, 888, 2,005, 2,778, 4,720, 8,660, 9,792, 30,012, 4,567 and 34,708 K.

The same kernel cycles by the work done (leaf functions, `census-cold-over.md`): path lookup and dentries (85 K on
hello, 2,993 K on raddbg, 6,576 K on musl), zeroing pages (95 / 4,466 / 3,045), page cache lookup and file mapping
(54 / 3,131 / 3,455), page tables and rmap (124 / 3,079 / 561), locks and RCU (125 / 1,777 / 1,792), opening and
closing files (27 / 1,799 / 3,306).

Counts a compile (`counts.tsv`, from `strace` and the fault log):

| a compile | intx | hello | lvm | shell | sqlite | radbin | lnk | raddbg | lua | musl |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| system calls | 16 | 121 | 417 | 546 | 545 | 1,691 | 1,846 | 2,785 | 937 | 10,711 |
| headers opened | 0 | 29 | 124 | 162 | 157 | 510 | 553 | 764 | 162 | 257 |
| opens that fail | 0 | 9 | 8 | 16 | 11 | 53 | 47 | 80 | 5 | 134 |
| directories listed | 0 | 3 | 4 | 4 | 4 | 16 | 14 | 37 | 4 | 52 |
| page faults | 63 | 83 | 258 | 147 | 293 | 295 | 305 | 1,117 | 488 | 674 |
| of them: the compiler's image | 10 | 16 | 17 | 17 | 33 | 34 | 34 | 34 | 33 | 33 |
| its `.data` and `.bss` | 13 | 20 | 46 | 49 | 52 | 57 | 62 | 66 | 52 | 51 |
| the stack | 2 | 13 | 13 | 13 | 14 | 15 | 15 | 15 | 23 | 25 |
| the arenas | 38 | 34 | 182 | 38 | 47 | 115 | 108 | 546 | 378 | 564 |
| mapped inputs | 0 | 0 | 0 | 30 | 146 | 72 | 84 | 454 | 0 | 0 |
| 2 MiB pages | 0 | 1 | 2 | 4 | 5 | 9 | 9 | 15 | 6 | 13 |
| anonymous kB written (4 KiB pages) | 192 | 1,312 | 3,484 | 5,300 | 6,476 | 14,496 | 15,544 | 27,848 | 7,604 | 22,868 |
| reserved MiB | 455 | 455 | 461 | 531 | 533 | 541 | 541 | 541 | 824 | 824 |

### Every reason, one by one

1. **The process itself.** A static program that only exits costs 109.2 K cycles to spawn, run and reap (106.1 K in
   the kernel; `raw/base`). `buster-wf-cc` on `int x;` costs 341 K. The driver already has its own entry point, raw
   system calls and a late libc start, and its user-side start-up is 11 K instructions: nothing is left there.
2. **The image.** 10 to 34 faults map the executable's code and constants 16 pages at a time (fault-around), 0.6 to
   1.8 MB in all, and `.data`/`.bss` take 13 to 66 faults of their own.
3. **Anonymous memory.** 3 to 10 `mmap` reservations (455 to 824 MiB), 3 to 18 `madvise` calls, 0 to 15 huge-page
   faults and 53 to 627 4 KiB faults. A 2 MiB page costs 78 K to 106 K in place while the zeroing stays in the caches,
   and 207 K to 222 K on raddbg and musl, where it does not. A 4 KiB page costs 2.5 K to 2.7 K alone (1.1 K to 2.2 K
   kernel and 0.5 K of user-side trap), 1.5 K to 1.9 K through `MADV_POPULATE_WRITE`, and 0.25 K to 0.28 K again at
   exit. Three things here are not needed:
   - *4 KiB pages next to a huge page with room.* hello writes 1,312 kB in all, less than the one 2 MiB page it
     already has zeroed, and still takes 66 4 KiB faults and 120 K of populate calls for the rest. `lvm.c` writes
     3,484 kB, has two huge pages and 239 such faults; the Lua batch has 447 and musl 627, of which 298 and 408 are
     in the batch's header pool (`wf_hdr_pool_ensure_cold`), whose 2.1 MB and 2.9 MB written would fit the two huge
     pages it already has. This is
     [buster#5349](https://github.com/buster14a/buster/issues/5349)'s finding, for every arena, `.bss` and the stack.
   - *`MADV_COLLAPSE` of `data_sec`* on the unity tier (`wf_pop_unity_data_cold`): raddbg writes `.data` into 4 KiB
     pages (326 faults in `memmove`) and then collapses its first 2 MiB: about 1.0 M of the 1,483 K `madvise` row
     (zeroing the new page 410 K, copying into it 297 K, the IPI 72 K). A huge page at the first write costs 0.22 M
     there; the code's own fallback, populating the rest, would cost 0.5 M to 0.65 M at the price list.
   - *Scattered pages.* A 4 KiB page far from any other needs its own page-table page; a dense run costs 1.15 K a page
     in the kernel.
4. **Inputs mapped.** A header or source of 64 KiB or more is mapped and faulted 16 pages at a time (fault-around):
   297 to 315 kernel cycles a page alone, 213 in place on `sqlite3.c`. `MAP_POPULATE` costs 372 in the kernel, which
   is why the source path touches one byte a window instead (`BUSTER_WF_USE_MMAP`). Nothing is left here.
5. **Files.** Each header costs `openat` (1.7 K to 4.2 K in place, 1.5 K alone), `fstat` (0.44 K), `read` and, at
   exit, the close of its descriptor (0.6 K to 0.7 K; 1.9 K on raddbg, whose 800 open files have gone cold by then).
   Failed opens cost 0.8 K. The include search lists each directory once (`getdents64`: 104 K for `/usr/include`'s 504
   entries, 71.9 K of hello's 863 K).
6. **Output.** Written over: small objects by `write` (2.9 K for 1 KiB), large ones through a shared mapping of the
   existing file (0.18 cycles a byte on raddbg). New: `open(O_EXCL)` and `writev` (7.6 K, and 0.34 cycles a byte
   alone, 0.66 to 0.73 in place), or on the unity tier a mapping of the new file (0.87 cycles a byte on raddbg). New
   file pages are the cost; both routes pay it.
7. **Exit.** Unmapping costs 44 K to 2,844 K: every 4 KiB page mapped, file or anonymous, is unmapped one by one.
8. **The rest.** 15 libc start-up calls on the larger units (0.3 K each), `munmap` of the arenas' tails, ticks and
   RCU frees.

## Unit prices

Cycles on CPU 2, medians (`prices.tsv`, 106 rows; kernel and user apart).

| operation | cycles |
|---|---:|
| system call entry and return (`getpid`) | 157 |
| `fstat` of an open file | 361 |
| `fstatat(dirfd, name)` / `statx(dirfd, name)` / `statx` of an open directory | 891 / 991 / 399 |
| `faccessat(dirfd, name)`, present / missing | 707 / 510 |
| `openat(dirfd, name)` of a missing name | 796 |
| `openat` + `close` | 2,187 |
| `openat` + `read` + `close`, small header (with `fstat`: 3,501) | 2,999 |
| `pread` of it through a kept descriptor | 574 |
| `read` of an inotify descriptor with no event (add and remove one watch: 4,841) | 393 |
| `getdents64` of `/usr/include` to the end, with open and close | 104,213 |
| `mmap` + `munmap`, 64 MiB untouched | 4,471 |
| `madvise` | 467 |
| anonymous 4 KiB page, first write: fresh / recycled | 2,506–2,695 / 1,716–2,055 |
| the same through `MADV_POPULATE_WRITE` | 1,476–1,919 |
| anonymous 2 MiB page, first write: memory the kernel has not touched lately / recycled | 424,000–480,000 / 79,000–120,000 |
| `memset` of 2 MiB that is mapped / `memcpy` of 2 MiB | 67,600 / 147,200 |
| file page mapped: fault-around / `MAP_POPULATE` / `pread` into a reused 256 KiB buffer | 461–506 / 393 / 374 |
| private file page, first write (copy) | 2,514 |
| new tmpfs file, `open(O_EXCL)` + `write` + `close`: 1 KiB / 1 MiB / 4 MiB | 7,818 / 357,097 / 1,410,445 |
| existing tmpfs file written over: 1 KiB / 1 MiB / 4 MiB | 3,095 / 147,845 / 585,598 |
| existing file through a new shared mapping: 1 KiB / 1 MiB / 4 MiB | 9,728 / 197,393 / 767,565 |
| existing file, mapping kept: copy + `utimensat`: 1 KiB / 1 MiB / 4 MiB | 417 / 73,299 / 282,885 |
| new file through `ftruncate` + mapping: 1 KiB / 1 MiB / 4 MiB | 15,231 / 674,834 / 2,630,918 |
| socket pair, 256 bytes there and read | 1,616 |
| spawn + exit + wait of a static program that only exits (whole core) | 109,187 |

In place, byte-proportional and lookup work costs more than alone, because the compile has evicted the kernel's data:
`openat` 1.13 to 2.5 times, a new object's `writev` 0.66 to 0.73 cycles a byte against 0.34. The floors below
therefore start from the measured rows and remove operations, and price what they add with that in-place factor.

## Architecture

1. **One reservation, written from the front.** Everything a compile writes (arenas, the tables now in `.bss`, the
   stack) is laid out in address order from one 2 MiB-aligned base, hottest and earliest first, so that the pages
   written are the first `ceil(touched / 2 MiB)` huge pages and nothing else. No populate call, no `MADV_COLLAPSE`, no
   4 KiB page beside a huge page with room. The break-even is 40 to 55 written 4 KiB pages for a 2 MiB page
   (78 K to 106 K against 1.9 K a page with its exit), so only `int x;` (48 pages) stays on 4 KiB pages, as one dense
   run. Size classes stay; they only choose where the front ends.
2. **Nothing is released while the process lives.** In a batch and in a warm process every unit reuses the same pages;
   resetting is the user-side clearing of what the next unit assumes zero. No `munmap`, no `MADV_DONTNEED`, no
   remapping of anonymous memory over a file mapping (the warm path does that today for sources of 64 KiB or more).
3. **Inputs: ask instead of open.** Cold, without state: a header's device and inode are already in the directory
   listing (`d_ino`), and a file below 64 KiB tells its size by its `read`, so the `fstat` between `openat` and `read`
   goes. With state: a snapshot file of the include tree's headers and directory listings
   ([buster#5254](https://github.com/buster14a/buster/issues/5254)), mapped once, each header
   checked by one `fstatat(dirfd, name)` (0.89 K, against 3.5 K for `openat` + `fstat` + `read` + close alone) and
   each directory by one `statx` (0.40 K, against 104 K for listing `/usr/include`).
4. **Output.** Unchanged cold: write over what exists, `writev` what is new. Warm: the object's mapping is kept and
   the next compile copies into it, or builds the sections in it; the kernel's part is one `utimensat`.
5. **The image.** One read-only segment for code and constants, linked at a 2 MiB boundary and padded to 2 MiB
   (`-z noseparate-code -z max-page-size=0x200000`), collapsed once into a 2 MiB page of the page cache
   (`MADV_COLLAPSE`, `CONFIG_READ_ONLY_THP_FOR_FS`): every later process maps it with one fault.
6. **Warm execution.** A long-lived process that keeps the arenas, the include tree's bytes and the object's mapping,
   and learns of changes from one inotify descriptor: 393 cycles a compile when nothing changed. Compiles arrive
   over a kept socket (15.5 K a request, measured in the
   [warm census](../wavefront-5249-5280-5281-warm-census-2026-12-17/README.md)); a client process a request costs at
   least the 109 K of a process, 137 K measured there.
7. **Not worth building.** `io_uring` for the header calls
   ([buster#5216](https://github.com/buster14a/buster/issues/5216), part C): batching removes at most the 157-cycle
   entry of each call, 0.44 M of raddbg's 178 M and 1.7 M of musl's 134 M before its own set-up and per-operation
   cost. Giving memory back between units. Per-arena choices between 4 KiB and 2 MiB pages (the
   [arena census](../wavefront-5267-5283-arena-census-2026-12-17/README.md) already said no).

## Cold floors

Kernel K cycles a compile, objects written over: today → floor A → floor B (`floors-cold.md`, `scripts/floor.py`;
new objects are in the same file).

| row | intx | hello | lvm | shell | sqlite | radbin | lnk | raddbg | lua | musl |
|---|---|---|---|---|---|---|---|---|---|---|
| process: launcher, exec, exit bookkeeping, deferred frees | 111 | 158 | 289 | 378 | 471 | 656 | 688 | 1500 | 449 | 1253 |
| the compiler's image: its pages mapped | 29 | 53 | 52 | 60 | 93 | 137 | 133 | 138 | 64 | 78 |
| anonymous memory: faults, zeroing, populate, mmap | 109 → 58 | 320 → 81 | 744 → 164 | 597 → 260 | 816 → 396 | 1646 → 847 | 1593 → 850 | 6633 → 3111 | 1512 → 332 | 4563 → 2485 |
| inputs mapped (files of 64 KiB and more) | 0 | 0 | 0 | 106 | 495 | 260 | 298 | 2014 | 0 | 0 |
| files opened, read and closed; include search | 12 | 210 → 198 → 57 | 616 → 562 → 226 | 786 → 716 → 264 | 966 → 898 → 282 | 3600 → 3381 → 1031 | 4041 → 3800 → 1145 | 9738 → 9406 → 2194 | 1197 → 1126 → 564 | 15345 → 15233 → 13210 |
| output: bytes written or mapped | 1.2 | 2.9 | 14 | 129 | 183 | 420 | 480 | 1352 | 137 | 2447 |
| exit: unmapping | 44 | 109 → 70 | 183 → 88 | 231 → 201 | 519 → 496 | 478 → 412 | 557 → 491 | 2844 → 2706 | 260 → 135 | 491 → 250 |
| other calls | 1.6 | 14 | 55 | 83 | 131 → 126 | 279 → 275 | 274 → 270 | 423 → 419 | 177 → 173 | 1229 → 1225 |
| **kernel, all (M)** | 0.301 → 0.249 | 0.863 → 0.572 → 0.431 | 1.948 → 1.219 → 0.883 | 2.366 → 1.929 → 1.477 | 3.670 → 3.154 → 2.538 | 7.468 → 6.379 → 4.029 | 8.053 → 7.000 → 4.345 | 24.622 → 20.625 → 13.413 | 3.791 → 2.411 → 1.849 | 25.385 → 22.949 → 20.926 |
| kernel bound (M) | 0.244 | 0.331 | 0.489 | 1.000 | 2.208 | 2.568 | 2.789 | 10.356 | 1.085 | 12.654 |
| 2 MiB pages today → at the floor | 0 | 1 | 2 | 4 → 3 | 5 → 4 | 9 → 8 | 9 → 8 | 15 → 14 | 6 → 4 | 13 → 12 |
| 4 KiB anonymous faults today → at the floor | 53 → 48 | 66 → 0 | 239 → 0 | 96 → 0 | 108 → 0 | 178 → 0 | 176 → 0 | 612 → 0 | 447 → 0 | 627 → 0 |

How each row is priced:

- **Anonymous memory** at the floor is `ceil(touched / 2 MiB)` huge pages at the corpus's own measured cost of a huge
  page (78 K to 222 K), or the touched pages as a dense 4 KiB run at 1.15 K when that is less (`int x;`), plus one
  `mmap` and one `madvise`. Each fault removed also returns 0.5 K user cycles. Zeroing is what is left, and a fresh
  process cannot avoid it: 38 to 108 cycles a kB written.
- **Files, floor A**: today's row less 435 cycles for each header's `fstat`. **Floor B**: less the headers' share of
  `openat`, `read`, `fstat`, close and all of `getdents64`; plus one `fstatat` a header at the in-place factor, one
  `statx` a directory, the snapshot's pages at 372 each and its open, mapping and close.
- **Exit** scales with the pages left to unmap.
- **Bound**: what is left if nothing had to be checked or searched: a null process, the image, the huge pages, every
  input byte at 372 cycles a page, one open, read and close a unit, the output and the exit. It is not a design
  (it trusts unchanged inputs without asking); it shows that floor B is within 3.1 M of it on every single unit.
- musl's batch keeps 13.2 M of file work at floor B: 1,336 sources opened and read and 1,336 objects made are 9.9 K
  a unit, and its headers were already read once for the whole batch.
- The process row is the kernel's: 109 K for a null process and the rest proportional to what the process mapped
  and opened. The compiler cannot shrink it except by mapping and opening less, which the other rows count.

### Measured: the compiler's text as one 2 MiB page

`scripts/thp_build.sh` links the same objects with one read-only segment at `0x400000` padded to 2 MiB;
`scripts/thpfile.c` collapses the file's first 2 MiB in the page cache. Whole-core cycles a compile, three rounds of
three, the stock executable against the collapsed copy (`text-2m-page.tsv`; `FilePmdMapped: 2048 kB` in
`raw/thp/*_smaps_2m.txt`; objects identical). The
[layout census of buster#5248](../wavefront-5248-layout-pgo-census-2026-12-17/README.md) measured the same idea on a
PGO build, collapsed copy against uncollapsed copy, by wall time: −0.12% to −1.07% on the large corpora and −9.6% on
`<stdio.h>`. This run counts the whole core and compares with the executable as shipped:

| a compile | stock: all cycles | 2 MiB text: all cycles | difference | faults |
|---|---:|---:|---:|---|
| `int x;` | 314,342 | 282,175 | −32,167 (−10.2%) | 65.3 → 56.3 |
| hello | 1,352,715 | 1,309,054 | −43,661 (−3.2%) | 85.2 → 70.2 |
| `lvm.c` | 9,194,509 | 9,123,362 | −71,147 (−0.8%) | 261.1 → 245.2 |
| `sqlite3.c` | 48,595,267 | 48,408,163 | −187,104 (−0.4%) | 298.4 → 269.9 |

The rounds' ranges do not overlap (`sqlite3.c`: 48,560–48,609 K against 48,358–48,416 K). The same file left as
4 KiB pages is 20 K to 37 K slower than stock on the three smaller units, so the padding alone costs; the gain is the
collapse. It needs something to collapse the file once after it is written or after the page cache drops it (an
install step, or the compiler asking for its own text); that step's cost and the cost of asking when it is already
done were not measured. It depends on this kernel's `CONFIG_READ_ONLY_THP_FOR_FS`.

## Warm

A warm compile today (`warm.tsv`, `warm-rows.md`, `floors-warm.md`):

| a warm compile | hello | lvm | shell | sqlite | radbin | lnk | raddbg |
|---|---:|---:|---:|---:|---:|---:|---:|
| source bytes (m: mapped) | 60 | 59,115 | 1,182,638 m | 9,507,037 m | 2,597 | 324,871 m | 44,272 |
| object bytes | 1,264 | 66,544 | 581,704 | 1,428,240 | 1,052,024 | 1,590,192 | 7,569,608 |
| system calls | 7 | 9 | 13 | 15 | 18 | 21 | 18 |
| page faults | 0 | 0 | 35 | 147 | 0 | 21 | 4 |
| user K cycles | 396 | 6,483 | 15,084 | 44,488 | 42,559 | 54,941 | 149,475 |
| kernel K cycles | 6.5 | 38.6 | 324 | 1,271 | 344 | 666 | 3,971 |
| of them: `write` of the object over the old one | | 5 | 100 | 249 | 161 | 287 | 3,546 |
| the source mapped again (`mmap`, its faults) | | | 171 | 912 | | 165 | |
| a 2 MiB page faulted by the source's first `read`, then discarded ([buster#5709](https://github.com/buster14a/buster/issues/5709)) | | | | 105 | | | |
| `faccessat` | | 8 | 25 | 12 | 45 | 35 | 31 |
| kernel K cycles at the floor, the source changed | 5.8 | 5.8 | 119 | 918 | 5.8 | 37.3 | 5.8 |
| kernel K cycles at the floor, one small header changed | 5.8 | 5.8 | 5.8 | 5.8 | 5.8 | 5.8 | 5.8 |
| without inotify: `fstatat` of every file, K cycles more | 26.7 | 111 | 145 | 141 | 456 | 494 | 682 |
| as a server: one request and reply, K cycles more | 15.5 | 15.5 | 15.5 | 15.5 | 15.5 | 15.5 | 15.5 |
| with a client process a request, K cycles more | 137 | 137 | 137 | 137 | 137 | 137 | 137 |

hello's kernel cycles are below the counters' resolution (17.8 K kernel instructions a compile); 6.5 K is its seven
calls at the price list.

- The engine's memory is already kept: no fault and no `mmap` for a unit whose source is read with `read`.
- The warm path does not check headers at all today, so a server built on it needs the inotify read (393 cycles) or
  the `fstatat` row.
- **Floor** = inotify read (0.39 K) + the changed file opened, read and closed (3.5 K, and 393 cycles for each 4 KiB
  page when it is mapped) + the object's `fstatat` and `utimensat` (1.9 K) = 5.8 K, with the object copied into its
  kept mapping (0.48 of today's `write` cost, in user cycles) or built there (no copy).
- A changed source of 64 KiB or more has to be mapped or read again: 372 kernel cycles a page is the price of a file
  page on this kernel either way. `sqlite3.c` pays 0.91 M for it today, which is that price; if only a header changed,
  its mapping can stay and it pays nothing.
- In all cycles (`floors-all.md`): hello 0.403 → 0.402 M, `lvm.c` 6.521 → 6.491, `shell.c` 15.407 → 15.251,
  `sqlite3.c` 45.759 → 45.526 (44.614 when a header changed), `radbin` 42.903 → 42.642, `lnk.c` 55.608 → 55.116,
  raddbg 153.447 → 151.183 (149.481 with the object built in its mapping).
- Against cold today a warm compile is 3.5 times fewer cycles on hello, 1.42 on `lvm.c`, 1.06 to 1.16 on the large
  units; through a spawned client hello is 0.54 M, 2.6 times fewer.

## What to do with it

In the order of what each is worth cold (objects written over, all cycles):

| change | hello | lvm | sqlite | raddbg | lua batch | status |
|---|---:|---:|---:|---:|---:|---|
| anonymous memory from one front, in huge pages; no populate, no collapse (A) | −22.3% | −8.6% | −1.0% | −2.2% | −3.7% | estimate from measured rows; [buster#5349](https://github.com/buster14a/buster/issues/5349) is its first part |
| header snapshot with `fstatat` checks (B − A) | −10.1% | −3.6% | −1.3% | −4.0% | −1.4% | estimate; [buster#5254](https://github.com/buster14a/buster/issues/5254) |
| text as one 2 MiB file page | −3.2% | −0.8% | −0.4% | | | measured |
| header `fstat` removed (in A) | −0.9% | −0.6% | −0.1% | −0.2% | −0.2% | estimate |
| close header descriptors at once on the unity tier | | | | −0.6% | | estimate (1.9 K at exit against 0.65 K) |

Warm, the three recurring costs are the object's `write` (kept mapping), the source's remapping (keep it while the
file is unchanged; the 2 MiB page its first `read` faults is
[buster#5709](https://github.com/buster14a/buster/issues/5709)) and header validation, which does not exist yet.

## Limits

- One host, one kernel (6.18.50, THP `always`, `init_on_alloc` on, tmpfs outputs, btrfs inputs). `init_on_alloc`
  zeroes new page-cache pages that `write` then fills: 3.5% to 4.5% of the new-object write rows.
- The cold floors A and B are arithmetic on measured rows and prices. The in-place factor on path lookups (1.13 to
  2.5) is the corpus's own `openat` against the price list's and is applied to the `fstatat` checks; a real snapshot
  could do better or worse.
- Floor A assumes the tables in `.bss` and the stack can move into the front; where they cannot, their 15 to 81
  faults stay (37 K to 200 K).
- Warm numbers are in-process (`--bench-warm`); the server and client rows come from the earlier warm census.
- Nothing here measures a cold page cache or a disk.

## Files

- `provenance.txt`: host, kernel settings, commit, SHA-256 of every binary used.
- `prices.tsv`, `counts.tsv`; `census-cold-over.*`, `census-cold-new.*`; `floors-cold.*`, `floors-warm.*`,
  `floors-all.*`; `warm.tsv`, `warm-rows.*`; `text-2m-page.tsv`.
- `scripts/`: `build.sh`, `prep.sh`, `corp.sh` (binaries, inputs, corpora); `lock.sh` (one run under the host lock);
  `queue*.sh` (the runs, one hold each); `cw.sh` (whole-core counters and profiles), `census.sh`, `warm.sh`, `aslr.sh`,
  `explore.sh`, `exitprobe.sh` (per-task steps, kept as cross-checks); `kprice*.c`, `kprice*_run.sh`, `spawn_run.sh`,
  `spawnn.c`, `exit0.c`, `thpoff.c` (prices); `thp_build.sh`, `thp_run.sh`, `thpfile.c`, `pad.s` (the 2 MiB text);
  `kbucket.c` (samples to buckets); `cw_sum.py`, `cw_tables.py`, `counts.py`, `prices.py`, `floor.py`, `warm_sum.py`,
  `warm_rows.py`, `floor_warm.py`, `floor_all.py`, `thp_sum.py`, `strace_sum.py`, `pf_sum.py`, `bucket_sum.py`,
  `cwstat.py` (tables).
- `raw/CORPUS/`: `cw_stat_{ow,fresh}.csv` and `cw_buckets_{ow,fresh,warm}.tsv` (whole core), `strace_*`, `pf_*`,
  `smaps*`, `warm_*`, and the per-task `stat_*` and `prof_*`; `raw/kprice`, `raw/spawn`, `raw/base`, `raw/thp`; the
  queues' logs and the first exploration of `sqlite3.c` (`res_explore_sqlite.txt.xz`). Files over 64 KiB are `.xz`: run `xz -dk` on them before the scripts.

Tables again from the raw files:

```sh
cd raw && xz -dk */*.xz
python3 ../scripts/counts.py . intx hello lvm shell sqlite radbin lnk raddbg lua musl > ../counts.tsv
python3 ../scripts/prices.py kprice > ../prices.tsv
python3 ../scripts/cw_tables.py . ow ../census-cold-over.tsv intx hello lvm shell sqlite radbin lnk raddbg lua musl
python3 ../scripts/cw_tables.py . fresh ../census-cold-new.tsv intx hello lvm shell sqlite radbin lnk raddbg lua musl
python3 ../scripts/floor.py ../counts.tsv ../census-cold-over.tsv ../census-cold-new.tsv ../floors-cold.tsv
python3 ../scripts/warm_sum.py . ../warm.tsv hello lvm shell sqlite radbin lnk raddbg
python3 ../scripts/warm_rows.py . ../warm.tsv ../warm-rows.tsv lvm:100 shell:60:m sqlite:40:m radbin:30 lnk:30:m raddbg:12
python3 ../scripts/floor_warm.py . ../warm.tsv ../prices.tsv ../counts.tsv ../floors-warm.tsv hello lvm shell sqlite radbin lnk raddbg
python3 ../scripts/floor_all.py ../floors-cold.tsv ../floors-warm.tsv ../warm-rows.tsv ../floors-all.tsv
python3 ../scripts/thp_sum.py thp intx hello lvm sqlite
```
