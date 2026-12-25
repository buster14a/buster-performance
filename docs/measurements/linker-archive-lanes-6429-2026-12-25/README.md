# buster-ld: lanes for links whose code is in archives (buster#6429)

December 25, 2026, on the Ryzen 7 9700X, each run in a hold of the host's lock. Inputs on btrfs and in memory, outputs on tmpfs.

**What changed.** Without `--lanes`, `buster-ld` chose its lanes by the objects on the command line, before it resolves anything. A program whose code
is in archives was linked on one lane, whatever its size. Now the archives' symbol indexes count, too, from 5 MiB on, and then for all lanes.

## The release links of mold's suite

Default lanes. The three with little in objects gain, and the others do the same as before.

| Link | Before, ms | After, ms | Head / base, 95% | How |
| --- | ---: | ---: | ---: | --- |
| Clang | 218 | 84 | 0.405 [0.374, 0.414] | `raw/pair3.txt` |
| Godot | 168 | 83 | 0.504 [0.472, 0.540] | the same |
| Blender | 503 | 182 | 0.363 [0.357, 0.366] | the same |
| PyTorch | 152 | 154 | 1.000 [0.993, 1.027] | the same |
| LibreOffice | 208 | 208 | 0.992 [0.989, 1.013] | the same |
| Firefox | 738 | 737 | 0.999 [0.997, 1.000] | four places, 28 rounds |
| ClickHouse | 3,311 | 3,311 | 1.000 [0.9995, 1.0015] | four places, 9 rounds |
| TensorFlow | 5,789 | 5,799 | 0.987 [0.966, 1.017] | four places, 4 rounds |

- **At one place of the code,** Firefox read 1.008, ClickHouse 1.009 and TensorFlow 1.021. For Firefox and ClickHouse that was `executable_sha1_bytes`, the
  build ID's hash on one lane, which the change doesn't touch and which had moved by 16 bytes in its cache line. One place of four hashes 1.6% faster, for
  both builds. `raw/stages-*.txt` has `--time`'s stages of each link, `scripts/four.py` the evaluation.
- **TensorFlow** varies too much for a verdict by time. It does the same work: 334.10 billion instructions with both builds, six runs each, within 0.007%
  (`raw/step.txt`).
- These builds had the step at 200 KB (`four.txt`) and 3 MiB (`pair3.txt`). All eight links lie far above or don't depend on it.

## Where the step is

A small C program linked with a part of the Clang link's archives, of which it needs nothing. Such a link has to stay as fast as on one lane.

- **`raw/sweep.txt`, `raw/precise.txt`:** `--lanes 1` to `8`. Two to four lanes are slower than one below 2 MB of indexes, so all lanes come at once.
- **`raw/pair.txt`, `raw/pair2.txt`:** steps at 200 and 350 KB, on the default lanes. Links between the step and 1 MB got 5 to 27% slower. A static C++ `hello` got
  23% faster, which the final step gives up (buster#6450).
- **`raw/large.txt`:** a step at 1.5 MiB, and archives from the smallest up. It looked right from 3 MB on.
- **`raw/step.txt`:** just below and above 3 MiB, by the final build of that state. Above, with one larger archive among them, it was 1.5 to 8% slower.
- **`raw/step2.txt`:** both extremes, many small archives and few large ones, at four places, 170 rounds in each of two holds:

  | Indexes, MB | 3.4 or 3.5 | 3.9 or 4.0 | 4.4 or 4.5 | 4.9 or 5.0 | 5.8 or 6.0 | 8.0 |
  | --- | ---: | ---: | ---: | ---: | ---: | ---: |
  | Many small archives, 151 to 172 | 0.962, 0.982 | 0.883, 0.879 | 0.839, 0.868 | 0.871, 0.869 | 0.818, 0.819 | 0.733, 0.742 |
  | Few large ones, 4 to 10 | 1.061, 1.055 | 1.020, 1.012 | 0.978, 1.028 | 0.919, 0.975 | 0.838, 0.875 | 0.709, 0.713 |

- **`raw/step3.txt`:** a step at 4.5 MiB, 470 rounds a hold. Few large archives read 0.935 and 0.955 at 4.72 MB, and 0.930 and 0.952 at 4.79. The cases that are named
  "below" lie above: the link line of `hello` brings `libgcc.a` twice, with 15 KB of index each. The step stays at 5 MiB, as a hold before read 1.028 at 4.5 MB.
- **`raw/step4.txt`:** the final build at its step. 470 rounds in each of two holds:

  | Indexes, MB | Lanes | Many small archives | Few large ones |
  | --- | ---: | ---: | ---: |
  | 5.14, just below | 1 | 0.996, 1.000 | 0.991, 0.999 |
  | 5.32, just above | 8 | 0.865, 0.860 | 0.930, 0.921 |

## Files

- `raw/`: what each run printed, without the lock's lines
- `scripts/`: what ran on the host. `cases.sh` made the first cases from the Clang link, and `archives1` to `4` are the lists of the later ones
- The executables, by SHA-256, at the four places of their code:

  | | |
  | --- | --- |
  | the final build's base | `910851a1c75230487c5390b8f6f95ef1284542a7025ed71a05f024451b619223`<br>`510d3034aece9bb70cc819f38eed8adca68812b1a75651990ccc33aff8bb6e47`<br>`c19da16ed1b84e20b05fea1376793d4e19cfd8e7bd1bf0a1c79bcf128ef03e42`<br>`3eb338642b3adf29e91f6b6246f90940f46d47dfcc0e12904c6efc735b72f302` |
  | the final build, buster `6f387c28` | `77327a1384116d76c6d164d0b24f13246d2f256ed34c30bf248af49f85e5db98`<br>`709d62fa4a68bf4a6f0f91e2c1254846063da51449ac77e843780b1484192355`<br>`ca6627756dd3eb7857caf837e81b6bf088c9a7cc6b8c9a4b1d354784cf21a7c8`<br>`23930a0f1e3c8b4fcd3476dca4d20029203971bf89192e1379c8e062ca80f881` |
  | `four.txt`'s base | `9a183c9b1cb209e38831d0933e3a3c8fa006feb3b52bd9c2154ed013391e7901`<br>`add430da12725d68b6ab8e36436d4cf8d18dcc64e41ac1e4c5bc878dd72b408c`<br>`612f7f54476b438e16f0de16d5861cd314480ddd4fcc432d5c1f401d52a7a0f2`<br>`4996d1cd8acd0d2df2ad2820962ecbacc14bc692b809b4b0e2e06ca4c80f34c4` |
  | `four.txt`'s head | `445a1c0a24985f17593ece01843bc110cdd81d43993ee58a9b2e5e4dc4f15a2c`<br>`b30c798a133d9d768e81ee13ed90cea94e94677f72998d5ad10629885a894411`<br>`ba0aa8628aaa5d518c9123ba6496462adfe61e521451274bf37bfb5975e77b7d`<br>`f5b16c8288794930a8d3cc879b423a34a9f4dcdf1d77e893a8d28e7da3d2bfd5` |
