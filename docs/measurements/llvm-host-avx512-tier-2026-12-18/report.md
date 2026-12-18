# A portable Clang/LLD toolchain that can use AVX-512 on the host

**Question.** Can the compiler and linker *processes* run AVX-512 on Zen 5 (Ryzen 7 9700X) while the same distribution still runs on older x86-64 Linux machines? Is an AVX-512 build tier worth maintaining?

**Pinned sources.**
- LLVM `llvmorg-23.1.8`, commit `8bd1f7f0e77138b8a5a310dd1d74e74510aa32a3` (2026-12-15). This is the latest 23.x tag.
- glibc `glibc-2.44`, commit `c3a3a9808ad3ab4a3336836833f83288b672ccbf`. I also read the 2.41, 2.42 and 2.43 tags.
- Linux `v6.18` stable tree: `arch/x86/kernel/fpu/xstate.c` and `tools/perf/pmu-events/arch/x86/amdzen5/floating-point.json`.

All paths below are relative to those trees.

**Labels.** Every number is marked:
- **[published]**: from a cited document.
- **[source]**: a fact read from code at the pinned revision.
- **[projected]**: my estimate, not measured.
- **[measured]**: nothing in this report is measured. Nothing was run on the 9700X/benchpress or anywhere else.

---

## Decisions made after the first draft (2026-12-18)

- **Baseline CPU: x86-64-v3** (AVX2, BMI1/2, LZCNT, MOVBE, FMA; Haswell, Zen 1 and later). So the v2/v3 gains (POPCNT, LZCNT/TZCNT, BMI, the SSE4.2 lexer path) ship in the baseline. The AVX-512 question is then exactly **v4 vs v3**, and the v3 arm in §4 is the shipping baseline itself.
- **glibc floor: 2.33 or newer.** This permits the launcher-free v4 tier: shared `libLLVM`/`libclang-cpp` in `lib/glibc-hwcaps/x86-64-v4/`, which `ld.so` selects with an XCR0-aware check. Building against an older sysroot (glibc 2.28) still satisfies the floor. Building against glibc 2.34+ does not: binaries would need `GLIBC_2.34` symbols.
- **The kill test (§5) is staged:** built in a cloud container, to be run on the 9700X later. See the record in buster-performance, `docs/measurements/llvm-host-avx512-tier-2026-12-18/`.

Where the text below says x86-64-v1 or `ISA=x86-64` for the baseline, read **x86-64-v3** (`ISA=x86-64-v3`). The v1 arm stays an optional extra row.

---

## Result of the kill test (measured, 9700X, 2026-12-18)

**The AVX-512 build does not pay; drop it.** Builds: x86-64-v4 against the x86-64-v3 baseline, `-mtune=generic`, no PGO or LTO. One core, 11 paired rounds.
- **SQLite `-O2`:** `cycles:u` v4/v3 = **0.9983** [0.9910, 1.0017].
- **LLD relink of clang:** v4/v3 = **1.0046** [0.9969, 1.0129].
- **Precise IBS samples of v4:** only **0.189%** (SQLite) and **0.526%** (LLD) land on AVX-512 instructions. Both are under the 1% kill threshold.
- **Layout:** a random `.text` shuffle of the same v4 code costs **7.0%** on SQLite. Code layout (PGO ordering, BOLT) is worth about 40× the host ISA.

**With PGO** (one shared IR profile, measured the same day): v4p/v3p `cycles:u` = **1.0018** [1.0003, 1.0077] on SQLite and **1.0035** [0.9968, 1.0075] on LLD. AVX-512 instructions take 0.433% and 0.648% of v4p's samples. PGO alone saves **15.5%** of SQLite cycles: v3 without PGO is 1.1830× v3p.

Record: buster-performance `docs/measurements/llvm-host-avx512-tier-2026-12-18`; issue buster14a/buster#5446. Everything below labelled projected is superseded where this measurement covers it.

## 0. Recommendation (short)

1. **Ship design (a):** one baseline x86-64-v3 binary set, built with IR PGO, ThinLTO and BOLT, and linked statically against a pinned libc++, zlib and zstd. Build it against a glibc 2.28 sysroot. This is what upstream's own Linux release cache already does (`clang/cmake/caches/Release.cmake`: `LLVM_RELEASE_ENABLE_PGO ON`, `LLVM_RELEASE_ENABLE_LTO THIN`, `CLANG_BOLT INSTRUMENT` on Linux) **[source]**.
2. **On Zen 5 this build already runs every AVX-512 code path upstream LLVM has,** plus glibc's AVX-512 memory and string routines, because both are dispatched at run time (§1).
3. **Do not maintain an AVX-512 tier until the A/B in §4 shows it pays.** Run the cheap kill-test in §5 first. Add a v4 tier (design (b), §2–3) only if **x86-64-v4 beats x86-64-v3** with tuning, profile, revision and layout held equal. Baseline vs v4 alone does not show that AVX-512 is what helped.
4. **Design (c)** (runtime-dispatched AVX-512 clones of hot functions) only fits coarse, buffer-sized kernels. LLVM already does it for its one such kernel (BLAKE3). The only other plausible candidate is Clang's lexer scanning loops, which would be an upstream patch rather than a packaging choice.

---

## 1. What LLVM 23.1.8, Clang and LLD already dispatch at run time

Method: I grepped `llvm/lib`, `llvm/include`, `clang/lib`, `clang/include`, `lld`, `llvm/tools` and `clang/tools` for `immintrin`/`_mm*`, `__AVX*__`, `__SSE*__`, `cpuid`, `xgetbv`, `__builtin_cpu_supports`, `target(...)` and `target_clones`. I excluded code that emits target code (`lib/Target`, `clang/lib/Headers`, CodeGen and CIR builtins). "Reached" below means traced through call sites in the source, not inferred from intrinsics or disassembly.

