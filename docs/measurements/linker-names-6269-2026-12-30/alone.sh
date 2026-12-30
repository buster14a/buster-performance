#!/bin/bash
# alone.sh [SYSROOT]: every new file of the linker and its tests alone
M=/work; cd $M/tree; mkdir -p $M/alone; rm -f $M/alone/*
F="-fsyntax-only -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -march=znver5 -DBUSTER_HOST_STATIC=1 -D_GNU_SOURCE -Wmissing-prototypes -Wno-unused-function $1"
export F M
ls src/buster/linker/*.[ch] src/tests/linker/*.[ch] src/tests/process.[ch] src/*/tools/dev/{call_graph,profile,parallel}*.[ch] 2>/dev/null | grep -v "tests/linker/\(client\|daemon\)\.c" | xargs -P 4 -I{} sh -c 'x=""; case {} in *.h) x="-x c-header -Wno-pragma-once-outside-header";; esac; clang $F $x {} > $M/alone/$(echo {} | tr / _) 2>&1 || echo {}' | sort > $M/alone.failed
echo "$(ls $M/alone | wc -l) files, $(wc -l < $M/alone.failed) fail"; for f in $(head -${2:-6} $M/alone.failed); do grep -m2 "error:" $M/alone/$(echo $f | tr / _) | cut -c1-230; done
