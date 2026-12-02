# Hosted Zen 5 bundles on Benchpress

The tested head was `7d7620708c8d1553f5a73e8bb85c86c091609029`, and the comparison base was
`c1932f9c2ffdd36867ceb2d494fd2e1f6c6f379f`. Both came from protected main.
GitHub Actions built the two revisions and their four checker placements as
one immutable artifact. [Buster #2035](https://github.com/buster14a/buster/issues/2035) · [Hosted run 46948113621](https://github.com/buster14a/buster/actions/runs/46948113621)

The native commands ran on the Ryzen 7 9700X through the same shared
`exclusive.sh` lock used by CI. The baseline, bundle trials and transport probe take independent holds.
The lock interval is measured from entry into the command inside the hold to
return from the lock wrapper immediately after release. The wrapper's owner
timestamp records acquisition at one-second resolution. Queue time is
reported separately. Process and load snapshots bracket each native hold.
These are manual lock observations for this workload. CI job setup, the full
native correctness inventory and the full campaign were outside this rehearsal.

Both measurement arms use `taskset -c 2` and compile the frozen SQLite
amalgamation with one Buster lane. Each revision uses offsets 0, 16, 32 and 48.
Each placement gets one warmup, then three repetitions under
`perf stat -e cycles:u,instructions:u`. The output hashes come from the last
execution of each placement. The reproduction harness records the flags and
transport verification. [Harness](measure.sh)

## Host-built baseline

| Phase | Seconds |
| --- | ---: |
| Wait for shared lock | 351.107 |
| Source checkout | 5.789 |
| Pinned Clang and build-tool staging | 0.529 |
| Head, base and pragma oracle build | 124.106 |
| Frozen corpus download and verification | 15.117 |
| SQLite warmups and measurements | 0.684 |
| Benchpress lock occupation | about 146.237 |

The baseline had a warm Clang/tool cache and fetched the corpus archive from
its pinned release. The CI worker can also reuse the verified archive in its
private cache. [Raw baseline](baseline/)

## Hosted producer and Benchpress bundle trial

The paired build barrier took 659.509 seconds on the hosted runner. The
artifact ZIP was 1,218,159,289 bytes. A separate hosted runner downloaded,
verified and relocated it successfully. The hosted download took about
208 seconds by the action log, and the remainder of that verifier job took
about 53 seconds. [Producer log](hosted-producer.log) · [Hosted verification log](hosted-verify.log)

Benchpress acquired the same lock for the bundle path. The transfer watchdog
expired after 240.005 seconds of occupation with 169,000,960 bytes received
(13.9% of the ZIP, 0.704 MB/s over the hold). The received prefix remained
unverified. Verification, table baking, SQLite measurement and the behavioral
capture could only start after a complete artifact passed verification.
[Raw sequential trial](candidate-serial/)

This transport attempt exceeded the host-built baseline by about 93.8 seconds
before verification. This attempt ended before behavioral qualification could start.

## Parallel transport

The probe fetched 2 MiB through a single range in 1.578 seconds and 8 MiB
through four concurrent ranges in 1.917 seconds. Each returned range matched
the corresponding bytes of the earlier ZIP prefix. [Probe measurements](transport-probe.tsv)

The full retry used 16 concurrent workers and 24 MiB ranges. It downloaded
and reassembled the 1.22 GB ZIP in 39.672 seconds. The complete SHA-256 matched
GitHub's published digest. This hold occupied Benchpress for 40.734 seconds
and ended when the qualification harness called `unzip`. Benchpress has
`bsdtar` for the same operation. The follow-up PR uses it where available.
[Parallel trial](candidate-parallel/) · [Buster PR #3981](https://github.com/buster14a/buster/pull/3981)

## Installation and SQLite measurement

The resumed hold verified the retained ZIP digest, extracted its two entries
with `bsdtar` and passed the independent Zstandard archive, identity and file
manifest checks. The native capability probe passed before any hosted
compiler ran. The installed bundle remained intact while the harness baked
copies of the current, base and placement compilers.

| Phase | Seconds |
| --- | ---: |
| Parallel byte-range download and assembly | 39.672 |
| Complete transfer hold, including ZIP hash | 40.734 |
| ZIP digest check and extraction on resume | 1.517 |
| Bundle verification and installation | 49.549 |
| Capability check and deferred table baking | 2.813 |
| SQLite warmups and measurements | 0.681 |
| Resumed Benchpress lock occupation | about 54.571 |
| Combined measured lock occupation | about 95.305 |

The combined occupation was about 50.932 seconds shorter than the
146.237-second host-built baseline. The combined figure adds two separate
lock holds around the ZIP reader correction. The resumed hold reused the
already verified controller checkout and included a second ZIP digest check.
This compares a representative manual workload and excludes runner-hook
setup, the full CI correctness inventory and other campaign blocks.
[Resumed hold](candidate/) · [Bundle verification record](installed.verification.tsv)

All eight SQLite object digests matched their host-built counterparts.
The median of the four placement means for user cycles was 1.42% higher
for the hosted head and 1.33% higher for the hosted base in this sample.
User instructions differed by about 0.01% for each revision. These counts
describe this rehearsal. The native workload used three repetitions per
placement. [Baseline samples](baseline/) · [Bundle samples](candidate/)


## Native behavioral qualification

The sealed native capture covered both revisions, the ordinary compiler and
all four checker placements, for both build paths. The off-host report
verified the independent capture digest and found equivalent behavior across
all 200 compiler cases and the oracle's version and pragma cases. It compared
diagnostics, preprocessing, emitted objects, executed output, baked tables
and the frozen SQLite workload. All 71 CPU and OS capability checks passed.
[Qualification verdict](qualification-report.tsv) · [Raw sealed capture](capture/)

The Ubuntu producer added the explicit target, sysroot and GCC toolchain
paths. The recorded target macro probes matched for both revisions. The
prepared oracle's named libraries and interpreter resolved inside its
sealed runtime. [Build flag differences](capture.report/) · [Loader trace](capture/oracle-loader.stdout)

The first capture stopped at an address-only leading row from the sealed
glibc loader. The second stopped when the supervisor detected the host
compiler's asynchronous exit helper. The accepted rerun recognized the one
leading unnamed mapping and kept compiler teardown inside every supervised
probe. The complete capture held Benchpress for about 26.659 seconds in a
separate hold. The 95.305-second comparison above excludes this diagnostic
capture. [Initial loader record](capture-initial/) · [Exit helper record](capture-exit-helper/) · [Accepted capture hold](qualify/)

This rehearsal verifies a representative immutable bundle and measures the
actual manual lock holds. The production gate still calls for reviewed
runner-hook evidence and rollout through the nightly and requested benchmark
workflows. [Buster PR #3981](https://github.com/buster14a/buster/pull/3981)

The published waiting lines omit other sessions' commands. The lock and
phase timestamp files retain their original bytes.

---

Agent session 6b106bbc-202c-83eb-aa80-15da8871b04e (OpenAI Codex session ID, no share URL is exposed).
Model OpenAI / GPT-6 (Codex).
