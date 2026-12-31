# Reproducible relink and manifest recipe for Validation 2 (`injected/`)

> **Artificial test data / harness validation only — never PR or queue evidence.**
> This procedure modifies **only** disposable `head/p*/buster-cc` copies inside the separate disposable sweep directory `build/sweep-7192-injected/`. It leaves the `buster` repository, compiler sources, original compiler objects, `base/p*/buster-cc` binaries, and all shipped executables completely untouched.

All commands run from the `buster` repository root (`<repo-root>`) checked out at `8e96a9df2db71c3b0e950b32b606632913023cd5` (merge base with `origin/main`: `2e171310fce52cd0307a8fbc513c6270e79eb66e`), with pinned inputs in `/tmp/wf-inputs` and pinned upstream LLVM/Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`) staged via `session-toolchain` (`relink-recipe.txt` records the exact resolved `TOOLCHAIN_DIR`, `HOST_FLAGS`, `COMPILE_FLAGS`, and `LINK_FLAGS`).

## 1. Build fresh unmodified sweep directory and preserve original manifest (sanitized actual commands)

```sh
export XDG_RUNTIME_DIR=/run/user/1000
SWEEP_DIR=build/sweep-7192-injected
DELAY_DIR=build/delay-7192
OUT=build/evidence-7192/val2-injected

# Build wf_bench once using the pinned Clang 23.1.4 binary (same binary as Validation 1)
CLANG2314="$HOME/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang"
"$CLANG2314" -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Isrc src/buster/tools/dev/bench.c -o build/wf_bench -lm

# Build fresh unmodified sweep directory (16 drivers: 8 pads base + 8 pads head)
rm -rf "$SWEEP_DIR" "$DELAY_DIR"
mkdir -p "$DELAY_DIR" "$OUT"
CORES_TITLE="buster #7192 injected base build" CORES_LINK="https://github.com/buster14a/buster/pull/7209" \
  cores -n 4 -- build/wf_bench --sweep build "$SWEEP_DIR" /tmp/wf-inputs 2>&1 | tee "$OUT/sweep-build-orig.log"

# Preserve original pre-injection manifest (identity f49c63c17c31a4e4)
cp "$SWEEP_DIR/manifest" "$OUT/manifest.orig"
sha256sum "$SWEEP_DIR/manifest" | tee "$OUT/manifest.orig.sha256"

# Verify all 8 base binaries match Validation 1 byte-for-byte
for p in 0 528 1056 1584 2112 2640 3168 3696; do
    cmp -s "build/sweep-7192-control/base/p${p}/buster-cc" "$SWEEP_DIR/base/p${p}/buster-cc"
done
```

## 2. Assemble the disposable 200,000 ns entry object (sanitized actual commands)

Copy `wf_delay.S` from this directory into `build/delay-7192/wf_delay.S` and assemble with the same pinned Clang 23.1.4 binary:

```sh
"$CLANG2314" -c "$DELAY_DIR/wf_delay.S" -o "$DELAY_DIR/wf_delay.o"
sha256sum "$DELAY_DIR/wf_delay.S" "$DELAY_DIR/wf_delay.o" | tee "$OUT/delay-object.sha256"
```

Expected hashes:
- `wf_delay.S`: `3f424366ba94380c013075d451c9d60d1796d617ec3d7ff0f5082ab73db2f789`
- `wf_delay.o`: `879b291c4dbb7d3b075cb194d44f535093f8afb254498ba54282667fb4c41304`

## 3. Recreate untouched compiler `.o` objects, verify unmodified relink against `base`, and relink ONLY disposable `head` copies (sanitized actual commands)

```sh
DFLAGS="$SWEEP_DIR/src-head/src/buster/app/drivers.flags"
COMPILE_FLAGS=$(awk '$1=="buster-cc" && $2=="compile" { $1=""; $2=""; sub(/^  */, ""); print }' "$DFLAGS")
LINK_FLAGS=$(awk '$1=="buster-cc" && $2=="link" { $1=""; $2=""; sub(/^  */, ""); print }' "$DFLAGS")
HOST_FLAGS=$(cat "$SWEEP_DIR/head.host")
TOOLCHAIN_DIR=$(cat "$SWEEP_DIR/head.path")