### 1a. LLVM's own host code

| Code | ISA paths | How it is selected | Reached by representative workloads? |
|---|---|---|---|
| `llvm/lib/Support/BLAKE3/` (vendored BLAKE3 1.8.2, see its `README.md`). Assembly: `blake3_{sse2,sse41,avx2,avx512}_x86-64_unix.S`, wired up in `BLAKE3/CMakeLists.txt` | SSE2, SSE4.1, AVX2, AVX-512 (`blake3_hash_many_avx512`, which is 16-way; `compress_in_place`; `xof`) | **Runtime.** `blake3_dispatch.c:get_cpu_features()` reads CPUID leaves 0/1/7 and checks OSXSAVE; then `xgetbv(0)`, requiring `(mask & 6) == 6` for SSE/AVX state and `(mask & 224) == 224` for opmask, ZMM_Hi256 and Hi16_ZMM state before it sets `AVX512F`/`AVX512VL` (lines ~123–160). `hash_many` needs F+VL (line ~259). The result is cached in a static. Symbols are renamed `llvm_blake3_*` by `llvm_blake3_prefix.h`. **[source]** | **LLD: yes, whenever `--build-id` is sha1/md5/tree.** In `lld/ELF/Options.td:60`, bare `--build-id` is an alias for `sha1`. In `lld/ELF/Writer.cpp:2964–3005`, `md5` and `sha1` are computed with `BLAKE3::hash<16/20>` over 1 MiB chunks in `parallelFor` (`computeHash`, line ~2951). `--build-id=fast` uses xxh3, which is scalar. Clang passes `--build-id` only when built with `ENABLE_LINKER_BUILD_ID` (default OFF, `clang/CMakeLists.txt:278`, `Linux.cpp:330`). GCC-driven links on distros commonly pass it. **Clang compile of C/C++ to ELF: no.** Other callers are CodeView type hashing (`-gcodeview`), `clang-scan-deps` module hashing (`clang/lib/DependencyScanning/ModuleDepCollector.cpp:485`), MemProf, CAS and ORC. None of these is on a normal `-O2 -c` path. **[source]** |
| `clang/lib/Lex/Lexer.cpp:49,1993` `fastParseASCIIIdentifier` | SSE4.2 `pcmpistri` | **Compile time only** (`#ifdef __SSE4_2__`). Absent from an x86-64-v1 build, present from v2 up. **[source]** | Yes, on every identifier, but only in a v2+ build. This is a *source-level* difference between the arms: see the A/B caveats in §4. |
| `clang/lib/Lex/Lexer.cpp:2943` `SkipBlockComment` | SSE2 | Compile time (`__SSE2__`, always true on x86-64) **[source]** | Yes |
| `llvm/lib/Support/xxhash.cpp` (xxh3, used by LLD for string merging `InputSection.cpp:1486`, ICF `ICF.cpp:493`, and `--build-id=fast`) | Scalar on x86. Only a NEON path exists (`LLVM_XXH_USE_NEON`). | none **[source]** | Yes (LLD), as scalar code |
| `llvm/lib/TargetParser/Host.cpp`, `getHostCPUFeatures` | (detection only) | CPUID plus XCR0 (`HasAVX512Save = … (EAX & 0xe0) == 0xe0`, ~line 1461) **[source]** | Used for `-march=native`, not for host-side dispatch |

**No other host-side AVX-512, ifunc, `target_clones` or `__builtin_cpu_supports` dispatch exists in LLVM, Clang or LLD at this revision [source].** Everything else is compiled to the build's `-march`. A v4 build changes only (i) what the auto-vectorizer and the instruction selector produce from ordinary C++, and (ii) `#ifdef`-selected source such as the lexer's SSE4.2 path.

### 1b. Optimized libc routines (not LLVM's code, but they run inside clang and ld.lld)

glibc picks the routines at run time with IFUNCs, through `sysdeps/x86/cpu-features.c`. It verifies XCR0 for opmask, ZMM0–15 and ZMM16–31 (lines ~213–215) before it marks any AVX-512 feature usable **[source]**.
- **memmove/memcpy:** `sysdeps/x86_64/multiarch/ifunc-memmove.h` selects `avx512_unaligned_erms` when AVX512F+VL are usable and `Prefer_No_AVX512` is unset **[source]**. That bit is set only for some Intel parts (lines ~976, ~1142, and a Hygon case). On AMD Zen 4/5, glibc ≥ 2.33-era code therefore already runs ZMM memcpy.
- **strlen/memchr/strchr family:** these use EVEX variants (`ifunc-avx2.h`, `ifunc-evex.h`). **glibc 2.44 adds `Prefer_EVEX512` for AMD family 0x1A, which is Zen 5** (`cpu-features.c:1012–1015`). The flag is absent in the 2.41, 2.42 and 2.43 tags **[source]**. On Zen 5 with glibc 2.44, the 512-bit string routines are chosen.
- **Consequence:** a baseline clang dynamically linked to the host glibc already executes AVX-512 in libc on the 9700X. The amount depends on the **host's glibc version**, not on the toolchain build. Hold glibc fixed in any A/B.

### 1c. Target code the toolchain emits

This is separate and unaffected. Clang's default x86-64 CPU is `"x86-64"` whatever the host is (`clang/lib/Driver/ToolChains/Arch/X86.cpp:104–105`) **[source]**. Building clang with `-march=x86-64-v4` does not change the code it generates. The A/B must check this as byte-identical outputs (§4).

---

## 2. Three designs compared

