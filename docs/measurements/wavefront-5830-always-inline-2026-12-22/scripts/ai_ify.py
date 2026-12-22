# every static function definition or prototype at column 0 becomes always_inline
import sys,re
s=open(sys.argv[1]).read()
AI='__attribute__((always_inline)) '
n=0
def f(m):
    global n; n+=1
    return 'static inline '+AI+m.group(1)
# a header up to ( ... ) followed by { or ;   (no = [ before the paren)
s=re.sub(r'(?m)^(?:SQLITE_PRIVATE|static)\s+(?!const char \*const|struct \w+ *\{)((?:inline\s+)?[A-Za-z_][\w \t\*\n]*?\b[\w]+\s*\((?:[^(){};]|\([^(){};]*\))*\)\s*[{;])',f,s)
open(sys.argv[2],'w').write(s); print(n,file=sys.stderr)
