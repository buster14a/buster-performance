#!/usr/bin/env bash
cd "$(dirname "$0")"
one() { c=$1; if ./build1.sh $c 2> out/$c.build.err; then for u in raddbg radbin lnk; do ./run1.sh $c $u > out/$c.$u.size 2>&1 || echo "RUNFAIL $c $u"; done; echo "done $c"; else echo "BUILDFAIL $c"; fi; }
export -f one; nice xargs -P 3 -I{} bash -c 'one {}' < all.txt; echo "ALL FINISHED $(ls out/*.tsv | wc -l)"
