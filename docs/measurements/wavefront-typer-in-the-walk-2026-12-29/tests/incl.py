# incl.py DRIVERDIR UNIT...: calls and inclusive instructions of the cold readers, by callgrind on pf9/UNIT.i
import subprocess,sys,re,bisect
S='/tmp/claude-0/s/848741719886/scratchpad/'; d=sys.argv[1]; units=sys.argv[2:]
want=['wf_type_walk_expr','wf_type_call_cold','wf_type_postfix_cold','wf_type_unary_cold','wf_type_binary_cold','wf_type_rare_atom_cold','wf_type_lparen_cold','wf_probe_reader_cold','wf_walk_type_cold','wf_type_expr_cold','wf_infer_expr_type_cold','wf_ce_expr_cold','wf_eval_const_expr_named_cold','wf_const_is_null_cold','wf_expr_name_cold','wf_expr_binary_cold','wf_expr_prefix_cold','wf_type_make_cold','wf_const_expr_cold','wf_ce_fold_cold','wf_eval_sizeof_size_cold','wf_init_takes_whole_cold','wf_discard_access_cold','wf_generic_pick_cold']
P=[(u,subprocess.Popen(['valgrind','--tool=callgrind','--callgrind-out-file=/dev/shm/ci.%s'%u,S+d+'/buster-cc','-w','-c',S+'pf9/%s.i'%u,'-o','/dev/shm/ci.%s.o'%u],stderr=subprocess.PIPE,text=True)) for u in units]
sy=sorted((int(l.split()[0],16),l.split()[2]) for l in subprocess.run(['nm',S+d+'/buster-cc'],capture_output=True,text=True).stdout.split('\n') if len(l.split())==3 and l.split()[1] in 'tTwW'); ad=[x[0] for x in sy]
for u,p in P:
    e=p.communicate()[1]; tot=int(re.search(r'refs:\s+([\d,]+)',e).group(1).replace(',',''))
    # parse the raw file: fn=, cfn=, calls=, inclusive cost lines
    names={}; calls={}; incl={}; self={}; cur=None; pend=None
    def nm(s):
        m=re.match(r'\((\d+)\)(?: (.*))?$',s); k=m.group(1)
        if m.group(2): names[k]=m.group(2)
        n=names.get(k,k)
        n=n.split("'")[0]
        if n.startswith('0x'):
            i=bisect.bisect_right(ad,int(n,16))-1; n=sy[i][1] if i>=0 else n
        return n
    callee=None
    for l in open('/dev/shm/ci.%s'%u):
        l=l.rstrip('\n')
        if l.startswith('fn='): cur=nm(l[3:])
        elif l.startswith('cfn='): callee=nm(l[4:])
        elif l.startswith('calls='): pend=int(l[6:].split()[0])
        elif l and (l[0].isdigit() or l[0] in '+-*'):
            c=int(l.split()[-1])
            if pend is not None:
                calls[callee]=calls.get(callee,0)+pend
                if callee!=cur: incl[callee]=incl.get(callee,0)+c
                pend=None
            else: self[cur]=self.get(cur,0)+c
    print('%s: %d instructions'%(u,tot))
    for n in want:
        if n in calls: print('  %-32s %7d calls  incl %10d  %.4f%%  self %9d  per call %6d'%(n,calls[n],incl.get(n,0),100.0*incl.get(n,0)/tot,self.get(n,0),incl.get(n,0)//max(1,calls[n])))
    subprocess.run('rm -f /dev/shm/ci.%s*'%u,shell=True)
