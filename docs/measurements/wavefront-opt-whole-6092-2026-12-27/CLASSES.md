# Which instructions the programs executed

I used Callgrind 3.24.0 locally on the **same checked dynamic binaries** at layout zero, one execution of each workload per compiler in the reported set. All 30 runs passed the original output checks. These are counts in a simulated run. The [runtime results](RUNTIME.md) use the hardware counters and elapsed times from the 9700X.

| Application instructions, M | Buster -O2 | Clang -O2 | GCC -O2 |
| --- | ---: | ---: | ---: |
| SQLite speedtest1 | 4545.5 | 3062.3 | 3094.4 |
| Lua, five scripts | 5145.8 | 3770.2 | 3659.9 |
| bzip2 | 798.1 | 511.5 | 531.6 |
| zlib | 1059.8 | 596.7 | 680.9 |
| radbin | 2948.5 | 1242.9 | 1615.5 |
| radlink | 6288.1 | 3043.7 | 3317.6 |

[The raw table](classes/visits.tsv) gives the individual scripts. `summary` is Callgrind's total including shared libraries. `exe` counts visits to non-PIE addresses matched in the main executable. The sum for Lua covers all five programs run by the interpreter.

## Excess over Clang -O2

Each entry here is Buster -O2 minus Clang -O2. Positive numbers mean Buster executed more instructions of that class.

| Million instructions | All in executable | Jcc | Jmp | Call | Register mov | Stack source | Stack destination | Other source | Other destination |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite speedtest1 | 1483.2 | 69.7 | 40.9 | 21.8 | 247.1 | 194.1 | 74.2 | 291.3 | 35.0 |
| Lua, five scripts | 1375.6 | 18.0 | 31.6 | 23.0 | 316.1 | 325.6 | 27.7 | 201.4 | 55.7 |
| bzip2 | 286.6 | 7.3 | 18.6 | 0.8 | 44.8 | 5.7 | -2.9 | 68.7 | 12.4 |
| zlib | 463.1 | 22.1 | 4.4 | 0.0 | 111.7 | 32.7 | -0.4 | 116.1 | 10.4 |
| radbin | 1705.7 | 145.5 | 58.6 | 34.6 | 212.8 | 474.2 | 236.8 | 61.0 | 33.3 |
| radlink | 3244.3 | 232.6 | 102.4 | 67.1 | 473.1 | 828.6 | 497.1 | 231.6 | 48.0 |

