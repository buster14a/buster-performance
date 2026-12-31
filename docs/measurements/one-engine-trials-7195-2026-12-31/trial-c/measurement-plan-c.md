# Trial C 9700X Measurement Plan (`buster#7195`, Step 1 of `#7187`)

**Status:** PROPOSAL FOR REVIEW ONLY — **ZERO 9700X runs, ZERO `perf` runs, ZERO `benchpress` access executed.** Full counts and pair sizes await Astra's authorization.

## 1. Attribution Arms & Pairings (Frozen Base `f52284f6477a5f5e152c898d10e7bf29f80410f1`)

All arms use pinned upstream Clang `23.1.4` + LLD `23.1.4`, `BUSTER_HOST_ARCH=znver5`, `SOURCE_DATE_EPOCH=1700000000`, and `A4R`'s frozen flags (`drivers.flags`, `cc.ld`) and fixed same-day `cc.layout` (`b5db8f47...`) / `cc.order` (`c517a094...`) (`A6_fresh` uses its own same-day `cc.layout`/`cc.order`). Both `C1` and `C2` use the **v2 zero-copy `(argc - 1, argv + 1)` dispatch** (2,048-byte `stack_argv[256]` confound removed; v1 artifacts archived separately under `legacy-v1-stack-copy/`):

1. **`A6_fresh` vs `C0=A4R`** — isolates linking dormant optimizer into `cc`-first binary (no prefix change).
2. **`C0=A4R` vs `C1`** — isolates literal first word `argv[1]="cc"` selector forwarding `(argc - 1, argv + 1)` (identical file size `4,709,624 B`, `PT_LOAD=3`, `1,076` file 4 KiB pages; stack equalized to exact byte).
3. **`C1` vs `C2`** — isolates linking actual `#7014` `buster-ld` code (`+1,950,128 B` file, `+1,651,648 B` `.text`, `+452` file 4 KiB pages, `PT_LOAD=3` unchanged) behind `"ld"` while both pass literal `argv[1]="cc"`.
4. **`A6_fresh` vs `C2`** — end-to-end single-executable tiny-process cost (plain fresh `buster-cc` vs full `cc`+optimizer+`ld` single binary invoked with `"cc"`).
5. **Identical-arm control (`C2` vs genuine duplicate `C2_dup`)** — checks baseline ratio = `1.000` and empirical noise floor.

*Unavoidable `C2`-only build additions:* `src/buster/unity/buster-ld.c` (unchanged) compiles as a separate object `buster_ld.o` with `buster-ld`'s own `#7014` production Release flags (`-O3 -fno-pie -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -fno-stack-protector -DBUSTER_HOST_STATIC=1 -DBUSTER_TRIAL_C2_INPROC_LD=1 -ffunction-sections -fdata-sections`) and links with `-Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl`. `cc.c` flags, `cc.layout`, `cc.order`, `cc.ld` (all assertions pass with `PT_LOAD=3`), and `drivers.flags` are unchanged.

## 2. Exact Stock `wf_bench --pair --both-orders` Execution (Zero Forked Timing Algorithms)

All runs execute on `benchpress` CPU `2` (CI first, `BUSTER_SWEEP_LOCK` unset), each individual comparison wrapped in **one short `exclusive.sh` hold** (never around a series):
```sh
EXCLUSIVE_OWNER=neon-7195 \
EXCLUSIVE_TITLE="buster #7195 trial-c <pair> <workload> p<pad>" \
EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/7195 \
~/buster-fast-bench/exclusive.sh <COMMAND>
```

### 2a. Single-Process `tiny_int_x.c` (`int x;\n`, 7 bytes)
Invokes **unmodified stock `wf_bench --pair --both-orders`** directly against the compiler binaries (ZERO wrapper process). Notice:
- Arm labels are exact uppercase **`A1`, `B1`, `B2`, `A2`** (`src/buster/tools/dev/bench.c:2839`).
- `A1` and `A2` command text is **100% identical** (`wfb_argv_equal(var_argv[0], var_argv[3])`), and `B1` and `B2` command text is **100% identical** (`wfb_argv_equal(var_argv[1], var_argv[2])`), using **`-o '{out}'`** with **`--out-state new`** (`wfb_pair_out_setup`, `bench.c:2068`) so `wf_bench` allocates a fresh private directory and distinct equal-length `arm-00.o..arm-03.o` paths automatically while validating identical original commands!
- **`--equalize-stack`** runs `wfb_pair_env_setup()`, padding `BUSTER_SWEEP_PAD_*` so `A` and `B` start with identical Linux initial stack footprints even when `B` passes literal `argv[1]="cc"`.

