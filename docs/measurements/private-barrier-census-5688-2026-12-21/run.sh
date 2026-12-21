#!/usr/bin/env bash
# buster#5688's census, as run in a cloud container (Intel Xeon with AVX-512, Ubuntu 24.04, glibc 2.39, clang 23.1.8).
# Static counts over WFIRBIN1 dumps: no timing, so no 9700X lock. BUSTER is a checkout of buster at e5323c4bb.
set -euo pipefail
BUSTER=${BUSTER:?checkout of buster14a/buster at e5323c4bb}
W=${W:?work directory}
here=$(cd -- "$(dirname -- "$0")" && pwd)
mkdir -p "$W/bin" "$W/dumps"
I="$W/inputs"
[ -d "$I" ] || bash "$BUSTER/tools/ci/fetch-wavefront.sh" "$I"   # needs zstd
clang -std=c17 -O3 -march=native -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function \
    -I"$BUSTER/src" -I"$BUSTER/tools/wavefront" "$BUSTER/tools/wavefront/wf_opt_b1_test.c" -o "$W/bin/wf_opt_b1_test" -lm
clang -std=c17 -O2 -march=native -fno-strict-aliasing -Wall -Wextra -Wno-unused-function \
    -I"$BUSTER/src" -I"$BUSTER/tools/wavefront" "$here/wf_private_mem_census.c" -o "$W/bin/census" -lm
B="$W/bin/wf_opt_b1_test"
# wf_gates' sqlite and lua dump lines.
"$B" --file "$I/corpus/sqlite/sqlite3.c" --require-fn sqlite3VdbeExec --require-fn yy_reduce \
    --dump-bin "$W/dumps/sqlite3.wfir" -w "-I$I/corpus/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
"$B" --file "$I/lua/src/lvm.c" --require-fn luaV_execute --dump-bin "$W/dumps/lvm.wfir" \
    -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
# RAD: wf_gates' system-header layout (-nostdinc, clang's resource directory, glibc's). Two departures from the
# 9700X's frozen headers: clang 23's avx512fp16intrin.h/avx512vlfp16intrin.h declare three _mm*_set1_pch functions
# with a _Float16 _Complex parameter, which the wavefront refuses, so a copy of the resource directory takes float
# there (no RAD code calls them); and --no-verify, because this glibc's headers trip the #5568 call-signature check
# in str8_cstring_capped. Needs libfreetype-dev, libx11/xext/xfixes/xrandr/xi/xcursor/xinerama-dev, libgl/egl/gles-dev.
R="$(clang -print-resource-dir)"
rm -rf "$W/clanginc" && cp -r "$R/include" "$W/clanginc"
sed -i 's/_Float16 _Complex __h/float __h/; s/_Float16 _Complex h)/float h)/' "$W/clanginc/avx512fp16intrin.h" "$W/clanginc/avx512vlfp16intrin.h"
mkdir -p "$I/raddebugger/build"
(cd "$I/raddebugger/build" && "$B" --file ../src/raddbg/raddbg_main.c --no-verify --dump-bin "$W/dumps/raddbg.wfir" \
    --unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf \
    -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
    -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$W/clanginc" \
    -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
(cd "$W/dumps" && sha256sum lvm.wfir raddbg.wfir sqlite3.wfir)
"$W/bin/census" "$W/dumps/sqlite3.wfir" "$W/dumps/lvm.wfir" "$W/dumps/raddbg.wfir" > "$W/census.md"