### (a) One baseline build: PGO + ThinLTO (+ BOLT)
- **Speed sources** **[published]**:
  - `bolt/docs/OptimizingClang.md`: on a 48-core Haswell building clang, a PGO+LTO+BOLT clang 7 took 180.11 s vs 202.72 s for PGO+LTO, **12% faster**. BOLT on a non-PGO/LTO clang gave **25%** (253.32 s baseline).
  - LLVM's Windows release PGO change, PR #71067, as quoted in the llvm-commits archive: building clang took PGO **−22%**, PGO+ThinLTO **−26%**, with the toolchain build itself taking **+149%** longer for PGO+ThinLTO. I read this from the archive snippet and did not re-verify the full thread.
- **AVX-512 on Zen 5:** BLAKE3 in LLD and glibc's mem/str routines, both runtime-dispatched (§1). No ISA risk on old CPUs.
- **Cost:** one pipeline. This is upstream's recipe (`Release.cmake`).

### (b) Baseline + x86-64-v4 behind an ISA-safe launcher
- Two complete PGO/ThinLTO/BOLT builds. **Each needs its own BOLT profile**, because BOLT profiles are binary-specific. The IR-PGO profile can be shared (see §4).
- **Dispatch options:**
  - **Static binaries:** a tiny launcher `execve`s the tier's binary. It costs one extra `execve` + ELF load per tool invocation: **[projected]** tens to a few hundred µs. That matters for per-process workloads (musl ≈ 1.6k processes) and not for batched ones; measure it (§4).
  - **Shared `libLLVM`/`libclang-cpp`** (`LLVM_LINK_LLVM_DYLIB`/`CLANG_LINK_CLANG_DYLIB`): no launcher. Install the v4 libraries in `lib/glibc-hwcaps/x86-64-v4/`, and glibc ≥ 2.33's `ld.so` picks them. `sysdeps/x86_64/dl-hwcaps-subdirs.c` uses `get_isa_level()`, which is XCR0-aware, and `elf/dl-load.c` applies the hwcaps subdirectories to every search-path element, including `$ORIGIN`-based RUNPATH **[source]**. On glibc < 2.33 the subdirectory is ignored and the baseline library loads, which fails safe. The cost is a dylib build: PIC calls across the DSO boundary and no LTO across it. LLVM mitigates this with `-fno-semantic-interposition` (`HandleLLVMOptions.cmake:464–471`) and `-Bsymbolic-functions` (`llvm-shlib/CMakeLists.txt:87`) **[source]**. Its speed relative to static is **[projected]** slower and must be measured if chosen.
- **v4 vs `-march=znver5`:**
  - `x86-64-v4` = v3 + AVX512F/BW/CD/DQ/VL. Clang's own definition is in `X86TargetParser.cpp:470` and compiler-rt `cpu_model/x86.c:1230–1232` **[source]**.
  - Its `ProcModel` uses `SkylakeServerModel` with `X86_64V4Tuning`, which includes `TuningPrefer256Bit` (`X86.td:1003–1013`, `2272`) **[source]**.
  - `znver5` adds VBMI/VBMI2/IFMA/VNNI/BITALG/GFNI/BF16/VPOPCNTDQ (Zen 4) and MOVDIRI/MOVDIR64B/VP2INTERSECT/PREFETCHI/AVXVNNI (`X86.td:1729–1759`) **[source]**. It does not run on Zen 4 or on Intel AVX-512 parts.
  - `ZN5Tuning` lacks `TuningPrefer256Bit` (only `X86.td:1013` and `:1139` use it), so 512-bit vectors are allowed **[source]**.
  - Treat znver5 only as an experiment that bounds the Zen 5-specific ceiling.
- **Tuning trap for the A/B:** with any `-march`, clang passes no `-tune-cpu` (`clang/lib/Driver/ToolChains/Clang.cpp:2234–2237`). Tuning and the scheduling model then follow the `-march` CPU: `x86-64` → SandyBridgeModel, `v3` → HaswellModel, `v4` → SkylakeServerModel (`X86.td:2263–2272`) **[source]**. Pass `-mtune=generic` in every arm so that only the ISA differs. With `-mtune=generic`, the `generic` model has no `Prefer256Bit` (`X86.td:1887–1894`), so v4 may use ZMM **[source]**.

### (c) One baseline binary with runtime-dispatched AVX-512 clones of hot functions
- **Mechanisms:**
  - `__attribute__((target_clones("default","arch=x86-64-v4")))`. Its ifunc resolver uses compiler-rt's `__cpu_indicator_init`, which gates AVX-512 bits on XCR0 (`cpu_model/x86.c:984–987` `HasAVX512Save`) **[source]**.
  - A hand-written dispatch like BLAKE3's.
- **Limitation:** each dispatched function is an indirect call that cannot be inlined, while PGO and ThinLTO get much of their gain from inlining. LLVM's hot code is fine-grained (hash-table probes, IR walks, SelectionDAG, MC), so clones pay only for loops over large buffers. In 23.1.8 the realistic candidates are:
  - BLAKE3, which is already done.
  - The lexer's identifier, comment and whitespace scans, where only compile-time SSE2/SSE4.2 exists today. **[projected]** small share of `-O2` compile cycles, larger for `-E`/`-fsyntax-only`.
  - LLD's section copy, which is already glibc's AVX-512 memcpy.
- This design requires patching LLVM.

### How CPU and OS state are checked, and VM behaviour

Every checker in the stack tests both CPUID **and** XCR0 (OS-enabled XSAVE state):
- BLAKE3: `blake3_dispatch.c`
- glibc: `cpu-features.c`, which drives both IFUNCs and glibc-hwcaps
- compiler-rt: `__builtin_cpu_supports("x86-64-v4")`
- LLVM `Host.cpp`

**[source]** A launcher must do the same. `__builtin_cpu_supports("x86-64-v4")` does, so a hand-rolled CPUID-only check is the thing to avoid.