CORES_TITLE="buster #7192 injected head relink" CORES_LINK="https://github.com/buster14a/buster/pull/7209" \
  cores -n 4 -- bash -euo pipefail -c '
    SWEEP_DIR="'"$SWEEP_DIR"'"
    DELAY_DIR="'"$DELAY_DIR"'"
    TOOLCHAIN_DIR="'"$TOOLCHAIN_DIR"'"
    HOST_FLAGS="'"$HOST_FLAGS"'"
    COMPILE_FLAGS="'"$COMPILE_FLAGS"'"
    LINK_FLAGS="'"$LINK_FLAGS"'"
    # Pinned upstream Clang 23.1.4 + lld from session-toolchain precede system PATH
    export PATH="$TOOLCHAIN_DIR:$PATH"
    mkdir -p "$DELAY_DIR/objs"
    build_pad() {
        local p="$1"
        local obj="$DELAY_DIR/objs/p${p}"
        mkdir -p "$obj"
        (
            cd "$SWEEP_DIR/src-head"
            # 1) Compile untouched buster-cc.o and buster-cc-pad.o using exact wfs_driver flags
            clang $HOST_FLAGS $COMPILE_FLAGS -DBUSTER_WF_HOT_PAD_BYTES="$p" -Isrc -c src/buster/app/cc.c -o "$OLDPWD/$obj/buster-cc.o"
            clang -DWF_PAD_BYTES="$p" -c src/buster/tools/dev/pad.c -o "$OLDPWD/$obj/buster-cc-pad.o"
            # 2) Link unmodified and prove byte-for-byte identity with base/p${p}/buster-cc
            clang "$OLDPWD/$obj/buster-cc-pad.o" "$OLDPWD/$obj/buster-cc.o" -o "$OLDPWD/$obj/buster-cc.unmodified" $LINK_FLAGS
            cmp -s "$OLDPWD/$obj/buster-cc.unmodified" "$OLDPWD/$SWEEP_DIR/base/p${p}/buster-cc"
            # 3) Relink ONLY the disposable head/p${p}/buster-cc copy with wf_delay.o + -Wl,-e,wf_delay_start
            clang "$OLDPWD/$obj/buster-cc-pad.o" "$OLDPWD/$obj/buster-cc.o" "$OLDPWD/$DELAY_DIR/wf_delay.o" \
                -o "$OLDPWD/$SWEEP_DIR/head/p${p}/buster-cc" $LINK_FLAGS -Wl,-e,wf_delay_start
        )
    }
    export -f build_pad
    export SWEEP_DIR DELAY_DIR TOOLCHAIN_DIR HOST_FLAGS COMPILE_FLAGS LINK_FLAGS
    printf "%s\n" 0 528 1056 1584 2112 2640 3168 3696 | xargs -P 4 -I {} bash -c "build_pad {}"
'
```

Note on initial error: the first attempt looked for `src/buster/compiler/drivers.flags` (`EXIT: 2`); the actual path in `src-head` is `src/buster/app/drivers.flags`, used above (`EXIT: 0`; all 8 unmodified relinks matched `base` byte-for-byte, hashes recorded in `object-and-binary-hashes.log`).

## 4. Recompute altered manifest with actual delayed head hashes and verify distinct identity (sanitized actual commands)

```sh
(
    cd "$SWEEP_DIR"
    export LC_ALL=C
    header=$(head -n 1 manifest)
    {
        echo "$header"
        sha256sum wf_bench base/*/buster-cc head/*/buster-cc
        find -L wavefront-inputs -name .git -prune -o -path 'wavefront-inputs/raddebugger/*' -prune -o -type f -print0 \
            | sort -z | xargs -0 sha256sum | sha256sum | sed 's/-$/wavefront-inputs/'
    } > manifest.new
    mv manifest.new manifest
)
cp "$SWEEP_DIR/manifest" "$OUT/manifest"
sha256sum "$SWEEP_DIR/manifest" | tee "$OUT/manifest.sha256"
test "$(cut -c1-16 "$OUT/manifest.orig.sha256")" != "$(cut -c1-16 "$OUT/manifest.sha256")"

