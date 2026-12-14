# Independently rebuilt compiler controls for #2924

An independent Release build of `cc7d4ffb4` on the Ryzen 7 9700X had identical contents for every file-backed ELF section except five debugging sections. The archive contains the section sizes and SHA-256 digests. The executable code, read-only constants and initialized program data matched byte for byte.

Each of the six configurations ran seven rounds on core 2 with the shared exclusive lock. Each round started four fresh compiler processes under each of seven executable labels. Every executable occupied every launch position once. Both parent executables and five source variants were present in each round. The runs compiled 34 Lua units, the SQLite amalgamation and 1,336 musl units, with debug information and one compiler lane. All 42 groups completed successfully.

The table gives the median percentage change in user cycles against the arithmetic mean of the two parent measurements in the same round. Positive values mean more cycles. The original and rebuilt columns quantify variation between two executables with identical code. Observing that variation does not establish a regression threshold.

| Tier | Corpus | Original parent | Rebuilt parent | Wide division | Direct member resolution | Contiguous IR ranges | IR with extra-list detection | Cold wide division |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| tier0 | lua | +0.106% | -0.106% | -0.002% | +0.089% | +0.092% | +0.000% | +0.052% |
| tier0 | sqlite | +0.138% | -0.138% | -0.210% | -0.060% | -0.096% | -0.047% | +0.084% |
| tier0 | musl | +0.045% | -0.045% | +0.005% | -0.018% | +0.128% | +0.073% | -0.117% |
| tier1 | lua | -0.062% | +0.062% | +0.062% | +0.191% | +0.285% | +0.096% | -0.014% |
| tier1 | sqlite | -0.044% | +0.044% | -0.066% | +0.075% | +0.101% | +0.090% | -0.082% |
| tier1 | musl | +0.032% | -0.032% | +0.145% | +0.011% | +0.131% | +0.025% | -0.077% |

Cold wide division reduced median cycles in all three Tier 1 configurations and in Tier 0 musl. Tier 0 Lua and SQLite still took more cycles than the paired parent mean. IR with extra-list detection improved the complete compilation median on Tier 0 SQLite. The IR optimizer pass driver is measured separately.

[ELF section comparisons, all per-process counters, round medians and runners](seven-way-compilations.tar.xz)

## Four independently merged compilers on the same main revision

Five Release executables were built in the same source directory on the locked Ryzen 7 9700X. Each PR was merged independently onto the same main revision, `e7f9c792e484fcf47113e4988b312b11b6b0a9e4`. Each candidate reproduced the baseline’s 2,742 debug objects and both compiler streams on Lua, SQLite and musl at both tiers.

