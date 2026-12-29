# proj.sh NAME: sets D (folder), FILES (relative to D) and FLAGS as gpucc's scripts/bench.py does (commit 15c7fcf).
proj() {
  I=$R/in
  case $1 in
    zlib)    D=$I/zlib-1.3.1; FILES=$(cd $D; ls *.c | grep -v -x -e example.c -e minigzip.c); FLAGS="-I. -DHAVE_UNISTD_H -D_LARGEFILE64_SOURCE=1";;
    lua)     D=$I/lua-5.4.7/src; FILES=$(cd $D; ls *.c | grep -v -x luac.c); FLAGS="-I. -DLUA_USE_POSIX";;
    zstd)    D=$I/zstd-1.5.6/lib; FILES=$(cd $D; find . -name '*.c' | grep -v /legacy/ | sed 's,^\./,,' | sort); FLAGS="-I. -Icommon -DZSTD_DISABLE_ASM -DXXH_NAMESPACE=ZSTD_";;
    mbedtls) D=$I/mbedtls-2.28.9; FILES=$(cd $D; ls library/*.c); FLAGS="-Iinclude -Ilibrary -D_POSIX_C_SOURCE=200112L";;
    sqlite)  D=$I/sqlite-amalgamation-3470200; FILES="sqlite3.c shell.c"; FLAGS="-I. -D_GNU_SOURCE -DSQLITE_THREADSAFE=1 -DSQLITE_OMIT_LOAD_EXTENSION";;
    ffmpeg)  D=$I/ffmpeg-7.1; FILES=$(cat $I/ff_files.txt); FLAGS="-I. -Icompat/atomics/gcc -Ilibavutil -Ilibavcodec -Ilibavformat -Ilibavfilter -Ilibswscale -Ilibswresample -DHAVE_AV_CONFIG_H -D_ISOC99_SOURCE -D_FILE_OFFSET_BITS=64 -D_LARGEFILE_SOURCE -D_POSIX_C_SOURCE=200112 -D_XOPEN_SOURCE=600 -DPIC";;
    single)  D=$I/single; FILES=c99_torture.c; FLAGS=-I.;;
    zstdu)   proj zstd; FLAGS="$FLAGS -U__GNUC__ -DZSTD_NO_INTRINSICS"; FILES=$(echo $FILES | tr " " "\n" | grep -v zstd_compress.c);;
    zstdp)   proj zstd; D=$I/zstdp/lib; FLAGS="$FLAGS -U__GNUC__ -DZSTD_NO_INTRINSICS";;
    mbedtlsu) proj mbedtls; FLAGS="$FLAGS -U__GNUC__";;
    ffmpegr) D=$I/ffmpeg-7.1; FILES=$(cat $I/ff_files.txt); FLAGS="-I. -Icompat/atomics/gcc -Ilibavcodec -DHAVE_AV_CONFIG_H -D_ISOC11_SOURCE -D_FILE_OFFSET_BITS=64 -D_LARGEFILE_SOURCE -D_POSIX_C_SOURCE=200112 -D_XOPEN_SOURCE=600 -DPIC -std=c17";;
  esac
}
