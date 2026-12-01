# Frozen RAD Debugger and the Buster tape lexer on the Ryzen 7 9700X

The RAD Debugger GUI compiled in 88.792 ms with the short hexadecimal integer path, down from 101.144 ms. Its four embedded font and icon arrays contain 1,262,016 hexadecimal byte literals. On the baseline GUI compile, the general number parser took 13.37% of sampled user cycles. [GUI profile](runs/radbase-raddbg_main.profile)

The next experiment starts with that lexer and processes consecutive static byte-array initializers together. It measures the same five RAD units and SQLite, plus all 33 Lua units and 1,355 musl units. [Byte-array results and comparison workloads](byte-initializers/)

## Frozen source

The bundle contains the complete upstream RAD Debugger source tree at `5b0d5f67a46af5fffa52322e95a116dabf393103`, the headers used by all five Linux units, target predefines, compile options and a standalone `raddbg-assets.c`. Its SHA-256 is `7ac4a66cce29160e6c4ce45a3ede1615bfab33452cb1c322c884011e5d687604`. The unmodified upstream tarball has SHA-256 `2e5aedf977d1547fddc4a75c3136eddc65e9df24c811c49451d8a48d2e12d01b`. [Frozen bundle](raddebugger-tape-5b0d5f6.tar.gz) · [Upstream source](https://github.com/EpicGamesExt/raddebugger/tree/5b0d5f67a46af5fffa52322e95a116dabf393103)

```sh
sha256sum --check raddebugger-tape-5b0d5f6.tar.gz.sha256
tar -xzf raddebugger-tape-5b0d5f6.tar.gz
cd raddebugger-tape-5b0d5f6
sha256sum --quiet --check SHA256SUMS
```

The archive retains RAD's license and component notices in `raddebugger/`. The standalone C file copies its four declarations from RAD's generated header. Clang's resource headers and predefines, the Linux and glibc headers and the graphics headers retain their respective terms. The archive's `licenses/` contains additional license texts and package notices, and `system-packages.txt` identifies the installed header versions.

The extracted README gives a compile command for each unit. A fresh extraction on the 9700X verified all 1,055 manifest entries. The replay produced five RAD unity objects and the standalone asset object with the `buster tape` producer. The standalone `-g` object passed `llvm-dwarfdump --verify`. [Replay](runs/frozen-replay.txt)

## Results

The SQLite and standalone asset pairs used Buster `6b4138cd9dae4e4e1d6b2b4515cc4db9eddd1646`. Both versions at that revision left the tape path on all five complete RAD units at the unused-value diagnostic, even with `-w`. The five whole-unit pairs used the earlier RAD-capable revision `40feac9186403caace863f41a7f8b56d889760c8`. The same lexer patch was applied at both revisions. [Coverage by build](runs/frozen-coverage.tsv) · [Lexer patch](lexer.patch)

| Input | Source bytes | Wall ms before → after | User cycles, millions before → after | GB/s before → after |
| --- | ---: | ---: | ---: | ---: |
| RAD GUI | 35,509,826 | 101.144 → 88.792 | 469.353 → 401.285 | 0.351 → 0.400 |
| RAD metagen | 8,368,654 | 14.629 → 14.603 | 59.595 → 59.389 | 0.572 → 0.573 |
| RAD server | 8,906,448 | 16.416 → 16.371 | 67.009 → 66.754 | 0.543 → 0.544 |
| RAD radbin | 10,258,136 | 23.967 → 23.941 | 102.353 → 101.930 | 0.428 → 0.428 |
| RAD radlink | 11,155,298 | 27.373 → 27.283 | 119.967 → 119.377 | 0.408 → 0.409 |
| RAD assets alone | 6,330,352 | 21.348 → 10.839 | 114.529 → 56.166 | 0.297 → 0.584 |
| SQLite | 9,507,037 | 13.498 → 13.513 | 66.845 → 66.889 | 0.704 → 0.704 |

Each timing starts a fresh Release compiler on CPU 2 and ends after the object is written. Buster's `time-runs` interleaved before and after at four code placements, with two warm-ups and eleven measured compiles per build and placement. Its median is the 23rd sorted reading out of the 44 for each build and input. For RAD unity units, bytes include each distinct source and header in that unit's dependency list once. For the two single-file measurements, bytes are the size of the C file. The SQLite input SHA-256 is `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`.

The GUI's wall-time reduction ranged from 11.74% to 12.51% across placements. The SQLite pairs ranged from 0.34% faster to 0.23% slower. All seven before/after pairs produced byte-identical objects. Radlink embeds `__TIME__`, so its object comparison used two compiles within the same second. For the standalone source, all four ELF symbol payloads independently matched the bytes in the original array initializers. [All timing logs](runs/) · [Object hashes](runs/object-hashes.sha256) · [Array hashes](runs/asset-oracle.tsv)

At `6b4138cd9` with the change, `test-tape --cross-check` passed 76 programs at four window sizes, 85 refusals, both generated 1,500-function programs and the debug checks. The unchanged SQLite instruction gate measured 163,056,850 instructions, 0.300% below its 163,547,366 reference and within its 0.500% band. [Tape tests](runs/test-tape.log) · [Instruction gate](runs/instruction-gate.txt)

## Repeating the timings

On the 9700X, build one clean Buster worktree and a second at the same revision with `git apply /absolute/path/to/lexer.patch`. Use the host's per-run lock and the Release toolchain from `./build.sh` (Clang 23.1.4 in this run). From each worktree, set `shift_dir` to a separate absolute output directory and build with the same four offsets. Export the lock owner, title and session or issue link before running these commands. [9700X lock and build guide](https://github.com/buster14a/buster/blob/6b4138cd9dae4e4e1d6b2b4515cc4db9eddd1646/docs/commands/benchpress.md#working-there)

```bash
~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 \
    ./build.sh shifts --config Release "$shift_dir" c_tape.c 0 256 1024 2048
```

Set `before` and `after` to those two output directories and `kit` to the absolute path of the extracted bundle. This example times the complete GUI. Each compiler invocation uses the original source and frozen include tree.

```bash
cd "$kit/raddebugger/build"
source "$kit/options.sh"
builds=()
for offset in 0 256 1024 2048; do
    builds+=(--build before "$before/compiler-$offset" --build after "$after/compiler-$offset")
done
~/buster-fast-bench/exclusive.sh taskset -c 2 "$before/compiler-0" time-runs \
    --runs 11 --warmups 2 "${builds[@]}" --list "${rad_flags[@]}" \
    ../src/raddbg/raddbg_main.c -o "$kit/raddbg.o"
readelf -p .comment "$kit/raddbg.o" | grep -F 'buster tape'
```

For the other unity units, substitute their source paths from `options.sh`. For the arrays, run from the bundle root with `--list -c --tape -w raddbg-assets.c -o "$kit/assets.o"`. The SQLite log records the CI corpus and its four compile-time defines. The build hashes list the archived `lexer.patch` under its benchmark filename, `hex-v2.patch`. [Code placements](runs/placements.log) · [Build hashes](runs/build-hashes.sha256) · [SQLite command and readings](runs/timing-sqlite.txt)
