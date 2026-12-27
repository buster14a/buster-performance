T=/tmp/claude-0/s/038137940478/scratchpad/c75; cd /home/user/buster-6075; L='b->direct_phi_bb_cnt -= b->direct_phi_bb_cnt <= 64u ? 1u : 0u;'
one() { local d=$T/srcF$1; rm -rf $d; mkdir $d; git archive HEAD | tar -x -C $d; python3 - $d "$L" "$3" <<'P'
import sys
p=sys.argv[1]+'/src/buster/compiler/c_wavefront_opt_ir.c'; s=open(p).read(); assert s.count(sys.argv[2])==1; open(p,'w').write(s.replace(sys.argv[2],sys.argv[3]))
P
bash $T/build.sh $d $T/opt-F$1 2>&1 | grep -m2 error; GEN=stress.py $T/gen.sh $T/opt-F$1 1 60 12 > $T/lists.$1; echo "$2: $(grep -c '^seed' $T/lists.$1) of 60 programs, $(grep -c 'does not dominate' $T/lists.$1) refused by the IR's check, $(grep -c differ $T/lists.$1) give another answer; $(grep '^seed' $T/lists.$1 | grep -v 'dominate\|differ' | head -1 | cut -c1-150)"; rm -rf $d; }
one 0 "control" "$L"; one 1 "one entry too many goes" 'b->direct_phi_bb_cnt -= b->direct_phi_bb_cnt <= 64u && b->direct_phi_bb_cnt > 1u ? 2u : 0u;'; one 2 "the entry stays" ''; one 3 "an overflowed list counts as whole again" 'b->direct_phi_bb_cnt -= 1u;'
