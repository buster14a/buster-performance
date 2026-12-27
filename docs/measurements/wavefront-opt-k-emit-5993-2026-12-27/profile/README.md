# K-Emit samples for [Buster #6571](https://github.com/buster14a/buster/pull/6571)

The production `buster-opt -O2` driver emitted 229,008 ops for `sqlite3.c` on both revisions. The complete objects have the same SHA-256. K-Emit went from 15.719 to 11.056 million sampled user cycles, or 68.64 to 48.28 cycles per emitted operation.

| Revision | Commit | Driver SHA-256 |
| --- | --- | --- |
| base | `44984253b78fc8c52df1d770e010955903999858` | `147deb895f1b5ceb43cadf8babefb941b635a92b20f5b8039a3ffa5cd28a73e5` |
| head | `c33ce43333341ccb471ef68c267d802968b35ec0` | `c53c5ed80c0d30cf6ea52b5fa3fe5d16e0c0d3071e72dd783083902c2d8e2ee1` |

The table uses **one code placement** and fresh processes on CPU 2 of the Ryzen 7 9700X under `exclusive.sh`. The order alternated between base then head and head then base. Each event ran separately with no instrumentation in the compiler. These are counts sampled at IPs in `wf_opt_emit_func` and `wf_ke_*`, including the code inlined into those symbols. Samples in library routines such as `memset` remain outside the stage. Sampling can skid, and fixed instruction intervals can favor some addresses in a loop. The per-compile estimate is hits times period divided by runs on that side. The eight-placement 1% gate is a separate measurement.

| Event in user mode | Period | Runs per side | Base hits | Head hits | Base per compile | Head per compile |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `cycles` | 120011 | 360 | 47154 | 33164 | 15719440.82 | 11055680.01 |
| `instructions` | 570007 | 300 | 19680 | 11324 | 37392459.20 | 21515864.23 |
| `branch-misses` | 3511 | 300 | 19327 | 14053 | 226190.32 | 164466.94 |
| `ic_tag_hit_miss.instruction_cache_miss` | 23003 | 190 | 11186 | 9396 | 1354271.36 | 1137558.88 |
| `op_cache_hit_miss.op_cache_miss` | 32009 | 190 | 12273 | 9200 | 2067612.93 | 1549909.47 |
| `l2_cache_req_stat.ls_rd_blk_c` | 521 | 190 | 3860 | 3365 | 10584.53 | 9227.18 |

## How the samples were collected

The driver builds use Buster's Clang 23.1.4, `BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags` and the `buster-opt` compile and link lines in `src/buster/app/drivers.flags`. The sampled binaries have no padding object. The three cache events are the named Zen 5 instruction-cache tag misses, op-cache misses and data requests that missed in L2. They count different events and cannot be added to the cycle count.

Run the following inside the host lock, pinned with `taskset -c 2`, with the event name, period and run count from one row. The original holds used the output prefix below. Use a private prefix for a new run.

```bash
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$sq" "$sq/sqlite3.c" -O2)
id=measure-base-head-$event
perf record --no-buildid -e "$event:u" -c "$period" -o "$id.data" -- bash -ec '
    runs=$1
    shift
    for ((i=0;i<runs;i++)); do
        if ((i%2)); then arms=(head base); else arms=(base head); fi
        for arm in "${arms[@]}"; do
            ./"$arm" "$@" -o /dev/shm/k-emit-6b317451-"$arm".o
        done
    done
' loop "$runs" "${args[@]}"
sha256sum /dev/shm/k-emit-6b317451-{base,head}.o "$id.data"
perf script -i "$id.data" -F ip,sym,comm | awk -v id="$id" '
    $1=="base" || $1=="head" {
        by[$1" "$3]++
        if ($3 ~ /^wf_ke_|^wf_opt_emit_func/) hist[$1" "$2" "$3]++
    }
    END {
        for(i in hist) print i,hist[i] > id".ips"
        for(i in by) print i,by[i]
    }
' | sort -k1,1 -k3rn > "$id.syms"
awk '$2 ~ /^wf_ke_|^wf_opt_emit_func/ {print}' "$id.syms"
```

## Receipts

The following extracts preserve the start and end observations, hashes, perf summaries and K-Emit symbol totals from the locked comparisons. Timestamps are UTC. Each row beginning with `base` or `head` and a function name gives the number of hits. The totals marked M are in millions per compile. The machine and perf version come from the interleaved counter comparison on the same host.

```text
Linux 6.18.50-2-lts x86_64
model name	: AMD Ryzen 7 9700X 8-Core Processor
0-9,11-15
performance
perf version 7.2.9-1
```

