# Running the dynamically linked programs

At [`afae25a2c`](https://github.com/buster14a/buster/commit/afae25a2cfdcaa8aee6354ef988c7c01085ee021), Buster -O2 took **1.372× Clang -O2's wall time** and **1.335× GCC -O2's** on the Ryzen 7 9700X. The six programs count equally. Buster -O2 beat its own -O0 on each program in every layout. Each of the four Clang and GCC builds beat Buster -O2 on each program in every layout.

| Elapsed ms | Buster -O2 | Buster -O0 | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite speedtest1 | 270.838 | 388.538 | 213.939 | 215.641 | 216.033 | 216.201 |
| Lua, five scripts | 215.738 | 312.356 | 168.542 | 164.425 | 164.421 | 164.226 |
| bzip2 | 67.518 | 90.998 | 61.353 | 58.179 | 61.747 | 59.593 |
| zlib | 99.249 | 104.432 | 83.185 | 85.112 | 83.228 | 82.739 |
| radbin | 143.299 | 252.890 | 72.230 | 84.813 | 72.455 | 75.435 |
| radlink | 463.181 | 675.662 | 293.328 | 308.457 | 287.946 | 297.739 |

The units are milliseconds per invocation, or the sum of five invocations for Lua. Medians of four interleaved rounds per layout come first. The table shows their geometric means across eight layouts. Clang is 23.1.4 and GCC is 14.2.0. All run with a single worker. The first four programs target x86-64-v3, the two RAD programs x86-64 with CX16. No fast math. Contraction is off. See the [commands](REPRODUCE.md), [output checks](STAGING.md), [absolute values and counters](runtime/regular.programs.tsv), [all layouts](runtime/regular.layouts.tsv) and [input rows and logs](runtime).

## Layout sensitivity

All ratios below divide the Buster -O2 measurement by the named peer's. Values below one favor Buster for elapsed time and cycles. Each layout pairs the same padding and link order across compilers. The last column drops each layout in turn and shows the extremes of the remaining geometric means.

| Buster -O2 / peer | Wall | User cycles | Instructions | Lowest to highest wall | Omit any one layout |
| --- | ---: | ---: | ---: | ---: | ---: |
| Buster -O0 | 0.7134 | 0.7061 | 0.6141 | 0.7083–0.7202 | 0.7125–0.7142 |
| Clang -O2 | 1.3718 | 1.3961 | 1.7332 | 1.3603–1.3829 | 1.3703–1.3735 |
| GCC -O2 | 1.3349 | 1.3545 | 1.6058 | 1.3271–1.3502 | 1.3327–1.3360 |
| Clang -O3 | 1.3772 | 1.4024 | 1.7543 | 1.3696–1.3891 | 1.3755–1.3783 |
| GCC -O3 | 1.3699 | 1.3926 | 1.7159 | 1.3621–1.3803 | 1.3684–1.3710 |

| Wall ratios | Buster -O0 | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 | Clang -O2 range |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite speedtest1 | 0.697 | 1.266 | 1.256 | 1.254 | 1.253 | 1.247–1.273 |
| Lua, five scripts | 0.691 | 1.280 | 1.312 | 1.312 | 1.314 | 1.257–1.290 |
| bzip2 | 0.742 | 1.100 | 1.161 | 1.093 | 1.133 | 1.093–1.110 |
| zlib | 0.950 | 1.193 | 1.166 | 1.193 | 1.200 | 1.137–1.209 |
| radbin | 0.567 | 1.984 | 1.690 | 1.978 | 1.900 | 1.963–2.000 |
| radlink | 0.686 | 1.579 | 1.502 | 1.609 | 1.556 | 1.553–1.621 |

The full [ratio table](runtime/ratios.tsv) also shows the number of faster layouts and each script. All 3,200 rows passed the order, repetition, output and coverage checks. All four user events ran for 100% of their enabled time on every row. Each turn has its own output files. The [path replay](STAGING.md#checking-the-rad-paths) checks the RAD hashes between machines. I recalculated the 4,400 layout values and 585 comparison values independently from the raw rows, including the Lua sums and both weighting schemes.

## Where the difference comes from

| Buster -O2 / Clang -O2 | User cycles | Instructions | Branches | Mispredictions | Buster IPC | Clang IPC |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite speedtest1 | 1.268 | 1.460 | 1.229 | 1.095 | 3.225 | 2.801 |
| Lua, five scripts | 1.282 | 1.328 | 1.120 | 1.245 | 4.807 | 4.644 |
| bzip2 | 1.101 | 1.558 | 1.374 | 0.984 | 2.149 | 1.520 |
| zlib | 1.194 | 1.775 | 1.219 | 1.136 | 1.936 | 1.302 |
| radbin | 2.030 | 2.404 | 2.602 | 1.520 | 4.172 | 3.522 |
| radlink | 1.708 | 2.105 | 1.921 | 1.459 | 2.970 | 2.410 |

The largest relative difference is radbin. The largest elapsed difference on this input is radlink, about 170 ms. The geometric mean of the other four programs is 1.2077× Clang -O2. The two RAD cases merit separate attention.

* radbin retired 3.19 billion instructions. Its instruction excess over Clang -O2 was 1.86 billion. At an assumed eight instructions per cycle the Buster stream would need about 399 million cycles. This scale estimate ignores fusion and differences between x86 instructions and macro-ops. Clang took about 377 million user cycles. With this simple Zen 5 model, improving delivery of the existing stream alone would still leave a gap.
* On radbin the difference between the two geometric means was 388 million user cycles and 0.820 million branch misses. At 25.6–35 cycles per miss, the extra misses correspond to about 21–29 million cycles. On radlink the corresponding values are 940 million cycles, 1.337 million extra misses and about 34–47 million cycles. Miss penalties can overlap other work. These are scale estimates. They do not assign cycles to individual functions.
* On bzip2 Buster retired 56% more instructions and used 10% more cycles. It retired more instructions per cycle than Clang on all six programs. A count of instructions saved in one function needs a whole-program timing check.

The measurements are end to end. User counters exclude kernel work, and wall time includes it. In particular radlink writes three substantial files. A ratio in one metric cannot stand in for the other.

## Updating the December 22 weighting

The original [#6092](https://github.com/buster14a/buster/issues/6092) comparison gives SQLite and **each script** the same weight. In the last row only, the five scripts have five votes. The first three numeric columns are absolute elapsed times. The last three divide Buster -O2's counter by the peer's.

| Workload | Buster -O2 ms | Clang -O2 ms | GCC -O2 ms | Clang -O2 cycles ratio | GCC -O2 cycles ratio | Clang -O2 misses ratio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite speedtest1 | 270.838 | 213.939 | 215.641 | 1.268 | 1.257 | 1.095 |
| arithmetic | 36.214 | 32.593 | 29.663 | 1.106 | 1.214 | 1.637 |
| calls | 21.442 | 19.810 | 18.157 | 1.077 | 1.175 | 1.693 |
| closures | 63.835 | 47.663 | 45.990 | 1.342 | 1.392 | 1.301 |
| strings | 45.989 | 36.154 | 37.551 | 1.281 | 1.229 | 1.069 |
| tables | 48.245 | 32.311 | 33.061 | 1.504 | 1.467 | 0.994 |
| Geometric mean | — | — | — | 1.255 | 1.285 | 1.270 |

That gives 1.255× Clang -O2's user cycles for the old workload mix, against the originally published 1.68×. The corresponding radbin ratios are 2.030× and 6.81×. The older results keep their own build, inputs and sampling procedure. The two studies do not isolate the effect of any one change. The [register comparison](HISTORY.md#the-register-design) and [static-label measurements](HISTORY.md#promotion-and-static-label-storage) have their own paired controls.

The largest relative Lua difference is on `tables`. Against Clang -O2 it takes about 50% more cycles with roughly the same number of mispredictions. For `calls`, where the branch-miss ratio is 1.69, the cycle ratio is only 1.08. Across all five scripts, the excess of 0.637 million branch misses corresponds to 16–22 million cycles under the same model. Total excess is about 259 million user cycles. A dispatch change can affect taken branches, layout and instruction count as well as predictions. A claim about it needs results at multiple placements.

## Compiler defaults

Buster -O2 produced [identical binaries](checks/dmain.compare) at its default setting for the first four programs. I timed the corresponding default Clang and GCC binaries alongside the contraction-off ones. The first four numeric columns are Buster -O2 / peer wall time. The last two divide the duplicate RAD control's time by the original peer's, using the same RAD executable each time.

| Peer | Four, off | Four, default | Six, off | Six, default | Control radbin | Control radlink |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Clang -O2 | 1.2077 | 1.2079 | 1.3718 | 1.3723 | 0.9994 | 0.9993 |
| GCC -O2 | 1.2220 | 1.2218 | 1.3349 | 1.3349 | 0.9997 | 0.9997 |
| Clang -O3 | 1.2102 | 1.2119 | 1.3772 | 1.3788 | 0.9993 | 0.9997 |
| GCC -O3 | 1.2229 | 1.2204 | 1.3699 | 1.3682 | 0.9992 | 1.0000 |

`Four` here covers the dynamically linked x86-64-v3 builds. The [static comparison](static) uses different executables. The extra RAD runs are controls for position in the round. They have no additional weight in the primary score. The two six-program columns differ by less than 0.2% in every row. There is no estimate of the effect of executing an individual fused instruction here.

## Lua dispatch on this main

I counted unconditional jump instructions in [the linked versions of `luaV_execute`](runtime/jumps.tsv). Within each compiler all eight layouts give the same counts. There are no symbols in the FTLC executable for this check.

| Compiler | Direct jumps | Indirect via register | Indirect via memory | Direct to an indirect jump |
|---|---:|---:|---:|---:|
| Buster -O2 | 270 | 1 | 0 | 77 |
| Buster -O0 | 188 | 78 | 0 | 0 |
| Clang -O2 | 207 | 0 | 22 | 0 |
| GCC -O2 | 189 | 2 | 5 | 0 |
| Clang -O3 | 224 | 0 | 23 | 0 |
| GCC -O3 | 212 | 2 | 5 | 0 |

Only an unconditional direct jump whose target address **is** an indirect jump counts in the last column. A jump to an earlier instruction in the block does not qualify. These are static counts. Clang -O2 has 22 indirect jumps in this build. The 46 in [#6534](https://github.com/buster14a/buster/issues/6534) describe a different build.

Here are two paths into the same dispatch site in Buster -O2 at layout zero.

```asm
4313c5: mov    (%rdx,%rsi,8),%rcx
4313c9: mov    %rax,%r15
4313cc: jmp    *%rcx

431403: mov    (%rsi,%rdi,8),%rcx
431407: mov    %rax,%r15
43140a: jmp    4313cc <luaV_execute+0x9c>
```

All 77 incoming direct jumps at this placement follow an indexed load into RCX and a move to R15. The source of that move is RDX in 52 cases and RAX in 25. One more path falls through. This establishes that the shape in the [older experiments](HISTORY.md#what-was-measured-for-computed-goto) remains after the static-label change. It says nothing about the time saved by changing the shape.

To check these sites with [jumps.c](tools/jumps.c), run

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror -pedantic "$T/tools/jumps.c" -o tools/jumps
for a in main o0 clang2 gcc2 clang3 gcc3; do
    for k in {0..7}; do
        objdump -dw --no-show-raw-insn --disassemble=luaV_execute "bin/$a.lua.$k" | tools/jumps "$a" "$k"
    done
done | cmp - <(tail -n +2 "$T/runtime/jumps.tsv")
```
