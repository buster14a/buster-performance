# evdp.py FILE [ROWS]: the allocator's functions and the rest: main, and the difference
import sys,collections
D=collections.defaultdict(lambda:collections.defaultdict(float)); E=[]
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)==4:
        D[p[2]][(p[0],p[1])]+=float(p[3])
        if p[1] not in E: E.append(p[1])
X=('emit_slow','emit_nonfast','color_spills','over_calls','over_call','walk_slot','evict_gpr','emit_sync_rmask','order_slots','list_calling','list_calls','add_times','phis_take','phis_take_homes','emit_moves','emit_reload','emit_arg','emit_home_movs','emit_places_back','crossing','compute_bb_rmask','loss','ra','emit_pick_scratch_cold','emit_spill_store','place_moves','moves_sort','moves_grow','resolve_all_edges','emit_call_slow','emit_div','emit_try_spill_fold','phis_behind','price_rows','pack','build_in_reg_xbb','emit_free_gpr','emit_save_scratch','emit_restore_scratch','value_bits')
def ra(f): return f.startswith('wf_b2_soa_ra_') or f in ['wf_b2_soa_'+x for x in X]
def row(n,fs): print('%-36s'%n,' '.join('%9.0f %+8.1f'%(sum(D[f][('A',e)] for f in fs),sum(D[f][('B',e)]-D[f][('A',e)] for f in fs)) for e in E))
F=list(D); k=E[0]; print('%-36s'%'K a compile: main, difference',' '.join('%18s'%e[-18:] for e in E)); row('all',F); row('the allocator',[f for f in F if ra(f)]); row('the rest',[f for f in F if not ra(f)])
new=[f for f in F if ra(f) and D[f][('A',k)]==0]; row('allocator: new functions',new); row('allocator: others that rose',[f for f in F if ra(f) and f not in new and D[f][('B',k)]>D[f][('A',k)]]); row('allocator: others that fell',[f for f in F if ra(f) and f not in new and D[f][('B',k)]<=D[f][('A',k)]])
for f in sorted([f for f in F if ra(f)],key=lambda f:D[f][('A',k)]-D[f][('B',k)])[:40]: row('  '+f.replace('wf_b2_soa_','')[:34],[f])
print('the rest:')
for f in sorted([f for f in F if not ra(f)],key=lambda f:-abs(D[f][('A',k)]-D[f][('B',k)]))[:int(sys.argv[2]) if len(sys.argv)>2 else 14]: row('  '+f[:34],[f])