### `cycles:u`

```text
1.38 2.35 2.43 3/450 4170774
PSR %CPU     PID ELAPSED USER     COMMAND
 14  0.4 3979588     618 root     kworker/14:2-mm_percpu_wq
 15  0.4 4025420     408 root     kworker/15:2-mm_percpu_wq
  7  0.4 4026022     405 root     kworker/7:1-events
 12  0.4 3403114    1588 root     kworker/12:0-events
  0  0.4 3709459    1079 root     kworker/0:0-mm_percpu_wq
 13  0.3 3387741    1718 root     kworker/13:2-events
  4  0.3 3390628    1708 root     kworker/4:0-events
  8  0.3 3993043     465 root     kworker/8:0-events
  1  0.2 3678328    1107 root     kworker/1:1-events
2026-12-27T21:09:35+00:00
147deb895f1b5ceb43cadf8babefb941b635a92b20f5b8039a3ffa5cd28a73e5  base
c53c5ed80c0d30cf6ea52b5fa3fe5d16e0c0d3071e72dd783083902c2d8e2ee1  head
0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d  /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c
[ perf record: Woken up 154 times to write data ]
[ perf record: Captured and wrote 34.902 MB measure-base-head-cycles.data ]
2026-12-27T21:10:03+00:00
1.31 2.26 2.39 2/451 4171597
PSR %CPU     PID ELAPSED USER     COMMAND
 14  0.4 3979588     645 root     kworker/14:2-events
 15  0.4 4025420     435 root     kworker/15:2-cgroup_free
 12  0.4 3403114    1616 root     kworker/12:0-mm_percpu_wq
  0  0.3 3709459    1106 root     kworker/0:0-mm_percpu_wq
  7  0.3 4026022     432 root     kworker/7:1-mm_percpu_wq
 13  0.3 3387741    1745 root     kworker/13:2-events
  4  0.3 3390628    1735 root     kworker/4:0-mm_percpu_wq
  8  0.2 3993043     493 root     kworker/8:0-events
  1  0.2 3678328    1134 root     kworker/1:1-mm_percpu_wq
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-base.o
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-head.o
b207c452cf8f66f151217505c933bc0a8d0ef80aef846934f0513ea14f141696  measure-base-head-cycles.data
base wf_opt_emit_func 23655
base wf_ke_ops 19617
base wf_ke_copies 3660
base wf_ke_move 144
base wf_ke_copy 32
base wf_ke_setcc 17
base wf_ke_fconst 16
base wf_ke_const 10
base wf_ke_memory_call 2
base wf_ke_swap 1
head wf_ke_ops 17824
head wf_opt_emit_func 11828
head wf_ke_copies 3261
head wf_ke_move 152
head wf_ke_copy 35
head wf_ke_setcc 31
head wf_ke_fconst 17
head wf_ke_const 11
head wf_ke_swap 3
head wf_ke_memory_call 2
base 15.7194 M (47154 samples)
head 11.0557 M (33164 samples)
```

### `instructions:u`

```text
1.53 2.21 2.37 3/439 137965
PSR %CPU     PID ELAPSED USER     COMMAND
 15  0.3 4025420     831 root     kworker/15:2-events
 13  0.3 3387741    2141 root     kworker/13:2-mm_percpu_wq
 14  0.3 3979588    1041 root     kworker/14:2-events
  4  0.3 3390628    2131 root     kworker/4:0-events
 12  0.3 3403114    2011 root     kworker/12:0-mm_percpu_wq
  0  0.3 3709459    1501 root     kworker/0:0-events
  7  0.3 4026022     828 root     kworker/7:1-events
  6  0.2 2544120    4166 root     kworker/6:0-events
  8  0.2 3993043     888 root     kworker/8:0-mm_percpu_wq
2026-12-27T21:16:38+00:00
147deb895f1b5ceb43cadf8babefb941b635a92b20f5b8039a3ffa5cd28a73e5  base
c53c5ed80c0d30cf6ea52b5fa3fe5d16e0c0d3071e72dd783083902c2d8e2ee1  head
0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d  /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c
[ perf record: Woken up 53 times to write data ]
[ perf record: Captured and wrote 12.641 MB measure-base-head-instructions.data ]
2026-12-27T21:17:00+00:00
1.38 2.13 2.34 2/442 138639
PSR %CPU     PID ELAPSED USER     COMMAND
 15  0.3 4025420     853 root     kworker/15:2-events
 13  0.3 3387741    2163 root     kworker/13:2-mm_percpu_wq
 14  0.3 3979588    1063 root     kworker/14:2-mm_percpu_wq
  4  0.3 3390628    2153 root     kworker/4:0-events
 12  0.3 3403114    2033 root     kworker/12:0-events
  0  0.3 3709459    1523 root     kworker/0:0-events
  7  0.3 4026022     850 root     kworker/7:1-events
  6  0.2 2544120    4188 root     kworker/6:0-mm_percpu_wq
  8  0.2 3993043     910 root     kworker/8:0-mm_percpu_wq
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-base.o
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-head.o
5fb4afb12dbe6e9010ea5625ec304f3aa48087560ee4da4784b791f291b02188  measure-base-head-instructions.data
base wf_opt_emit_func 10743
base wf_ke_ops 7160
base wf_ke_copies 1678
base wf_ke_move 51
base wf_ke_fconst 23
base wf_ke_setcc 18
base wf_ke_const 7
head wf_ke_ops 7096
head wf_opt_emit_func 3009
head wf_ke_copies 1172
head wf_ke_move 41
head wf_ke_setcc 6
base 37.3925 M (19680 samples)
head 21.5159 M (11324 samples)
```