# Exact self-check matching wfs_hold on benchpress
(
    cd "$SWEEP_DIR"
    export LC_ALL=C
    {
        head -n 1 manifest
        sha256sum wf_bench base/*/buster-cc head/*/buster-cc
        find -L wavefront-inputs -name .git -prune -o -path 'wavefront-inputs/raddebugger/*' -prune -o -type f -print0 \
            | sort -z | xargs -0 sha256sum | sha256sum | sed 's/-$/wavefront-inputs/'
    } | cmp -s - manifest
)
```

Result: original `manifest.orig` identity `f49c63c17c31a4e4` -> altered `manifest` identity `5cbbd818f13104d6` (`MANIFEST_SELF_CHECK=PASS`, `EXIT: 0`).

## 5. Pre-send placement, static ELF, `strace`, mode, and corpus output equivalence checks (sanitized actual commands)

- **Placements (all 8 pads on each side, explicit relative paths from `<repo-root>`):**
```sh
build/wf_bench --check-placements \
    build/sweep-7192-injected/base/p0/buster-cc \
    build/sweep-7192-injected/base/p528/buster-cc \
    build/sweep-7192-injected/base/p1056/buster-cc \
    build/sweep-7192-injected/base/p1584/buster-cc \
    build/sweep-7192-injected/base/p2112/buster-cc \
    build/sweep-7192-injected/base/p2640/buster-cc \
    build/sweep-7192-injected/base/p3168/buster-cc \
    build/sweep-7192-injected/base/p3696/buster-cc \
    ::: \
    build/sweep-7192-injected/head/p0/buster-cc \
    build/sweep-7192-injected/head/p528/buster-cc \
    build/sweep-7192-injected/head/p1056/buster-cc \
    build/sweep-7192-injected/head/p1584/buster-cc \
    build/sweep-7192-injected/head/p2112/buster-cc \
    build/sweep-7192-injected/head/p2640/buster-cc \
    build/sweep-7192-injected/head/p3168/buster-cc \
    build/sweep-7192-injected/head/p3696/buster-cc
```
- **Static ELF & non-timed `strace` probe:** see `static-elf-check.log`, `strace-probe-full.log`, `strace-probe-summary.log`, and `commands-and-statuses.log` steps `6a`–`6b`.
- **Mode & corpus output equivalence (preserving the initial wrong path error in `mode-and-output-check.log`):**
  1. Initial script passed all 8 pad mode checks (`p0..p3696`), then exited `1` on the wrong path `/tmp/wf-inputs/corpus/sqlite3.c` (`fatal error: wavefront compile failed (/tmp/wf-inputs/corpus/sqlite3.c): cannot open source file`, retained verbatim in `mode-and-output-check.log`).
  2. First follow-up (`EXIT: 0`) verified byte-identical `.o` outputs for `/tmp/wf-inputs/corpus/sqlite/sqlite3.c` (`-I/tmp/wf-inputs/corpus/sqlite`, `sha256=64202104...`) and `/tmp/wf-inputs/raddebugger/src/shell/shell.c` (`sha256=a6671e0e...`, selected first by `find /tmp/wf-inputs -name shell.c | head -1`).
  3. Second follow-up (`EXIT: 0`) explicitly verified byte-identical `.o` output for the pinned SQLite shell corpus `/tmp/wf-inputs/corpus/sqlite/shell.c` (`-I/tmp/wf-inputs/corpus/sqlite`, `sha256=79e77a6b...`). All three outputs remain appended in chronological order in `mode-and-output-check.log`.