```sh
SOURCE_DATE_EPOCH=1700000000 ./wf_bench --pair --both-orders \
  --cpu 2 --reps "$REPS_TINY" --repeat 2 --copies 4 --copy-dir /dev/shm/tc_tiny_copies \
  --out-state new --core-cycles --equalize-stack --raw "$RAW_OUT" -- \
  A1 "$BIN_A" $PFX_A -c "$TINY_C" -o '{out}' ::: \
  B1 "$BIN_B" $PFX_B -c "$TINY_C" -o '{out}' ::: \
  B2 "$BIN_B" $PFX_B -c "$TINY_C" -o '{out}' ::: \
  A2 "$BIN_A" $PFX_A -c "$TINY_C" -o '{out}'
```
*(When `$PFX_A` is omitted for `A6_fresh`/`C0`, omit the token rather than passing an empty argument.)*

### 2b. Per-Process `ctest220` (220 Separate Compiler Processes per Sample — NEVER Batched)
Uses **unmodified stock `wf_bench --pair --both-orders`** for ALL timing, separate `cycles_u`/`cycles_k` (CPU-wide on CPU `2`), `wait4` accumulated child page faults, balanced `A1/B1/B2/A2` ordering, sibling-CPU check, and `between-files` / `between-rounds` t-CI statistics, invoking the hardened C launcher `tools/trial_c_perproc_ctest220` (ZERO timing/CI code):

1. **Verified `wf_bench` copy-file naming convention (from `src/buster/tools/dev/bench.c:1705,1777`):**
   - `wfb_make_copies` creates 16 files `unit = copy * 4 + arm` (`copy in 0..3`, `arm 0=A1, 1=B1, 2=B2, 3=A2`) at exact path `"%s/wf_bench-%08x-%02u", dir, pid, unit` (`00..15`).
   - Verified by functional trace across all 16 unit indices (`probes/launcher-functional-check.txt`): `trial_c_perproc_ctest220 --copy-bin-dir /dev/shm/tc_comp_copies` parses the exact `-<NN>` suffix from `argv[0]` and resolves `/dev/shm/tc_comp_copies/u<NN>` directly (no fallback; fails closed if missing or non-regular).
2. **Pre-stage 16 genuine independent `O_EXCL` compiler copies BEFORE taking the lock:**
   - `/dev/shm/tc_comp_copies/u{00,04,08,12}` -> 4 copies of `BIN_A` (`A1`)
   - `/dev/shm/tc_comp_copies/u{03,07,11,15}` -> 4 copies of `BIN_A` (`A2`)
   - `/dev/shm/tc_comp_copies/u{01,05,09,13}` -> 4 copies of `BIN_B` (`B1`)
   - `/dev/shm/tc_comp_copies/u{02,06,10,14}` -> 4 copies of `BIN_B` (`B2`)
   - Pre-flight asserts **16 distinct `st_ino`**, exact SHA-256 of every `u00..u15` matching its arm's signed binary, and `sha256(BIN_A) != sha256(BIN_B)` (except on the explicit `C2 vs C2_dup` control).
3. **Exact stock `wf_bench --pair --both-orders` command (with `--equalize-stack` AND identical-length `--prefix no` vs `--prefix cc`, identical `A1==A2` and `B1==B2`, and pinned `--expect-inputs-sha256`):**
```sh
SOURCE_DATE_EPOCH=1700000000 ./wf_bench --pair --both-orders \
  --cpu 2 --reps "$REPS_CTEST" --repeat 2 --copies 4 --copy-dir /dev/shm/tc_launcher_copies \
  --core-cycles --equalize-stack --raw "$RAW_OUT" -- \
  A1 "$LAUNCHER" --copy-bin-dir /dev/shm/tc_comp_copies --list "$CTEST_LIST" --out /dev/shm/tc_c220.o --prefix "$PFX_A" --expect-count 220 --expect-inputs-sha256 c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948 --pad-ptrs "$PP_A" --pad-bytes "$PB_A" ::: \
  B1 "$LAUNCHER" --copy-bin-dir /dev/shm/tc_comp_copies --list "$CTEST_LIST" --out /dev/shm/tc_c220.o --prefix "$PFX_B" --expect-count 220 --expect-inputs-sha256 c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948 --pad-ptrs "$PP_B" --pad-bytes "$PB_B" ::: \
  B2 "$LAUNCHER" --copy-bin-dir /dev/shm/tc_comp_copies --list "$CTEST_LIST" --out /dev/shm/tc_c220.o --prefix "$PFX_B" --expect-count 220 --expect-inputs-sha256 c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948 --pad-ptrs "$PP_B" --pad-bytes "$PB_B" ::: \
  A2 "$LAUNCHER" --copy-bin-dir /dev/shm/tc_comp_copies --list "$CTEST_LIST" --out /dev/shm/tc_c220.o --prefix "$PFX_A" --expect-count 220 --expect-inputs-sha256 c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948 --pad-ptrs "$PP_A" --pad-bytes "$PB_A"
```
- **Stack equalization at BOTH levels:**
  - Outer launcher level: `--equalize-stack` on `wf_bench` + equal-length `--prefix no` / `--prefix cc` (both 2 bytes).
  - Inner compiler child level: `trial_c_perproc_ctest220` strips any inherited `BUSTER_SWEEP_PAD_*` and applies `--pad-ptrs 2 --pad-bytes 40` (for `--prefix no`) vs `--pad-ptrs 1 --pad-bytes 37` (for `--prefix cc`) so every spawned compiler child starts with the **exact same `(stack_ptrs, stack_bytes)` to the single byte** (verified on `minipc` in `probes/launcher-functional-check.txt`: `stack_ptrs=73, stack_bytes=11686` across all 16 `u00..u15` unit copies in Section 2, and `stack_ptrs=73, stack_bytes=11768` for equal-length `u00` vs `u01` on full 220-file runs in Section 1). Same-prefix pairs (`C1 vs C2`, `A6 vs C0`) use `0 / 0`.
