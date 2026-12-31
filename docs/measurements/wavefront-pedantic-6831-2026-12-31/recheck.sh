set -eu
d=$1
export PATH="$(cat build/sweep-$d/head.path):$PATH"
o=build/recheck-$d
mkdir -p "$o"
read -r -a compile < <(sed -n "s/^buster-$d compile //p" src/buster/app/drivers.flags)
read -r -a link < <(sed -n "s/^buster-$d link //p" src/buster/app/drivers.flags)
clang $(cat build/sweep-$d/head.host) "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=0 -Isrc -c src/buster/app/$d.c -o "$o/buster-cc.o"
if [ "$d" = cxx ]; then
 printf '.section .text.unlikely,"ax",@progbits\n.space 0, 0xcc\n' | clang -x assembler -c - -o "$o/buster-cc-pad.o"
else
 clang -DWF_PAD_BYTES=0 -c src/buster/tools/dev/pad.c -o "$o/buster-cc-pad.o"
fi
clang "$o/buster-cc-pad.o" "$o/buster-cc.o" -o "$o/buster-cc" "${link[@]}"
sha256sum build/sweep-$d/{base,head}/p0/buster-cc "$o/buster-cc"
cmp "build/sweep-$d/head/p0/buster-cc" "$o/buster-cc"
