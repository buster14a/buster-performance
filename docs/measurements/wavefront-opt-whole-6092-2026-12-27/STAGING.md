# Toolchain and input checks

Use the directories and packages in [REPRODUCE.md](REPRODUCE.md). The Debian build host has the packages in [toolchain.packages](checks/toolchain.packages). `R` is an absolute path to the working directory. `T` is this published record.

## Matching compilers

The following commands build the small sysroot that accompanies the two static Buster drivers to the timing host. `checks/kitroot` identifies the regular files. The `asm` headers also use relative links to `usr/lib/linux/uapi/x86`.

```sh
set -euo pipefail
export LC_ALL=C
export S="$R/kitroot"
mkdir -p "$S/usr/"{bin,include,lib/x86_64-linux-gnu,lib/gcc/x86_64-linux-gnu/14,libexec/gcc/x86_64-linux-gnu/14,lib/clang/23} "$S/libdep"
inst=$S/usr/lib/gcc/x86_64-linux-gnu/14
cp -L "$(which clang-23)" "$S/usr/bin/clang"
cp -L /usr/bin/{gcc-14,ld,as} "$S/usr/bin/"
cp -a "$(clang -print-resource-dir)/include" "$S/usr/lib/clang/23/"
cp -a /usr/lib/gcc/x86_64-linux-gnu/14/include "$inst/"
cp -L /usr/lib/gcc/x86_64-linux-gnu/14/{crtbegin*.o,crtend*.o,libgcc.a,libgcc_eh.a,libatomic.a} "$inst/"
cp -L /usr/libexec/gcc/x86_64-linux-gnu/14/{cc1,liblto_plugin.so} "$S/usr/libexec/gcc/x86_64-linux-gnu/14/"
cp -L /usr/lib/x86_64-linux-gnu/{crt*.o,libm.a,libm-[0-9]*.a,libmvec.a,libc.a,libc_nonshared.a,libpthread.a,libdl.a,librt.a} "$S/usr/lib/x86_64-linux-gnu/"
dpkg-query -W gcc-14 gcc-14-base binutils libc6-dev linux-libc-dev libcrypt-dev libgcc-14-dev >checks/toolchain.packages
dpkg -L libc6-dev linux-libc-dev libcrypt-dev |grep '^/usr/include/'|grep -v -- '-linux-gnu' >checks/inc.list
dpkg -L libc6-dev linux-libc-dev libcrypt-dev |grep '^/usr/include/x86_64-linux-gnu/' >>checks/inc.list
(cd /; sed 's@^/@@' "$R/checks/inc.list"|tar --no-recursion -cf - -T -) |tar xf - -C "$S"
for name in libbfd-2.44-system.so libsframe.so.1 libctf.so.0 libjansson.so.4 libmpc.so.3 libisl.so.23 libmpfr.so.6 libgmp.so.10;do cp -L "/usr/lib/x86_64-linux-gnu/$name" "$S/libdep";done
mkdir -p "$S/usr/lib/linux/uapi"
cp -a /usr/lib/linux/uapi/x86 "$S/usr/lib/linux/uapi/"
test -z "$(find kitroot -xtype l -print -quit)"
sha256sum --quiet -c "$T/checks/kitroot"
```

On the 9700X the system Clang and GCC were 23.1.1 and 16.2.1 respectively. The timed builds use explicit paths to the staged 23.1.4 and 14.2.0. The archive includes no system loader or shared libc. Both toolchains run on the 9700X's shared libc. Static links for Buster, Clang and GCC use the staged headers, startup files, math library, libc and GNU ld.

## FTLC

The build used a Debian user namespace with a private temporary directory and no home directory or network. Install `bc` in that namespace or put a copy in its working directory. With the published FTLC checkout exported under `src` inside a new directory `F`, the commands were as follows.

```sh
cp "$ft/scripts/build-ftlc.sh" "$F/"
cp apt/root/usr/bin/bc "$F/"
bwrap --unshare-all --die-with-parent --new-session --clearenv --setenv PATH /work:/usr/bin:/bin --setenv LC_ALL C --setenv HOME /tmp \
    --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib --symlink usr/lib64 /lib64 \
    --proc /proc --dev /dev --tmpfs /tmp --bind "$F" /work --chdir /work /bin/bash ./build-ftlc.sh /work/src
cmp "$F/src/build/stage2" "$F/src/build/stage3"
(cd "$F/src"; sha256sum build/stage{2,3}; grep x64-linux checksums.txt) | cmp - "$T/checks/bootstrap"
cp "$F/src/build/stage2" "$F/ftlc"
```

