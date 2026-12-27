# w.sh SIDE DEAL: each unit's work by part, at eight parts
S=/tmp/claude-0/s/807251852245/scratchpad; O="--import 100 --anchor 24 --cohere 150000 --spread 2 --tests-optnone --report"; mkdir -p $S/deal/out
for u in main_unit_executable main_unit_dynamic main_unit_link main; do
  [ $1 = base ] && f=$S/basewt/build/cmake/native/CMakeFiles/buster_$u.dir/Develop/src/buster/compiler/$u.c.o || f=/home/user/wt-mod2/build/cmake/native/CMakeFiles/buster_$u.dir/Develop/src/buster/app/$u.c.o
  echo "$1 $2 $u $(DEAL=$2 $S/deal/try $f 8 $S/deal/out $O 2>/dev/null | cut -d' ' -f2-)"
done
