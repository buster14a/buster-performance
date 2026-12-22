#!/bin/bash
# The sizes of .eh_frame and the read-only data that each linker writes, for a list of objects (buster#5846).
# usage: sections.sh OBJECTS_FILE LIBRARIES LABEL=LINKER...    (the container's glibc and GCC 13)
objects=$1; libraries=$2; shift 2
G=/usr/lib/gcc/x86_64-linux-gnu/13; C=/usr/lib/x86_64-linux-gnu; o=$(mktemp)
for spec in "$@"; do
    label=${spec%%=*}; linker=${spec#*=}
    $linker --hash-style=gnu --build-id --eh-frame-hdr -m elf_x86_64 -pie -dynamic-linker /lib64/ld-linux-x86-64.so.2 -o $o $C/Scrt1.o $C/crti.o $G/crtbeginS.o $(cat $objects) -L$G -L$C $libraries $G/crtendS.o $C/crtn.o || echo "$label failed"
    echo "$label: file $(stat -c %s $o), CIEs $(readelf --debug-dump=frames $o 2> /dev/null | grep -c ' CIE')$(readelf -SW $o | awk '{ for (i = 1; i <= NF; i += 1) if ($i ~ /^\.(rodata.*|eh_frame|eh_frame_hdr|gcc_except_table)$/) printf ", %s 0x%s", $i, $(i + 4) }')"
done
