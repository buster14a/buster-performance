S=$1; cd $S/wt; export BUSTER_TOOLCHAIN=path
for a in old new; do rm -f $S/$a.spawn; SPAWNED=$S/$a.spawn $S/${a}_i --arch vector --inputs $S/wfin --clang $(command -v clang) --require-qemu --tmp /dev/shm/cmp > $S/$a.log 2>&1; echo "$a exit $?"; rm -rf /dev/shm/cmp; done
