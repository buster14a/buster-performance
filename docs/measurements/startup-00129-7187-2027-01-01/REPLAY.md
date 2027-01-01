# Reproduce the record

## Offline check

Check out this record together with the sibling [directive](../directive-helpers-7187-2027-01-01), [readiness](../shared-lexer-readiness-7187-2027-01-01) and [original lexer](../shared-lexer-7187-2027-01-01) records. Use GNU Make, Bash, GNU coreutils, awk, sed, grep, patch, diff and a C17 compiler. From this directory run

```sh
make -s replay REQUIRE_PASS=1
```

This checks the manifests, input selection, stage path digests, controls, placement receipts, diagnostic logs, link order, all child launches, medians, signs and decision. The replay starts no Buster process. [trace.c](trace.c) checks [sites.tsv](sites.tsv) against every stream and checks that dropping just the three specified executable faults gives the entire remaining fixed sequence. The stored site names can be regenerated from verified images below. A separate [numeric sort](copies.mk) checks the middle observations. [Negative checks](negative.mk) require status 2 on damaged input. The [screen reader](decide.c) uses status 0 for pass and 1 for a positive median difference. A successful replay without `REQUIRE_PASS=1` means the recorded decision reproduced.

## Rebuild with the same inputs

Let `r` be the absolute path of this directory and `BUSTER` a clone with `f52284f6477a5f5e152c898d10e7bf29f80410f1`, tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`. Use upstream LLVM 23.1.4 and the [pinned packages](../directive-helpers-7187-2027-01-01/build/packages.sha256). The [previous instructions](../directive-helpers-7187-2027-01-01/REPLAY.md) cover the two packages with the same name but different static C archives. Set `PACKAGES` to the absolute package directory. The private sysroot avoids changing the host. On a host with the project's core queue, use `cores` per build. No compiler under test needs to run on the build host.

In an empty directory on Debian 13, with enough space for two build trees, run

```bash
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
p=$(realpath "$r/../directive-helpers-7187-2027-01-01")
mkdir images probe
cd images
make -sf "$p/build/unpack.mk" PACKAGES="$PACKAGES" unpack
make -sj2 -f "$p/build/sysroot.mk" SYSROOT="$PWD/sysroot" BUSTER="$BUSTER" verify-images
make -sf "$r/build/layout.mk" SYSROOT="$PWD/sysroot" layout verify-layout
make -sf "$r/build/audit.mk"
cmp proof/checks.tsv "$r/build/checks.tsv"
cmp proof/crossings.tsv "$r/build/crossings.tsv"
make -sf "$r/build/map.mk" | cmp "$r/sites.tsv" -
make -sf "$r/build/branches.mk" | cmp "$r/branches.tsv" -
images=$PWD
cd ../probe
make -sf "$p/prepare.mk" BUSTER="$BUSTER" prepare inputs controller
cd stage
make -sf "$r/controller.mk"
cmp controller.sha256 "$r/checks/controller.sha256"
mkdir bins
for arm in t4p t4s t5p t5s t6s; do
    for pad in 0 528 1056 1584 2112 2640 3168 3696; do
        file="$arm/p$pad/buster-cc"
        install -D -m 755 "$images/$file" "bins/$file"
    done
