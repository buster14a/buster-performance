#!/bin/bash
# Probes link-foreign's coverage of common linker options and inputs: each case links the same small program through
# the clang driver with lld and with link-foreign (wrapper.sh), runs both outputs, and prints one TSV line:
# case, lld link status, lld run output, buster link status, buster run output, buster's first message line.
cd "$(dirname "$0")"
P=$PWD
mkdir -p out
clang -O2 -c main.c -o main.o
clang -O2 -c lib.c -o lib.o
clang -O2 -fPIC -c lib.c -o lib_pic.o
clang -O2 -c wrap.c -o wrap.o
clang -O2 -g -c main.c -o main_g.o
clang -O2 -g -c lib.c -o lib_g.o
clang -O2 -g -gz=zstd -c main.c -o main_gz_zstd.o
clang -O2 -g -gz=zlib -c main.c -o main_gz_zlib.o
clang -O2 -flto=thin -c lib.c -o lib_lto.o
clang -O2 -ffunction-sections -fdata-sections -c main.c -o main_fs.o
clang -O2 -ffunction-sections -fdata-sections -c lib.c -o lib_fs.o
clang -O2 -c -fsplit-dwarf-inlining -gsplit-dwarf main.c -o main_split.o 2> /dev/null
llvm-ar rcs libprobe.a lib.o
probe() {
    name=$1
    shift
    clang -fuse-ld=lld "$@" -o out/$name.lld > out/$name.lld.txt 2>&1
    ls=$?
    lr=-
    [ $ls = 0 ] && [ -x out/$name.lld ] && lr=$(cd out && timeout 5 ./$name.lld 2>&1 | head -1)
    clang --ld-path=$P/wrapper.sh "$@" -o out/$name.buster > out/$name.buster.txt 2>&1
    bs=$?
    br=-
    [ $bs = 0 ] && [ -x out/$name.buster ] && br=$(cd out && timeout 5 ./$name.buster 2>&1 | head -1)
    msg=$(grep -v '^clang' out/$name.buster.txt | head -1 | cut -c1-160)
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$name" "$ls" "$lr" "$bs" "$br" "$msg"
}
printf 'case\tlld\tlld_run\tbuster\tbuster_run\tbuster_message\n'
probe baseline main.o lib.o
probe gc_sections main_fs.o lib_fs.o -Wl,--gc-sections
probe icf_all main_fs.o lib_fs.o -Wl,--icf=all
probe wrap main.o lib.o wrap.o -Wl,--wrap=malloc
probe linker_script_insert main.o lib.o -Wl,-T,$P/script.ld
probe version_script_shared -shared lib_pic.o -Wl,--version-script=$P/lib.map
probe dynamic_list main.o lib.o -Wl,--dynamic-list=$P/dyn.list
probe export_dynamic main.o lib.o -rdynamic
probe compress_debug_zlib main_g.o lib_g.o -Wl,--compress-debug-sections=zlib
probe compress_debug_zstd main_g.o lib_g.o -Wl,--compress-debug-sections=zstd
probe input_debug_zstd main_gz_zstd.o lib.o
probe input_debug_zlib main_gz_zlib.o lib.o
probe gdb_index main_g.o lib_g.o -Wl,--gdb-index
probe map_file main.o lib.o -Wl,-Map=$P/out/map.txt
probe defsym main.o lib.o -Wl,--defsym=lib_alias=helper
probe relr main.o lib.o -Wl,-z,pack-relative-relocs
probe emit_relocs main.o lib.o -Wl,--emit-relocs
probe relocatable -nostdlib -Wl,-r main.o lib.o
probe start_lib main.o -Wl,--start-lib lib.o -Wl,--end-lib
probe build_id_sha1 main.o lib.o -Wl,--build-id=sha1
probe build_id_none main.o lib.o -Wl,--build-id=none
probe separate_code main.o lib.o -Wl,-z,separate-code
probe hash_both main.o lib.o -Wl,--hash-style=both
probe O1 main.o lib.o -Wl,-O1
probe max_page_size main.o lib.o -Wl,-z,max-page-size=0x200000
probe symbol_ordering main.o lib.o -Wl,--symbol-ordering-file=$P/order.txt
probe bsymbolic -shared lib_pic.o -Wl,-Bsymbolic
probe lto_thin main.o lib_lto.o -flto=thin
probe threads_flag main.o lib.o -Wl,--threads=4
probe no_undefined_shared -shared lib_pic.o -Wl,--no-undefined
probe z_defs -shared lib_pic.o -Wl,-z,defs
probe execstack main.o lib.o -Wl,-z,execstack
probe fatal_warnings main.o lib.o -Wl,--fatal-warnings
probe exclude_libs main.o libprobe.a -Wl,--exclude-libs,ALL
probe discard_all main.o lib.o -Wl,-x
probe print_gc main_fs.o lib_fs.o -Wl,--gc-sections,--print-gc-sections
probe color main.o lib.o -Wl,--color-diagnostics
probe nodelete -shared lib_pic.o -Wl,-z,nodelete
probe split_dwarf main_split.o lib.o
probe static_pie -static-pie main.o lib.o
probe no_pie main.o lib.o -no-pie
probe static main.o lib.o -static
probe archive main.o libprobe.a
probe whole_archive main.o -Wl,--whole-archive libprobe.a -Wl,--no-whole-archive
probe m32 -m32 -nostdlib -Wl,-e,main lib.c 2> /dev/null
probe version_flag -Wl,--version
probe v_flag -Wl,-v main.o lib.o