| Situation | What happens |
|---|---|
| Hypervisor masks AVX-512 in CPUID (e.g., QEMU `-cpu EPYC-Rome`, or a libvirt model without avx512) | All checkers see no AVX-512, so the baseline runs. KVM also limits the guest's XCR0 to the exposed features, so stray AVX-512 instructions fault (#UD). |
| CPUID shows AVX-512 but the kernel did not enable ZMM/opmask state (e.g., Linux booted with `clearcpuid=avx512f`) | Linux drops the opmask/ZMM xfeatures from XCR0 when `X86_FEATURE_AVX512F` is cleared (`arch/x86/kernel/fpu/xstate.c:71–79`, `~863`) **[source]**. Raw CPUID may still say AVX-512, so the XCR0 check is what makes the fallback work. A CPUID-only launcher would hit SIGILL here. |
| Live migration from a Zen 5 host to a host without AVX-512 | A process that selected v4 at `exec` can hit SIGILL after migration. The toolchain can't fix this: the cluster must expose a migration-safe CPU model, which then makes everything pick baseline. |
| Containers | Same kernel, so same XCR0. Behaves as the host does. |
| `GLIBC_TUNABLES=glibc.cpu.hwcaps=-AVX512F` | Changes glibc's IFUNCs and hwcaps directory choice, **not** compiler-rt's `__builtin_cpu_supports`. A launcher and `ld.so` can then disagree. Give the launcher its own override variable, and never use tunables to pick A/B arms, because they also change libc's memcpy. |

---

## 3. Build recipe

Designs (a) and (b) share every step. (b) adds the tier build and the launcher. The minimum CPU and the glibc ABI are fixed separately:

| Item | Baseline tier | v4 tier (only if §5 says so) |
|---|---|---|
| **Minimum CPU** | **x86-64-v3** (decided): AVX2, BMI1/2, LZCNT, MOVBE, FMA, F16C + OS XSAVE of YMM state. Built with `-march=x86-64-v3 -mtune=generic`. (A v1 build covers every x86-64 CPU, if ever needed.) | x86-64-v4 + OS XSAVE of opmask/ZMM, `-march=x86-64-v4 -mtune=generic` |
| **glibc ABI floor** | **2.33** (decided): highest `GLIBC_x.y` symbol version ≤ 2.33. Building in an AlmaLinux 8 sysroot (2.28) gives ≤ 2.28, which satisfies it. Verified with `objdump -T`. | Same floor. glibc-hwcaps (dylib variant) works on every supported glibc, so no launcher is needed. |
| **C++ runtime** | libc++/libc++abi/libunwind from the pinned LLVM, statically linked (`LLVM_ENABLE_LIBCXX`, `LLVM_STATIC_LINK_CXX_STDLIB`), so there are no `GLIBCXX_*` requirements | same `.a` files |

### Dependencies that can silently raise the baseline
- **Build-host static libraries.** RHEL 10 and AlmaLinux 10 build their system packages for x86-64-v3, so linking their `libzstd.a`, `libxml2.a` or `libstdc++.a` into a "baseline" clang embeds v3 code. Build every static dependency from a pinned source with `-march=x86-64 -mtune=generic -fPIC`. Alternatively, turn the dependency off: `LLVM_ENABLE_LIBXML2=OFF`, `LLVM_ENABLE_LIBEDIT=OFF`, `LLVM_ENABLE_LIBPFM=OFF`, `LLVM_ENABLE_FFI=OFF`, `LLVM_ENABLE_CURL=OFF`, `LLVM_ENABLE_HTTPLIB=OFF`. All these options exist at 23.1.8 (`LLVM_ENABLE_TERMINFO` no longer exists). zstd's own BMI2 path is runtime-dispatched, so it stays safe.
- **Runtimes in the resource directory** (`lib/clang/23/…`: compiler-rt, crt, libc++) are **target** code. Build them once, in the baseline build, with the default target CPU. **Never build runtimes in the v4 tier build:** configure it without `LLVM_ENABLE_RUNTIMES` and reuse the baseline resource directory.
- **Static glibc:** don't use it, because of NSS and `dlopen`. Link glibc dynamically and pin the floor through the sysroot.
- **The PGO profile runtime and BOLT instrumentation** exist only in the training binaries. Confirm with `nm` that no `__llvm_profile_*` or `__bolt_*` symbols remain in the shipped binaries.

### Commands

Run them in a container with `almalinux:8` + `gcc-toolset-13` + cmake ≥ 3.20 + ninja + python3. That host compiler is used only for stage 1.

```bash
git clone --depth 1 --branch llvmorg-23.1.8 https://github.com/llvm/llvm-project.git
git -C llvm-project rev-parse HEAD   # expect 8bd1f7f0e77138b8a5a310dd1d74e74510aa32a3
```

**Stage 1: bootstrap compiler.** It is identical for every arm.

```bash
cmake -G Ninja -S llvm-project/llvm -B s1 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/s1 \
  -DLLVM_ENABLE_PROJECTS="clang;lld;bolt" \
  -DLLVM_ENABLE_RUNTIMES="compiler-rt;libcxx;libcxxabi;libunwind" \
  -DLLVM_TARGETS_TO_BUILD=X86 \
  -DLIBCXX_ENABLE_SHARED=OFF -DLIBCXXABI_ENABLE_SHARED=OFF -DLIBUNWIND_ENABLE_SHARED=OFF \
  -DLIBCXX_STATICALLY_LINK_ABI_IN_STATIC_LIBRARY=ON \
  -DLLVM_ENABLE_PER_TARGET_RUNTIME_DIR=ON
```

```bash
ninja -C s1 install
```

**Static dependencies** (zlib and zstd at baseline ISA, from pinned tarballs; record their SHA-256):