### `branch-misses:u`

```text
1.22 1.99 2.28 3/441 139321
PSR %CPU     PID ELAPSED USER     COMMAND
 15  0.3 4025420     897 root     kworker/15:2-mm_percpu_wq
 13  0.3 3387741    2207 root     kworker/13:2-mm_percpu_wq
 14  0.3 3979588    1107 root     kworker/14:2-events
  4  0.3 3390628    2197 root     kworker/4:0-events
 12  0.3 3403114    2078 root     kworker/12:0-mm_percpu_wq
  0  0.3 3709459    1568 root     kworker/0:0-events
  7  0.2 4026022     895 root     kworker/7:1-events
  6  0.2 2544120    4232 root     kworker/6:0-events
  5  0.2 2804716    3566 root     kworker/5:0-cgroup_free
2026-12-27T21:17:45+00:00
147deb895f1b5ceb43cadf8babefb941b635a92b20f5b8039a3ffa5cd28a73e5  base
c53c5ed80c0d30cf6ea52b5fa3fe5d16e0c0d3071e72dd783083902c2d8e2ee1  head
0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d  /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c
[ perf record: Woken up 68 times to write data ]
[ perf record: Captured and wrote 13.500 MB measure-base-head-branch-misses.data ]
2026-12-27T21:18:07+00:00
1.14 1.91 2.24 2/449 139994
PSR %CPU     PID ELAPSED USER     COMMAND
 13  0.3 3387741    2229 root     kworker/13:2-mm_percpu_wq
 15  0.3 4025420     920 root     kworker/15:2-mm_percpu_wq
 14  0.3 3979588    1129 root     kworker/14:2-mm_percpu_wq
  4  0.3 3390628    2219 root     kworker/4:0-mm_percpu_wq
 12  0.3 3403114    2100 root     kworker/12:0-events
  0  0.3 3709459    1590 root     kworker/0:0-events
  7  0.2 4026022     917 root     kworker/7:1-events
  6  0.2 2544120    4254 root     kworker/6:0-mm_percpu_wq
  5  0.2 2804716    3588 root     kworker/5:0-mm_percpu_wq
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-base.o
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-head.o
e26665786381950961cc3d8de26ee087663fbbe632bfa8d13247dbc2f3455b8f  measure-base-head-branch-misses.data
base wf_opt_emit_func 10143
base wf_ke_ops 7784
base wf_ke_copies 1315
base wf_ke_move 49
base wf_ke_fconst 10
base wf_ke_setcc 10
base wf_ke_copy 9
base wf_ke_const 5
base wf_ke_memory_call 2
head wf_ke_ops 7506
head wf_opt_emit_func 4816
head wf_ke_copies 1595
head wf_ke_move 90
head wf_ke_fconst 13
head wf_ke_setcc 13
head wf_ke_copy 12
head wf_ke_const 6
head wf_ke_memory_call 1
head wf_ke_swap 1
base 0.2262 M (19327 samples)
head 0.1645 M (14053 samples)
```

### `ic_tag_hit_miss.instruction_cache_miss:u`

