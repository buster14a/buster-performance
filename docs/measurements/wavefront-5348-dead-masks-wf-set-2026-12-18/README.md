# Wavefront `#5348`: dead `comma_p0/p1_mask` + `last_bf_meta` removal and `wf_set_*` non-batch dirty-tracking + `noinline` fix (9700X)

- **Issue:** `buster14a/buster#5348` (Part of `#4961`)
- **Base commit:** `46bb39a4f08dba3b5a96c359d0ce1ffec1acf281` (`origin/main`)
- **Candidate commit:** `4da69d2dbb57553814cdf97128299bc06baa0b04` (branch `wf-5348-dead-masks-wf-set`, patch SHA-256 `fbf7ecf24ab1af19bb638691e91752d721fd827cc8772ba244d0e7b321cad90f`)
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Linux `6.18.50-2-lts`, Clang `23.1.4`, `cpu2_gov=performance`, `cpu10_online=0`, `perf_paranoid=-1`, zero busy processes during lock holds)
- **Gates & parity:** `9/9` `wf_gates` PASS (incl. ASan/UBSan + `BUSTER_WF_CHECK_LABELS=1`), `./build.sh --config Release` + `check-call-graph` PASS (`0` cycles), `1,374/1,374` SHA-256 `.o` byte-identity across all 7 canonical corpora (`buster-wf-cc`), `1,369/1,369` warm-batch SHA-256 parity (`buster-wf`), `nm -u` diff empty (`0` new glibc symbols).

## Clang 23.1.4 `-march=znver5` Section Sizes (`wf_cc.o`)

| Section | Base | Cand | Delta |
| --- | ---: | ---: | ---: |
| `.text.wf_hot_be` | `0x2817` (10,263 B) | `0x2817` (10,263 B) | `0 B` |
| `.text.wf_hot_enc` | `0x0ca2` (3,234 B) | `0x0ca2` (3,234 B) | `0 B` |
| `.text.wf_warm_be` | `0x48e9` (18,665 B) | `0x47f9` (18,425 B) | `-240 B` |
| `.text.wf_hot_fe` | `0x495a` (18,778 B) | `0x491a` (18,714 B) | `-64 B` |
| `.text.wf_warm_fe` | `0x36783` | `0x36783` | `0 B` |
| `.text.wf_cold` | `0x33d0` | `0x33d0` | `0 B` |

## 3-Placement Paired Cold A/B (`wf_bench --cpu 2 --reps 19 --pair`, `WF_PAD_BYTES={0,1040,2096}`)

Ratios are `cand / base` (`< 1.0000` is faster).

