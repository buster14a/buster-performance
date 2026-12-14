# Dominator tree and natural-loop construction on Zen 5

## Natural-loop measurements for PR 3455

The original November 23 runs compare revisions `6c67b3b85` (`full4`) and `86e84d6c3` (`full5`) with the same parent, `968a085fe`. Each directory contains three paired SQLite CFG runs and three paired synthetic runs on CPU 2 of the locked Ryzen 7 9700X. The SQLite correctness run checked 7,806 control-flow graphs from 2,602 functions and passed 33,748,419 checks. Both builds, both correctness fixtures and every benchmark process exited successfully. The archive preserves the original author's runner, exact revisions, executable hashes, status records and raw logs.

[Native measurement archive](natural-loop-handoff.tar.xz) · [Original issue handoff](https://github.com/buster14a/buster/issues/2953) · [Natural-loop implementation](https://github.com/buster14a/buster/pull/3455)

## Natural-loop back edges and irreducible components

Every reachable DFS-ancestor edge identifies either a natural-loop header or a source whose SCC needs the conservative irreducibility flag. The first implementation classifies both during one scan and uses the natural-loop body bit to recognize previously absorbed members. The second implementation records witnesses during classification and runs the reverse SCC walk only when a witness exists. The last build includes the source and documentation changes submitted for review.

The Release compilers ran on CPU 2 of the locked Ryzen 7 9700X. Measurements compare each candidate with cc7d4ffb4 in three alternating paired rounds. Every percentage is the median paired change in cycles per block. The current reader accepts the two current IR forms. Removing the third, scalar-promoted form from the historical SQLite export yields 5,204 records from 2,602 functions. For every function its old third graph was byte-identical to its second after the form number. The original SHA-256 is `dde6529090a5641b935330fc8f5632a19651c1999194531dd2d30052740e0d98`, and the two-form fixture is `dfcfc5ff70eb860723668df8214eb7186fa04b0217f550e4d54b6f2ac9e02204`.

| SQLite set | One scan, loops | One scan, full | Witnesses, loops | Witnesses, full | Shipping loops | Shipping full |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| blocks[2,4) | -0.82% | +1.63% | -4.27% | -3.86% | -4.94% | -4.01% |
| blocks[4,8) | +1.74% | +3.47% | -6.68% | -5.17% | -7.77% | -7.58% |
| blocks[8,16) | -9.81% | -7.29% | -15.32% | -15.16% | -18.22% | -17.69% |
| blocks[16,32) | -7.53% | -6.39% | -14.94% | -12.96% | -18.06% | -15.57% |
| blocks[32,64) | -8.27% | -6.99% | -18.07% | -14.95% | -19.26% | -17.30% |
| blocks[64,128) | -7.50% | -6.34% | -21.04% | -18.23% | -22.31% | -20.16% |
| blocks[128,256) | -8.22% | -10.62% | -26.97% | -26.63% | -27.77% | -27.92% |
| blocks[256,512) | -5.10% | -8.39% | -16.25% | -22.16% | -17.61% | -22.46% |
| blocks[512,1024) | -3.36% | -2.46% | -13.57% | -11.47% | -14.00% | -11.90% |
| blocks[1024,2048) | -3.83% | -2.41% | -4.64% | -3.55% | -4.85% | -4.35% |
| largest-1 | -3.80% | -2.65% | -4.36% | -3.62% | -5.11% | -4.40% |
| largest-2 | -4.23% | -3.90% | -4.78% | -3.66% | -5.60% | -4.47% |
| largest-3 | -4.66% | -3.47% | -13.40% | -11.00% | -14.52% | -11.56% |
| largest-4 | -3.73% | -2.87% | -13.14% | -10.90% | -13.40% | -11.70% |
| largest-5 | -2.78% | -2.38% | -13.76% | -10.77% | -14.94% | -12.07% |
| largest-6 | -2.93% | -2.78% | -13.08% | -10.83% | -14.04% | -11.37% |
| largest-7 | -5.32% | -4.36% | -14.70% | -12.89% | -14.30% | -12.99% |
| largest-8 | -5.48% | -5.36% | -13.72% | -12.53% | -14.53% | -12.67% |
| all | -4.77% | -3.92% | -12.97% | -11.83% | -14.10% | -13.33% |

| Synthetic shape | One scan, loops | One scan, full | Witnesses, loops | Witnesses, full | Shipping loops | Shipping full |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| diamonds | -7.90% | -8.10% | -9.17% | -5.33% | -9.77% | -8.52% |
| nested | -9.99% | -1.96% | -18.59% | -3.95% | -19.33% | -3.92% |
| irreducible | -7.00% | -5.49% | -4.40% | -6.13% | -7.08% | -2.88% |
| dispatch | -27.06% | -21.45% | -31.22% | -23.96% | -31.89% | -25.26% |
| ladder | -5.08% | +1.61% | -9.82% | -1.54% | -14.64% | -1.99% |
| nested-ifs | -7.10% | -5.20% | -12.14% | -9.28% | -13.93% | -9.62% |
| fan-in | -6.54% | -4.34% | -7.84% | -5.42% | -11.58% | -7.44% |

The historical random dispatch graph has 2,049 blocks and 8,195 edges. Its loop analysis originally cost 255.658 cycles per block on the pre-3455 revision and 297.801 on the full5 revision. The new paired shipping comparison measured 308.060 on its own parent and 209.812 on the candidate.

Each compiler passed the 46,597,165-check default dominance suite and three additional seeds. The actual IR producer passed 22,641,582 checks over all 5,204 SQLite forms, plus the repository’s source fixture. The independent oracle rejected mutations that dropped natural-loop headers or omitted the conservative component flags.

The uninstrumented full Tier 1 compilation used five paired rounds of three processes per executable in every round. Both pass configurations matched all 1,371 debug objects, stdout and diagnostics. The percentages below measure user cycles.

| Corpus | One scan, default | One scan, all passes | Witnesses, default | Witnesses, all passes | Shipping default | Shipping all passes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| lua | +0.045% | +0.017% | +0.008% | -0.144% | +0.239% | +0.080% |
| sqlite | +0.110% | +0.020% | -0.138% | -0.167% | +0.003% | -0.085% |
| musl | +0.037% | -0.019% | -0.011% | -0.017% | +0.141% | +0.282% |

[Source patches, fixture conversion, full compiler commands, mutation controls, correctness logs and raw measurements](natural-loop-edges.tar.xz)

## Combined tree and natural-loop experiments

The combined executable uses the natural-loop change from PR #3692 and a modified SEMI-NCA tree. DFS installs parents for single-predecessor blocks and collects joins. The solver initializes eight paired parent labels per vector store and resolves only the collected joins. Tree construction uses the existing CSR offsets to fill its children. This experimental tree retains the depth-dependent final climb.

All native samples ran under the exclusive lock on CPU 2 of the 9700X. Each cell shows the median of three paired candidate/baseline cycle ratios. The first three columns compare with cc7d4ffb4 on 5,204 SQLite forms. The final two columns compare against the archived pre-#3455 scalar-loop compiler, SHA-256 `6e60ddafad95813175997cd42db5e2ef686f00d952d4619ab1b97b18b93d14af`, on all 7,806 original forms. For that comparison only, the candidate benchmark reader accepts the archived third form. The ordinary executable was also measured against the historical compiler on the synthetic suite.

| SQLite row | Current tree | Current loops | Current all | Historical tree | Historical all |
| --- | ---: | ---: | ---: | ---: | ---: |
| blocks[2,4) | -1.33% | -8.32% | -8.33% | -5.11% | -9.09% |
| blocks[4,8) | -1.38% | -9.08% | -8.36% | -9.23% | -11.08% |
| blocks[8,16) | -6.94% | -24.40% | -24.53% | -13.14% | -20.76% |
| blocks[16,32) | -11.41% | -25.97% | -22.82% | -11.70% | -19.31% |
| blocks[32,64) | -14.32% | -28.45% | -24.54% | -14.58% | -20.01% |
| blocks[64,128) | -18.52% | -30.68% | -26.84% | -16.23% | -21.64% |
| blocks[128,256) | -7.07% | -32.57% | -36.46% | -11.91% | -30.45% |
| blocks[256,512) | -7.65% | -22.19% | -27.95% | -11.61% | -34.29% |
| blocks[512,1024) | -7.40% | -18.12% | -15.58% | -9.67% | -23.41% |
| blocks[1024,2048) | -7.86% | -9.74% | -7.41% | -10.17% | -11.24% |
| largest-1 | -7.17% | -9.19% | -7.11% | -8.96% | -10.71% |
| largest-2 | -8.23% | -10.71% | -8.28% | -10.83% | -11.30% |
| largest-3 | -5.12% | -17.87% | -15.39% | -10.34% | -11.14% |
| largest-4 | -8.41% | -18.35% | -15.82% | -8.55% | -23.92% |
| largest-5 | -6.48% | -17.46% | -14.72% | -9.46% | -25.84% |
| largest-6 | -6.82% | -17.49% | -14.89% | -9.38% | -25.40% |
| largest-7 | -6.61% | -18.50% | -17.00% | -9.41% | -19.64% |
| largest-8 | -7.38% | -19.11% | -17.27% | -9.64% | -20.97% |
| all | -9.06% | -20.86% | -19.17% | -10.39% | -18.88% |

| Synthetic shape and output | Against current compiler | Against historical compiler |
| --- | ---: | ---: |
| diamonds tree | -11.47% | -10.35% |
| diamonds loops | -19.94% | -19.06% |
| diamonds all | -17.92% | -16.24% |
| nested tree | -13.79% | -12.85% |
| nested loops | -25.43% | -94.79% |
| nested all | -5.24% | -75.70% |
| irreducible tree | -5.38% | -4.56% |
| irreducible loops | -14.66% | -50.77% |
| irreducible all | -6.18% | -44.78% |
| dispatch tree | -0.58% | -0.21% |
| dispatch loops | -32.16% | -17.83% |
| dispatch all | -26.15% | -16.95% |
| ladder tree | +2.30% | +7.64% |
| ladder loops | -10.54% | -5.01% |
| ladder all | +1.26% | +1.40% |
| nested-ifs tree | +4.14% | +3.70% |
| nested-ifs loops | -9.08% | -7.69% |
| nested-ifs all | -9.89% | -8.72% |
| fan-in tree | -3.55% | -0.96% |
| fan-in loops | -13.90% | -10.19% |
| fan-in all | -13.16% | -10.46% |

The combined executable also passed the frozen suite with four seeds and the source producer with 22,641,582 comparisons over 5,204 SQLite forms. All 1,371 debug objects, diagnostic streams and standard output matched per configuration. Complete compile results are the median paired change in user cycles over five rounds of three processes.

| Corpus | Default Tier 1 | All passes |
| --- | ---: | ---: |
| lua | -0.062% | -0.252% |
| sqlite | -0.221% | -0.395% |
| musl | -0.052% | -0.129% |

### Deep DFS children dominated from above

For each h the fixture has a chain numbered 0 through h. Block h and block 1 each have edges to the same h leaves. DFS descends the chain first. Every chain node has its preceding node as immediate dominator, and every leaf has block 1. The driver verifies every answer after every timing batch, outside the timed interval. The table reports timestamp-counter ticks per block for complete tree analysis, using seven warm samples per process and three measured processes.

The first two implementations climb the previously built dominator tree. The next three compute deferred immediate dominators through Lengauer–Tarjan buckets and compressed minimum labels. The last four resolve semidominator thresholds only for vertices whose semidominator differs from their DFS parent. All seven alternatives passed the 46,597,165-check independent definition suite. The deep fixture distinguishes per-leaf climbing from shared computations. Each alternative still needs its own size and production qualification.

| h | Parent | Modified SEMI-NCA | Buckets | Active buckets | Paired labels | Thresholds | Threshold bitmap | Lower links | Lower jumps |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 8 | 56.95 | 52.57 | 61.45 | 72.02 | 63.10 | 56.65 | 60.22 | 52.28 | 54.29 |
| 16 | 58.38 | 54.65 | 55.94 | 66.51 | 56.80 | 52.95 | 54.73 | 49.41 | 49.90 |
| 32 | 68.04 | 67.52 | 55.88 | 57.48 | 54.18 | 51.69 | 52.23 | 46.09 | 47.90 |
| 64 | 103.06 | 104.32 | 55.40 | 56.88 | 55.52 | 51.04 | 51.44 | 45.85 | 46.03 |
| 128 | 188.59 | 228.23 | 51.99 | 54.98 | 53.09 | 49.42 | 50.27 | 44.13 | 45.72 |
| 256 | 485.47 | 484.98 | 50.48 | 51.97 | 50.23 | 47.71 | 47.55 | 42.64 | 44.59 |
| 512 | 923.24 | 922.11 | 49.73 | 50.84 | 49.67 | 46.47 | 46.47 | 42.05 | 43.41 |
| 1024 | 1799.32 | 1799.22 | 52.16 | 52.44 | 51.15 | 46.86 | 48.59 | 42.39 | 43.40 |
| 2048 | 3549.12 | 3550.87 | 50.97 | 51.82 | 51.06 | 46.91 | 47.88 | 41.93 | 43.08 |
| 4096 | 7051.19 | 7053.45 | 51.48 | 52.03 | 51.76 | 47.07 | 48.03 | 42.26 | 44.72 |
| 8192 | 14066.32 | 14071.73 | 59.04 | 59.96 | 59.60 | 50.73 | 52.55 | 45.93 | 49.43 |
| 16384 | 28122.41 | 28109.85 | 64.18 | 61.49 | 63.69 | 56.12 | 56.01 | 48.55 | 51.84 |

[Compiler changes, historical reader adapter, independent deep-graph checks, build commands and paired raw results](combined-and-deep-joins.tar.xz)

## Sparse back-edge sources

DFS now marks a source when an outgoing edge reaches a discovered vertex that has not finished. The mask takes one bit per block and is allocated only for loop output. A candidate target is an ancestor when its preorder and reverse postorder are both at most the source’s. The analysis scans the outgoing edges of marked sources to identify natural headers and irreducibility witnesses. A reverse component walk runs only if a witness was found.

All rows below are median ratios from three alternating pairs on the locked 9700X against the same uninstrumented parent. Each pair processed 5,204 current-form SQLite graphs. The four standalone prototypes mark source blocks, target blocks, target counts, or use reverse postorder directly. Their raw runs are included for comparison.

| SQLite set | Loops | All outputs |
| --- | ---: | ---: |
| blocks[2,4) | -3.55% | -5.14% |
| blocks[4,8) | -11.14% | -12.14% |
| blocks[8,16) | -26.57% | -23.68% |
| blocks[16,32) | -27.56% | -22.79% |
| blocks[32,64) | -29.94% | -24.65% |
| blocks[64,128) | -31.69% | -27.61% |
| blocks[128,256) | -31.35% | -35.71% |
| blocks[256,512) | -21.27% | -26.71% |
| blocks[512,1024) | -18.63% | -15.14% |
| blocks[1024,2048) | -10.50% | -8.95% |
| largest-1 | -10.45% | -8.68% |
| largest-2 | -11.26% | -9.02% |
| largest-3 | -18.50% | -14.73% |
| largest-4 | -18.59% | -15.43% |
| largest-5 | -18.69% | -15.70% |
| largest-6 | -18.64% | -15.55% |
| largest-7 | -18.03% | -15.84% |
| largest-8 | -18.25% | -16.29% |
| all | -21.40% | -19.02% |

| Synthetic shape | Tree | Loops | All outputs |
| --- | ---: | ---: | ---: |
| diamonds | +0.25% | -16.39% | -13.75% |
| nested | +2.15% | -20.90% | -4.60% |
| irreducible | -1.07% | -9.00% | -6.60% |
| dispatch | -1.10% | -17.47% | -15.50% |
| ladder | -2.39% | -26.79% | -0.00% |
| nested-ifs | -4.51% | -27.43% | -19.62% |
| fan-in | +2.49% | -21.39% | -17.35% |

Complete Tier 1 debug compilations ran five pairs of three processes per configuration and corpus. All 1,371 objects in each configuration, standard output and diagnostics matched. The shipping executable passed 46,597,151 checks at seed 174 and seeds 1, 133 and 789. Its SQLite producer passed 22,641,582 checks on 5,204 forms and the checked-in IR producer passed 2,637 on 16 forms.

| Workload | Default | All passes |
| --- | ---: | ---: |
| lua | +0.135% | -0.078% |
| sqlite | +0.009% | -0.023% |
| musl | -0.079% | -0.038% |

[Sparse-source changes, four prototypes, native commands, outputs and raw timing](sparse-sources.tar.xz)

## Join worklist with bounded ancestor climbs

The combined compiler records DFS parents, numbers join blocks once in preorder and seeds the compressed parent/least-label links eight at a time. Incoming edges are examined only at joins. The final ancestor queries use at most four ordinary parent hops before consulting cached jump links. The jump lengths coalesce when two adjacent jumps have equal lengths. Cache entries are populated only for vertices actually queried. The tree output reuses cumulative offsets to place children and the loop pass uses the sparse back-edge source set.

The current-form benchmark used 5,204 SQLite graphs. The historical comparison retained all 7,806 original records and ran the archived scalar compiler. The compatibility build changes only the export reader’s form count. Entries are the median change in cycles per block over three paired rounds on CPU 2 of the locked Ryzen 7 9700X.

| SQLite set | Current tree | Current loops | Current all | Historical tree | Historical all |
| --- | ---: | ---: | ---: | ---: | ---: |
| blocks[2,4) | -5.13% | -11.87% | -10.52% | -8.89% | -11.34% |
| blocks[4,8) | -5.06% | -12.36% | -10.38% | -8.91% | -13.18% |
| blocks[8,16) | -7.48% | -31.20% | -30.25% | -15.37% | -24.44% |
| blocks[16,32) | -10.08% | -33.63% | -29.66% | -11.75% | -23.14% |
| blocks[32,64) | -10.63% | -35.76% | -31.47% | -12.82% | -23.68% |
| blocks[64,128) | -13.59% | -37.68% | -33.43% | -13.20% | -24.95% |
| blocks[128,256) | -4.27% | -32.88% | -39.04% | -6.84% | -37.53% |
| blocks[256,512) | -3.69% | -22.57% | -28.08% | -6.97% | -33.50% |
| blocks[512,1024) | -4.60% | -19.75% | -16.95% | -6.13% | -21.83% |
| blocks[1024,2048) | -5.11% | -11.56% | -9.80% | -8.10% | -9.67% |
| largest-1 | -4.24% | -10.59% | -9.25% | -7.80% | -8.02% |
| largest-2 | -6.17% | -11.96% | -10.37% | -8.59% | -9.28% |
| largest-3 | -5.02% | -20.56% | -17.15% | -8.99% | -9.53% |
| largest-4 | -5.27% | -20.26% | -18.02% | -4.74% | -24.22% |
| largest-5 | -2.98% | -18.50% | -16.19% | -7.17% | -25.09% |
| largest-6 | -4.07% | -17.88% | -15.71% | -6.43% | -25.08% |
| largest-7 | -7.85% | -23.60% | -21.21% | -4.43% | -18.69% |
| largest-8 | -8.66% | -24.45% | -21.81% | -5.56% | -18.24% |
| all | -6.94% | -26.54% | -23.74% | -8.91% | -22.05% |

| Synthetic analysis | Current parent | Historical scalar |
| --- | ---: | ---: |
| diamonds tree | -14.33% | -12.39% |
| diamonds loops | -26.62% | -24.59% |
| diamonds all | -24.46% | -21.73% |
| nested tree | -9.81% | -9.25% |
| nested loops | -25.02% | -94.90% |
| nested all | -5.45% | -75.65% |
| irreducible tree | -2.11% | +0.14% |
| irreducible loops | -9.60% | -49.81% |
| irreducible all | -7.27% | -46.34% |
| dispatch tree | +3.28% | +2.27% |
| dispatch loops | -21.21% | -9.92% |
| dispatch all | -16.86% | -8.09% |
| ladder tree | -1.37% | -2.64% |
| ladder loops | -24.91% | -25.28% |
| ladder all | +1.90% | -2.26% |
| nested-ifs tree | -3.96% | -4.14% |
| nested-ifs loops | -27.36% | -27.05% |
| nested-ifs all | -19.12% | -17.82% |
| fan-in tree | -14.18% | -12.05% |
| fan-in loops | -29.59% | -30.98% |
| fan-in all | -22.90% | -20.22% |

| Tier 1 corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | -0.129% | -0.226% |
| sqlite | -0.217% | -0.349% |
| musl | -0.138% | -0.240% |

All debug objects, stdout and diagnostics matched over the six ordinary compiler workloads. Each compiler ran five pairs of three processes. The source producer matched 22,641,582 checks on SQLite. Four seeds of the dominator differential suite passed. The separate deep-join graph has a known immediate dominator for every block. With a depth of 16,384 and 32,769 blocks, the locked median was 102.9 ticks per block, compared with 28,122 for the original unbounded climb. This test changes the number of joins and their distance to the semidominator together.

[Implementations, recorded inputs, commands, ordinary object hashes and raw measurements](join-worklist.tar.xz)

## Resolving already-known join parents

The native compiler omits a second ancestor query when DFS has already stored the semidominator as the parent. During predecessor evaluation it also stops reducing a minimum once it reaches the entry block. Four variants passed the 32,769-block independent deep-join fixture. The standalone columns below give the number of groups meeting the matching parent across three paired runs.

| Variant | SQLite tree | SQLite full analysis | Synthetic | Deep case, ticks per block |
| --- | ---: | ---: | ---: | ---: |
| earlyroots | 19/19 | 19/19 | 21/21 | 100.5 |
| skipjoins | 19/19 | 19/19 | 21/21 | 102.7 |
| rootpack | 17/19 | 19/19 | 19/21 | 103.5 |
| trimjoins | 17/19 | 18/19 | 20/21 | 103.8 |

The complete compiler used the second variant. Every one of the nineteen current SQLite sets improved for tree, loops, and full analysis. Every one of the nineteen historical sets improved for tree and full analysis, as did every historical synthetic comparison. Four frozen seeds passed. On the 5,204-graph SQLite source producer, 22,641,582 checks passed.

| Synthetic graph and analysis | Current parent | Historical scalar |
| --- | ---: | ---: |
| diamonds tree | -10.09% | -6.97% |
| diamonds loops | -22.67% | -22.53% |
| diamonds all | -21.57% | -19.18% |
| nested tree | -9.26% | -8.86% |
| nested loops | -25.29% | -94.92% |
| nested all | -5.37% | -75.89% |
| irreducible tree | -3.44% | -2.48% |
| irreducible loops | -8.23% | -50.23% |
| irreducible all | -6.17% | -45.69% |
| dispatch tree | -5.54% | -4.58% |
| dispatch loops | -35.19% | -22.18% |
| dispatch all | -27.03% | -4.59% |
| ladder tree | +1.48% | -1.92% |
| ladder loops | -26.39% | -27.29% |
| ladder all | +1.02% | -1.43% |
| nested-ifs tree | +1.81% | -0.53% |
| nested-ifs loops | -27.09% | -26.45% |
| nested-ifs all | -19.53% | -18.26% |
| fan-in tree | -7.06% | -8.45% |
| fan-in loops | -29.26% | -30.55% |
| fan-in all | -21.46% | -21.08% |

All six ordinary object manifests, standard outputs and diagnostics matched. Each cell below compares five paired rounds of three full compiler processes.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | -0.123% | -0.273% |
| sqlite | -0.127% | -0.159% |
| musl | -0.128% | -0.211% |

[Measured sources, working implementations, raw native runs and object manifests](known-join-parents.tar.xz)

## Grouping predecessor counts before depth-first search

Four standalone variants compare the active DFS frame in registers, finishing child leaves on discovery, classifying sets of sixteen predecessor counts before the walk, and combining the first and third changes. Each passed the independent dominator suite and the deep-join fixture through 32,769 blocks. Three paired rounds ran on the locked 9700X.

| Implementation | SQLite tree sets | SQLite full sets | Synthetic cases | All SQLite graphs, tree | All SQLite graphs, full | Deep fixture, ticks/block |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| activeframe | 19/19 | 19/19 | 19/21 | -10.37% | -25.97% | 105.3 |
| closeleaves | 19/19 | 19/19 | 18/21 | -9.43% | -24.81% | 101.6 |
| joinflags | 19/19 | 19/19 | 20/21 | -7.07% | -23.37% | 104.1 |
| frameflags | 19/19 | 19/19 | 20/21 | -9.62% | -25.28% | 106.2 |

The predecessor-count variant met the parent in twenty of the twenty-one synthetic comparisons. Complete analysis on the ladder graph took 0.026% more cycles per block.

[Implementations, fixtures, raw measurements and comparison](dfs-cursor-records.tar.xz)

## Holding the active depth-first frame in registers

DFS keeps the current block and its successor cursor in local variables. It saves a frame on descent and reads it back when the child completes. The resulting Release compiler passed four frozen seeds. Its SQLite producer passed 22,641,582 checks across 5,204 graphs. All nineteen SQLite sets improved over the parent for both loop analysis and complete analysis.

| SQLite set | Loop analysis | Complete analysis |
| --- | ---: | ---: |
| blocks[2,4) | -4.364% | -4.628% |
| blocks[4,8) | -14.427% | -14.969% |
| blocks[8,16) | -29.177% | -25.963% |
| blocks[16,32) | -29.383% | -23.934% |
| blocks[32,64) | -32.270% | -25.379% |
| blocks[64,128) | -33.818% | -29.750% |
| blocks[128,256) | -37.874% | -38.675% |
| blocks[256,512) | -28.085% | -31.558% |
| blocks[512,1024) | -24.872% | -20.949% |
| blocks[1024,2048) | -16.172% | -14.287% |
| largest-1 | -15.610% | -13.807% |
| largest-2 | -17.446% | -14.801% |
| largest-3 | -24.624% | -20.226% |
| largest-4 | -24.835% | -21.664% |
| largest-5 | -24.013% | -21.355% |
| largest-6 | -24.717% | -22.155% |
| largest-7 | -24.615% | -22.511% |
| largest-8 | -25.570% | -22.969% |
| all | -24.279% | -21.248% |

Three paired runs measured each synthetic case. The loop phase met the parent for every shape. Complete analysis on a ladder and tree analysis on two graphs still cost more.

| Synthetic graph | Tree | Loops | All outputs |
| --- | ---: | ---: | ---: |
| diamonds | -7.765% | -20.955% | -19.182% |
| nested | +1.789% | -19.625% | -4.057% |
| irreducible | +0.203% | -6.325% | -5.145% |
| dispatch | -2.178% | -18.021% | -13.817% |
| ladder | -8.778% | -24.886% | +0.825% |
| nested-ifs | -9.607% | -26.030% | -18.616% |
| fan-in | -8.660% | -22.392% | -17.077% |

All 2,742 debug objects, diagnostics and standard output matched. Each ordinary compiler cell is the median change in user cycles across five pairs of three processes per side.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | -0.265% | -0.309% |
| sqlite | -0.186% | -0.259% |
| musl | -0.124% | -0.182% |

[Release source, native measurements, tests and output digests](natural-loop-active-frame.tar.xz)

## Predecessor flags in the complete dominator implementation

Before DFS the candidate classifies sixteen consecutive predecessor counts per packet. The flags occupy the future child-offset workspace. The complete compiler was compared with cc7d4ffb4 and the archived scalar-loop compiler on the locked 9700X. Each cell gives the median paired change in core cycles across three rounds. The historical benchmark uses its original 7,806 SQLite forms. The archival compiler binary retained its published checksum. Rebuilding the CFG exporter at 0be4045eea42e8b3c8bcbf4ae20d823003f6437a and restoring the recorded corpus path reproduced the original input SHA-256, `dde6529090a5641b935330fc8f5632a19651c1999194531dd2d30052740e0d98`.

| SQLite set | Current tree | Current loops | Current combined | Historical tree | Historical combined |
| --- | ---: | ---: | ---: | ---: | ---: |
| blocks[2,4) | -5.30% | -8.78% | -7.72% | -8.12% | -9.53% |
| blocks[4,8) | -3.35% | -11.36% | -10.09% | -10.10% | -13.59% |
| blocks[8,16) | -7.18% | -30.37% | -29.13% | -11.45% | -23.30% |
| blocks[16,32) | -9.09% | -31.69% | -26.29% | -8.58% | -22.04% |
| blocks[32,64) | -11.69% | -34.09% | -28.37% | -10.01% | -22.78% |
| blocks[64,128) | -12.57% | -35.91% | -31.46% | -10.48% | -24.40% |
| blocks[128,256) | -2.10% | -32.41% | -38.24% | -5.75% | -37.66% |
| blocks[256,512) | -1.76% | -22.40% | -26.87% | -5.07% | -34.84% |
| blocks[512,1024) | -2.76% | -19.12% | -16.12% | -5.54% | -23.28% |
| blocks[1024,2048) | -3.89% | -10.68% | -8.65% | -7.61% | -10.45% |
| largest-1 | -3.42% | -10.24% | -8.46% | -6.87% | -9.68% |
| largest-2 | -4.73% | -11.84% | -9.39% | -8.48% | -10.49% |
| largest-3 | -3.26% | -19.94% | -16.83% | -8.67% | -10.47% |
| largest-4 | -4.70% | -21.22% | -17.15% | -4.10% | -24.95% |
| largest-5 | -1.13% | -17.68% | -14.24% | -8.29% | -27.41% |
| largest-6 | -1.47% | -17.53% | -14.18% | -7.56% | -26.66% |
| largest-7 | -5.63% | -22.50% | -20.16% | -4.58% | -17.65% |
| largest-8 | -6.17% | -23.29% | -20.55% | -4.72% | -17.61% |
| all | -7.33% | -25.26% | -22.62% | -7.40% | -21.53% |

| Synthetic graph and output | Current parent | Historical scalar |
| --- | ---: | ---: |
| diamonds tree | -12.19% | -8.23% |
| diamonds loops | -23.36% | -21.71% |
| diamonds all | -21.86% | -19.21% |
| nested tree | -9.59% | -9.96% |
| nested loops | -24.85% | -94.90% |
| nested all | -5.23% | -75.91% |
| irreducible tree | -3.45% | -6.72% |
| irreducible loops | -7.78% | -49.09% |
| irreducible all | -5.52% | -45.37% |
| dispatch tree | -4.35% | -4.64% |
| dispatch loops | -34.17% | -21.22% |
| dispatch all | -28.06% | -17.98% |
| ladder tree | -6.21% | -5.88% |
| ladder loops | -27.22% | -29.24% |
| ladder all | +0.61% | -1.17% |
| nested-ifs tree | -7.33% | -6.59% |
| nested-ifs loops | -27.88% | -27.94% |
| nested-ifs all | -19.38% | -18.07% |
| fan-in tree | -16.73% | -17.60% |
| fan-in loops | -31.89% | -33.97% |
| fan-in all | -23.63% | -21.69% |

The candidate met 20 of 21 current synthetic cells and 21 of 21 historical cells. Four native frozen seeds passed. The SQLite producer checked 22,641,582 answers across 5,204 forms.

[Shipping source under test, two complete baseline comparisons and the reproduced input](predecessor-flags-production.tar.xz)

## Whole compilation with predecessor flags

Each cell compares five paired rounds of three complete single-lane compiler processes. The instrument-free compilers produced the same debug objects on all 1,371 translation units with each pass configuration. Their stdout and diagnostics also matched. The figures are median paired changes in user cycles on the 9700X.

| Corpus | Default passes | All passes |
| --- | ---: | ---: |
| lua | -0.151% | -0.395% |
| sqlite | -0.171% | -0.355% |
| musl | -0.232% | -0.376% |

[Command, object manifests and full native samples](predecessor-flags-whole.tar.xz)

## Dominance frontiers on long and short ancestor walks

Both variants build dominance frontiers for the same complete dominator implementation. Each comparison used three alternating paired rounds under the exclusive lock on the 9700X. Percentages give the median paired change in core cycles. The current parent read 5,204 SQLite forms. The historical compiler read the reproduced export of 7,806 forms. Each candidate passed four native frozen seeds and the SQLite producer's 22,641,582 independent checks.

| Variant | Baseline | Output | Groups at parity or faster | Largest change |
| --- | --- | --- | ---: | ---: |
| upspan | current | tree | 17/19 | +2.28% |
| upspan | current | loops | 19/19 | -8.52% |
| upspan | current | all | 16/19 | +3.16% |
| upspan | current | synthetic | 19/21 | +11.39% |
| upspan | historical | tree | 19/19 | -3.54% |
| upspan | historical | all | 15/19 | +3.12% |
| upspan | historical | synthetic | 19/21 | +1.08% |
| shortclimb | current | tree | 19/19 | -2.43% |
| shortclimb | current | loops | 19/19 | -8.09% |
| shortclimb | current | all | 19/19 | -8.22% |
| shortclimb | current | synthetic | 20/21 | +2.80% |
| shortclimb | historical | tree | 19/19 | -5.39% |
| shortclimb | historical | all | 19/19 | -10.62% |
| shortclimb | historical | synthetic | 21/21 | -1.31% |

### Vectorized spans

| SQLite group | Current tree | Current loops | Current combined | Historical tree | Historical combined |
| --- | ---: | ---: | ---: | ---: | ---: |
| blocks[2,4) | +2.28% | -8.52% | -1.63% | -8.64% | -4.70% |
| blocks[4,8) | +0.59% | -10.53% | -2.67% | -8.15% | -4.44% |
| blocks[8,16) | -6.20% | -30.16% | -23.13% | -11.96% | -16.87% |
| blocks[16,32) | -5.38% | -31.08% | -20.24% | -5.85% | -13.70% |
| blocks[32,64) | -8.77% | -34.11% | -19.71% | -8.19% | -14.03% |
| blocks[64,128) | -13.48% | -36.54% | -23.40% | -7.27% | -15.26% |
| blocks[128,256) | -3.39% | -31.14% | -28.59% | -3.99% | -26.49% |
| blocks[256,512) | -2.01% | -21.29% | -16.84% | -6.03% | -22.67% |
| blocks[512,1024) | -3.06% | -18.81% | -3.08% | -3.75% | -9.67% |
| blocks[1024,2048) | -2.86% | -11.22% | +2.51% | -5.85% | +2.21% |
| largest-1 | -2.02% | -10.66% | +3.16% | -4.90% | +3.12% |
| largest-2 | -3.91% | -11.63% | +2.48% | -6.72% | +2.23% |
| largest-3 | -2.17% | -19.20% | -3.39% | -5.74% | +2.16% |
| largest-4 | -3.84% | -19.27% | -3.72% | -4.64% | -11.95% |
| largest-5 | -0.93% | -17.45% | -2.75% | -5.69% | -13.86% |
| largest-6 | -1.94% | -17.41% | -2.38% | -4.86% | -13.16% |
| largest-7 | -4.65% | -21.86% | -6.68% | -3.54% | -4.92% |
| largest-8 | -4.71% | -22.12% | -7.07% | -4.44% | -4.82% |
| all | -5.45% | -24.52% | -16.91% | -6.29% | -14.34% |

| Synthetic graph and output | Current parent | Historical scalar |
| --- | ---: | ---: |
| diamonds tree | -10.39% | -7.10% |
| diamonds loops | -22.35% | -19.76% |
| diamonds all | -6.85% | -4.61% |
| nested tree | -8.03% | -5.93% |
| nested loops | -23.51% | -94.73% |
| nested all | -79.40% | -94.74% |
| irreducible tree | +1.52% | +1.08% |
| irreducible loops | -5.12% | -46.87% |
| irreducible all | +11.39% | -35.35% |
| dispatch tree | -0.40% | +0.49% |
| dispatch loops | -33.26% | -18.15% |
| dispatch all | -30.32% | -21.23% |
| ladder tree | -6.69% | -7.21% |
| ladder loops | -26.52% | -24.85% |
| ladder all | -97.40% | -97.44% |
| nested-ifs tree | -6.50% | -5.77% |
| nested-ifs loops | -26.32% | -26.27% |
| nested-ifs all | -6.19% | -3.20% |
| fan-in tree | -15.86% | -17.89% |
| fan-in loops | -29.44% | -29.72% |
| fan-in all | -15.77% | -13.33% |

### Short ancestor walks

| SQLite group | Current tree | Current loops | Current combined | Historical tree | Historical combined |
| --- | ---: | ---: | ---: | ---: | ---: |
| blocks[2,4) | -5.35% | -8.09% | -8.22% | -9.77% | -10.62% |
| blocks[4,8) | -4.75% | -10.61% | -10.14% | -8.43% | -13.19% |
| blocks[8,16) | -7.34% | -31.84% | -30.29% | -13.59% | -24.34% |
| blocks[16,32) | -8.66% | -32.88% | -28.28% | -10.39% | -23.27% |
| blocks[32,64) | -10.37% | -36.14% | -29.54% | -12.39% | -24.06% |
| blocks[64,128) | -9.97% | -38.33% | -33.25% | -11.47% | -26.01% |
| blocks[128,256) | -2.89% | -34.28% | -40.18% | -8.02% | -39.42% |
| blocks[256,512) | -3.41% | -23.82% | -30.12% | -9.08% | -35.82% |
| blocks[512,1024) | -4.47% | -20.60% | -18.98% | -7.45% | -23.84% |
| blocks[1024,2048) | -5.50% | -12.56% | -11.38% | -10.08% | -13.28% |
| largest-1 | -5.33% | -12.00% | -10.91% | -9.29% | -12.75% |
| largest-2 | -6.99% | -13.11% | -12.11% | -10.37% | -13.35% |
| largest-3 | -5.40% | -21.03% | -19.38% | -10.46% | -13.67% |
| largest-4 | -7.78% | -21.85% | -20.98% | -7.35% | -26.02% |
| largest-5 | -2.62% | -17.79% | -17.44% | -9.54% | -28.17% |
| largest-6 | -2.43% | -18.36% | -17.03% | -8.75% | -27.29% |
| largest-7 | -4.96% | -23.60% | -23.00% | -6.62% | -19.39% |
| largest-8 | -5.34% | -24.95% | -23.26% | -5.39% | -19.22% |
| all | -6.25% | -25.87% | -23.47% | -8.84% | -22.74% |

| Synthetic graph and output | Current parent | Historical scalar |
| --- | ---: | ---: |
| diamonds tree | -9.22% | -8.65% |
| diamonds loops | -24.32% | -23.21% |
| diamonds all | -23.73% | -22.38% |
| nested tree | -10.63% | -10.42% |
| nested loops | -24.68% | -94.83% |
| nested all | -5.29% | -75.75% |
| irreducible tree | -3.64% | -4.65% |
| irreducible loops | -11.23% | -50.93% |
| irreducible all | -8.74% | -46.76% |
| dispatch tree | -5.01% | -6.45% |
| dispatch loops | -29.83% | -12.38% |
| dispatch all | -21.84% | -12.64% |
| ladder tree | -6.01% | -7.23% |
| ladder loops | -29.12% | -29.19% |
| ladder all | +2.80% | -1.31% |
| nested-ifs tree | -5.90% | -5.37% |
| nested-ifs loops | -28.49% | -28.03% |
| nested-ifs all | -22.56% | -20.12% |
| fan-in tree | -14.35% | -16.48% |
| fan-in loops | -32.25% | -31.97% |
| fan-in all | -25.40% | -23.99% |

[Candidate source, original inputs and all paired measurements](frontier-walks-production.tar.xz)

## Propagating only unfinished frontier packets

The builder finishes up to three ancestors immediately for each predecessor. It propagates the remaining frontier packets up the tree in reverse order. Each comparison used three alternating paired rounds under the exclusive lock on the 9700X. Percentages give the median paired change in core cycles. The current parent read 5,204 SQLite forms. The historical compiler read the reproduced export of 7,806 forms. The candidate passed four native frozen seeds and the SQLite producer's 22,641,582 independent checks.

| Variant | Baseline | Output | Groups at parity or faster | Largest change |
| --- | --- | --- | ---: | ---: |
| frontierpack | current | tree | 18/19 | +8.09% |
| frontierpack | current | loops | 19/19 | -8.41% |
| frontierpack | current | all | 19/19 | -7.08% |
| frontierpack | current | synthetic | 21/21 | -3.35% |
| frontierpack | historical | tree | 19/19 | -2.86% |
| frontierpack | historical | all | 19/19 | -7.55% |
| frontierpack | historical | synthetic | 20/21 | +1.47% |

### Bounded walks with packet propagation

| SQLite group | Current tree | Current loops | Current combined | Historical tree | Historical combined |
| --- | ---: | ---: | ---: | ---: | ---: |
| blocks[2,4) | -5.59% | -8.41% | -8.92% | -2.86% | -8.93% |
| blocks[4,8) | +8.09% | -10.52% | -11.28% | -8.05% | -12.11% |
| blocks[8,16) | -7.46% | -31.02% | -28.59% | -12.25% | -23.81% |
| blocks[16,32) | -9.31% | -32.62% | -22.73% | -8.97% | -19.22% |
| blocks[32,64) | -12.26% | -36.15% | -23.83% | -12.36% | -17.95% |
| blocks[64,128) | -14.67% | -38.32% | -26.69% | -14.29% | -18.59% |
| blocks[128,256) | -4.97% | -34.44% | -35.04% | -10.42% | -27.07% |
| blocks[256,512) | -6.92% | -23.72% | -23.62% | -6.31% | -31.14% |
| blocks[512,1024) | -4.08% | -20.93% | -13.92% | -4.93% | -21.19% |
| blocks[1024,2048) | -4.63% | -12.90% | -7.64% | -5.85% | -8.02% |
| largest-1 | -4.11% | -12.12% | -7.08% | -4.61% | -7.55% |
| largest-2 | -5.62% | -13.89% | -8.13% | -6.07% | -8.26% |
| largest-3 | -3.74% | -20.83% | -13.70% | -6.81% | -7.92% |
| largest-4 | -6.64% | -21.74% | -14.35% | -3.58% | -21.34% |
| largest-5 | -2.04% | -18.66% | -13.10% | -6.10% | -23.72% |
| largest-6 | -1.87% | -18.62% | -13.16% | -5.56% | -22.66% |
| largest-7 | -6.38% | -23.51% | -20.42% | -4.18% | -16.74% |
| largest-8 | -8.65% | -24.33% | -20.54% | -3.72% | -16.47% |
| all | -7.01% | -26.28% | -19.90% | -7.47% | -18.59% |

| Synthetic graph and output | Current parent | Historical scalar |
| --- | ---: | ---: |
| diamonds tree | -11.91% | -7.91% |
| diamonds loops | -23.11% | -20.24% |
| diamonds all | -22.69% | -19.60% |
| nested tree | -11.66% | -10.49% |
| nested loops | -27.48% | -95.02% |
| nested all | -78.83% | -94.55% |
| irreducible tree | -3.35% | +1.47% |
| irreducible loops | -10.66% | -49.84% |
| irreducible all | -10.03% | -47.16% |
| dispatch tree | -6.83% | -5.76% |
| dispatch loops | -32.70% | -19.93% |
| dispatch all | -25.71% | -17.38% |
| ladder tree | -6.62% | -7.96% |
| ladder loops | -28.48% | -27.66% |
| ladder all | -97.37% | -97.43% |
| nested-ifs tree | -6.57% | -6.95% |
| nested-ifs loops | -29.27% | -27.79% |
| nested-ifs all | -21.62% | -18.80% |
| fan-in tree | -15.74% | -16.45% |
| fan-in loops | -33.66% | -31.62% |
| fan-in all | -19.03% | -16.17% |

[Candidate source, original inputs and all paired measurements](bounded-frontier-packets.tar.xz)

## Whole compiler runs for three frontier implementations

Each implementation reproduced all 2,742 debug objects and diagnostic streams from the baseline over default and all-pass Tier 1 builds of Lua, SQLite and musl. Each percentage gives the median paired change in user cycles in five alternating rounds of three processes on the locked 9700X.

| Frontier implementation | Passes | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| Vectorized ancestor spans | default | -0.044% | -0.077% | -0.114% |
| Vectorized ancestor spans | all | -0.252% | -0.192% | -0.167% |
| Short ancestor walks | default | -0.130% | -0.218% | -0.118% |
| Short ancestor walks | all | -0.283% | -0.322% | -0.166% |
| Bounded walks and frontier packets | default | -0.175% | -0.143% | -0.096% |
| Bounded walks and frontier packets | all | -0.281% | -0.330% | -0.269% |

[Object manifests, process counters and reproduction scripts](frontier-production-compiler-processes.tar.xz)

## Separating the bounded frontier builder from its caller

The complete builder is out of line. It finishes up to three ancestors immediately for each predecessor. It propagates the remaining frontier packets up the tree in reverse order. Each comparison used three alternating paired rounds under the exclusive lock on the 9700X. Percentages give the median paired change in core cycles. The current parent read 5,204 SQLite forms. The historical compiler read the reproduced export of 7,806 forms. The candidate passed four native frozen seeds and the SQLite producer's 22,641,582 independent checks.

| Variant | Baseline | Output | Groups at parity or faster | Largest change |
| --- | --- | --- | ---: | ---: |
| outfront | current | tree | 17/19 | +5.66% |
| outfront | current | loops | 19/19 | -4.52% |
| outfront | current | all | 19/19 | -2.81% |
| outfront | current | synthetic | 21/21 | -6.81% |
| outfront | historical | tree | 17/19 | +7.72% |
| outfront | historical | all | 19/19 | -5.18% |
| outfront | historical | synthetic | 21/21 | -4.83% |

### Bounded walks with packet propagation

| SQLite group | Current tree | Current loops | Current combined | Historical tree | Historical combined |
| --- | ---: | ---: | ---: | ---: | ---: |
| blocks[2,4) | +4.76% | -4.52% | -2.81% | +7.72% | -5.69% |
| blocks[4,8) | +5.66% | -9.67% | -8.26% | +1.04% | -11.89% |
| blocks[8,16) | -3.87% | -28.81% | -26.58% | -9.41% | -22.04% |
| blocks[16,32) | -7.87% | -33.19% | -22.34% | -10.14% | -18.45% |
| blocks[32,64) | -10.09% | -35.65% | -21.68% | -10.66% | -17.33% |
| blocks[64,128) | -13.68% | -38.24% | -25.31% | -11.48% | -18.46% |
| blocks[128,256) | -5.23% | -35.33% | -33.80% | -6.89% | -26.17% |
| blocks[256,512) | -4.03% | -24.76% | -23.65% | -6.48% | -29.88% |
| blocks[512,1024) | -4.29% | -21.61% | -13.57% | -6.20% | -19.86% |
| blocks[1024,2048) | -4.56% | -13.21% | -6.03% | -8.28% | -6.48% |
| largest-1 | -3.05% | -12.23% | -5.51% | -6.59% | -5.18% |
| largest-2 | -6.19% | -14.50% | -7.11% | -9.12% | -6.94% |
| largest-3 | -3.68% | -21.76% | -13.17% | -8.76% | -7.07% |
| largest-4 | -6.00% | -23.14% | -13.94% | -6.31% | -20.84% |
| largest-5 | -1.79% | -19.49% | -12.83% | -8.87% | -24.35% |
| largest-6 | -3.42% | -20.43% | -13.61% | -8.13% | -22.85% |
| largest-7 | -4.96% | -23.16% | -17.57% | -4.65% | -14.72% |
| largest-8 | -6.97% | -24.25% | -18.76% | -6.00% | -15.23% |
| all | -5.53% | -25.55% | -18.20% | -5.70% | -17.67% |

| Synthetic graph and output | Current parent | Historical scalar |
| --- | ---: | ---: |
| diamonds tree | -6.90% | -4.83% |
| diamonds loops | -19.96% | -18.93% |
| diamonds all | -18.82% | -15.35% |
| nested tree | -7.99% | -7.89% |
| nested loops | -25.55% | -94.96% |
| nested all | -78.25% | -94.47% |
| irreducible tree | -6.81% | -7.90% |
| irreducible loops | -15.77% | -52.14% |
| irreducible all | -12.07% | -48.39% |
| dispatch tree | -7.23% | -6.69% |
| dispatch loops | -36.34% | -22.12% |
| dispatch all | -27.12% | -16.57% |
| ladder tree | -9.87% | -12.03% |
| ladder loops | -24.89% | -22.96% |
| ladder all | -97.22% | -97.26% |
| nested-ifs tree | -10.40% | -9.83% |
| nested-ifs loops | -26.13% | -26.07% |
| nested-ifs all | -18.20% | -16.73% |
| fan-in tree | -20.77% | -19.22% |
| fan-in loops | -30.87% | -29.58% |
| fan-in all | -11.54% | -11.57% |

[Candidate source, original inputs and all paired measurements](out-of-line-frontier-packets.tar.xz)

## Whole compiler runs with the out-of-line frontier builder

The out-of-line builder reproduced all 2,742 debug objects and diagnostic streams from the baseline over default and all-pass Tier 1 builds of Lua, SQLite and musl. Each percentage gives the median paired change in user cycles in five alternating rounds of three processes on the locked 9700X.

| Frontier implementation | Passes | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| Out-of-line bounded frontier builder | default | +0.017% | -0.135% | -0.047% |
| Out-of-line bounded frontier builder | all | -0.226% | -0.272% | -0.187% |

[Object manifests, process counters and reproduction scripts](outfront-compiler-processes.tar.xz)

## Allocating the tree columns together

The persistent tree columns share one allocation, and three temporary index columns share another. The out-of-line frontier builder finishes up to three ancestors immediately for each predecessor. It propagates the remaining frontier packets up the tree in reverse order. Each comparison used three alternating paired rounds under the exclusive lock on the 9700X. Percentages give the median paired change in core cycles. The current parent read 5,204 SQLite forms. The historical compiler read the reproduced export of 7,806 forms. The candidate passed four native frozen seeds and the SQLite producer's 22,641,582 independent checks.

| Variant | Baseline | Output | Groups at parity or faster | Largest change |
| --- | --- | --- | ---: | ---: |
| treestorage | current | tree | 19/19 | -2.71% |
| treestorage | current | loops | 19/19 | -12.72% |
| treestorage | current | all | 19/19 | -5.70% |
| treestorage | current | synthetic | 21/21 | -5.28% |
| treestorage | historical | tree | 19/19 | -3.86% |
| treestorage | historical | all | 19/19 | -4.57% |
| treestorage | historical | synthetic | 21/21 | -5.95% |

### Bounded walks with packet propagation

| SQLite group | Current tree | Current loops | Current combined | Historical tree | Historical combined |
| --- | ---: | ---: | ---: | ---: | ---: |
| blocks[2,4) | -15.65% | -20.35% | -19.32% | -19.54% | -18.28% |
| blocks[4,8) | -9.00% | -20.47% | -19.41% | -13.37% | -21.61% |
| blocks[8,16) | -11.03% | -33.57% | -30.61% | -15.82% | -24.34% |
| blocks[16,32) | -9.37% | -34.49% | -23.90% | -8.40% | -17.91% |
| blocks[32,64) | -11.27% | -35.99% | -22.87% | -9.21% | -16.33% |
| blocks[64,128) | -13.99% | -38.56% | -26.01% | -9.95% | -17.71% |
| blocks[128,256) | -6.05% | -35.47% | -34.33% | -8.00% | -25.55% |
| blocks[256,512) | -4.34% | -24.39% | -23.72% | -7.74% | -30.19% |
| blocks[512,1024) | -4.27% | -21.86% | -13.68% | -6.51% | -17.78% |
| blocks[1024,2048) | -5.20% | -13.50% | -6.62% | -5.87% | -5.76% |
| largest-1 | -4.22% | -12.72% | -5.70% | -3.86% | -4.57% |
| largest-2 | -6.65% | -14.68% | -7.74% | -8.65% | -6.14% |
| largest-3 | -3.96% | -22.23% | -12.14% | -8.74% | -6.30% |
| largest-4 | -5.90% | -23.36% | -13.88% | -6.67% | -18.95% |
| largest-5 | -2.71% | -20.10% | -13.22% | -7.53% | -22.44% |
| largest-6 | -4.01% | -20.67% | -13.91% | -6.50% | -21.06% |
| largest-7 | -5.22% | -23.02% | -16.84% | -4.52% | -12.61% |
| largest-8 | -6.88% | -24.88% | -18.10% | -5.64% | -13.07% |
| all | -8.64% | -27.46% | -20.55% | -8.41% | -18.71% |

| Synthetic graph and output | Current parent | Historical scalar |
| --- | ---: | ---: |
| diamonds tree | -18.30% | -10.71% |
| diamonds loops | -28.39% | -22.53% |
| diamonds all | -27.50% | -22.31% |
| nested tree | -12.96% | -11.99% |
| nested loops | -27.55% | -95.10% |
| nested all | -78.75% | -94.59% |
| irreducible tree | -5.28% | -5.95% |
| irreducible loops | -13.57% | -52.14% |
| irreducible all | -12.16% | -48.86% |
| dispatch tree | -6.69% | -7.45% |
| dispatch loops | -30.81% | -16.64% |
| dispatch all | -23.03% | -14.49% |
| ladder tree | -5.61% | -8.34% |
| ladder loops | -27.28% | -28.03% |
| ladder all | -97.29% | -97.34% |
| nested-ifs tree | -8.64% | -8.55% |
| nested-ifs loops | -28.88% | -27.88% |
| nested-ifs all | -20.21% | -18.24% |
| fan-in tree | -15.68% | -18.15% |
| fan-in loops | -30.52% | -31.41% |
| fan-in all | -17.47% | -15.42% |

[Candidate source, original inputs and all paired measurements](contiguous-tree-and-scratch-columns.tar.xz)

## Whole compiler runs with the contiguous tree and scratch columns

The contiguous column allocation reproduced all 2,742 debug objects and diagnostic streams from the baseline over default and all-pass Tier 1 builds of Lua, SQLite and musl. Each percentage gives the median paired change in user cycles in five alternating rounds of three processes on the locked 9700X.

| Dominator implementation | Passes | Lua | SQLite | musl |
| --- | --- | ---: | ---: | ---: |
| Contiguous dominator columns | default | -0.254% | -0.232% | -0.287% |
| Contiguous dominator columns | all | -0.453% | -0.352% | -0.341% |

[Object manifests, process counters and reproduction scripts](treestorage-compiler-processes.tar.xz)

## Evaluating independent predecessor paths and joins

The first implementation gathers eight predecessors of a join, halves their ancestor paths in parallel and reduces their labels. The second takes eight joins in DFS order, computes the minima of their incoming forward edges together, and resolves remaining back edges in dependency order. Each passed the independent definition suite with four seeds. On 5,204 actual SQLite CFG records, the exported tree and full-analysis results matched the merged solver byte for byte across 13,178,625 bytes. The comparison includes every immediate dominator, tree edge, frontier word, loop body, depth and irreducibility flag. The timed benchmark chooses its repetition count dynamically, so the separate differential pass visits each graph exactly once per output mode.

| Solver | SQLite tree at parity | SQLite full at parity | Synthetic at parity | Combined SQLite tree cycles/block | Combined SQLite full cycles/block |
| --- | ---: | ---: | ---: | ---: | ---: |
| Eight predecessors of one join | 1/19 | 1/19 | 6/21 | +11.81% | +7.53% |
| Eight independent joins | 0/19 | 0/19 | 6/21 | +11.00% | +6.48% |

The 9700X ran each group under the exclusive host lock with eleven samples per process and three alternating parent/candidate pairs. Both implementations exceed the current parent's per-size limits. The merged solver remains in use.

[Measured implementations, fixed-work output comparison, independent tests and raw native samples](packet-predecessors-and-joins.tar.xz)

## Removing the known parent from two-edge joins

At a two-predecessor join the DFS entry edge identifies one argument. The experiment removes that parent from the two source IDs with XOR and evaluates the one remaining dependency. Larger joins use eight-lane predecessor evaluation. All four independent test seeds passed. Tree and full results for all 5,204 SQLite CFGs matched over 13,178,625 bytes. The measured complete SQLite tree improved 0.125% and full analysis used 0.013% more cycles. Several size groups still exceeded parity.

| Analysis | Sizes at parity or faster | Combined SQLite change | Slowest size ratio |
| --- | ---: | ---: | ---: |
| tree | 4/19 | -0.125% | 1.280 |
| all | 6/19 | +0.013% | 1.171 |
| synthetic | 12/21 | — | 2.387 |

[Implementation, topology checks and raw counters](two-edge-join-evaluation.tar.xz)
