#!/bin/bash
# small-local.sh NAME [COUNT]: the first COUNT musl units, a process a unit, by local/direct-NAME; the loop's seconds.
export FEATURES=/scratch/bp/features.txt
head -n ${2:-400} /scratch/bp/../t/musl.list | while read -r unit; do
  /scratch/bp/local/direct-$1 --predefines /scratch/corpus/provenance/gnu17-pinned-predefines.txt -D_XOPEN_SOURCE=700 -I/scratch/corpus/libc/musl/arch/x86_64 -I/scratch/corpus/libc/musl/arch/generic -I/scratch/corpus/musl-generated/obj/src/internal -I/scratch/corpus/libc/musl/src/include -I/scratch/corpus/libc/musl/src/internal -I/scratch/corpus/musl-generated/obj/include -I/scratch/corpus/libc/musl/include "$unit" -o /dev/null > /dev/null 2>&1
done
