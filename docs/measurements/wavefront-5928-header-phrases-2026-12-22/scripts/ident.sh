#!/bin/bash
# ident.sh BASEBIN NEWBIN NAME...: objects of two compilers must be identical (container).
. /home/user/buster/build/ceiling/bench/corp_local.sh
cd /home/user/buster/build/ceiling || exit 1
a=$PWD/bin/$1; b=$PWD/bin/$2; shift 2
mkdir -p out/obj/a/lua out/obj/b/lua out/obj/a/musl out/obj/b/musl
for n in "$@"; do
  (
    if [ "$n" = lua ] || [ "$n" = musl ]; then
      args_for $n; (cd out/obj/a/$n && timeout 60 "$a" "${ARGS[@]}" > ../../../a_$n.txt 2>&1); (cd out/obj/b/$n && timeout 60 "$b" "${ARGS[@]}" > ../../../b_$n.txt 2>&1; echo "$n exit $?")
      diff -rq out/obj/a/$n out/obj/b/$n >/dev/null && echo "$n identical ($(ls out/obj/b/$n | wc -l) objects)" || diff -rq out/obj/a/$n out/obj/b/$n | head -5
    else
      args_for "$n" out/obj/a/$n.o; timeout 60 "$a" "${ARGS[@]}" >/dev/null 2>&1
      args_for "$n" out/obj/b/$n.o; timeout 60 "$b" "${ARGS[@]}" >out/b_$n.txt 2>&1; echo "$n exit $?"
      cmp out/obj/a/$n.o out/obj/b/$n.o && echo "$n identical ($(stat -c %s out/obj/b/$n.o) bytes)"
    fi
  ) &
done
wait