```text
1.38 1.98 2.19 3/435 304813
PSR %CPU     PID ELAPSED USER     COMMAND
  4  0.3 3390628    2621 root     kworker/4:0-events
 13  0.3 3387741    2631 root     kworker/13:2-events
 15  0.3 4025420    1321 root     kworker/15:2-mm_percpu_wq
 14  0.2 3979588    1531 root     kworker/14:2-cgroup_offline
 12  0.2 3403114    2501 root     kworker/12:0-events
  6  0.2 2544120    4656 root     kworker/6:0-events
  7  0.2 4026022    1318 root     kworker/7:1-events
  5  0.2 2804716    3989 root     kworker/5:0-events
  1  0.1 4028574    1307 root     kworker/1:2-mm_percpu_wq
2026-12-27T21:24:48+00:00
147deb895f1b5ceb43cadf8babefb941b635a92b20f5b8039a3ffa5cd28a73e5  base
c53c5ed80c0d30cf6ea52b5fa3fe5d16e0c0d3071e72dd783083902c2d8e2ee1  head
0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d  /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c
[ perf record: Woken up 48 times to write data ]
[ perf record: Captured and wrote 11.723 MB measure-base-head-ic_tag_hit_miss.instruction_cache_miss.data ]
2026-12-27T21:25:03+00:00
1.29 1.93 2.17 2/438 305208
PSR %CPU     PID ELAPSED USER     COMMAND
  4  0.3 3390628    2635 root     kworker/4:0-mm_percpu_wq
 13  0.3 3387741    2645 root     kworker/13:2-mm_percpu_wq
 15  0.2 4025420    1335 root     kworker/15:2-mm_percpu_wq
 14  0.2 3979588    1545 root     kworker/14:2-mm_percpu_wq
 12  0.2 3403114    2516 root     kworker/12:0-mm_percpu_wq
  6  0.2 2544120    4670 root     kworker/6:0-events
  7  0.2 4026022    1333 root     kworker/7:1-mm_percpu_wq
  5  0.2 2804716    4003 root     kworker/5:0-mm_percpu_wq
  1  0.1 4028574    1321 root     kworker/1:2-mm_percpu_wq
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-base.o
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-head.o
e1183fd5d803d3bab2b100102cda7aa44d0ce0cdc85279e4f04360b9e11d15a6  measure-base-head-ic_tag_hit_miss.instruction_cache_miss.data
base wf_opt_emit_func 5524
base wf_ke_ops 4575
base wf_ke_copies 1002
base wf_ke_move 67
base wf_ke_copy 6
base wf_ke_const 5
base wf_ke_fconst 3
base wf_ke_setcc 3
base wf_ke_swap 1
head wf_ke_ops 4262
head wf_opt_emit_func 4125
head wf_ke_copies 913
head wf_ke_move 66
head wf_ke_copy 10
head wf_ke_fconst 7
head wf_ke_setcc 7
head wf_ke_const 4
head wf_ke_memory_call 2
base 1.3543 M (11186 samples)
head 1.1376 M (9396 samples)
```

### `op_cache_hit_miss.op_cache_miss:u`

```text
1.29 1.93 2.17 3/438 305218
PSR %CPU     PID ELAPSED USER     COMMAND
  4  0.3 3390628    2635 root     kworker/4:0-mm_percpu_wq
 13  0.3 3387741    2645 root     kworker/13:2-mm_percpu_wq
 15  0.2 4025420    1336 root     kworker/15:2-mm_percpu_wq
 14  0.2 3979588    1545 root     kworker/14:2-mm_percpu_wq
 12  0.2 3403114    2516 root     kworker/12:0-mm_percpu_wq
  6  0.2 2544120    4670 root     kworker/6:0-events
  7  0.2 4026022    1333 root     kworker/7:1-mm_percpu_wq
  5  0.2 2804716    4004 root     kworker/5:0-mm_percpu_wq
  1  0.1 4028574    1321 root     kworker/1:2-mm_percpu_wq
2026-12-27T21:25:03+00:00
147deb895f1b5ceb43cadf8babefb941b635a92b20f5b8039a3ffa5cd28a73e5  base
c53c5ed80c0d30cf6ea52b5fa3fe5d16e0c0d3071e72dd783083902c2d8e2ee1  head
0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d  /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c
[ perf record: Woken up 66 times to write data ]
[ perf record: Captured and wrote 12.895 MB measure-base-head-op_cache_hit_miss.op_cache_miss.data ]
2026-12-27T21:25:17+00:00
1.23 1.88 2.16 2/437 305621
PSR %CPU     PID ELAPSED USER     COMMAND
  4  0.3 3390628    2650 root     kworker/4:0-mm_percpu_wq
 13  0.3 3387741    2659 root     kworker/13:2-mm_percpu_wq
 15  0.2 4025420    1350 root     kworker/15:2-mm_percpu_wq
 14  0.2 3979588    1560 root     kworker/14:2-events
 12  0.2 3403114    2530 root     kworker/12:0-mm_percpu_wq
  6  0.2 2544120    4685 root     kworker/6:0-mm_percpu_wq
  7  0.2 4026022    1347 root     kworker/7:1-mm_percpu_wq
  5  0.2 2804716    4018 root     kworker/5:0-mm_percpu_wq
  1  0.1 4028574    1335 root     kworker/1:2-mm_percpu_wq
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-base.o
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-head.o
dba51572e862ff0f27f1d25e2703dce10331dbb7fe6ade72557f3e720daff42c  measure-base-head-op_cache_hit_miss.op_cache_miss.data
base wf_opt_emit_func 6619
base wf_ke_ops 4412
base wf_ke_copies 1168
base wf_ke_move 50
base wf_ke_copy 10
base wf_ke_fconst 5
base wf_ke_const 3
base wf_ke_setcc 3
base wf_ke_memory_call 2
base wf_ke_swap 1
head wf_opt_emit_func 4428
head wf_ke_ops 3630
head wf_ke_copies 1088
head wf_ke_move 30
head wf_ke_copy 10
head wf_ke_setcc 6
head wf_ke_fconst 4
head wf_ke_const 2
head wf_ke_memory_call 2
base 2.0676 M (12273 samples)
head 1.5499 M (9200 samples)
```

