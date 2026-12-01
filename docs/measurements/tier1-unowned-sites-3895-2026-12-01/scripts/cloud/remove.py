import sys,os,shutil
# remove.py SDIR OUTDIR SITE...: hand removals of two sites' traffic in main's Tier 1 assembly (buster#3895). SITE is
# match, finishset, or match-pad: match's removal with 13 bytes of NOPs at the end of its never-run error block, so that
# the rest of match keeps base's addresses (a layout control); or rehash: its counting loop's temporaries and bound in
# registers the function saves and doesn't use until after the loop (rbx, rbp, r12, and the scratch r11), so that the
# loop spills and reloads nothing.
# Each edit names a function, a line of it (1 = the label), the text expected there, and its replacement (None deletes;
# a list inserts lines before it).
sdir,odir=sys.argv[1:3]; sites=sys.argv[3:]; os.makedirs(odir,exist_ok=True)
for n in os.listdir(sdir): shutil.copy(f'{sdir}/{n}',f'{odir}/{n}')
edits={
 ('lstrlib','match'):[
  (9,'\tlea .Lbuster_switch_1(%rip), %rbx','\tlea .Lbuster_switch_1(%rip), %r12'),   # the first table straight into the loop's r12
  (10,'\tlea .Lbuster_switch_2(%rip), %rbp',None),                                   # the second table, never read from rbp
  (17,'\t{load} mov %rbx, %r12',None),
  (34,'\t{load} mov %rbx, %r12',None)],
 ('lstrlib','match-pad'):[],
 ('ltable','rehash'):[
  (62,'\tmov %eax, 168(%rsp)',None),
  (63,'\tmov 16(%rsi), %rax','\tmov 16(%rsi), %rbx'),
  (64,'\tmov %r10d, 164(%rsp)',None),
  (65,'\t{load} mov %ecx, %r10d','\t{load} mov %ecx, %r11d'),
  (66,'\tsub $1, %r10d','\tsub $1, %r11d'),
  (67,'\tshl $4, %r10','\tshl $4, %r11'),
  (68,'\tmovzbl 8(%rax,%r10,1), %eax','\tmovzbl 8(%rbx,%r11,1), %r11d'),
  (69,'\tand $15, %eax','\tand $15, %r11d'),
  (70,'\tmov $1, %r10d','\tmov $1, %ebp'),
  (72,'\ttest %eax, %eax','\ttest %r11d, %r11d'),
  (73,'\tcmovne %r10d, %edx','\tcmovne %ebp, %edx'),
  (76,'\tmov 164(%rsp), %r10d',None),
  (77,'\tmov 168(%rsp), %eax',None),
  (79,'\tmov 172(%rsp), %edx',None),
  (80,'\t{load} cmp %edx, %ecx','\tcmp %r12d, %ecx'),
  (94,'\tmov %r10d, 172(%rsp)','\t{load} mov %r10d, %r12d'),
  (99,'\tmov %r8d, 172(%rsp)','\t{load} mov %r8d, %r12d')],

 ('lvm','luaV_finishset'):[
  (9,'\t{load} mov %rsi, %r12','\t{load} mov %rsi, %rbp'),   # the header takes t and slot where the body before it has them
  (10,'\t{load} mov %r8, %rbp','\t{load} mov %r8, %r12'),
  (13,'\t{load} mov %rbp, %r11',None),(14,'\t{load} mov %r12, %rbp',None),(15,'\t{load} mov %r11, %r12',None),
  (88,'\t{load} mov %r12, %rbp',None),
  (133,'\tadd $1, %ebx',['\t{load} mov %rbp, %r11','\t{load} mov %r12, %rbp','\t{load} mov %r11, %r12','\tadd $1, %ebx']),  # the cold latch swaps instead
  (137,'\ttest %rbp, %rbp','\ttest %r12, %r12'),
  (139,'\tmov (%r12), %r13','\tmov (%rbp), %r13'),
  (143,'\t{load} mov %rbp, %r11',None),(144,'\t{load} mov %r12, %rbp',None),(145,'\t{load} mov %r11, %r12',None)]}
edits[('lstrlib','match-pad')]=edits[('lstrlib','match')][:3]+[(34,'\t{load} mov %rbx, %r12','\t.nops 13')]
for (f,fn),es in edits.items():
    if {'match':'match','match-pad':'match-pad','luaV_finishset':'finishset','rehash':'rehash'}[fn] not in sites: continue
    fn={'match-pad':'match'}.get(fn,fn)
    lines=open(f'{odir}/{f}.s').read().split('\n'); s=lines.index(fn+':')
    for k,old,new in es:
        assert lines[s+k-1]==old,(fn,k,lines[s+k-1])
        lines[s+k-1]='\x00' if new is None else ('\n'.join(new) if isinstance(new,list) else new)
    open(f'{odir}/{f}.s','w').write('\n'.join(l for l in lines if l!='\x00'))
    print(fn,len(es),'edits')
