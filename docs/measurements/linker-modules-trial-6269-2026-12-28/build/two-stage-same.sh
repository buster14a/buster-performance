f=$1; b=$(echo $f | tr / .); Z="-std=gnu17 -Isrc -fno-strict-aliasing $M -fwrapv -funsigned-char -fno-stack-protector -Wall -Werror -DBUSTER_HOST_STATIC=1 -DBUSTER_LD_DAEMON=1 -ffunction-sections -gdwarf-4 -gline-tables-only -gno-call-site-info"
$S/irstep $S/2s/$b.ll clang $Z "-DBUSTER_FOREIGN_ARENA_BYTES=(1ull<<36)" -O3 -include-pch $S/system.pch -Xclang -disable-llvm-passes -emit-llvm -S $f -o -
clang -x ir $S/2s/$b.ll $M -fno-stack-protector -ffunction-sections -O3 -Wno-unused-command-line-argument -c -o $S/2s/$b.two.o
clang $Z "-DBUSTER_FOREIGN_ARENA_BYTES=(1ull<<36)" -O3 -include-pch $S/system.pch -c $f -o $S/2s/$b.one.o
if cmp -s $S/2s/$b.two.o $S/2s/$b.one.o; then echo "same file: $f"; else a=$(objdump -dr --no-show-raw-insn $S/2s/$b.two.o | sed 1,3d | sha256sum | cut -c1-12); c=$(objdump -dr --no-show-raw-insn $S/2s/$b.one.o | sed 1,3d | sha256sum | cut -c1-12); [ $a = $c ] && echo "same code: $f" || echo "DIFFERENT: $f"; fi