For the isolated static builds, copy the same source trees and `speedtest1.c` into `F`. Add the following options to the same `bwrap` invocation above, after `--chdir /work` and before its command.

```text
--ro-bind "$R/kitroot" /work/kitroot --ro-bind "$R/base-bin" /work/base-bin
--ro-bind "$R/tools/compile" /work/compile --setenv LD_LIBRARY_PATH /work/kitroot/libdep
```

Run the static `build` example in [REPRODUCE.md](REPRODUCE.md), using `./compile` inside the sandbox. On the measurement host I used the published [sandbox wrapper](../ftlc-comparison-2026-12-26/scripts/sandbox.sh), inside the shared lock. It unshares the network and mount namespaces and hides the home directory except for the session's own comparison kit.

## Output oracles

Establish the references from `clang2`, layout zero, before timing. Use the same input paths for every executable, especially for the linker's output names. For the six-program run this is the untimed check below. On the `d` builds the local check covers the first eight workloads. Their two RAD executables are hard links to the already checked ones. On the measurement host [whole](../wavefront-frame-places-6292-2026-12-26/kit/whole) repeats the Clang reference and checks every timed answer before recording the counters.

```sh
source kit/runner
d=$R/probe/whole
mkdir -p "$d/ref"
for a in clang2 main o0 clang3 gcc2 gcc3; do
for k in {0..7};do
for b in st arithmetic calls closures strings tables bz zl rad link; do
prepare "$a" "$b" "$k"
(cd "$work"; timeout -k 2 45 "$exe" "${args[@]}" <"$input" >"$output")
case $b in
st) grep '^Verification Hash: ' "$output" >"$d/hash";f=(hash);;
rad) f=(test.rdi);;
link) f=(output.exe output.rdi output.pdb);;
bz) f=(output); bzip2 -dc "$output"|cmp - "$input";;
zl) f=(output); gzip -dc "$output"|cmp - "$input";;
*) f=(output);;
esac
for x in "${f[@]}";do
test -s "$d/$x"
if [[ $a = clang2 && $k = 0 ]];then cp "$d/$x" "$d/ref/$b.$x";fi
cmp "$d/$x" "$d/ref/$b.$x" || { echo "failed $a $k $b $x";exit 1; }
done
printf '%s\t%s\t%s\tOK\n' "$a" "$k" "$b" >>"checks/$a.oracles"
done
done
echo "$a passed"
done
```

`prepare` and `answer` come from the [published runner](../wavefront-frame-places-6292-2026-12-26/kit/runner). [Reference digests](checks/oracles) are over the actual comparison files, including the complete SQLite verification line. The programs do the following work.

| Program | Work | Compared bytes |
|---|---|---|
| SQLite | `speedtest1 --size 25 --verify --testset main` in memory | Verification hash and length |
| Lua | Arithmetic, calls, closures, strings and tables with `luai_makeseed(L)=0x5eedu` | Standard output of each script |
| bzip2 | `-c` on the first 1,572,864 bytes of `sqlite3.c` | Complete stream and decompression |
| zlib | `minigzip -c` on its first 4,194,304 bytes | Complete stream and decompression |
| radbin | Produce RDI from the common debug SQLite executable with one worker | Entire RDI |
| radlink | 241 COFF objects, `/BREPRO /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1` | Entire PE, RDI and PDB |

Run each static executable inside the sandbox against the same reference files. For all three link orders (two for SQLite), use `bin/ARM.st.K`, `bin/ARM.lua.K`, `bin/ARM.bz.K` and `bin/ARM.zl.K` under `out/static`. The [88 executable hashes](checks/static-bin) are from the successful comparisons. All orders use the same program sources. Both FTLC modes compiled and ran the first four programs. [radbin](checks/f3.rad) needs missing x86 intrinsics and [radlink](checks/f3.link) needs the same prebuilt assembly objects as the other compilers. I left both unchanged and excluded them from the static score.

