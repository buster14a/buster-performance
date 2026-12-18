# buster#5397 follow-up: the daemon's cache size, and a CI test of the daemon

[buster#5397](https://github.com/buster14a/buster/issues/5397). Base: buster `main` at `fd62ee4c2` (its `buster-ld` is
the one #5405 merged, SHA-256 `84bf41ce…`, `ld-head` here). Head: `53c1d4e9576b677ee21329c920661fc0425056e9` (`ld-final2`, SHA-256
`da3fd5cc527982ae3712e20c2dd69d068bd5fbf4b67928d58d2c68f82f3520d4`). Both built in a cloud container with
`BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release --target buster-ld` and
run on benchpress (Ryzen 7 9700X) under the lock, one hold per script. Inputs: the census objects and response files
of `wavefront-5253-5255-5292-link-jit-census-2026-12-17`, each link sent to the daemon as `buster-ld --socket S @rsp`
with its own output path.

## Steps

1. `entries.sh` (`entries.log`), main's binary: memory per cached link (smaps_rollup Rss/Anonymous after each of 8
   distinct links): empty C program 0.9 MB, lua 3.4 MB, sqlite3_shell 3.8 MB, raddbg 4.3 MB. A sweep of 220 small
   links: 16 entries ~100 ms a pass, every pass; 256 entries 91 ms cold, 31–33 ms warm, 205 MB.
2. `budget.sh` (`budget-1gib.log`): 256 entries and a 1 GiB written-bytes budget: the sweep warm at 33 ms, but 300
   sqlite3_shell links grew the daemon to 1 GB (the count bound it, not the budget). Its "last 50 again" times are
   invalid: the script deleted each output, so the daemon rewrote them.
3. A 512 MiB budget (`budget-512mib-failing.log`, from `budget2.sh`): every empty_c link from the 149th failed, in both
   passes. Two reruns (`budget3.sh`, and a 220-link loop) didn't fail. In a container 220 live entries took the
   daemon's address space to 126.8 TiB of x86-64's 128: each entry keeps its arenas' reservations, 1.2 TiB with
   link-foreign's 1 TiB resolution arena, plus 64 GiB per resolution lane (more lanes on the 9700X), so the 149th
   entry's reservations failed.
4. An address-space budget (96 TiB, read from /proc/self/statm after a request that made a link) and an
   evict-and-retry on a failed reservation (`address-budget-1tib-arena.log`, `final.sh`): no failures, address
   space held at 95.9 TiB, but only ~85 small entries fit, so the sweep stayed at 103 ms.
5. Head: buster-ld's resolution arena reserves 64 GiB (`final.log`, `final2.sh`, `time3.sh`, `check2.sh`).

## Head on the 9700X

| | result |
|---|---|
| 220 small links, pass 1 / pass 2 | 92.9 ms / 31.6 ms, 205 MB RSS, 52.8 TiB address space |
| 220 sqlite3_shell links | 743 MB RSS at the byte budget, then LRU eviction (pass 2 misses) |
| 160 raddbg links | 264 MB RSS |
| census edit parity (`check2.sh`) | sqlite3_shell, radbin, lnk, raddbg, plain and `--incremental`: 0 differing bytes; sqlite3_shell runs `select 21+21` = 42 |
| failures | none |

Plain whole-process links, 41 alternating rounds after a warm-up, medians (q1–q3), ms:

| | main | head |
|---|---|---|
| sqlite3_shell | 1.694 (1.575–1.796) | 1.678 (1.567–1.957) |
| raddbg | 2.442 (2.409–2.464) | 2.417 (2.375–2.449) |

A 15-round run in `final.log`'s hold read sqlite3_shell 1.902 against 1.817 with a wide spread; the 41-round run
replaces it.

## CI test

`tests/foreign/daemon.c` (buster commit `b418262c0`), run by a new correctness block that builds buster-ld with the
row's host and sanitizer flags: 115 checks. In a container it fails 33 against the buster-ld before #5405 and passes
on main without a sanitizer and under ASan/UBSan, TSan and MSan.
