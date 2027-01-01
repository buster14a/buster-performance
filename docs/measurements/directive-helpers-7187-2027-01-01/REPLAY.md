# Replay the directive-helper trial

## Check the archived results without a benchmark host

Use the directory containing this file in a Git checkout. Keep both sibling records, [Trial 4](../shared-lexer-readiness-7187-2027-01-01) and [the first shared lexer experiment](../shared-lexer-7187-2027-01-01), beside it. The [pins](pins.sha256) select their inputs at [71099b465a](https://github.com/buster14a/buster-performance/commit/71099b465a314b1850dd631402507d63c24c3864). GNU Make, Bash, GNU coreutils, awk, sed, grep, diff and a C17 compiler are sufficient for the offline decision.

```sh
make replay
```

A successful replay means the recorded decision reproduced. `make replay REQUIRE_PASS=1` additionally requires a clean fault screen. Neither command starts a compiler under test. The [reader](decide.c) uses integer middle-pair sums, checks the launch receipts, reproduces the table and enforces the recorded stopping point. [Corruption checks](negative.mk) work on temporary copies after digest verification. A damaged stream must give exit 2, distinct from a measured miss at exit 1.

To reconstruct the *old* selection from scratch, run `make history`. This optional step needs Git with access to the [historical raw data](https://github.com/buster14a/buster-performance/tree/55ec31c202/docs/measurements/shared-lexer-readiness-7187-2027-01-01/units). It retrieves only the 16 child streams in a blob-filtered checkout, checks their sizes, Git IDs and SHA-256 digests, and runs Trial 4’s own C reader. [The result](checks/history.log) must match every row before filtering the four cases. The new screen has its own observations.

## Rebuild the images

Use a clone of [Buster](https://github.com/buster14a/buster/tree/f52284f647) containing `f52284f6477a5f5e152c898d10e7bf29f80410f1`, with upstream LLVM 23.1.4 first on PATH. The [pinned compiler and start files](../shared-lexer-readiness-7187-2027-01-01/build/packed.log) matter for byte reproduction. Set `BUSTER` to the absolute clone path and `rec` to the absolute directory containing this file. Use a fresh build directory. These commands create disposable source trees from Git archives. They do not edit the clone.

The [library receipt](build/library.log) includes the first, rejected links. The Arch build machine upgraded glibc between the two experiments. The earlier package is `glibc-2.44+r95+ga19add984c22-2-x86_64_v4.pkg.tar.zst`. On a host with this package in the cache, use the commands below to select just its static archive in a local directory. With the recorded `libc.a` already installed, omit the extraction and the `LIBDIR` argument. No package installation is necessary.

```bash
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
pkg=/var/cache/pacman/pkg/glibc-2.44+r95+ga19add984c22-2-x86_64_v4.pkg.tar.zst
echo "57c098d502b22dedf1181597eaf6390a3478a41a948f42ab26672a607ee82c21  $pkg" | sha256sum -c -
mkdir library
tar --zstd -C library -xf "$pkg" usr/lib/libc.a
export CORES_TITLE='Buster #7187 directive helper replay'
export CORES_LINK=https://github.com/buster14a/buster/issues/7187
cores -n 2 -- make -j2 -f "$rec/build/experiment.mk" BUSTER="$BUSTER" LIBDIR="$PWD/library/usr/lib" verify-images
cores -n 1 -- make -f "$rec/build/audit.mk" BUSTER="$BUSTER" audit
```

Use the `cores` prefix where the owner's queue is installed. Over SSH on the build host set `XDG_RUNTIME_DIR=/run/user/$(id -u)` before using it. To regenerate Trial 4’s order and linker inputs from the two original builds, run `make -s -f "$rec/../shared-lexer-readiness-7187-2027-01-01/build/release.mk" check-layout` in the same directory. [Regeneration log](build/layout.log).

The [build recipe](build/experiment.mk) calls the previous release recipe first. It verifies all 16 historical executables and the CRT variant, copies the shared tree, then applies [the incremental patch](build/helpers.patch) with zero fuzz. Each new pair uses one direct object. The private optimizer is the original t4p object. Both links keep their original link flags, scripts, symbol orders and optimizer-specific block profiles. The 2,112-byte shift preserves the modulo-64 object phase and always gets its own pad object. Intermediate files contain absolute DWARF build paths. Use the linked image digests across directories. The local object manifest checks that the build and audit see the same inputs.

### Rebuild with isolated dependency files

To avoid relying on the build host's installed glibc or GCC, use the [three exact CachyOS packages](build/packages.sha256). The C archive came from the build host’s saved `cachyos-znver4` package. A different package **with the same filename** from the generic x86-64-v4 archive has SHA-256 starting `03420198` and contains the wrong `libc.a` (`2aa9e6c7`). The [required archive](build/runtime.sha256) starts `ba925a46`. The two packages even report the same version and PKGBUILD hash. Use the complete package hashes before unpacking.

On Debian 13 with LLVM 23.1.4, GNU tar and zstd, set `PACKAGES` to an absolute directory holding those files. In an empty directory run

```bash
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
make -s -f "$rec/build/unpack.mk" PACKAGES="$PACKAGES" unpack
make -sj2 -f "$rec/build/sysroot.mk" SYSROOT="$PWD/sysroot" BUSTER="$BUSTER" verify-images
```

This extracts the headers, three CRT objects from glibc and four GCC link inputs, plus the static C archive. Clang and LLD remain the upstream LLVM binaries. The [Debian receipt](checks/debian.log) confirms all 32 images match the staged files byte for byte. The binaries being reconstructed are never run on the rebuild host.

### Other static checks

From the same directory with the four builds present, `make -s -f "$rec/build/calls.mk" calls` regenerates [the cross-unit branches](checks/calls.tsv) and [linked sections](checks/sections.tsv) with GNU objdump and readelf. The test scans each optimizer function's direct branches and matches all 15 target addresses to the linked owner symbols. To reproduce the rejected prototype's three lost references, run `cores -n 1 -- make -s -f "$rec/review/eleven.mk" BUSTER="$BUSTER" LIBDIR="$PWD/library/usr/lib" rejected`. This compiles only the discarded direct object and checks the missing names and counts against [the original finding](review/eleven.log).

In an empty directory on the Debian build host, `make -s -f "$rec/build/ir.mk" BUSTER="$BUSTER" ir` regenerates the pre-optimization ownership table and all 15 interface signatures. It uses Python 3 for the previous experiment's existing IR reader. The added code supplies the new patch, selects the frozen order and checks both sides' argument and result types.

## Prepare the launcher and sources

Set `images` to the directory containing the four sets of images. In a separate empty directory on Debian 13 with the [recorded LLVM and system tools](../shared-lexer-readiness-7187-2027-01-01/token/toolchain.txt), run the three steps in order. The first builds the original C launcher with the original diffs and the active-symbol placement checker. The second uses Buster's pinned fetcher for [c-testsuite](https://github.com/c-testsuite/c-testsuite/tree/5c7275656d751de0e68b2d340a95b5681858ed07) and checks Trial 4’s complete corpus digest. The third installs the controller. The lock wrapper differs from the original in its identifying labels.

```bash
set -euo pipefail
make -f "$rec/prepare.mk" BUSTER="$BUSTER" prepare inputs controller
mkdir -p stage/bins
for name in t4p t4s t5p t5s; do
    for p in 0 528 1056 1584 2112 2640 3168 3696; do
        file="$name/p$p/buster-cc"
        install -D -m 755 "$images/$file" "stage/bins/$file"
    done
done
(cd stage/bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256)
```

Transfer the contents of `stage/` without Git metadata to a new private directory on the Ryzen 7 9700X. The absolute directory name must be 53 bytes to reproduce the argument footprint. The list digests identify absolute paths, so a different directory name with the same length gives a new list digest. Source and executable digests are independent of that name.

## Fresh hardware run

Only a **new reproduction** starts this sequence. Never pool repetitions with the recorded campaign. Run from the 9700X stage. Each block acquires its own `exclusive.sh` hold with a 110-second timeout. The commands require CPU 2 alone, the sibling offline, 4 KiB pages and normal ASLR. Run the controller outside any existing hold.

```bash
set -euo pipefail
make -sf measure.mk focus
if test ! -f STOP; then
    make -sf measure.mk all-files
fi
cat results.tsv
```

The [plan](PLAN.md) fixes the order. The [controller](measure.mk) and [recorder](capture.c) verify the source, launcher and image manifests, check all placements, copy the programs to distinct files in `/dev/shm`, and write each block once. The launcher passes `-O0` or `--wf-opt -O2`, then `-w -c INPUT -o OUTPUT`. Its clean environment contains `PATH=/usr/bin:/bin`, `LC_ALL=C`, `SOURCE_DATE_EPOCH=1700000000` and the Trial 4 padding. The child sees 12 pointers and 332 or 341 string bytes for c-testsuite. The tiny path is 49 bytes shorter. Each child must write a new regular, nonempty file. The recorder retains its length and discards the file. No output equality is inferred.

Each of the four executable copies is used seven times per input. The [reader](decide.c) checks the expected slot, process count, input-list digest, argument footprint, copy digest, inode and sum of child counts. Major faults, malformed rows, duplicate copies, failed commands and missing or surplus samples invalidate the block. The veto uses each program's own 28-launch median at one file, placement and level. The paired counts describe repeatability only. A `STOP` file ends the trial. A failed command is an error even if no `STOP` file was written.

The [output and sweep procedures](../shared-lexer-readiness-7187-2027-01-01/REPLAY.md) are conditional on passing the **entire** screen. They are outside a stopped replay. A passing run would still require identical objects and diagnostics before any timing decision.

## Provenance

Original additions use [Apache-2.0 WITH LLVM-exception](../../../LICENSE). The patch is against the Buster sources and Trial 4 patch named above. The wrappers reuse Buster's own probes, readers and compiler flags at the [recorded revisions](pins.sha256). Source notices and [component terms](../../../THIRD_PARTY_NOTICES.md) remain in effect. The external package, compiler executables, original source corpus and object files are excluded.