### `l2_cache_req_stat.ls_rd_blk_c:u`

```text
1.23 1.88 2.16 3/437 305631
PSR %CPU     PID ELAPSED USER     COMMAND
  4  0.3 3390628    2650 root     kworker/4:0-mm_percpu_wq
 13  0.3 3387741    2660 root     kworker/13:2-mm_percpu_wq
 15  0.2 4025420    1350 root     kworker/15:2-mm_percpu_wq
 14  0.2 3979588    1560 root     kworker/14:2-events
 12  0.2 3403114    2530 root     kworker/12:0-mm_percpu_wq
  6  0.2 2544120    4685 root     kworker/6:0-mm_percpu_wq
  7  0.2 4026022    1347 root     kworker/7:1-mm_percpu_wq
  5  0.2 2804716    4018 root     kworker/5:0-mm_percpu_wq
  1  0.1 4028574    1336 root     kworker/1:2-mm_percpu_wq
2026-12-27T21:25:17+00:00
147deb895f1b5ceb43cadf8babefb941b635a92b20f5b8039a3ffa5cd28a73e5  base
c53c5ed80c0d30cf6ea52b5fa3fe5d16e0c0d3071e72dd783083902c2d8e2ee1  head
0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d  /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c
[ perf record: Woken up 62 times to write data ]
[ perf record: Captured and wrote 11.857 MB measure-base-head-l2_cache_req_stat.ls_rd_blk_c.data ]
2026-12-27T21:25:32+00:00
1.18 1.84 2.14 2/437 306019
PSR %CPU     PID ELAPSED USER     COMMAND
  4  0.3 3390628    2664 root     kworker/4:0-mm_percpu_wq
 13  0.3 3387741    2674 root     kworker/13:2-mm_percpu_wq
 15  0.2 4025420    1364 root     kworker/15:2-mm_percpu_wq
 14  0.2 3979588    1574 root     kworker/14:2-mm_percpu_wq
 12  0.2 3403114    2545 root     kworker/12:0-mm_percpu_wq
  6  0.2 2544120    4699 root     kworker/6:0-mm_percpu_wq
  7  0.2 4026022    1361 root     kworker/7:1-mm_percpu_wq
  5  0.2 2804716    4032 root     kworker/5:0-mm_percpu_wq
  3  0.1 1232323    5955 root     kworker/3:0-mm_percpu_wq
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-base.o
c1f4757dda1795c075c06fc0e40b019ef9a6394f5ddf9d83d4c5b55d41d4ef90  /dev/shm/k-emit-6b317451-head.o
1733bf8d609ae1e4485656f077abbd24d5cffa047ed241b10580bd3bd0a612f0  measure-base-head-l2_cache_req_stat.ls_rd_blk_c.data
base wf_opt_emit_func 3561
base wf_ke_ops 251
base wf_ke_copies 41
base wf_ke_copy 7
head wf_opt_emit_func 2960
head wf_ke_ops 350
head wf_ke_copies 51
head wf_ke_copy 3
head wf_ke_move 1
base 0.0106 M (3860 samples)
head 0.0092 M (3365 samples)
```