```bash
export DEPS_CFLAGS="-O2 -march=x86-64 -mtune=generic -fPIC"
# zlib: CC=/opt/s1/bin/clang CFLAGS="$DEPS_CFLAGS" ./configure --static --prefix=/opt/deps && make install
# zstd: make -C lib CC=/opt/s1/bin/clang CFLAGS="$DEPS_CFLAGS" libzstd.a && make -C lib install-static install-includes PREFIX=/opt/deps
```

**Common stage-2 options** (`common.sh`). `ISA` is the only per-arm variable.

```bash
COMMON=(
  -G Ninja -S llvm-project/llvm
  -DCMAKE_BUILD_TYPE=Release
  -DCMAKE_C_COMPILER=/opt/s1/bin/clang -DCMAKE_CXX_COMPILER=/opt/s1/bin/clang++
  -DLLVM_ENABLE_PROJECTS="clang;lld"
  -DLLVM_TARGETS_TO_BUILD="X86"            # keep identical across arms; widen for the product
  -DLLVM_ENABLE_LLD=ON -DLLVM_ENABLE_LIBCXX=ON -DLLVM_STATIC_LINK_CXX_STDLIB=ON
  -DLLVM_ENABLE_ASSERTIONS=OFF
  -DLLVM_ENABLE_ZLIB=FORCE_ON -DZLIB_ROOT=/opt/deps
  -DLLVM_ENABLE_ZSTD=FORCE_ON -DLLVM_USE_STATIC_ZSTD=ON -Dzstd_ROOT=/opt/deps
  -DLLVM_ENABLE_LIBXML2=OFF -DLLVM_ENABLE_LIBEDIT=OFF -DLLVM_ENABLE_LIBPFM=OFF
  -DLLVM_ENABLE_FFI=OFF -DLLVM_ENABLE_CURL=OFF -DLLVM_ENABLE_HTTPLIB=OFF
  "-DCMAKE_C_FLAGS=-march=$ISA -mtune=generic"
  "-DCMAKE_CXX_FLAGS=-march=$ISA -mtune=generic"
  "-DCMAKE_EXE_LINKER_FLAGS=-march=$ISA -rtlib=compiler-rt --unwindlib=libunwind -static-libgcc -Wl,--emit-relocs,-znow"
  "-DCMAKE_SHARED_LINKER_FLAGS=-march=$ISA -rtlib=compiler-rt --unwindlib=libunwind -static-libgcc"
)
```

`-Wl,--emit-relocs,-znow` matches what `Release.cmake` uses for BOLT. Passing `-march` to the linker also sets the ThinLTO back end's CPU.

**Stage 2i: IR-instrumented baseline build** (one profile shared by all arms, see §4):

```bash
ISA=x86-64; cmake "${COMMON[@]}" -B s2i -DLLVM_BUILD_INSTRUMENTED=IR -DLLVM_ENABLE_LTO=OFF
```

```bash
ninja -C s2i clang lld
```

**Training.** Use a custom corpus, kept disjoint from the benchmarks, that includes LLD links. The default `clang/utils/perf-training` corpus is `cxx/hello_world.cpp` plus building the `LLVMSupport` archive, which never runs LLD **[source]**.

```bash
export LLVM_PROFILE_FILE=/prof/raw/%m-%p.profraw
# e.g. LLVM test-suite CTMark minus sqlite3, built with s2i/bin/clang -fuse-ld=lld at -O0/-O2/-O3/-g,
# plus s2i/bin/ld.lld links of those programs and of a Release build of lld, with --build-id=sha1 and none
/opt/s1/bin/llvm-profdata merge -o /prof/llvm.profdata /prof/raw/*.profraw
```

**Stage 2: final arm** (repeat per ISA; for the product only `x86-64`, and `x86-64-v4` if justified):

```bash
ISA=x86-64; cmake "${COMMON[@]}" -B s2-$ISA -DCMAKE_INSTALL_PREFIX=/opt/tc-$ISA \
  -DLLVM_ENABLE_LTO=Thin -DLLVM_PROFDATA_FILE=/prof/llvm.profdata \
  -DLLVM_ENABLE_RUNTIMES="compiler-rt;libcxx;libcxxabi;libunwind"   # baseline arm ONLY
```

```bash
ninja -C s2-$ISA install
```

**BOLT, per binary and per arm**, with the flags upstream's `perf-helper.py:715–724` uses. Instrumentation mode needs no LBR, so it also works in containers.

```bash
for t in clang-23 lld; do
  /opt/s1/bin/llvm-bolt /opt/tc-$ISA/bin/$t -instrument -instrumentation-file=/bolt/$t.%p.fdata \
    -instrumentation-file-append-pid -o /bolt/$t.inst
  # run the same training corpus with /bolt/$t.inst in place of the binary
  /opt/s1/bin/merge-fdata /bolt/$t.*.fdata > /bolt/$t.fdata
  /opt/s1/bin/llvm-bolt /opt/tc-$ISA/bin/$t -o /opt/tc-$ISA/bin/$t.bolt -data /bolt/$t.fdata \
    -reorder-blocks=ext-tsp -reorder-functions=cdsort -split-functions -split-all-cold \
    -split-eh -dyno-stats -use-gnu-stack
  mv /opt/tc-$ISA/bin/$t.bolt /opt/tc-$ISA/bin/$t
done
```

**Package audit** (fail the package if any check prints a violation):

```bash
for f in /opt/tc-x86-64/bin/* ; do file "$f" | grep -q ELF || continue
  readelf -d "$f" | grep NEEDED          # allow only libc.so.6 libm.so.6 libpthread.so.0 libdl.so.2 librt.so.1 ld-linux-x86-64.so.2
  objdump -T "$f" | grep -o 'GLIBC_[0-9.]*' | sort -uV | tail -1   # must be <= GLIBC_2.33
  nm "$f" 2>/dev/null | grep -E '__llvm_profile_|__bolt_' && echo "instrumentation leaked: $f"
done
```

