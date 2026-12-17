cd ~/buster-fast-bench/5329-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
F=$(find $C/libc/musl/src -name lsearch.c); echo $F
I="-I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
mkdir -p ls_t; for t in base new base new; do tmp_$t/buster-wf -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $I -c $F -o ls_t/$t.o; md5sum ls_t/$t.o; done
for t in base new; do md5sum tmp_$t/musl_b/lsearch.o tmp_$t/musl_s/lsearch.o 2>/dev/null; done