The largest differences in stack-addressed operands are in RAD. In radlink Buster executed about 829 million extra instructions with a stack source and 497 million with a stack destination by these rules. On the other hand, bzip2 has fewer stack destinations and still executes more instructions overall. The largest differences merit separate checks on the actual data flow. [#6314](https://github.com/buster14a/buster/issues/6314) concerns the placement of frame objects. [#6525](https://github.com/buster14a/buster/pull/6525) addresses promotion. These measurements do not estimate either change's benefit.

The [class definitions](../wavefront-opt-6075-branch-exits-2026-12-26/kit/insn.c) are the same as in the earlier work. `Jmp` counts unconditional direct and indirect jumps. A memory operand starting with RSP or RBP is classified as stack-addressed. This syntactic test can include accesses using RBP as a general register. It cannot prove a spill. `reg_mov` is an integer `mov` with neither a bracket nor a hexadecimal immediate. The classes can overlap and omit instructions. Read the total separately.

## Where the programs spend instructions

This table counts instructions inside selected symbols, in millions. It includes all recursive entries into that symbol and excludes callees. The ranges use the exact linked name and size. They exclude separate cold functions and clones. Inlining moves work across those boundaries, so use the [whole-program data](RUNTIME.md) to compare the compilers.

| Program | Symbol | Buster -O2 | Clang -O2 | GCC -O2 |
| --- | --- | ---: | ---: | ---: |
| SQLite | `sqlite3VdbeExec` | 1364.3 | 1016.3 | 1042.9 |
| SQLite | `sqlite3BtreeIndexMoveto` | 292.7 | 259.4 | 210.4 |
| Lua | `luaV_execute` | 2753.0 | 2112.4 | 1982.9 |
| bzip2 | `mainGtU` | 171.1 | 70.5 | 90.7 |
| zlib | `longest_match` | 616.3 | 388.1 | 385.3 |
| zlib | `deflate_slow` | 221.0 | 146.4 | 152.6 |
| radbin | `str8_deserial_read_uleb128` | 787.0 | — | 506.8 |
| radbin | `d2r_convert` | 477.5 | 244.6 | 269.2 |
| radbin | `dw2_read_tag` | 425.4 | 435.1 | 320.5 |
| radbin | `dw2_read_form_val` | 281.0 | 231.3 | 251.4 |
| radlink | `rdim_bake` | 356.5 | 213.2 | 171.8 |
| radlink | `cv2r_convert` | 333.9 | 248.8 | 241.4 |

* The body of `luaV_execute` accounts for 53.5% of all Buster instructions in the Lua executable over five scripts. In zlib, `longest_match` alone accounts for 58.1%.
* In radbin, `str8_deserial_read_uleb128` accounts for 26.7%. Clang has no separate symbol with this name. The [December 24 profile](../wavefront-inline-programs-6090-2026-12-24/) showed a 16-byte load after two 8-byte stores. The present code moves the two halves separately at `47aade` through `47aaea`. The old cycle count cannot be applied to this build.
* In the pinned RAD source, `src/base/base_strings.h` lines 444–445 pass the size of the element as the granularity. For the byte at `base_strings.c` line 3046 that size is one. Line 2970 subtracts the remainder. The Buster executable sets ECX to one at `47aad9` and executes `div rcx` at `47ab1f` **10,794,600 times**. It calls `memmove@plt` at `47ab3d` 10,794,598 times. This identifies work that survived inlining. Its effect on runtime requires a separate experiment.

[The 47 symbol counts](classes/self.tsv) give the address in hexadecimal, byte size in decimal and instruction count for each workload. For all 47, summing the visits within the symbol reproduced Callgrind's self count. For example, SQLite's `sqlite3VdbeExec` has 1,329,287,534 at the first depth and 35,001,128 in the recursive entry.

## Lua's indirect jumps

I joined the instruction visits with the disassembly of `luaV_execute`. I counted direct and indirect unconditional jumps in the function and distinguished direct jumps landing **on** an indirect jump. Each percentage divides that last count by `summary` for the whole script including libraries. The last row uses sums before division.

| Buster -O2 | All direct | Indirect | Direct to indirect | Sites used of 77 | Share of whole script |
| --- | ---: | ---: | ---: | ---: | ---: |
| arithmetic | 39,931,044 | 25,914,393 | 25,914,392 | 23 | 2.055% |
| calls | 17,161,783 | 10,487,763 | 6,674,036 | 13 | 1.047% |
| closures | 13,700,086 | 9,000,064 | 7,500,057 | 20 | 0.493% |
| strings | 963,504 | 658,500 | 658,499 | 21 | 0.067% |
| tables | 15,462,596 | 9,023,789 | 7,966,499 | 26 | 0.673% |
| Total | 87,219,013 | 55,084,509 | 48,713,483 | — | 0.873% |

All three compilers produced **55,084,509** visits to indirect jumps in this function, with identical per-script counts. Clang -O2 executed 85,994,172 direct jumps and GCC -O2 executed 54,981,771. Neither had a direct jump landing exactly on an indirect jump. A compiler can branch to an earlier instruction and still share a dispatch site. See [the function counts](classes/dispatch.tsv), [the 77 direct sites and their destination](classes/main-sites.tsv) and [the disassembly example](RUNTIME.md#lua-dispatch-on-this-main).

The 48.7 million visits explain how often the shape in [#6534](https://github.com/buster14a/buster/issues/6534) occurs **with the current static table**. They are 0.873% of all Lua instructions in this run. They are not a prediction in cycles. On `strings`, for example, the interpreter executes only 658,499 such branches and the whole run executes 977,427,087 instructions.

## Reproducing the counts

Use the directories in [REPRODUCE.md](REPRODUCE.md). I ran the dynamic programs in a network-isolated Debian 13 environment with Valgrind 3.24.0 and the matching libc debug files. Mount or copy `probe/whole/ref` read-only as `/refs`, and use an empty writable `probe/whole` at the original path. This preserves the output paths embedded in RAD's files. I used separate temporary output directories at that same path inside three namespaces. The [original reader](classes/reader) takes a full Callgrind instruction trace and Intel syntax disassembly. [dispatch.c](tools/dispatch.c) reads the resulting visits and the AT&T syntax function listing.

```sh
branch=$M/wavefront-opt-6075-branch-exits-2026-12-26
(cd "$branch"; sha256sum -c "$T/classes/reader")
mkdir -p gate/cg
clang -std=c17 -O2 -Wall -Wextra -Werror "$branch/kit/insn.c" -o gate/cg/insn
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic "$T/tools/dispatch.c" -o tools/dispatch
source kit/runner
d=$R/probe/whole
for a in main clang2 gcc2; do
dir=$R/gate/cg
valgrind --version
for b in arithmetic calls closures strings tables st bz zl rad link;do
 prepare "$a" "$b" 0
 prefix=$dir/$a.$b
 echo "$a $b"
 (cd "$work"
 valgrind --tool=callgrind --skip-plt=no --dump-instr=yes --compress-pos=no --callgrind-out-file="$prefix.cg" "$exe" "${args[@]}" <"$input" >"$output" 2>"$prefix.err") || { head -16 "$prefix.err";exit 1; }
 case $b in
 st)grep '^Verification Hash: ' "$output" >"$d/hash";f=(hash);;
 rad)f=(test.rdi);;
 link)f=(output.exe output.rdi output.pdb);;
 *)f=(output);;
 esac
 for x in "${f[@]}";do cmp "$d/$x" "/refs/$b.$x";done
 answer "$b" >"$prefix.ans"
 objdump -d -Mintel --no-show-raw-insn "$exe" >"$prefix.asm"
 "$dir/insn" "$prefix.cg" "$prefix.asm" >"$prefix.classes"
 head -2 "$prefix.classes"
done
done
```

Use `--skip-plt=no` to count the jumps in the procedure linkage table at their own addresses. I checked this against the default. In Buster's radbin, the default attributes 19,874,286 extra visits to calls and 19,874,214 fewer to jumps at the same executable total. The call at `47ab3d` alone gets charged twice under the default. The script dispatch counts agree either way. The reported counts all use the explicit setting.

I took the fields from each `.classes` file in the reader's printed order. For all 30 cases `summary` equals both the raw trace's summary and the collected instruction count. The `.ans` files agreed with Clang's for each case. The [stored answers](classes) are in the runner's format. For a second check I counted jump visits directly from Callgrind's instruction records, excluding child costs on call arcs. This reproduced all 15 function rows independently.

```sh
for a in main clang2 gcc2; do
    objdump -dw --no-show-raw-insn --disassemble=luaV_execute "bin/$a.lua.0" >listing
    for b in arithmetic calls closures strings tables; do
        p=gate/cg/$a.$b
        gate/cg/insn "$p.cg" "$p.asm" 1 | awk '{print $1"\t"$2}' >visits
        tools/dispatch "$a" "$b" listing <visits
    done
done | cmp - <(tail -n +2 "$T/classes/dispatch.tsv")
```

For the exact recorded visits, restore `classes/pc/*.tsv` as described in `ARCHIVED.tsv` and use the corresponding file instead of regenerating `visits`. Columns are instruction count and hexadecimal address with a trailing colon.

To check a symbol in a trace, read its byte range with `nm`, sum the instruction visits in that half-open range, then compare with the self count. Add any numbered recursive entries such as `sqlite3VdbeExec'2`. For example

```sh
nm -S --defined-only bin/main.rad.0 | grep -w str8_deserial_read_uleb128
callgrind_annotate --inclusive=no --auto=no --show-percs=no --threshold=100 gate/cg/main.rad.cg | grep -w str8_deserial_read_uleb128
objdump -d -Mintel --no-show-raw-insn --disassemble=str8_deserial_read_uleb128 bin/main.rad.0
awk '$2 >= "47aaa0:" && $2 < "47aba5:" {s+=$1} END{print s}' "$T/classes/pc/main.rad.tsv"
```

All visited executable addresses in the stored files have six hex digits. The per-address counts use the same class reader and command as for Lua. Paths and library initialization can affect the last few digits in a fresh trace.