Baseline ISA audit: v2+ instructions outside the BLAKE3 symbols mean a dependency or flag leaked. (`tzcnt` may appear as `rep bsf` emitted on purpose; it runs as `bsf` on old CPUs.)

```bash
objdump -d --no-show-raw-insn /opt/tc-x86-64/bin/clang-23 | awk '/^[0-9a-f]+ <.*>:$/{fn=$2} /%[yz]mm|%k[1-7]|popcnt|lzcnt|pcmpistr|crc32|movbe|shlx|sarx|shrx|andn|pdep|pext|bzhi|vfmadd/{print fn}' | sort | uniq -c | grep -v llvm_blake3
```

### Layout for design (b) (static binaries + launcher)

Clang computes its resource directory as `parent(parent(realpath(exe)))/lib/clang/23` (`clang/lib/Options/OptionUtils.cpp:209–239`). The path is not normalised, and the comment there notes that it feeds into the module hash. Put each tier one level below the prefix, so both tiers resolve to the **same string**:

```
<prefix>/bin/{clang,clang++,clang-cpp,ld.lld,…}  -> the launcher (one static binary; tool chosen by basename(argv[0]))
<prefix>/bin.x86-64/{clang-23, clang -> clang-23, clang++ -> clang-23, ld.lld -> lld, lld, …}
<prefix>/bin.x86-64-v4/{same names}
<prefix>/lib/clang/23/…        (resource dir, from the baseline build only)
```

How the pieces fit:
- Clang re-runs cc1 inside the same process by default (`CLANG_SPAWN_CC1 OFF`, `clang/CMakeLists.txt:286`).
- When it does re-execute, it uses `getMainExecutable()` (`clang/tools/driver/driver.cpp:66–80`), which is the tier binary, so it never goes through the launcher again.
- Clang and LLD choose their mode from `argv[0]`, so the launcher must pass `argv` unchanged.
- Clang looks up sibling tools and `*.cfg` config files in its own directory, so each `bin.*` directory needs the full set of tools and any config files.

**Launcher** (C, static, about 40 lines):

```c
#define _GNU_SOURCE
#include <libgen.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *select_tier(void)
{
    const char *tier = "bin.x86-64";
    const char *force = getenv("LLVM_HOST_TIER");      /* "x86-64" forces the fallback, for A/B and support */
    if (force != NULL && strcmp(force, "x86-64") == 0)
    {
        tier = "bin.x86-64";
    }
    else
    {
        __builtin_cpu_init();
        if (__builtin_cpu_supports("x86-64-v4"))       /* CPUID + XCR0 opmask/ZMM state, compiler-rt/libgcc */
        {
            tier = "bin.x86-64-v4";
        }
    }
    return tier;
}

int main(int argc, char **argv)
{
    int status = 127;
    char self[PATH_MAX];
    char target[PATH_MAX];
    ssize_t length = readlink("/proc/self/exe", self, sizeof(self) - 1);
    (void)argc;
    if (length > 0)
    {
        self[length] = 0;
        char name[PATH_MAX];
        snprintf(name, sizeof(name), "%s", argv[0]);
        char *prefix = dirname(dirname(self));          /* <prefix>/bin/launcher -> <prefix> */
        snprintf(target, sizeof(target), "%s/%s/%s", prefix, select_tier(), basename(name));
        execv(target, argv);                            /* argv[0] unchanged: driver mode, lld flavor */
        perror(target);
    }
    return status;
}
```

Build the launcher with:

```bash
/opt/s1/bin/clang -O2 -march=x86-64 -static -o launcher launcher.c
```

### Smoke test on a host or VM without AVX-512

1. **Real kernel and hardware enforcement (KVM on the Zen 5 machine, any distro image):**

   ```bash
   qemu-system-x86_64 -enable-kvm -cpu EPYC-Rome -m 8G -smp 4 -drive file=guest.qcow2 …
   ```

   Inside the guest:

   ```bash
   grep -c avx512 /proc/cpuinfo        # expect 0
   /lib64/ld-linux-x86-64.so.2 --help | sed -n '/glibc-hwcaps/,$p'   # x86-64-v4 not "supported"
   <prefix>/bin/clang -O2 -c sqlite3.c -o g.o && cmp g.o native.o
   <prefix>/bin/ld.lld --build-id=sha1 … && <prefix>/bin/ld.lld --build-id=fast …
   ```

   The `cmp` checks that the object is byte-identical to one produced on the Zen 5 host. The two `ld.lld` runs exercise BLAKE3's fallback and the scalar path.
2. **Catch stray v2+ instructions in the baseline tier.** CPUID masking does not stop non-VEX instructions such as POPCNT or SSE4.2 on real hardware, so use QEMU TCG, which faults on instructions the CPU model lacks and has no AVX-512 at all:

   ```bash
   qemu-x86_64 -cpu qemu64 <prefix>/bin.x86-64/clang-23 -O2 -c sqlite3.c -o t.o && cmp t.o native.o
   ```
3. **XCR0-only case:** boot a test kernel with `clearcpuid=avx512f` and repeat step 1. CPUID still shows AVX-512 here, so the launcher must still choose `bin.x86-64`.

---

## 4. A/B that isolates the host ISA

