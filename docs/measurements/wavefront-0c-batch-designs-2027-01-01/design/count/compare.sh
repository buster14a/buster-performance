#!/bin/bash
# compare.sh TREE PROGRAM...: builds pipe4, runs it with the handover and prints how many statements and whole functions have today's micro-ops. TOP: how many causes.
cd "$(dirname "$0")"; tree=$1; shift; PROGRAMS=pipe4 ./build.sh "$tree" || exit 1
for p in "$@"; do (ENGINE=$PWD LVDEBUG=1 timeout 50 ./pipe4 $p 6144 > s.$p.out 2> s.$p.err; echo "exit $?" >> s.$p.err) & done; wait
for p in "$@"; do echo "== $p: $(tail -1 s.$p.err)"; grep -a "signal" s.$p.err | head -1; grep -a "^ *lists: \|calls: direct\|^statements\|^whole\|^  their\|^  the one\|^  tokens: [0-9]* in\|left open\| of .* |" s.$p.out; grep -a "differ: " s.$p.out | head -${TOP:-12}; done
