RD=$(clang -print-resource-dir)/include
FT=$(pkg-config --cflags freetype2)
RF=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -U__TIME__ '-D__TIME__="00:00:00"' -nostdinc -I../src -I../local $FT -isystem $RD -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