**Held fixed:**
- LLVM commit `8bd1f7f0`
- the stage-1 compiler (same `/opt/s1`)
- the `COMMON` options and link line
- the static dependencies
- the training corpus and **one** IR-PGO profile
- the runtime glibc (the 9700X's own)
- the kernel, governor and boost state
- the output flags (`--target=x86_64-linux-gnu -march=x86-64 -O2`, plus `-g` where stated)

**Why one IR-PGO profile:** IR instrumentation runs before vectorization and instruction selection, so a profile from the baseline-instrumented build applies to every arm. Functions whose source differs by `#ifdef` lose their profile. Lexer.cpp's SSE4.2 path is one; libc++ headers that test `__AVX*__` may add others. Count these mismatches per arm with `-Wbackend-plugin` while building, and report them. A second option is a per-arm instrumented build; the shared profile avoids adding training noise as a confound.

**Arms.** Every arm uses `-mtune=generic`. Each is built **with** and **without** `LLVM_PROFDATA_FILE`, and all use ThinLTO.

| Arm | `ISA` | Purpose |
|---|---|---|
| A | `x86-64` | shipping baseline |
| B | `x86-64-v3` | **control: removes the v2/v3 gains (POPCNT, LZCNT/TZCNT, BMI1/2, MOVBE, SSE4.2 lexer, AVX2)** |
| C | `x86-64-v4` | AVX-512 tier candidate; C − B is the AVX-512 effect |
| D | `znver5` (no `-mtune`) | Zen 5-only ceiling: extra ISA + znver5 tuning, 512-bit allowed |
| L | `x86-64-v4` rebuilt with `-Wl,--shuffle-sections='.text*=<seed>'` | **layout noise floor**: same ISA, different placement |

BOLT is optional, as a second pass on A and C, each with its own BOLT profile.

**Workloads.** Every run is pinned to one core except the parallel LLD and C++ rows. Each output is compared with `cmp` against arm A's: **any difference voids the run**. That keeps toolchain speed separate from the speed of the generated code.

| Workload | Per process | Batched |
|---|---|---|
| SQLite 3.x amalgamation, `-O2 -c` (and `-O0 -g`) | 1 process | n/a |
| Lua 5.4 (~35 TUs) `-O2 -c` | one `clang -c f.c` per TU | `clang -c *.c` (one driver, cc1 in-process per file) |
| musl 1.2.x (~1.6k TUs) `-O2 -c` | one process per TU | batches of 64 TUs per driver |
| Large C++: a fixed list of ~300 preprocessed `.ii` files from a pinned LLVM `lib/` build (from a different revision than the training corpus) at `-O2` | per process | batches |
| LLD: link a Release+`-g` clang from pinned objects (≈ GBs of input), `--threads=1` and `--threads=8`, each with `--build-id=sha1` and `--build-id=none` | 1 process | n/a |
| Launcher overhead (design b only) | `clang --version` ×1000, through the launcher vs direct | n/a |

**Measuring:**
- **Wall time, cycles, instructions:**

  ```bash
  perf stat -x, -e task-clock,cycles:u,cycles:k,instructions:u,instructions:k -- taskset -c 2 <cmd>
  ```
- **Peak RSS:** `/usr/bin/time -f %M <cmd>`. For per-process batches, take the maximum and the sum.
- **Run order and spread:** interleave the arms in a Williams or rotated order, ≥ 11 rounds, with one warm-up per input. Report medians and the spread across rounds.
- **Accept a delta only if it exceeds arm L's spread** (code placement alone moves this kind of measurement by about 1% on the 9700X, per this project's earlier notes).
- **Kernel time:** keep outputs on tmpfs with distinct names per arm, so filesystem truncation costs don't land on one arm.

**Verifying that AVX-512 executed in a hot path on Zen 5:**
1. **Dispatch-level proof (BLAKE3).** Keep `.symtab`, or use the unstripped binary.

   ```bash
   perf probe -x <tier>/lld llvm_blake3_hash_many_avx512
   ```

   ```bash
   perf stat -e probe_lld:llvm_blake3_hash_many_avx512 -- <tier>/ld.lld --build-id=sha1 …
   ```

   Expect a count > 0 with sha1, 0 with `--build-id=none`, and 0 in the EPYC-Rome VM (where `llvm_blake3_hash_many_avx2`/`_sse41` should be hit instead).
2. **libc proof:**

   ```bash
   /lib64/ld-linux-x86-64.so.2 --list-diagnostics | grep -iE 'avx512|preferred'
   ```

   Plus `perf probe -x /lib64/libc.so.6 __memmove_avx512_unaligned_erms` (and `__strlen_evex512` on glibc 2.44), which needs libc symbols via debuginfo.
3. **Instruction-level proof for compiler-generated AVX-512 in arm C/D:**
   - Sample precise IPs with Zen 5 IBS:

     ```bash
     perf record -e ibs_op//u -c 100003 -- taskset -c 2 <cmd>
     ```
   - Map each sample IP to its instruction with `perf script -F ip,sym` plus `objdump -d`.
   - Report the **fraction of samples on instructions that use `%zmm`, `%k1–7`, or `%xmm16–31`/`%ymm16–31`**, and the functions they are in.
   - This is also the input to the kill test in §5.
4. **Counters only as a cross-check:** `fp_ops_retired_by_width.pack_512_uops_retired` (PMCx008, umask 0x20, from `amdzen5/floating-point.json`) **[source]**. The integer event `packed_int_op_type.*` has 128- and 256-bit buckets only. Whether integer ZMM ops count under the "floating-point" width event is not stated, so calibrate it with a `vpaddd zmm` loop before trusting a zero.

---

## 5. Cheapest experiment that could kill the AVX-512 tier

**Arms:** B (v3) and C (v4), plus L (v4 with shuffled layout). All `-O3`, with no PGO, no LTO and no BOLT, `-mtune=generic`, built by the same clang 23.1.8. That is 2 builds; L relinks C's objects with `--shuffle-sections`. **Status (2026-12-18):** built in a cloud container and staged as the buster-performance record `llvm-host-avx512-tier-2026-12-18`, run on the 9700X the same day (results above). Static census of that build: the v3 arm's only AVX-512 is BLAKE3's 2,880 assembly instructions. The v4 arm's clang-23 has 118,794 AVX-512 instructions in 6,280 functions, mostly 64-byte `vmovups`/`vmovdqu64` ZMM copies and zeroing of objects. The SQLite object and the linked clang are byte-identical across all three arms.

