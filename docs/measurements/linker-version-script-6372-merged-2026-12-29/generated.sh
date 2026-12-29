set -e
d=$1; o=/dev/shm/syn-6480
for m in default one; do pin=(); l=(); [ $m = one ] && { pin=(taskset -c 2); l=(--lanes=1); }
for r in 1 2 3 4 5 6; do for a in $([ $((r%2)) = 1 ] && echo base head || echo head base); do p=$(ls $d/$a/p0/*); echo "$m $a $(${pin[@]} $p -shared --version-script v.map *.o ${l[@]} --time -o $o-$a | grep -oE 'link-foreign: [0-9.]+|names [0-9.]+|exports [0-9.]+' | xargs)"; done; done; done
sha256sum $o-base $o-head; rm $o-base $o-head
