#!/bin/bash
# alone4b.sh [FLAGS]: every file of the base, the linker, their tests, build/compiler and buster-ld alone, in /home/user/wt-mod4b
S=/tmp/claude-0/s/807251852245/scratchpad; M=$S/m4a; cd /home/user/wt-mod4b; mkdir -p $M/alone4b; rm -f $M/alone4b/*
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
export F="-fsyntax-only -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -march=znver5 -D_GNU_SOURCE -DBUSTER_HOST_STATIC=1 -Wmissing-prototypes $1" M
ls src/buster/*.[ch] src/buster/linker/*.[ch] src/tests/linker/*.[ch] src/tests/*.[ch] src/tests/app/*.c src/*/tools/dev/{call_graph,profile,parallel}*.[ch] src/buster/app/{main,ld}.c src/buster/tools/dev/{floors_input,benchmarks}*.[ch] src/buster/tools/dev/*_benchmark.c src/tests/tools/dev/floors_input.[ch] | grep -v "_resources.c\|tests/isa.c\|linker/client.c\|linker/daemon.c" | xargs -P 4 -I{} sh -c 'x=""; case {} in *.h) x="-x c-header -Wno-pragma-once-outside-header";; esac; clang $F $x {} > $M/alone4b/$(echo {} | tr / _) 2>&1 || echo {}' | sort > $M/alone4b.failed
echo "$(ls $M/alone4b | wc -l) files, $(wc -l < $M/alone4b.failed) fail"; for f in $(head -${2:-12} $M/alone4b.failed); do grep -m2 "error:" $M/alone4b/$(echo $f | tr / _) | cut -c1-230; done