**Workloads:** SQLite `-O2 -c` on one core, and the LLD link of clang with `--threads=1 --build-id=none`. 11 interleaved rounds, measuring `cycles:u`, plus one IBS capture of arm C.

**Kill criteria.** The tier is not worth maintaining if **either** holds:
- **(i) Amdahl ceiling.** Less than about 1% of arm C's IBS samples fall on AVX-512-only instructions (ZMM, mask registers, EVEX-only registers). Then even making those instructions free cannot pay. **[projected]** This is the likely outcome: LLVM has no other AVX-512 host kernels, and libc's AVX-512 already runs in every arm.
- **(ii) Direct measurement.** The median cycles of C/B are within arm L's layout spread on both workloads.

If C beats B by more than the layout spread, rerun the full §4 matrix with PGO. PGO changes inlining and could expose more vectorizable loops. **[projected]** Expect the gap to shrink rather than grow, because PGO and BOLT remove the front-end and branch costs that wider vectors don't address.

**If B beats A but C does not beat B:** the speed-up comes from x86-64-v3 (BMI, LZCNT/TZCNT, POPCNT, SSE4.2 lexer), not from AVX-512. The same launcher or glibc-hwcaps mechanism could then ship a **v3** tier instead. That serves far more CPUs, including Zen 2–4 and Intel parts without AVX-512.

---

## Evidence table

| # | Claim | Label | Source |
|---|---|---|---|
| 1 | The only runtime-dispatched host SIMD (incl. AVX-512) in LLVM/Clang/LLD 23.1.8 is BLAKE3 1.8.2. It checks CPUID + XCR0 (`(xcr0&0xe0)==0xe0`). | source | `llvm/lib/Support/BLAKE3/blake3_dispatch.c:115–160,258–261`; `README.md` |
| 2 | LLD runs BLAKE3 for `--build-id`, `=sha1`, `=md5`, `=tree` (1 MiB chunks, parallel); `=fast` is scalar xxh3. | source | `lld/ELF/Options.td:60`; `lld/ELF/Writer.cpp:2948–3005`; `Driver.cpp:944–965` |
| 3 | A Clang C/C++ compile to ELF never calls BLAKE3. Clang's lexer SIMD is compile-time (`__SSE4_2__`, `__SSE2__`). | source | `clang/lib/Lex/Lexer.cpp:49,1993,2943`; BLAKE3 callers listed in §1a |
| 4 | glibc already runs ZMM memmove on AMD; 2.44 (not ≤ 2.43) prefers EVEX512 string routines on family 0x1A. | source | glibc `sysdeps/x86/cpu-features.c:1012–1015`; `ifunc-memmove.h`; `ifunc-avx2.h` |
| 5 | glibc-hwcaps selects `x86-64-v4` libraries with an XCR0-aware ISA level on glibc ≥ 2.33, for every search directory including RUNPATH. | source | glibc `sysdeps/x86_64/dl-hwcaps-subdirs.c`; `elf/dl-load.c:493–519,689` |
| 6 | `-march=x86-64-vN` without `-mtune` changes the scheduling model and tuning (SandyBridge/Haswell/SkylakeServer); the v4 tuning prefers 256-bit vectors. | source | `clang/lib/Driver/ToolChains/Clang.cpp:2234–2237`; `X86.td:1003–1013,2263–2272,1887–1894` |
| 7 | Linux removes the AVX-512 xfeatures from XCR0 when `avx512f` is cleared. | source | `arch/x86/kernel/fpu/xstate.c:71–79,~863` (v6.18) |
| 8 | PGO+LTO+BOLT clang 12% faster than PGO+LTO; BOLT alone 25% (clang 7, 48-core Haswell, building clang). | published | `bolt/docs/OptimizingClang.md:105–126` |
| 9 | PGO −22%, PGO+ThinLTO −26% clang build time; +149% toolchain build time (Windows). | published (archive snippet, not re-verified) | llvm-commits, PR #71067 |
| 10 | Upstream's Linux release recipe is PGO + ThinLTO + BOLT (instrument mode), clang only, no BOLT for lld. | source | `clang/cmake/caches/Release.cmake`; `clang/tools/driver/CMakeLists.txt:26–40` |
| 11 | No published primary-source measurement of Clang/LLD speed vs the **host** ISA (v1/v3/v4) was found. Phoronix's Ubuntu amd64v3 reviews are distro-wide and report mixed, mostly small changes, nothing specific to the compiler. | published (absence) | Phoronix, "Ubuntu 26.10 amd64v3" and "Ubuntu 25.10 amd64v3" reviews |
| 12 | AVX-512 tier gain over v3 for `-O2` compiles and LLD links: about 0–1%. | **projected** | reasoning from rows 1–4 and 6 (compiler hot code is branchy and fine-grained) |
| 13 | Launcher cost: tens to a few hundred µs per process. | **projected** | measure with the §4 launcher row |

Sources (web): [bolt/docs/OptimizingClang.md](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.8/bolt/docs/OptimizingClang.md), [llvm-commits PR #71067 thread](https://lists.llvm.org/pipermail/llvm-commits/Week-of-Mon-20231106/1236347.html), [Phoronix: Ubuntu 26.10 amd64v3](https://www.phoronix.com/review/ubuntu-2610-amd64v3), [Phoronix: Ubuntu 25.10 amd64v3](https://www.phoronix.com/review/ubuntu-2510-amd64v3/5), [LLVM AdvancedBuilds](https://www.llvm.org/docs/AdvancedBuilds.html), [LLVM HowToBuildWithPGO](https://www.llvm.org/docs/HowToBuildWithPGO.html).
