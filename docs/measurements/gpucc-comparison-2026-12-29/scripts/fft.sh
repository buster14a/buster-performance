#!/bin/bash
# fft.sh SRC: links one of FFmpeg's test programs with gcc's, buster-cc's and buster-opt's libavutil and libswscale; compares output and status.
S=/tmp/claude-0/s/222835166050/scratchpad; cd $S/corpora/ffmpeg-7.1; n=$(echo ${1%.c} | tr / _); o=$S/ffobj/t/$n; F="-I. -DHAVE_AV_CONFIG_H -D_ISOC11_SOURCE -D_FILE_OFFSET_BITS=64 -D_LARGEFILE_SOURCE -D_POSIX_C_SOURCE=200112 -D_XOPEN_SOURCE=600 -std=c17 -w"
gcc -O1 $F -c $1 -o $o.o 2>/dev/null || { echo "NOBUILD $1"; exit; }
gcc -no-pie $o.o libswscale/libswscale.a libavutil/libavutil.a -lm -lpthread -latomic -o $o.gcc 2>/dev/null || { echo "NOLINK $1"; exit; }
timeout 25 $o.gcc < /dev/null > $o.gcc.out 2>&1; g=$?; timeout 25 $o.gcc < /dev/null > $o.gcc2.out 2>&1
[ $g = 124 ] && { echo "SLOW $1"; exit; }; cmp -s $o.gcc.out $o.gcc2.out || { echo "UNSTABLE $1"; exit; }
r="$1 status=$g bytes=$(stat -c %s $o.gcc.out)"
for a in cc opt; do if gcc -no-pie $o.o $S/ffobj/libswscale.$a.a $S/ffobj/libavutil.$a.a -lm -lpthread -latomic -o $o.$a 2> $o.$a.ld; then timeout 60 $o.$a < /dev/null > $o.$a.out 2>&1; x=$?; if [ $x = $g ] && cmp -s $o.gcc.out $o.$a.out; then r="$r $a=same"; else r="$r $a=DIFF($x)"; fi; else r="$r $a=LINKFAIL"; fi; done; echo "$r"
