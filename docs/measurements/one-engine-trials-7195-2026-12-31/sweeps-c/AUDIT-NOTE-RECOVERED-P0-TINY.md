# Audit Note — Recovered Initial Duplicate-Control Stream (`1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2`)

> **Original artifacts preserved untouched:** Neither `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/*` nor `runs/locks-ledger.tsv` has been overwritten or re-run. This note documents the exact provenance, what is directly recorded vs. inferred or unknown, and why no speed or hold-duration claim depends on placeholder metadata.

## 1. Untouched Artifact Hashes & Sizes

| Relative path | Size (B) | Lines | SHA-256 |
|---|---:|---:|---|
| `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/raw.txt` | `148,218` | `842` | `a25c09f670ad1b3bec0ac95ab890a811628165e39a71755b501a34150e8d9583` |
| `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/wf_bench.stdout.txt` | `1,277` | `11` | `0ddfdc4d1cf54c14208cb5f8309adb2941e5247921bf011b1fca71fed96848e4` |
| `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/wf_bench.stderr.txt` | `0` | `0` | `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` |
| `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/meta.json` | `1,892` | `70` | `4d30710defe3f1004ee4de9d00343f0d6357a64a9c664ccb4ca6ac4e88213299` |
| `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-2-n4/raw.txt` | `297,077` | `1,682` | `186fbc1eab496a4303de471704615c222bb888fe94a45edaeb7c26ca2442d280` |
| `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-2-n4/meta.json` | `2,598` | `84` | `fcdb959f03a9701859bd60af672d1482a776dae2b3396338d76e8c875a125d9e` |
| `runs/1-c2v2-vs-c2v2/tiny/p0/decision.json` | `308` | `15` | `14f7b5d715a8c80c60a4d39c0ca39e7f2f2147c2783009d458c43a09c0921391` |
| `runs/locks-ledger.tsv` | `11,238` | `99` | `1932a1771f46bce4645495f8c01b7f8feb3394cd0b978d02e5a305a4005fcb08` |

## 2. Exact Sequence of Events

1. On the first live Trial C invocation (`run_trial_c_benchpress.py --pairs 1-c2v2-vs-c2v2`, executed on `benchpress`), `run_one_attempt` ran the single live `exclusive.sh` hold for `1-c2v2-vs-c2v2 tiny p0 attempt-1-n2` using stock unmodified `wf_bench_stock` (`174b9379...`).
2. That live `wf_bench_stock` process completed and wrote:
   - `raw.txt` (`842` lines: `1` header, `8` `first`, `32` `warmup`, `800` `sample` (`400` `state=self` + `400` `state=other`), `1` `both-orders-end` footer; filesystem `mtime` `2027-01-01T03:07:35Z`).
   - `wf_bench.stdout.txt` (`11` lines; `mtime` `2027-01-01T03:07:35Z`), containing:
     ```text
     pair | both-orders (F=A1,B1,B2,A2 R=B2,A2,A1,B1) | rounds=25 after warm-up round 0 | sets=2 (8 files) | 2 runs in a row | copy-dir=/dev/shm/tc_1-c2_t_p0_n2_bimap79b/cp | out=new | core-cycles=on | no SMT sibling online
     both-orders | time   | B/A | between-files 1.013332 [0.976050, 1.052039] (n=2 sets, df=1) | between-rounds 1.005266 [0.990392, 1.020363] (R=25 rounds, k=5, df=14)
     both-orders | cycles | B/A | between-files 1.013652 [0.979697, 1.048783] (n=2 sets, df=1) | between-rounds 1.005343 [0.990435, 1.020476] (R=25 rounds, k=5, df=14)
     ```
   - `wf_bench.stderr.txt` (`0 B`; `mtime` `2027-01-01T03:07:35Z`).
