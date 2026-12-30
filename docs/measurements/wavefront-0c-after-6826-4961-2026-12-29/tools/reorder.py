#!/usr/bin/env python3
# reorder.py ENGINE.H: moves the large arrays of WfEngine behind its small fields, each with its own comment
import re,sys
p=sys.argv[1]; L=open(p).read().split('\n')
a=next(i for i,l in enumerate(L) if l=='struct WfEngine'); e=next(i for i in range(a,len(L)) if L[i]=='};')
names='''ctrl inc_cont inc_stack defined_bloom inc_dir_bloom t1s_dirty_sets attr_memos tail_memos phrase_memos undo is_macro_bits is_defined_bits
fn_fixups raw_relocs late_objects tag_undo sec_objs cleanups fn_align_vals fn_align_ids l2_dirty_sets memb_dirty_sets inl_prefixes expr_sc_meta init_reps
label_data_fixups goto_labels ctrl_cont_lbl sym_aliases pp_macro_stack cli_defines cond_ran_du_hash src_dir_path out_dir_path'''.split()
got={}; drop=set()
for n in names:
    i=next((i for i in range(a,e) if re.match(r'    [A-Za-z_][\w \*]*[ \*]'+n+r'\[[^;]*;',L[i])),None)
    if i is None: print('not found:',n); continue
    j=i
    while L[j-1].startswith('    // '): j-=1
    # a comment above an array that is followed by other fields of its group stays where it is, unless it is directly the array's own
    got[n]=L[j:i+1]; drop.update(range(j,i+1))
body=[l for k,l in enumerate(L[a:e],a) if k not in drop]
at=next(k for k in range(len(body)-1,0,-1) if body[k]=='#if BUSTER_WF_CXX')
new=['    // The large inline arrays, after every scalar and pointer above. Those are 14 KiB and stay within four pages; spread between',
     '    // these arrays, a unit of one declaration touched 23 pages of them, at about 2,100 cycles a page on the 9700X (#4961). So a new',
     '    // small field goes above, never behind an array. mops, expr_vstk and expr_ostk keep their place at the head. First the arrays',
     '    // that every unit writes to.']
got['ctrl']=[l for l in got['ctrl'] if not l.startswith('    //')]
for n in names: new+=got.get(n,[])
body=body[:at]+new+body[at:]
open(p,'w').write('\n'.join(L[:a]+body+L[e:])); print(len(got),'arrays moved')
