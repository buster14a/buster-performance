# prof.sh OUT TREE: buster-wf-cc with block counters
OUT=$1; cd $2; mkdir -p $OUT; H=$(cat /tmp/hostflags); fl(){ grep "^buster-wf-cc $1 " tools/wavefront/drivers.flags | cut -d' ' -f3-; }
clang $H $(fl compile) -fprofile-generate -mllvm -runtime-counter-relocation -Isrc -Itools/wavefront -c tools/wavefront/wf_cc.c -o $OUT/cc.o && clang $OUT/cc.o $(fl link) -fprofile-generate -mllvm -runtime-counter-relocation -o $OUT/buster-wf-cc; echo $?
