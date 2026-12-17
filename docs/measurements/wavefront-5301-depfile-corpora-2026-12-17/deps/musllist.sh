#!/usr/bin/env bash
# The musl units wf_gates compiles (wf_collect_musl_files): each src/<dir>/x86_64/*.c, then each src/<dir>/*.c whose
# name no x86_64 file took, directories in sorted order.
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src
declare -A seen
for d in $(ls $C | sort); do [ -d $C/$d/x86_64 ] && for f in $(ls $C/$d/x86_64/*.c 2>/dev/null | sort); do echo $f; seen[$d/$(basename $f)]=1; done; done
for d in $(ls $C | sort); do [ -d $C/$d ] && for f in $(ls $C/$d/*.c 2>/dev/null | sort); do [ -z "${seen[$d/$(basename $f)]:-}" ] && echo $f; done; done
