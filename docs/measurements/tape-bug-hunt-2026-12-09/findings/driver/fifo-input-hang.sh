#!/bin/bash
# The tape path opens its input (and every include candidate) with a blocking open(): a FIFO hangs it.
B=${B:-/home/user/buster/build/tapehunt/compiler-release}
d=$(mktemp -d); cd $d
mkfifo f.c
(echo 'int x = 1;' > f.c &); sleep 0.2
timeout 10 $B -c f.c -o f.o; echo "tape: rc=$? (124 = hung until the timeout)"
(echo 'int x = 1;' > f.c &); sleep 0.2
timeout 10 $B -c --no-tape f.c -o fn.o; echo "--no-tape: rc=$?"; nm fn.o
(echo 'int x = 1;' > f.c &); sleep 0.2
timeout 10 clang -c f.c -o fc.o; echo "clang: rc=$?"
# an include candidate that is a FIFO
mkfifo inc.h; printf '#if __has_include("inc.h")\nint y;\n#endif\nint x;\n' > has.c; printf '#include "inc.h"\nint x;\n' > use.c
timeout 5 $B -c has.c -o h.o; echo "tape __has_include(fifo): rc=$?"
timeout 5 $B -c --no-tape has.c -o h.o; echo "--no-tape __has_include(fifo): rc=$?"
timeout 5 $B -c use.c -o u.o; echo "tape #include fifo: rc=$?"
timeout 5 $B -c --no-tape use.c -o u.o; echo "--no-tape #include fifo: rc=$?"