done
(cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256 -c ../build/layout.sha256)
```

The previous recipe creates disposable source trees, verifies the two Trial 4 images per pad and alternate CRT, then applies the directive patch. [The relink](build/layout.mk) uses the recorded entry lists. It rejects different lists, membership, order patch or executable digests. The only link argument that changes is the symbol ordering file. It checks the original pad and both t5s objects against the build's own manifest before and after the link. [Object hashes](build/objects.sha256) include paths in debug information and apply to the Debian build directory. Use the linked hashes across hosts. [Debian receipt](build/rebuild.log) · [Neon's independent link](build/neon-link.log) · [Tool and runtime pins](../directive-helpers-7187-2027-01-01/build/experiment.mk).

The launcher and placement checker must reproduce [both hashes](probes.sha256). [The controller](checks/controller.sha256) was built on Debian 13 with the [original compiler and system tools](../shared-lexer-readiness-7187-2027-01-01/token/toolchain.txt). The controller changes are in [capture.c](capture.c), [screen.h](screen.h), [decide.c](decide.c) and [measure.mk](measure.mk), adapted from the [pinned files](prior.sha256). They add the fifth arm and restrict the run to block zero. The child launcher itself is unchanged.

## Independent hardware reproduction

The archived run has ended. A new measurement needs its own private, empty 53-byte absolute stage path under `~/buster-fast-bench/` on the Ryzen 7 9700X. Copy the contents of `probe/stage/` there, excluding Git metadata. The screen creates its own `raw`, `lists` and `checks`. The original path is in the [Makefile](Makefile) solely to reproduce launch-list digests. An equal-length path changes those digests. Keep the new results separate.

Run each step from that stage outside an existing lock. Each invokes [the hold wrapper](hold) and the host's `exclusive.sh` with its own 110-second command limit, CPU 2 alone and its sibling offline. Require normal ASLR and 4 KiB pages. The diagnostic commands need perf, GDB, GNU awk and binutils. The screen uses the launcher alone.

```bash
set -euo pipefail
make -sf trace.mk before
make -sf entries.mk entries
make -sf reads.mk reads
make -sf trace.mk after
make -sf measure.mk focus
cat results.tsv
```

The first three commands concern only frozen images. Originally we collected those data before selecting the relink. Neon ran the last two commands with the hash-checked candidate. Complete all diagnostic work before the uninstrumented decision. Never retry a valid loss. No further inputs are part of this investigation.

### Reading the logs

* [The perf recipe](trace.mk) records `minor-faults` at period one with data addresses. It selects the PID by the compiler's copy name, retaining that PID's earlier events. Each line is `P` (before exec) or `E` (compiler name), fault address, IP. `D` replaces a high address and `K` a kernel IP. Low addresses remain hexadecimal. Each arm uses four distinct copies twice per pad. The launcher checks its output and returns the child's own `wait4` counts. We never mix profiled and unprofiled observations.
* [The GDB entry recipe](entries.mk) installs temporary breakpoints on named text symbols in the three regions, plus selected counterparts and callers. Each `HIT` gives entry, return address at the stack pointer and symbol. The probes record only the first hit of each function. A tail jump retains the incoming return address. [The operand recipe](reads.mk) uses separate launches and reports the executed instruction and effective address. No breakpoint launch contributes fault data.
* [sites.tsv](sites.tsv) records the first launch's ordered low addresses for each binary. `seq` omits high addresses and pre-exec events. The map uses GNU readelf and nm, including only symbols whose extent contains the address. [branches.tsv](branches.tsv) lists selected direct calls and jumps extracted with GNU objdump. They are static references. Breakpoints show which entries executed. A lookup can run with no fault.
* [The screen](measure.mk) checks 40 binaries, 221 inputs, two probes and the controller before and after the block. The extra source hashes belong to the frozen manifest. Only the three files on [the list](prior.tsv) run. The controller checks placements in both modes without running Buster. `tools/fault-child` launches `BIN --wf-opt -O2 -w -c INPUT -o OUTPUT` with `PATH=/usr/bin:/bin`, `LC_ALL=C`, `SOURCE_DATE_EPOCH=1700000000` and the original one-pointer, 40-byte padding. Each source produces a fresh, nonempty file. The launcher removes it. No comparison of output contents follows.
* [The transfer manifest](checks/hardware.sha256) records hashes read on the host. The controller manifest was copied into `checks/`. The five lock logs retain CPU activity, load, commands and status. User names, unrelated queue messages and trailing whitespace are removed. A format check with `true`, two perf-format probes with frozen t4s and an early failed awk formatting attempt on a control are excluded from the fixed diagnostic series. No candidate ran in those checks. After the frozen traces, two shell preconditions were split into separate checks to fail closed. No trace selection or launch argument changed.

Original additions use [Apache-2.0 WITH LLVM-exception](../../../LICENSE). The earlier Buster sources, tools, package inputs and corpus retain their [terms](../../../THIRD_PARTY_NOTICES.md). No executables or external corpus files are included.
