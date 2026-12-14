# Fresh-process static linking on the Ryzen 7 9700X (#2546)

Issue #2546 asks for a full-driver static hello-world link near the historical warm `benchmark-link` result of 0.294 ms. This run measures Release `main` at `7d7620708`, which includes the borrowed runtime bytes and contiguous snapshot packets. [Issue #2546](https://github.com/buster14a/buster/issues/2546) · [Measured revision](https://github.com/buster14a/buster/commit/7d7620708c8d1553f5a73e8bb85c86c091609029) · [PR #3359](https://github.com/buster14a/buster/pull/3359) · [PR #3843](https://github.com/buster14a/buster/pull/3843)

| Ryzen 7 9700X median | Original `4c8c3c9c` | Current `7d7620708` |
| --- | ---: | ---: |
| Static build wall time | 2.350 ms | 1.723 ms |
| Static `runtime` | 0.113 ms | 0.051 ms |
| Static `executable` | 0.620 ms | 0.226 ms |
| Static `write` | 0.244 ms | 0.181 ms |
| Static link stages | 0.977 ms | 0.458 ms |
| Dynamic build wall time | 1.572 ms | 1.199 ms |
| Dynamic link stages | 0.112 ms | 0.058 ms |
| Warm `benchmark-link`, 1-worker static | 0.294 ms | 0.265 ms |

The archived fixture’s static link stages took 53% less time and the whole static build took 27% less wall time. These are measurements from two dates with the same archived fixture and target machine. They measure the aggregate change on `main` without isolating the effect of any one pull request. The fresh link is 1.56 times the issue’s 0.294 ms target and 1.73 times the current warm benchmark.

## Method

- Ryzen 7 9700X `benchpress`, CPU 2, Linux 6.18.50-2-lts, glibc 2.44, system transparent huge pages and `build.sh --config Release`. Each campaign held the repository’s shared benchpress lock. The raw before and after reports capture the host load and holder.
- The archived `hello.c` calls `puts`. The archived `procbench.c` and fixed-list commands come from the original measurement record, with source, output and cache paths moved to task-specific paths on tmpfs. Snapshots and output files are primed. Every measured compiler command starts a fresh process.
- The original 16-row fixed list ran separately for 31 rounds. The fixed-list timings exclude one warm-up per row per round. The dynamic and static `--time-stages` rows ran separately for 11 rounds. Each instrumented run contributes the sum of its `runtime`, `executable` and `write` stages to the current link median. The issue’s original link times add the medians of its three stages.
- The initial combined campaign counted a median of 629 minor faults per uninstrumented static process. Its instrumented `executable` stage had a median of 70 minor faults and added 3,456 KiB to peak RSS. The `write` stage had a median of 87 minor faults. Stage times have 1 µs resolution.
- Dynamic, static and static PIE smoke executables all printed `hello` successfully. The archived and current static outputs were both 740,168 bytes.

[Original whole-build measurement record](https://github.com/buster14a/buster-performance/tree/c8aeb9c568ffb7398d80da593774de638485b4d8/docs/measurements/whole-build-672-2026-11-12)

## Fresh `printf` and the warm comparison

The issue describes a call to `printf` and the archived `hello.c` calls `puts`. The separate `printf` fixture had `printf` as the undefined symbol in its object and printed `hello, world`. Its static build took 1.651 ms across 31 fresh processes. Its static link stages took 0.455 ms across 11 instrumented processes, close to the archived fixture’s 0.458 ms.

`benchmark-link --only direct --kinds dynamic,static --cpus 2` reported 264.7 µs for one static worker in four units, 741,600 output bytes and 12,058 fixups. A second invocation reported 260.6 µs for the same shape. It reports per-stage medians inside a reused process with the copying binder. The full driver’s `executable` stage also runs `link_check`. The two timings retain their respective semantics.

## Combined replay and page policies

The initial campaign combined the fixed list and both instrumented hello-world commands into 31 rotated rounds. It measured 1.695 ms static wall time and 0.650 ms of static link stages. The dedicated stage replay and the focused campaign below were both faster. The campaigns used different command mixes and ran at different times. The observed difference has no isolated cause in these runs.

The page-policy campaign rotated default, disabled and forced huge pages for 31 rounds in each set. All three produced byte-identical static outputs.

| Page policy | Static build wall time | Static link stages | `executable` minor faults |
| --- | ---: | ---: | ---: |
| Default | 1.664 ms | 0.446 ms | 70 |
| `BUSTER_HUGE_PAGES=0` | 1.926 ms | 0.517 ms | 188 |
| `BUSTER_HUGE_PAGES=1` | 1.663 ms | 0.444 ms | 70 |

Disabling huge pages raised the median link-stage time by 16% and the wall time by 16%. The default was `system` in all 31 focused, instrumented runs. The primary campaign reported `system` on 30 instrumented static runs and `busy` once. None of the observed campaign medians reached the original target.

## Linker arena experiment

The probe expanded the base-page region from 64 KiB to 512 KiB for the binding state, the output-table arena, or both. Its control used the same compiler binary with the original prefixes. The experiment rotated five settings for 41 rounds and verified that every static output matched the stock compiler byte for byte.

| Setting | Static build wall time | Static link stages |
| --- | ---: | ---: |
| Stock `main` | 1.884 ms | 0.471 ms |
| Probe control | 1.770 ms | 0.465 ms |
| Binding state only | 1.645 ms | 0.454 ms |
| Output-table arena only | 1.712 ms | 0.494 ms |
| Both arenas | 1.679 ms | 0.491 ms |

Binding alone saved a median of 11 µs against the same-binary control and won 39 of 41 paired stage comparisons. Expanding the output-table arena added 29 µs in the paired comparison. Expanding both added 25 µs. The stock and probe control also differed in whole-process time, so the trial uses the same-binary control for the arena effects. The probe covers the small fixture. Larger links still need qualification. The acceptance target remains unmet.

[Reproduction commands and artifact inventory](REPRODUCE.md)