3. Immediately afterward, **outside `exclusive.sh`**, `run_trial_c_benchpress.py` called the initial pre-fix `wf_c_analyze.py` (`19,517 B`), whose `_trimmed_rounds_ci` used the wrong SE formula `sqrt(ssw / (m * (m - 1)))` instead of frozen `src/buster/tools/dev/bench.c:1386`'s `sqrt(ssw / (n - 1)) * sqrt(n) / m`. The cross-check against stock `wf_bench_stock --read-raw` immediately aborted `run_trial_c_benchpress.py` with exit code `1` **before** writing `meta.json` or appending to `locks-ledger.tsv`. Exact verbatim failure output from that invocation:
   ```text
   === PAIR 1-c2v2-vs-c2v2: C2v2 / C2v2 (identical duplicate control (fresh copies both sides)) ===
   Traceback (most recent call last):
     File "<benchpress>/run_trial_c_benchpress.py", line 295, in <module>
       raise SystemExit(main())
     File "<benchpress>/run_trial_c_benchpress.py", line 272, in main
       m1 = run_one_attempt(pk, wl, pad, 1, 2, info_a, info_b, root, sc, ledger_path)
     File "<benchpress>/run_trial_c_benchpress.py", line 191, in run_one_attempt
       parsed = wca.parse_and_validate_both_orders_raw(
           raw_file, want_sets=sets, want_rounds=25, require_cycles=True, stock_wf_bench=wf_bench
       )
     File "<benchpress>/wf_c_analyze.py", line 404, in parse_and_validate_both_orders_raw
       raise ValueError(f"stock --read-raw mismatch on {lbl}: stock={got_s} vs exact={exp_v:.9f}")
   ValueError: stock --read-raw mismatch on wall.rounds.low: stock=0.990392 vs exact=0.990182934
   ```
4. `_trimmed_rounds_ci` in `wf_c_analyze.py` was then fixed to match `bench.c:1386`, and `run_trial_c_benchpress.py` was given an `if raw_file.exists():` recovery branch so the already-completed `raw.txt` would be parsed and finalized without re-running the live benchmark.
5. On resumption (`2027-01-01T03:08:04Z`), that recovery branch validated the existing `raw.txt` (without starting a new live hold), wrote `meta.json` with `"resumed_from_existing_raw": true`, placeholder `"dur_s": 0.0`, synthesized `"utc_start"`/`"utc_end"` copied from `raw.txt`'s `st_mtime` (`2027-01-01T03:07:35Z`), assumed `"rc": 0`, and omitted `"cmd"`; it also appended the corresponding row with `dur_s=0.000` to `locks-ledger.tsv`. It then immediately proceeded to execute the mandatory `N=4` retest (`attempt-2-n4`) in a normal directly recorded live hold (`utc_start=2027-01-01T03:08:04Z`, `utc_end=2027-01-01T03:08:05Z`, `dur_s=0.682`, `rc=0`, full `cmd`).

## 3. Direct Proof vs. Inferred / Unknown Fields