## Checking the RAD paths

For each set of timings, all compilers write to **the same paths** as that turn's reference. The harness removes each previous output first. The SQLite verification line, the five Lua outputs and both compressed streams also matched the local reference hashes on all eight turns.

RAD output includes paths. In a separate local check, changing only the working directory changed the RDI from radbin for the same input bytes. Changing only the output directory changed all three outputs from radlink. The PE contains the PDB and RDI paths. The original staging checks used another directory. Keeping a single staging hash for these outputs across different paths would reject correct results.

I used a local, network-isolated mount namespace with the staged `bin`, `coff` and `common` directories mounted read-only at the measurement paths. For the invocation, arguments and hashes see [the first log](runtime/regular-0.log), [the runner](../wavefront-frame-places-6292-2026-12-26/kit/runner) and [the replay](checks/path-replay). The relative input for radbin was `common/debug` from the directory `/home/david/buster-fast-bench/6092-codex-6b30f2` inside the namespace. The working directory for radlink was its `coff` subdirectory. With no change to the binaries or inputs I reproduced the one distinct radbin RDI and all eight sets of linker outputs from the local Clang -O2 reference at layout 0. I checked the resulting 32 entries against their corresponding hashes on the host. This replay is a cross-check of the reference. Every timed comparison checks the full bytes using `cmp` on the host.

For additional checks, use the same output test in the dynamic loop for `dclang2 dgcc2 dclang3 dgcc3` and the eight non-RAD workloads. Keep the existing Clang -O2 reference files. In the static sandbox copy those reference files to `ref`, the test scripts to `lua` and both compression inputs to `common`. After the static build run these checks with `set -eo pipefail` in the sandbox.

```sh
for p in st lua bz zl; do
    n=3
    if [ "$p" = st ]; then n=2; fi
    for a in main o0 clang2 gcc2 clang3 gcc3 f3 f0; do
        for ((i=0;i<n;++i)); do
            x=out/static/bin/$a.$p.$i
            case $p in
                st) timeout 30 "$x" --size 25 --verify --testset main | grep '^Verification Hash: ' | cmp - ref/st.hash;;
                lua) for b in arithmetic calls closures strings tables; do timeout 30 "$x" "lua/$b.lua" | cmp - "ref/$b.output"; done;;
                bz) timeout 30 "$x" -c <common/book | cmp - ref/bz.output;;
                zl) timeout 30 "$x" -c <common/long | cmp - ref/zl.output;;
            esac
            sha256sum "$x"
        done
    done
done
```

Save the output of this check, sorted by filename. The [stored list](checks/static-bin) identifies all 88 binaries that passed. Each Lua executable has five tests, so there are 184 program runs here. The other preflights cover 480 ordinary and 256 default-option runs. The 64 duplicate RAD entries reuse the common binaries and have no separate preflight.

## Checking main after #6552

I rebuilt the two drivers from a clean [`5fa706482`](https://github.com/buster14a/buster/commit/5fa706482c7a20bfcda6522cb5ef19ffd2a84f51). This includes #6552's C lowering work. The compiler objects and binaries have [new hashes](checks/drivers.sha). The [separate #6504 study](../wavefront-6504-hot-cold-l1i-diet-2026-12-27/) compares its compile times with the same base as here.

I used the [original driver and program build commands](REPRODUCE.md#dynamic-executables) from the same directory, with `fresh` in place of `main` and `freshcc` in place of `o0`. The [file comparison](checks/5fa706482.tsv) covers both levels, 61 translation units at each and 48 linked layouts at each. In the filename column, substitute the arm name for `VAR`.

* 120 objects and 80 executables matched exactly.
* The remaining two objects and 16 executables are all radlink. [Each timestamp](checks/stamps.tsv) consists of the NUL-terminated time and date, at the same byte offsets in both copies of each file. For those files the final column is the SHA-256 after [clearing the one timestamp](tools/stamp.c) on both sides. All bytes outside that range agree.
* I also [ran all 16 rebuilt linkers](checks/link-recheck) with the same inputs and output paths used in the original local check. Each run reproduced all bytes of the EXE, PDB and RDI from Clang -O2.

This check covers generated code for the dynamic comparisons. The source-to-object, static, budget and profile measurements remain specific to `afae25a2c`.
