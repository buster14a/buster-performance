#!/usr/bin/env python3
# textstat.py FILE...: what the text of a file consists of
import re,sys
rx=re.compile(rb'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|^[ \t]*#(?:[^\n\\]|\\.|\\\n)*|[A-Za-z_]\w*|\.?\d[\w.]*|/|[^\s\w]',re.S|re.M)
for f in sys.argv[1:]:
    s=open(f,'rb').read(); n=dict(comment=0,line=0,string=0,char=0,directive=0,ident=0,number=0,slash=0,punct=0); b=dict(n)
    short=0
    for m in rx.finditer(s):
        t=m.group(); c=t[:1]
        k='comment' if t[:2]==b'/*' else 'line' if t[:2]==b'//' else 'string' if c==b'"' else 'char' if c==b"'" else 'directive' if t.lstrip()[:1]==b'#' and len(t)>1 else 'ident' if c.isalpha() or c==b'_' else 'number' if c.isdigit() or (c==b'.' and len(t)>1) else 'slash' if c==b'/' else 'punct'
        n[k]+=1; b[k]+=len(t); short+=k=='comment' and len(t)<64
    print(f.split('/')[-1],len(s),'bytes; '+', '.join('%s %d (%.1f%%)'%(k,n[k],100*b[k]/len(s)) for k in n),'comments under 64 bytes',short,'newlines',s.count(b'\n'))
