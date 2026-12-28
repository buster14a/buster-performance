# Sibling calls on Linux x86-64

The [reviewed head](https://github.com/buster14a/buster/commit/f06aa3dfc69aefe959c4a1636376b5f519c39895) adds a permanent direct and indirect prototype test and updates the guide. It has the same compiler sources as the revision below. See the [final combined checks](review/#final-combined-checks) and [updated self gate](gates/self-final.log).

These correctness checks for [#6538](https://github.com/buster14a/buster/issues/6538) ran on a cloud AMD EPYC host, away from Benchpress. The compiler source is [6025215e924f](https://github.com/buster14a/buster/commit/6025215e924fe818fa0946b9796f6ee18cfe0468). The last change on that revision only updates the checks for sibling jumps in two disassembly tests. The production compiler comes from the same source as [4fbd6c038](https://github.com/buster14a/buster/commit/4fbd6c038).

## Stack depth and unwind rows

[probe.c](probe.c) and [probe.cpp](probe.cpp) sample the actual entry stack pointer of a call made once per step. A two-instruction assembly entry records the pointer before any prologue. Depth is checked independently by counting visits. Each test process had a soft stack limit of 256 KiB. See [result.txt](result.txt) for both inline modes, the negative control and compiler versions.

| Site | Steps with optimization | Samples | Range of rsp in bytes | Range with optimization disabled at 1,001 steps |
|---|---:|---:|---:|---:|
| left | 10,000,001 | 5,000,001 | 0 | 112,000 |
| right | 10,000,001 | 5,000,001 | 0 | 112,000 |
| around, indirect with two stack arguments | 10,000,001 | 10,000,002 | 0 | 192,192 |

Every sample had `rsp % 16 == 8`. A fixed frame per entry point gives a constant offset from the sampled pointer. The [instructions](probe.asm) explain why the range stays zero. At each transfer, saved registers are reloaded and `leave` sets the stack pointer back to the return address. The jump neither pushes a return address nor leaves any part of the frame allocated. Induction over the cycle bounds stack use by the largest individual frame plus the temporary call to the sampling function. In the control, each repeated pair of direct calls used 224 bytes and each indirect step used 192.

- In `around`, the stores at 0x113 and 0x117 use 16 and 24 bytes above rbp. The indirect jump at 0x145 reads r11 after all five saved registers and rbp are restored. In `drive`, 0x1f2 reloads the spilled target before those restores. The caller of `drive` is a [Clang-built Win64-to-SysV adapter](bridge.asm). It saves rsi, rdi and xmm6–xmm15 around the call, and the incoming stack arguments start after the 32-byte home space. A separate ten-double call reverses both register and stack arguments.
- The [frame description entries](probe.frames) give the caller's row (CFA = rsp + 8) throughout the five bytes at 0x41 and three bytes at 0x145. They restore the body row at 0x46 and 0x148, respectively. A C++ throw crosses the indirect and direct transfers from `relay` and `transfer`, then unwinds through the ordinary call in `outer`. The handler caught 271, and the zero case returned 3.
- Wavefront targets SysV here. [ms.c](ms.c) exercises five forms of the unsupported `ms_abi` attribute in callers, callees and function pointers. Each failed with a diagnostic and no object. This checks the existing Win64 boundary. It makes no claim of native Windows code generation.

## Independent fixtures and interoperability

DeepSeek V4.1 Flash prepared the three standalone `sibling_flash_*.c` files on unmodified main at [1c4e6c05de10](https://github.com/buster14a/buster/commit/1c4e6c05de1031a2c9f0b822fff075fa416a6d90). The [mutual pair](sibling_flash_pair.asm) ran five million steps. The [indirect fixture](sibling_flash_indirect.asm) has three register-only edges and three with three stack arguments. Each ends in a jump through r11. Its register cycle runs one million steps. The [negative cases](sibling_flash_refuse.asm) keep calls where an escaped local or a return conversion matters. Each program matched both clang and GCC.

[mixed.py](mixed.py) generates 160 argument permutations of lengths 1 through 36, each as both a direct and an indirect call. They cover signed and unsigned integers, narrow arguments, float and double, including movement between register and stack positions. The caller and reference targets were built separately with clang and GCC. All 320 transfers were jumps when enabled and calls when disabled. There were zero mismatches in each mode. [mixed.txt](mixed.txt) includes the object checks and sanitizer results. The ASan+UBSan compiler and release compiler produced identical objects for all six sources. [tail.asm](tail.asm) includes the in-tree controls, including the first ordinary call then the sibling jump in `shuffle` and the retained call in `short_frame`.

## Reproduce

Use the vector drivers and object checker from the repository's `wf_gates --arch vector --keep-tmp` build and absolute paths. In this directory run

```sh
bash verify.sh "$bin/buster-opt" "$bin/wf_objcheck" >result.txt 2>&1
bash mixed.sh "$bin/buster-opt" "$bin/wf_objcheck" "$bin/buster-opt-san" "$repo" >mixed.txt 2>&1
clang++ -O2 -fno-pie -c probe.cpp -o bridge.o
objdump -dr --no-show-raw-insn bridge.o | sed -n '/<bridge>:/,/^$/p'
```

The first two hashes in result.txt identify buster-opt and wf_objcheck in that order. Both scripts compile with `-O2 --opt-strict --opt-verify`. The assembly listings use `objdump -dr --no-show-raw-insn`, and the unwind rows use `readelf -wf`.

## Default Wavefront gates

The cloud machine exposed five logical CPUs with a four-CPU quota. The [logs](gates/) retain failures as well as successful resumes. Checkout and temporary path prefixes are shortened. The base and head releases of `buster-cc`, compiled with identical vector flags and Clang 23.1.4, were byte-identical (SHA-256 `c501df686cbf37c730c739e35e7cf53a30d2fe91af63dbb6c0c73b032212abb3`).

| Log | Gates passed | Reason for resuming |
| --- | --- | --- |
| [gates.log](gates/gates.log) | build | Two disassembly readers missed jumps in the atomic helper and thread pointer tests. The final commit updates those readers. |
| [gates2.log](gates/gates2.log) | self, tile, ctest, sqlite, lua, musl | Added the development library links in the temporary environment for RAD. |
| [gates3.log](gates/gates3.log) | rad, libraries, skip, objcheck, opt | The sanitized B2 execution test exceeded the 120 second watchdog. |
| [gates4.log](gates/gates4.log) | | With extra time for B2, the sanitized IR check hit its own watchdog. |
| [gates5.log](gates/gates5.log) | san | A [local two-line patch](watchdog.patch) allows these two processes 360 seconds each. |
| [cxx.log](gates/cxx.log) | cxx | Used the unmodified final runner. |

All 14 default gates passed across the runs. Use `wf_gates --arch vector --inputs DIR --keep-tmp` and select the remaining gates with `--only`, pointing `--tmp` to the directory of built drivers. The timeout patch was used only in the scratch runner, with the original drivers, commands and input counts. The optional QEMU startup check was unavailable. The only function the object checker could not follow at either optimization level was the expected hand-written jump in musl's `__unmapself`.
