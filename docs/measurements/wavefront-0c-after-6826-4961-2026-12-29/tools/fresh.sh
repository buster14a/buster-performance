# fresh.sh NAME...: the inputs and the executables of these builds copied anew. A file in tmpfs that was swapped out comes back with pages that the kernel's fault-around leaves out: one fault for
# each 4 KB, not for 64 KB, 2,200 more for sqlite3.c. Prints the faults of one compile of it, 390 where all is well.
D=/dev/shm/claude-wf0c-next; cd $D; rm -rf inputs.n; cp -a inputs inputs.n && rm -rf inputs && mv inputs.n inputs
for b in "$@"; do for f in bin/$b+*/buster-cc bin/$b/buster-cc; do [ -f $f ] && cp $f $f.n && mv $f.n $f; done; done
cd out; ../tools/cold ../args 1 200 2 sqlite3 A=$D/bin/$1+0/buster-cc > /tmp/wf0c.f; echo "faults of $1 on sqlite3.c: $(tail -1 /tmp/wf0c.f | awk '{print $NF}')"
