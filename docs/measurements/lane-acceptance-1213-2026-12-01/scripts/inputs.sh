#!/usr/bin/env bash
# The inputs, after bin/base exists: Lua 5.4.8 (checked), synth's 64 units of 200 functions (the base's generator),
# musl's 1,336 units (the first source of each base name), the rusage wrapper.
set -u
D=$HOME/buster-fast-bench/1213-claude
cd $D
tarball=$HOME/buster-fast-bench/2841-claude/inputs/lua-5.4.8.tar.gz
echo "4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae  $tarball" | sha256sum --check || exit 1
rm -rf lua-5.4.8 && tar -xzf $tarball && ls $D/lua-5.4.8/src/*.c | grep -v '/luac\.c$' > lua.txt
wc -l < lua.txt
rm -rf synth && bin/base test-check-units --generate $D/synth --units 64 --functions 200 > synth.log 2>&1; echo "generate $?"
ls synth | head -3; ls synth/*.c | wc -l
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
musl=$corpus/libc/musl
declare -A seen
: > musl.txt
for f in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do b=${f##*/}; if [[ -z ${seen[$b]:-} ]]; then seen[$b]=1; echo "$f" >> musl.txt; fi; done
wc -l < musl.txt
cc -O2 -Wall -o bin/rusage scripts/rusage.c && echo rusage ok