- **Launcher overhead policy:** Keep launcher overhead **visible and raw** inside the reported stock `wf_bench` measurements; **NEVER subtract `/bin/true` or synthesize adjusted times.** Report direct zero-launcher `tiny_int_x.c` results alongside raw 220-process `ctest220` results.

### 2c. Counts First at Pad 0 (Confirmed Zen 5 Groups `G1..G3` Only — Zero `0x81`)
Before any multi-pad sweep, collect pad-0 non-multiplexed counts on `tiny_int_x.c` and per-process `ctest220` using ONLY the confirmed Zen 5 event groups from Trial A `counter-plan-zen5.md` (`<= 5` HW events per group, reject `running_pct < 99.5%`, **NEVER use generic `L1-icache-load-misses` / raw `0x81`**):
- **G1:** `cycles:u`, `cycles:k` (strictly separate), `instructions:u`, `ex_ret_brn:u`, `ex_ret_brn_misp:u` + SW `page-faults`, `minor-faults`.
- **G2:** `ic_tag_hit_miss.instruction_cache_miss:u` (`0x18e/0x18`), `ic_cache_fill_l2:u` (`0x82`), `ic_cache_fill_sys:u` (`0x83`), `op_cache_hit_miss.op_cache_miss:u` (`0x28f/0x04`), `op_cache_hit_miss.all_op_cache_accesses:u` (`0x28f/0x07`).
- **G3:** `l2_cache_req_stat.ic_access_in_l2:u` (`0x64/0x07`), `l2_cache_req_stat.ic_hit_in_l2:u` (`0x64/0x06`), `l2_cache_req_stat.dc_access_in_l2:u` (`0x64/0xf8`), `l2_cache_req_stat.dc_hit_in_l2:u` (`0x64/0xf0`), `l2_cache_req_stat.ic_dc_miss_in_l2:u` (`0x64/0x09`).

Exact rotation counts and pair repetition sizes will be fixed per Astra's count-phase authorization.

## 3. Enforced Pre-Flight & Per-Run Anti-Error Invariants

1. **No accidental batching or wrong input set:** `trial_c_perproc_ctest220` enforces `count == 220`, strict pairwise uniqueness of full paths and basenames, absolute regular non-empty `.c` files, exact pinned content+order digest `--expect-inputs-sha256 c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948`, and strictly 1 file per `posix_spawn` (verified via `strace`: `220` compiler `execve`s).
2. **No fake success, empty object, or stale output:** Before each spawn, `unlink` + `lstat ENOENT` proves zero stale output; after each `wait4`, direct compiler exit `0` + `lstat` regular file `st_size >= 64` + `\x7fELF` header check is enforced on every unit.
3. **No omitted `"cc"` selector:** Pre-flight verifies `C1` and `C2` fail with exit `1` when `"cc"` is omitted.
4. **No wrong mode, eager glibc, or dropped optimizer/linker:** Pre-flight `probe_sym_hits` verifies `0` hits on `wf_opt_init_cold`, `wf_cc_run_opt_inproc_cold`, `wf_cc_start_glibc`, `wf_cc_enter_glibc`, `__libc_start_main`, `buster_ld_inproc_main`, and `run_foreign_link` on plain `tiny_int_x.c`; verifies `--wf-opt -O2 --opt-list` (`execve=1`, `44d349ea...`); and verifies isolated `C2 ld` smoke link produces an executable returning `42` (`execve=1`, `buster_ld_inproc_main=1`).
5. **No hidden fallback or broken copy mapping:** Pre-flight validates all 16 `/dev/shm/tc_comp_copies/u00..u15` inodes, SHA-256 sums, exact `A1/B1/B2/A2` mapping, and `VERIFY_START` stack-footprint equality.
