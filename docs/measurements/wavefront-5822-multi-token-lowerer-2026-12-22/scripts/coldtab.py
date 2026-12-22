# coldtab.py FILE HEAD: rawsum.py's lines as a table, one row a corpus, one column a base placement.
import re,sys,collections,statistics as st
d=collections.OrderedDict()
for l in open(sys.argv[1]):
    m=re.match(r'pair_\w*?__?(sqlite|radbin|lnk|musl|raddbg|shell|lua)_\S*\s.*'+re.escape(sys.argv[2])+r' ([\d.]+) ms \(x([\d.]+)',l)
    if m: d.setdefault(m.group(1),[]).append(float(m.group(3)))
for c,v in d.items(): print('%-7s %s  mean %.4f'%(c,' '.join('%.4f'%x for x in v),st.mean(v)))
a=[x for v in d.values() for x in v]; print('all %d cells: mean %.4f, %d below 1'%(len(a),st.mean(a),sum(x<1 for x in a)))