| Change | PR head | Measured merge tree |
| --- | --- | --- |
| Branch sizing (#3689) | `748039f96a4c89da47714fe0ef925d271887501d` | `ef0b923d0c69c64ca9d30c0123414df3aa568442` |
| Wide integer division (#3684) | `639389b4e1961f50de68f5bb828d1f186f49d69d` | `f56ff7e4cc5af11fa663368fbccc356b4940a207` |
| Identifier interning (#3725) | `cc477e1bcdfb4c171de61dcf511b1c98d75c583f` | `3db62ac6ff2c6e4fcc609793172b209e8191699c` |
| Record-member lookup (#3683) | `24b7d7241974cd80c4ab4312ce59fd972e84437f` | `da6b236a0c7256d37d49e799801951ebd482250f` |

Each locked round compared all ten executable aliases on a single physical core, with four complete compilations per alias and workload. The numbers give median paired percentage changes across five rounds.

### User cycles

| Project | Baseline aliases | Branch sizing | Wide integer division | Identifier interning | Record-member lookup |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tier 0 Lua | +0.323% | +0.237% | +0.126% | +0.139% | +0.237% |
| Tier 0 SQLite | -0.081% | +0.421% | +0.082% | -0.029% | -0.241% |
| Tier 0 musl | -0.786% | -0.587% | -0.600% | -0.759% | -0.040% |
| Tier 1 Lua | +0.077% | -0.005% | -0.110% | +0.352% | +0.103% |
| Tier 1 SQLite | -0.029% | +0.033% | -0.082% | +0.199% | +0.062% |
| Tier 1 musl | -0.087% | +0.121% | -0.108% | -0.018% | +0.169% |

### Elapsed time

| Project | Baseline aliases | Branch sizing | Wide integer division | Identifier interning | Record-member lookup |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tier 0 Lua | +0.739% | +1.232% | +0.562% | +0.359% | +1.287% |
| Tier 0 SQLite | +5.886% | -1.303% | -2.215% | +3.127% | -0.635% |
| Tier 0 musl | -19.461% | -9.901% | -10.902% | -11.380% | -11.006% |
| Tier 1 Lua | +0.087% | +2.371% | +0.195% | +0.436% | +0.147% |
| Tier 1 SQLite | +0.329% | +0.121% | -0.253% | +0.077% | +0.313% |
| Tier 1 musl | -0.194% | +3.272% | +0.173% | +0.129% | +0.251% |

### Difference between aliases of each unchanged executable, user cycles

| Project | Baseline aliases | Branch sizing | Wide integer division | Identifier interning | Record-member lookup |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tier 0 Lua | +0.323% | +0.602% | +0.065% | -0.094% | +0.605% |
| Tier 0 SQLite | -0.081% | +0.293% | -0.028% | +0.041% | -0.182% |
| Tier 0 musl | -0.786% | -0.058% | +0.083% | +0.024% | +0.024% |
| Tier 1 Lua | +0.077% | +0.170% | +0.073% | -0.042% | +0.120% |
| Tier 1 SQLite | -0.029% | -0.013% | +0.041% | -0.056% | +0.020% |
| Tier 1 musl | -0.087% | +0.151% | -0.065% | -0.008% | +0.055% |

### Difference between aliases of each unchanged executable, elapsed time

| Project | Baseline aliases | Branch sizing | Wide integer division | Identifier interning | Record-member lookup |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tier 0 Lua | +0.739% | +1.296% | +0.095% | +0.146% | +0.845% |
| Tier 0 SQLite | +5.886% | +11.549% | +9.157% | -0.793% | +10.277% |
| Tier 0 musl | -19.461% | -0.381% | -0.026% | -0.245% | -0.021% |
| Tier 1 Lua | +0.087% | +5.048% | +0.195% | +0.139% | +0.219% |
| Tier 1 SQLite | +0.329% | -0.230% | +0.332% | +0.056% | +0.167% |
| Tier 1 musl | -0.194% | +6.254% | -0.371% | -0.062% | +0.934% |

### Crossover with binary positions rotated between rounds

The ordinary timing harness starts its four inner run orders at the same place on each invocation. In a separate Tier 1 musl run, the branch-sizing and wide-division binaries used 0.010% and 0.066% fewer median cycles, respectively. The first fixed-position rounds on that same set of objects gave different estimates. Before those rounds finished, a second comparison was specified. It rotates the binaries across five positions in each half of the ten-alias argument list. Each binary occupies every position once over five rounds. The compiler binaries, data, command arguments, CPU, output directory, inner order and four trials per alias are identical to the first comparison. Each round releases the machine lock.

#### User cycles across all five position assignments

The first value is the geometric mean of the five paired ratios. The second is the median. Negative values indicate an improvement.

| Project | Branch sizing | Wide integer division | Identifier interning | Record-member lookup |
| --- | ---: | ---: | ---: | ---: |
| Tier 0 Lua | +0.216% / +0.254% | +0.176% / +0.194% | +0.398% / +0.378% | +0.270% / +0.210% |
| Tier 0 SQLite | +0.177% / +0.137% | -0.008% / -0.010% | +0.075% / +0.041% | +0.211% / +0.174% |
| Tier 0 musl | -0.016% / -0.122% | -0.156% / -0.228% | +0.155% / +0.224% | +0.234% / +0.131% |
| Tier 1 Lua | +0.214% / +0.211% | +0.365% / +0.363% | +0.569% / +0.553% | +0.305% / +0.261% |
| Tier 1 SQLite | +0.174% / +0.198% | +0.315% / +0.306% | +0.338% / +0.347% | +0.209% / +0.194% |
| Tier 1 musl | +0.035% / +0.036% | +0.342% / +0.381% | +0.334% / +0.280% | +0.410% / +0.429% |

#### Elapsed time across all five position assignments

The first value is the geometric mean of the five paired ratios. The second is the median. Negative values indicate an improvement.

| Project | Branch sizing | Wide integer division | Identifier interning | Record-member lookup |
| --- | ---: | ---: | ---: | ---: |
| Tier 0 Lua | +0.185% / +0.273% | -0.138% / -0.262% | +0.025% / +0.176% | -0.057% / -0.786% |
| Tier 0 SQLite | +1.505% / -0.260% | +1.878% / +2.338% | +2.391% / +4.647% | +1.791% / +0.772% |
| Tier 0 musl | -0.148% / +0.260% | -1.306% / -0.333% | -0.542% / -0.507% | +1.370% / +0.944% |
| Tier 1 Lua | +0.133% / +0.152% | +0.369% / +0.248% | +0.446% / +0.641% | +0.457% / +0.128% |
| Tier 1 SQLite | -0.087% / -0.112% | +0.071% / +0.207% | +0.367% / +0.445% | +0.086% / +0.161% |
| Tier 1 musl | -0.005% / -0.133% | +0.424% / +0.458% | +0.429% / +0.258% | +0.292% / +0.163% |

#### User cycles paired changes by round

Each PR column reports how many of the five rounds used more of the metric than main and the full range of paired changes. The baseline column gives the median absolute difference between two labels of the unchanged main executable across rounds.

| Project | Main alias difference | Branch sizing | Wide integer division | Identifier interning | Record-member lookup |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tier 0 Lua | 0.088% | 5/5 (+0.034% to +0.434%) | 4/5 (-0.138% to +0.505%) | 5/5 (+0.233% to +0.666%) | 3/5 (-0.289% to +1.156%) |
| Tier 0 SQLite | 0.059% | 5/5 (+0.061% to +0.371%) | 2/5 (-0.104% to +0.117%) | 4/5 (-0.076% to +0.316%) | 5/5 (+0.040% to +0.445%) |
| Tier 0 musl | 0.433% | 2/5 (-0.340% to +0.456%) | 2/5 (-0.531% to +0.258%) | 4/5 (-0.308% to +0.503%) | 3/5 (-0.154% to +0.791%) |
| Tier 1 Lua | 0.040% | 5/5 (+0.133% to +0.291%) | 5/5 (+0.312% to +0.416%) | 5/5 (+0.477% to +0.692%) | 5/5 (+0.193% to +0.596%) |
| Tier 1 SQLite | 0.032% | 5/5 (+0.089% to +0.202%) | 5/5 (+0.282% to +0.347%) | 5/5 (+0.281% to +0.384%) | 5/5 (+0.121% to +0.315%) |
| Tier 1 musl | 0.105% | 3/5 (-0.077% to +0.130%) | 5/5 (+0.098% to +0.541%) | 5/5 (+0.216% to +0.509%) | 4/5 (-0.028% to +0.894%) |

#### Elapsed time paired changes by round

Each PR column reports how many of the five rounds used more of the metric than main and the full range of paired changes. The baseline column gives the median absolute difference between two labels of the unchanged main executable across rounds.

| Project | Main alias difference | Branch sizing | Wide integer division | Identifier interning | Record-member lookup |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tier 0 Lua | 1.595% | 4/5 (-0.741% to +0.690%) | 2/5 (-0.683% to +0.447%) | 3/5 (-1.302% to +1.157%) | 1/5 (-0.867% to +2.770%) |
| Tier 0 SQLite | 2.782% | 2/5 (-4.263% to +8.656%) | 4/5 (-3.784% to +5.745%) | 3/5 (-2.480% to +5.810%) | 3/5 (-4.754% to +9.582%) |
| Tier 0 musl | 0.898% | 3/5 (-12.521% to +13.531%) | 2/5 (-12.892% to +8.304%) | 2/5 (-12.731% to +11.640%) | 3/5 (-11.817% to +19.265%) |
| Tier 1 Lua | 0.609% | 3/5 (-1.843% to +2.163%) | 4/5 (-1.696% to +2.656%) | 4/5 (-1.805% to +2.606%) | 4/5 (-1.603% to +2.973%) |
| Tier 1 SQLite | 0.343% | 2/5 (-0.472% to +0.303%) | 4/5 (-0.494% to +0.419%) | 3/5 (-0.250% to +0.935%) | 3/5 (-0.478% to +0.735%) |
| Tier 1 musl | 0.409% | 1/5 (-2.301% to +2.698%) | 3/5 (-1.845% to +3.147%) | 4/5 (-1.843% to +3.234%) | 3/5 (-2.537% to +3.165%) |

### Cost of building all three projects at both tiers

For each round, this sums the six workload medians for each alias, then averages the two aliases of each binary. Each figure is the geometric mean of the five paired round ratios. Each project and tier contributes one complete build. See the individual rows above for workload-specific differences.

| Change | Elapsed time | User cycles | Baseline alias, cycles | Candidate alias, cycles |
| --- | ---: | ---: | ---: | ---: |
| Branch sizing | +0.051% | +0.107% | -0.085% | -0.030% |
| Wide integer division | +0.053% | +0.237% | -0.085% | -0.077% |
| Identifier interning | +0.316% | +0.321% | -0.085% | -0.027% |
| Record-member lookup | +0.513% | +0.285% | -0.085% | -0.058% |

### Retired instructions in ordinary builds

Each cell gives the geometric mean of the five paired changes after averaging the two aliases in each round.

| Project | Branch sizing | Wide integer division | Identifier interning | Record-member lookup |
| --- | ---: | ---: | ---: | ---: |
| Tier 0 Lua | -0.0075% | +0.0000% | +0.0653% | +0.0006% |
| Tier 0 SQLite | -0.0149% | +0.0000% | +0.0149% | +0.0000% |
| Tier 0 musl | -0.0015% | -0.0001% | +0.0321% | +0.0003% |
| Tier 1 Lua | -0.0024% | +0.0000% | +0.0163% | +0.0002% |
| Tier 1 SQLite | -0.0022% | +0.0000% | +0.0016% | +0.0000% |
| Tier 1 musl | -0.0002% | +0.0006% | +0.0201% | +0.0011% |


[Counter samples, output comparisons, tests and measurement scripts](four-existing-prs-current-main.tar.xz)

## Fresh executable copies and the timing driver

Each timed command ran on the same 9700X core. Before each of 6 independently locked rounds, the runner created two fresh, byte-identical executable files for main and for each PR. It copied the files without reflinks and verified every copy with `cmp`. Separately, two labels invoked the original main executable, the same inode that hosted the timing driver. Every build rotated through every position in each half of the launch order. Each alias ran four complete processes per workload. The archive includes every timing sample, the copy checks and the inode identities.

Both values in each cell compare against the mean of the two fresh baseline copies. The first is elapsed time and the second is user cycles. Figures are geometric means of paired round ratios. The timing-executable column compares an unmodified baseline to its own copies.

| Workload | Timing executable | Branch sizing | Wide division | Identifier interning | Member lookup |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tier 0 Lua | -0.726% / -0.039% | -4.873% / +0.200% | -6.312% / +0.116% | -4.133% / +0.244% | -5.826% / +0.237% |
| Tier 0 SQLite | -0.597% / -0.289% | +0.485% / +0.215% | -0.310% / -0.056% | -0.167% / -0.124% | -0.179% / +0.019% |
| Tier 0 musl | -1.230% / -0.415% | -0.377% / +0.191% | -1.203% / +0.095% | -0.331% / -0.018% | -0.609% / +0.230% |
| Tier 1 Lua | -0.048% / -0.084% | +0.264% / +0.315% | +1.398% / +0.223% | +0.186% / +0.603% | +0.818% / +0.249% |
| Tier 1 SQLite | +0.253% / -0.059% | +0.435% / +0.142% | +0.066% / +0.103% | +0.231% / +0.287% | +0.016% / +0.122% |
| Tier 1 musl | -0.257% / -0.392% | -0.137% / +0.100% | +0.378% / +0.139% | +0.455% / +0.124% | -0.047% / +0.094% |

### Combined cost of the six ordinary builds

Each project and tier contributes one complete build. The last two columns compare the two executable aliases of each unchanged binary.

| Change | Elapsed time | User cycles | Baseline alias, cycles | Candidate alias, cycles |
| --- | ---: | ---: | ---: | ---: |
| Timing executable | -0.265% | -0.228% | +0.283% | -0.009% |
| Branch sizing | -0.017% | +0.158% | +0.283% | +0.217% |
| Wide division | -0.138% | +0.117% | +0.283% | +0.377% |
| Identifier interning | +0.064% | +0.201% | +0.283% | +0.160% |
| Member lookup | -0.206% | +0.141% | +0.283% | +0.251% |

### Round variation in user cycles

Each cell gives the number of rounds in which the measured compiler took more cycles than the fresh baseline, followed by its full range. The baseline-copy column shows the median absolute difference between two fresh copies of the same binary.

| Workload | Baseline copies | Timing executable | Branch sizing | Wide division | Identifier interning | Member lookup |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Tier 0 Lua | 0.154% | 3/6 (-0.272% to +0.186%) | 5/6 (-0.031% to +0.437%) | 4/6 (-0.262% to +0.535%) | 5/6 (-0.017% to +0.473%) | 4/6 (-0.113% to +0.671%) |
| Tier 0 SQLite | 0.496% | 1/6 (-0.676% to +0.237%) | 4/6 (-0.279% to +0.651%) | 3/6 (-0.396% to +0.431%) | 2/6 (-0.637% to +0.316%) | 2/6 (-0.477% to +0.897%) |
| Tier 0 musl | 0.545% | 1/6 (-0.694% to +0.062%) | 4/6 (-0.386% to +0.643%) | 3/6 (-0.266% to +0.388%) | 3/6 (-0.517% to +0.504%) | 3/6 (-0.316% to +0.922%) |
| Tier 1 Lua | 0.242% | 2/6 (-0.229% to +0.070%) | 6/6 (+0.224% to +0.443%) | 5/6 (-0.037% to +0.522%) | 6/6 (+0.329% to +0.820%) | 5/6 (-0.120% to +0.459%) |
| Tier 1 SQLite | 0.105% | 1/6 (-0.175% to +0.072%) | 6/6 (+0.065% to +0.264%) | 4/6 (-0.027% to +0.214%) | 6/6 (+0.181% to +0.436%) | 5/6 (-0.007% to +0.276%) |
| Tier 1 musl | 0.561% | 0/6 (-0.775% to -0.082%) | 4/6 (-0.251% to +0.471%) | 5/6 (-0.320% to +0.591%) | 4/6 (-0.579% to +0.745%) | 3/6 (-0.418% to +0.728%) |

[Counter samples, output comparisons, tests and measurement scripts](fresh-executable-placements.tar.xz)
