# faults.py TREE [ONLY]: plants one fault at a time in a copy of TREE and says which check catches it
import subprocess,sys,os,shutil,concurrent.futures as cf
T='/tmp/claude-0/s/038137940478/scratchpad/c75/'; TREE=sys.argv[1]; K='src/buster/compiler/c_wavefront_opt_b1_sink.c'; I='src/buster/compiler/c_wavefront_opt_ir.c'
F=[('control',K,'',''),
('a constant side means the opposite',K,'side.arm != 0u ? side.arm : wf_sink_edge(side.row, true), (wf_b1_v_imm(side.v) != 0) != side.flip)','side.arm != 0u ? side.arm : wf_sink_edge(side.row, true), (wf_b1_v_imm(side.v) != 0) == side.flip)'),
('the last constant means the opposite',K,'wf_sink_open(ssa, ways, edge, (wf_b1_v_imm(v) != 0) != flip);','wf_sink_open(ssa, ways, edge, (wf_b1_v_imm(v) != 0) == flip);'),
('! is forgotten',K,'            flip = flip != join.flip;\n','            flip = flip && !join.flip;\n'),
('! is forgotten in a closed join',K,'.arm = join.right_arm, .flip = flip }','.arm = join.right_arm, .flip = side.flip }'),
("a side's branch has its ways swapped",K,'wf_sink_open(ssa, ways, wf_sink_edge(side.row, true), !side.flip);\n            wf_sink_open(ssa, ways, wf_sink_edge(side.row, false), side.flip);','wf_sink_open(ssa, ways, wf_sink_edge(side.row, true), side.flip);\n            wf_sink_open(ssa, ways, wf_sink_edge(side.row, false), !side.flip);'),
('edges of && and || mean the opposite',K,'join->edges[i], join->truth != flip)','join->edges[i], join->truth == flip)'),
('a list loses what is appended',K,'return first != 0u ? first : more;','return first;'),
('a list loses its middle',K,'            (void)wf_sink_lead(ssa, edge, next);\n        }\n        edge = next;','        }\n        edge = next;'),
('a dead arm keeps its jump',K,'            if (side.arm != 0u)\n            {\n                wf_sink_kill(ssa, side.row);\n            }\n',''),
('joins that are gone stay known',K,'sink->joins[i].seen = sink->joins[i].seen >= join.end ? UINT32_MAX : sink->joins[i].seen;','(void)i;'),
('a row that is used elsewhere is dropped',K,'f_id + 1u == f_row && ((kind == WF_B1_V_IMM_I && made == WF_IR_OP_ICONST) || (kind == WF_B1_V_SSA_I1 && made == WF_IR_OP_ZEXT)),','f_id + 1u == f_row && kind != 255u && (made == WF_IR_OP_ICONST || made == WF_IR_OP_ZEXT),'),
('a join that is assigned is taken back',I,'        ok = b->bb_write_head[b->emit_order[n - 1u - i]] == UINT32_MAX;','        ok = true;'),
('a closed join that is assigned goes',K,'ssa->bb_head[join->bb] == join->phi && ssa->bb_write_head[join->bb] == UINT32_MAX &&','ssa->bb_head[join->bb] == join->phi &&'),
('open edges of a cast join are lost',K,'BUSTER_UNLIKELY(v.u == sink->join_seen)','BUSTER_UNLIKELY((uint32_t)v.u == sink->join_seen)'),
("the constant's block of a closed join stays",K,'            if (join.blocks == 2u)\n            {\n                wf_sink_kill(ssa, join.phi - 1u);\n            }\n',''),
('joins are counted wrongly',I,'            b->total_direct_phis -= b->bb_direct_phi_cnt[gone];\n',''),
('a closed join still counts',K,'        ssa->bb_direct_phi_cnt[join.bb] = 0u;\n',''),
('an assumption costs tests',K,'        if (in.op == WF_IR_OP_COND_BR && (in.op1 == ssa->cur_bb || in.op2 == ssa->cur_bb))','        if (in.op == WF_IR_OP_COND_BR && row + 1u == body)'),
('an arm that assigns counts as only a constant',K,'return ssa->bb_write_head[bb] == UINT32_MAX && (end == head','return (end == head'),
('?: without a middle means the opposite',K,'    join->truth = true;\n','    join->truth = false;\n'),
('an emptied block is given out twice',K,'        ssa->spare_bb_cnt -= 1u;\n        bb = ssa->spare_bbs[ssa->spare_bb_cnt];','        ssa->spare_bb_cnt -= ssa->spare_bb_cnt > 1u ? 1u : 0u;\n        bb = ssa->spare_bbs[ssa->spare_bb_cnt];'),
('the first side is tested in the wrong block',K,'                wf_opt_ssa_set_block(ssa, join.bb);\n                fc->cur_terminated = false;\n                v = join.left;','                wf_opt_ssa_set_block(ssa, join.bb);\n                fc->cur_terminated = false;'),
('an `if` forgets its other edges',K,'                        .others = others,','                        .others = c_i1 == BUSTER_WF_IR_VAL_NONE ? 0u : others,'),
('! behind an assignment takes it back',K,'uop == WF_TOK_LNOT && wf_sink_is_join(sink, v))','uop == WF_TOK_LNOT && wf_sink_join_of(sink, v) != NULL)'),
('a store in a first arm goes with its join',K,'            for (uint32_t i = join->phi + 1u; i < side.row && ok; i += 1u)','            for (uint32_t i = join->phi + 1u; i < side.row && ok && false; i += 1u)'),
('the arm of a list that is too long',K,'if (edges != 0u && edges <= BUSTER_WF_SINK_JOIN_EDGES && wf_b1_ok(fc))','if (edges != 0u && wf_b1_ok(fc))'),
('a value behind a join counts as the join',K,'sink->join_seen + 1u == sink->ssa->draft_count &&','true &&'),
('sides of one truth are a join',K,'const bool same = left_known && right_known && wf_b1_v_imm(join->left) == wf_b1_v_imm(right);','const bool same = false;'),
('a conversion of a value is taken back',K,'ends && !same && (!converted || left_known)','ends && !same'),
('a walk takes a first side that is edges',K,'side_count += join.edge_count == 0u ? 2u : 1u;','side_count += 2u;'),
('a walk forgets the first side',K,'side_count += join.edge_count == 0u ? 2u : 1u;','side_count += 1u;'),
('only the second side is asked',K,'side_count += join->edge_count == 0u ? 2u : 1u;','side_count += 1u;'),
('the first side is only opened if it is edges',K,'                if (join.edge_count == 0u)\n                {\n                    wf_sink_close(sink','                if (join.edge_count != 0u)\n                {\n                    wf_sink_close(sink')
]
only=[int(x) for x in sys.argv[2:]] or range(len(F))
def run(k):
    n,f,a,b=F[k]; W='/dev/shm/ft%d'%k; shutil.rmtree(W,ignore_errors=True); subprocess.run(['cp','-r',TREE,W],check=True)
    s=open(W+'/'+f).read()
    if a:
        if s.count(a)!=1: return k,n,'NOT PLANTED (%d places)'%s.count(a)
        open(W+'/'+f,'w').write(s.replace(a,b))
    e=subprocess.run(['bash',T+'b1t.sh',W,W+'/b1t'],capture_output=True,text=True).stdout.strip()
    if e: return k,n,'does not build: '+e[:200]
    by=[]
    r=subprocess.run([W+'/b1t','--op-families'],capture_output=True,text=True,timeout=120); 
    if r.returncode or 'FAIL' in r.stdout+r.stderr: by.append('family'+('' if r.returncode>=0 else ' (crash)'))
    subprocess.run("mapfile -d '' -t H < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags); clang \"${H[@]}\" -O1 -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -Isrc -Itools/wavefront tools/wavefront/wf_opt_cc.c -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -o opt",shell=True,executable='/bin/bash',cwd=W,capture_output=True)
    r=subprocess.run(['bash',TREE+'/conds.sh',W+'/opt','1','40','60'],capture_output=True,text=True,timeout=300); bad=[l for l in r.stdout.splitlines() if l.startswith('seed')]
    if bad: by.append('%d of 40 random programs'%len(bad))
    shutil.rmtree(W); return k,n,'caught by '+' and '.join(by) if by else 'NOT CAUGHT'
with cf.ThreadPoolExecutor(3) as ex:
    for k,n,r in ex.map(run,only): print('%2d %-52s %s'%(k,n,r),flush=True)
