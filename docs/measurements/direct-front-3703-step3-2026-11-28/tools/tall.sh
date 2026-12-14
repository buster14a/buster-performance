#!/bin/bash
# tall.sh: every stream comparison (sqlite, tests, musl, the compiler's sources).
cd /scratch/t
C=/scratch/corpus
musl=/scratch/corpus/libc/musl
./tdir.sh $PWD/sqlite-tok sqlite.list --predefines $C/provenance/gnu17-pinned-predefines.txt -S $C/headers/usr/lib/clang/23/include -S $C/headers/usr/local/include -S $C/headers/usr/include --define "SQLITE_OMIT_LOAD_EXTENSION 1" --define "SQLITE_THREADSAFE 0" --define "SQLITE_ENABLE_MEMSYS5 1" --define "SQLITE_ENABLE_RTREE 1" -I $C/sqlite
./tdir.sh $PWD/tests-tok tests.list
./tdir.sh $PWD/musl-tok musl.list --strict --predefines $C/provenance/gnu17-pinned-predefines.txt --define "_XOPEN_SOURCE 700" -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$C/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$C/musl-generated/obj/include" -I "$musl/include"
./tdir.sh $PWD/src-tok src.list --predefines $C/provenance/gnu17-pinned-predefines.txt -I /home/user/buster/src -S $C/headers/usr/lib/clang/23/include -S $C/headers/usr/local/include -S $C/headers/usr/include