| Corpus | `p0` | `p1040` | `p2096` | `med3` (after-itself) | `med3` (after-other) | Base `med3` (ms) | Cand `med3` (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | `0.9979` | `0.9951` | `0.9970` | **`0.9970`** | `0.9967` | `8.346` | `8.328` |
| `shell` | `0.9962` | `0.9920` | `0.9954` | **`0.9954`** | `0.9955` | `3.169` | `3.153` |
| `lua` | `1.0016` | `0.9946` | `0.9981` | **`0.9981`** | `0.9964` | `7.825` | `7.816` |
| `musl` | `1.0039` | `0.9893` | `0.9955` | **`0.9955`** | `0.9948` | `25.259` | `25.146` |
| `radbin` | `0.9960` | `0.9883` | `0.9925` | **`0.9925`** | `0.9940` | `9.003` | `8.941` |
| `lnk` | `0.9946` | `0.9903` | `0.9932` | **`0.9932`** | `0.9950` | `11.595` | `11.508` |
| `raddbg` | `0.9985` | `0.9931` | `0.9943` | **`0.9943`** | `0.9936` | `34.597` | `34.360` |
| `stdio` | `0.9900` | `1.0060` | `1.0061` | **`1.0060`** | `0.9902` | `0.273` | `0.274` |

## `--perf-stages 5` (`STRUCT` & total cycles, `100.00%` running share)

| Corpus | Stage | Base cyc (M) | Cand cyc (M) | Delta cyc | Base insns (M) | Cand insns (M) | Delta insns |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | `TOTAL_REF` | `42.300` | `42.336` | `+0.036M` (`+0.09%`) | `97.670` | `97.677` | `+0.007M` |
| `sqlite3` | `STRUCT` | `0.315` | `0.276` | `-0.039M` (`-12.38%`) | `1.132` | `1.088` | `-0.044M` |
| `shell` | `TOTAL_REF` | `14.470` | `14.445` | `-0.025M` (`-0.17%`) | `35.270` | `35.279` | `+0.009M` |
| `shell` | `STRUCT` | `0.090` | `0.079` | `-0.011M` (`-12.22%`) | `0.320` | `0.308` | `-0.012M` |
| `radbin` | `TOTAL_REF` | `41.166` | `41.087` | `-0.079M` (`-0.19%`) | `121.497` | `121.403` | `-0.094M` |
| `radbin` | `STRUCT` | `0.452` | `0.395` | `-0.057M` (`-12.61%`) | `1.625` | `1.561` | `-0.064M` |
| `lnk` | `TOTAL_REF` | `53.976` | `53.794` | `-0.182M` (`-0.34%`) | `148.647` | `148.525` | `-0.122M` |
| `lnk` | `STRUCT` | `0.520` | `0.455` | `-0.065M` (`-12.50%`) | `1.865` | `1.791` | `-0.074M` |
| `raddbg` | `TOTAL_REF` | `153.093` | `153.830` | `+0.737M` (`+0.48%`) | `494.535` | `494.093` | `-0.442M` |
| `raddbg` | `STRUCT` | `2.125` | `1.860` | `-0.265M` (`-12.47%`) | `7.636` | `7.334` | `-0.302M` |

## Non-Multiplexed `perf stat -j -r 5` (`cc_*_p0`, `100.00%` running share)

| Corpus | Event | Base | Cand | Delta |
| --- | --- | ---: | ---: | ---: |
| `sqlite3` | `cycles:u` | `42,784,682` | `42,673,282` | `-111,400` (`-0.26%`) |
| `sqlite3` | `instructions:u` | `97,333,074` | `97,243,512` | `-89,562` (`-0.09%`) |
| `sqlite3` | `branches:u` | `13,250,997` | `13,222,033` | `-28,964` (`-0.22%`) |
| `sqlite3` | `branch-misses:u` | `632,055` | `631,680` | `-375` (`-0.06%`) |
| `sqlite3` | `cycles:k` | `3,046,729` | `3,015,149` | `-31,580` (`-1.04%`) |
| `sqlite3` | `page-faults` | `288` | `285` | `-3` (`-1.04%`) |
| `sqlite3` | `L1-icache-load-misses:u` | `300,592` | `267,021` | `-33,571` (`-11.17%`) |
| `sqlite3` | `L1-dcache-load-misses:u` | `815,086` | `808,949` | `-6,137` (`-0.75%`) |
| `raddbg` | `cycles:u` | `160,887,047` | `159,836,914` | `-1,050,133` (`-0.65%`) |
| `raddbg` | `instructions:u` | `491,146,400` | `490,577,038` | `-569,362` (`-0.12%`) |
| `raddbg` | `branches:u` | `72,475,383` | `72,336,763` | `-138,620` (`-0.19%`) |
| `raddbg` | `branch-misses:u` | `1,218,465` | `1,216,005` | `-2,460` (`-0.20%`) |
| `raddbg` | `cycles:k` | `23,945,355` | `24,249,498` | `+304,143` (`+1.27%`) |
| `raddbg` | `page-faults` | `1,090` | `1,073` | `-17` (`-1.56%`) |
| `raddbg` | `L1-icache-load-misses:u` | `1,186,747` | `1,022,384` | `-164,363` (`-13.85%`) |
| `raddbg` | `L1-dcache-load-misses:u` | `4,416,816` | `4,372,427` | `-44,389` (`-1.00%`) |
| `musl` | `cycles:u` | `112,391,462` | `112,412,842` | `+21,380` (`+0.02%`) |
| `musl` | `instructions:u` | `304,699,345` | `305,689,003` | `+989,658` (`+0.32%`) |
| `musl` | `branches:u` | `47,605,767` | `47,583,658` | `-22,109` (`-0.05%`) |
| `musl` | `branch-misses:u` | `1,021,100` | `1,020,790` | `-310` (`-0.03%`) |
| `musl` | `cycles:k` | `26,955,535` | `26,881,653` | `-73,882` (`-0.27%`) |
| `musl` | `page-faults` | `654` | `653` | `-1` (`-0.15%`) |
| `musl` | `L1-icache-load-misses:u` | `1,315,959` | `1,442,278` | `+126,319` (`+9.60%`) |
| `musl` | `L1-dcache-load-misses:u` | `8,028,053` | `8,020,608` | `-7,445` (`-0.09%`) |
| `lua` | `cycles:u` | `39,382,338` | `39,425,737` | `+43,399` (`+0.11%`) |
| `lua` | `instructions:u` | `94,512,787` | `94,655,187` | `+142,400` (`+0.15%`) |
| `lua` | `branches:u` | `15,738,950` | `15,720,714` | `-18,236` (`-0.12%`) |
| `lua` | `branch-misses:u` | `516,922` | `517,708` | `+786` (`+0.15%`) |
| `lua` | `cycles:k` | `4,137,168` | `4,333,665` | `+196,497` (`+4.75%`) |
| `lua` | `page-faults` | `435` | `434` | `-1` (`-0.23%`) |
| `lua` | `L1-icache-load-misses:u` | `388,568` | `380,259` | `-8,309` (`-2.14%`) |
| `lua` | `L1-dcache-load-misses:u` | `1,015,259` | `1,013,614` | `-1,645` (`-0.16%`) |
| `stdio` | `cycles:u` | `820,848` | `829,723` | `+8,875` (`+1.08%`) |
| `stdio` | `instructions:u` | `1,575,079` | `1,574,047` | `-1,032` (`-0.07%`) |
| `stdio` | `branches:u` | `282,924` | `282,414` | `-510` (`-0.18%`) |
| `stdio` | `branch-misses:u` | `9,865` | `9,858` | `-7` (`-0.07%`) |
| `stdio` | `cycles:k` | `693,960` | `682,239` | `-11,721` (`-1.69%`) |
| `stdio` | `page-faults` | `67` | `67` | `+0` (`+0.00%`) |
| `stdio` | `L1-icache-load-misses:u` | `10,149` | `10,247` | `+98` (`+0.97%`) |
| `stdio` | `L1-dcache-load-misses:u` | `10,635` | `10,609` | `-26` (`-0.24%`) |

## Files

- `scripts/run_5348_benchpress.sh`: exact verification script run on `benchpress`
- `summary/`: parsed TSV tables (`ab_paired_summary.tsv`, `perf_stages_summary.tsv`, `perf_stat_summary.tsv`)
- `raw/gates/`: all `9/9` `wf_gates` logs + `build_sh_release.txt` + `check_call_graph.txt`
- `raw/parity/`: `1,374/1,374` `base_objects.sha256` & `cand_objects.sha256` + `1,369/1,369` `wf_batch_cand_objects.sha256`
- `raw/pair/`: all 24 paired A/B `.txt`, `.raw`, `.meta` files
- `raw/perf/`: all `--perf-stages 5` logs and non-multiplexed `perf stat -j` JSONs + `.meta` files
- `raw/`: `provenance.txt`, `sections.txt`, `nm_placements.txt`, `nm_u_*.txt`, `bin_sha256.txt`, `wf_bench_selftest.txt`, `disasm_*.txt`, `run.log`
