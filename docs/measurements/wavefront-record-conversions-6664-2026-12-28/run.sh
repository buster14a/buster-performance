# run.sh NAME COMMAND...: writes NAME.txt with the exit status of each case
n=$1; shift; export CMD="$*" N=$n
seq 0 $(($(wc -l < index.txt)-1)) | xargs -P 8 -n 200 bash -c 'for i in "$@"; do t=$(timeout 20 $CMD -w -c c$i.c -o /dev/shm/r64-$N-$i.o 2>&1); r=$?; rm -f /dev/shm/r64-$N-$i.o; echo "$i $r $(echo "$t" | grep -m1 error | cut -c1-150)"; done' _ | sort -n > $n.txt