| Field | Value in untouched `meta.json` / `locks-ledger.tsv` | Actual Provenance |
|---|---|---|
| Raw sample stream (`raw.txt`) | `sha256=a25c09f6...` | **DIRECTLY RECORDED & INDEPENDENTLY VERIFIED** (`842` lines, `400` after-self samples; passes `wf_c_analyze.py` and stock `wf_bench_stock --read-raw` across all 12 CI numbers within half-ULP `<= 5e-7`) |
| Live stdout (`wf_bench.stdout.txt`) | `11` lines | **DIRECTLY RECORDED & VERIFIED** (matches stock `--read-raw` verbatim on both 6-number `time` and `cycles` CI lines; proves `out=new \| core-cycles=on \| no SMT sibling online` and `copy-dir=/dev/shm/tc_1-c2_t_p0_n2_bimap79b/cp`) |
| Live stderr (`wf_bench.stderr.txt`) | `0 B` | **DIRECTLY RECORDED** (empty) |
| Hold duration (`dur_s`) | `0.0` / `0.000` | **UNKNOWN** (`0.0` / `0.000` is a **synthesized placeholder**, NOT a measured `0.000s` and NOT a claimed `0.6s`; excluded from the `97`-hold duration summary) |
| Hold start / end UTC (`utc_start`, `utc_end`) | `2027-01-01T03:07:35Z` | **UNKNOWN** (synthesized from `raw.txt` filesystem `st_mtime` only; actual hold start/end timestamps were not persisted before the parser exception) |
| Subprocess exit status (`rc`) | `0` / `rc=0` | **INFERRED `0` (not directly persisted)** — inferred because live `raw.txt` and `wf_bench.stdout.txt` completed cleanly, `wf_bench.stderr.txt` is `0 B`, and the pre-fix script only reached line `191` after passing `if cp.returncode != 0:` |
| Exact `argv` (`cmd`) | *(absent from `meta.json`)* | **NOT DIRECTLY RECORDED** in `meta.json` (only the live `wf_bench.stdout.txt` header `sets=2 (8 files) \| 2 runs in a row \| copy-dir=... \| out=new \| core-cycles=on \| no SMT sibling online` is preserved) |

## 4. Separation & Impact

- **Attempt accounting:** Across Trial C, **`97` live holds** have directly recorded `utc_start`, `utc_end`, `dur_s`, `rc=0`, and exact `cmd` arrays (`DIRECT_HOLD`), and **`1` stream** (`1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2`) is a recovered pre-existing raw stream (`RECOVERED_RAW_NO_HOLD_TIMER`, never counted as a new run or a measured hold duration), giving **`98` independently verified sample streams** total.
- **Zero effect on any decision or speed claim:** `1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2` was the initial `N=2` identical-program duplicate control (`geom_wall_ratio = 1.013332225093378 > 1.01`, `PB*100^8 > PA*101^8`), which cleanly triggered the mandatory wholly fresh `N=4` retest (`attempt-2-n4`, directly recorded `dur_s=0.682`, deciding at `0.998165081468271`, `WITHIN`). All `80/80` deciding cells (including `1-c2v2-vs-c2v2/tiny/p0/attempt-2-n4`) have `DIRECT_HOLD` provenance.

## 5. Published-Record Path Redactions & Pre- vs. Post-Anonymization Hashes

- **Immutable archived raw files (`98/98`) & non-command receipts:** All `98` `runs/**/raw.txt` files (including `attempt-1-n2/raw.txt` `a25c09f6...` and `attempt-2-n4/raw.txt` `186fbc1e...`), all `98` `wf_bench.stdout.txt`/`wf_bench.stderr.txt`, all `56` `copy-inodes.json`, all `80` `decision.json`, `runs/locks-ledger.tsv` (`1932a177...`), and `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/meta.json` (`4d30710d...`, which has no `cmd` array) contain zero private paths and are published byte-for-byte identical to the original local captures.
- **Documented redactions applied only on publication:**
  - `97` `DIRECT_HOLD` `runs/**/meta.json` `"cmd"` arrays and `preflight/postflight-benchpress-hold.log`: replaced the `benchpress` home staging prefix with `<STAGE>`.
  - `bins32-manifest.tsv`: replaced the local scratch root prefix in column 6 with `<WORK>/`.
  - Example pre- vs. post-anonymization hash (`runs/1-c2v2-vs-c2v2/tiny/p0/attempt-2-n4/meta.json`): pre-anonymization local SHA-256 `fcdb959f03a9701859bd60af672d1482a776dae2b3396338d76e8c875a125d9e` → published anonymized SHA-256 `c1c9e1df385bd24d1833c6d27b0d30096b9a504c2217674154c86c6f4a0a33a5` (only `"cmd"` path prefix strings redacted; all binary SHAs, timestamps, `dur_s=0.682`, `rc=0`, and statistical values identical).
