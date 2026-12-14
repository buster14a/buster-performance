# include search oddities; each program prints V
import h, os
P='int printf(const char *, ...);\n'
M='int main(void) { printf("%d\\n", V); return 0; }\n'
items=[]
def add(name, src, flags="-w", files=None, setup=None, fname=None):
    o={}
    if setup: o['setup']=setup
    if fname: o['fname']=fname
    items.append((name, src+P+M, flags.split(), files or {}, o))
H1="#define V 1\n"; H2="#define V 2\n"
add("dir-shadows-file", '#include <x.h>\n', "-w -Ia -Ib", {"a/x.h/keep": "", "b/x.h": H1})
add("dir-shadows-file-quote", '#include "x.h"\n', "-w -Ib", {"x.h/keep": "", "b/x.h": H1})
add("dangling-symlink-first", '#include <x.h>\n', "-w -Ia -Ib", {"a/x.h": ("->", "nowhere.h"), "b/x.h": H1})
add("symlink-loop-first", '#include <x.h>\n', "-w -Ia -Ib", {"a/x.h": ("->", "x.h"), "b/x.h": H1})
add("case-differs", '#include <X.h>\n', "-w -Ia -Ib", {"a/x.h": H2, "b/X.h": H1})
add("dotslash", '#include "./x.h"\n#include "./././y.h"\n', files={"x.h": "#define W 1\n", "y.h": "#define V W\n"})
add("double-slash", '#include "a//x.h"\n#include "a///b//y.h"\n', files={"a/x.h": "#define W 1\n", "a/b/y.h": "#define V W\n"})
add("dotdot", '#include "a/../x.h"\n#include "a/b/../../a/y.h"\n', files={"x.h": "#define W 1\n", "a/y.h": "#define V W\n", "a/b/k": ""})
add("dotdot-through-symlink", '#include "s/../x.h"\n', files={"x.h": H2, "a/b/k": "", "a/x.h": H1, "s": ("->", "a/b")})
add("dotdot-missing-dir", '#if __has_include("nodir/../x.h")\n#define V 2\n#else\n#define V 1\n#endif\n', files={"x.h": H2})
add("file-as-dir", '#if __has_include("x.h/../x.h")\n#define V 2\n#else\n#define V 1\n#endif\n', files={"x.h": H2})
add("trailing-slash", '#if __has_include("x.h/")\n#define V 2\n#else\n#define V 1\n#endif\n', files={"x.h": H2})
add("has-include-dir", '#if __has_include("a")\n#define V 2\n#else\n#define V 1\n#endif\n', files={"a/k": ""})
add("has-include-dir-angle", '#if __has_include(<a>)\n#define V 2\n#else\n#define V 1\n#endif\n', "-w -I.", files={"a/k": ""})
add("has-include-empty", '#if __has_include("x.h") && __has_include(<x.h>)\n#define V 1\n#else\n#define V 2\n#endif\n', "-w -I.", files={"x.h": ""})
add("space-in-name", '#include "a b.h"\n#include <c  d.h>\n', "-w -I.", files={"a b.h": "#define W 1\n", "c  d.h": "#define V W\n"})
add("angle-space-inside", '#if __has_include(<x.h >)\n#define V 2\n#else\n#define V 1\n#endif\n', "-w -I.", files={"x.h": H2})
add("angle-leading-space", '#if __has_include(< x.h>)\n#define V 2\n#else\n#define V 1\n#endif\n', "-w -I.", files={"x.h": H2})
add("odd-chars", '#include "a#b.h"\n#include "c%d.h"\n#include "e\'f.h"\n#include <g"h.h>\n', "-w -I.", files={"a#b.h": "#define W1 1\n", "c%d.h": "#define W2 W1\n", "e'f.h": "#define W3 W2\n", 'g"h.h': "#define V W3\n"})
add("backslash-in-name", '#include "a\\b.h"\n', files={"a\\b.h": H1})
add("comment-like-name", '#include "a//b.h"\n#include <c/*d.h>\n#include "*/e.h"\n', "-w -I.", files={"a/b.h": "#define W 1\n", "c/*d.h": "#define W2 W\n", "*/e.h": "#define V W2\n"})
add("long-name", '#include "%s.h"\n' % ("n"*250), files={("n"*250)+".h": H1})
add("long-path", '#include "%s/x.h"\n' % "/".join(["d"*100]*30), files={"/".join(["d"*100]*30)+"/x.h": H1})
add("too-long-name", '#if __has_include("%s.h")\n#define V 2\n#else\n#define V 1\n#endif\n' % ("n"*300))
add("main-in-subdir", '#include "x.h"\n', files={"sub/x.h": H1, "x.h": H2, "sub/t.c": ("=>", "t.c")}, fname="t.c")
add("quote-then-I-order", '#include "x.h"\n', "-w -Ia", files={"a/x.h": H2, "x.h": H1})
add("angle-skips-cwd", '#include <x.h>\n', "-w -Ia", files={"a/x.h": H1, "x.h": H2})
add("iquote-before-I", '#include "x.h"\n', "-w -Ia -iquote b", files={"a/x.h": H2, "b/x.h": H1})
add("iquote-not-angle", '#include <x.h>\n', "-w -Ia -iquote b", files={"a/x.h": H1, "b/x.h": H2})
add("isystem-after-I", '#include <x.h>\n', "-w -isystem a -Ib", files={"a/x.h": H2, "b/x.h": H1})
add("idirafter-last", '#include <x.h>\n', "-w -idirafter a -isystem b", files={"a/x.h": H2, "b/x.h": H1})
add("I-dup-system", '#include <x.h>\n', "-w -Ia -isystem a -Ib", files={"a/x.h": H1, "b/x.h": H2})
add("I-dup-system-next", '#include <x.h>\n', "-w -Ia -isystem a -Ib -isystem c", files={"a/x.h": "#include_next <x.h>\n", "b/x.h": H1, "c/x.h": H2})
add("include-next-in-quote-dir", '#include "x.h"\n', "-w -Ia -Ib", files={"x.h": "#include_next <x.h>\n", "a/x.h": H1, "b/x.h": H2})
add("include-next-skips-same-dir", '#include <x.h>\n', "-w -Ia -Ib -Ia", files={"a/x.h": "#ifndef ONCE\n#define ONCE\n#include_next <x.h>\n#endif\n", "b/x.h": H1})
add("includer-dir-chain", '#include "a/x.h"\n', files={"a/x.h": '#include "y.h"\n', "a/y.h": '#include "b/z.h"\n', "y.h": H2, "a/b/z.h": '#include "w.h"\n', "a/b/w.h": H1, "a/w.h": H2, "w.h": H2})
add("includer-dir-via-I", '#include <x.h>\n', "-w -Ia", files={"a/x.h": '#include "y.h"\n', "a/y.h": H1, "y.h": H2})
add("symlinked-header-dir", '#include "s/x.h"\n', files={"real/x.h": '#include "y.h"\n', "real/y.h": H1, "y.h": H2, "s": ("->", "real")})
add("symlinked-header-file", '#include "x.h"\n', files={"real/x.h": '#include "y.h"\n', "real/y.h": H2, "y.h": H1, "x.h": ("->", "real/x.h")})
add("I-nonexistent", '#include <x.h>\n', "-w -Inone -Ia -Inone2", files={"a/x.h": H1})
add("I-is-file", '#include <x.h>\n', "-w -Ifile -Ia", files={"file": "", "a/x.h": H1})
add("I-trailing-slash", '#include <x.h>\n#include <sub/y.h>\n', "-w -Ia/ -Ib//", files={"a/x.h": "#define W 1\n", "b/sub/y.h": "#define V W\n"})
add("I-dot-dot", '#include <x.h>\n', "-w -Ia/b/..", files={"a/x.h": H1, "a/b/k": ""})
add("I-empty-arg", '#include <x.h>\n', "-w -I -Ia", files={"a/x.h": H1})
add("I-separate-arg", '#include <x.h>\n', "-w -I a", files={"a/x.h": H1})
add("abs-include", '#include "/proc/self/cwd/x.h"\n', files={"x.h": H1})
add("once-two-paths", '#include "a/x.h"\n#include "a/../a/x.h"\n#include "./a//x.h"\n', files={"a/x.h": "#pragma once\nenum { V = 1 };\n"})
add("once-copy-not-same", '#include "a/x.h"\n#include "b/x.h"\n', files={"a/x.h": "#pragma once\nenum { V = 1 };\n", "b/x.h": "#pragma once\nenum { W = 1 };\n"})
add("guard-same-two-files", '#include "a/x.h"\n#include "b/x.h"\n#ifndef V\n#define V 1\n#endif\n', files={"a/x.h": "#ifndef X_H\n#define X_H\n#define A 1\n#endif\n", "b/x.h": "#ifndef X_H\n#define X_H\n#define V 2\n#endif\n"})
def big(wd):
    os.makedirs(wd+"/big")
    for i in range(6000):
        open(wd+"/big/f%05d.h"%i,"w").write("#define F%d %d\n"%(i,i))
add("big-dir-6000", '#include <f00000.h>\n#include <f05999.h>\n#include <f03000.h>\n#define V (F0 + F5999 + F3000)\n', "-w -Ibig", setup=big)
add("big-dir-miss-then-next", '#include <x.h>\n', "-w -Ibig -Ia", files={"a/x.h": H1}, setup=big)
def manyI(wd):
    for i in range(300):
        os.makedirs(wd+"/i%d"%i)
    open(wd+"/i299/x.h","w").write(H1)
add("many-I-300", '#include <x.h>\n', "-w "+" ".join("-Ii%d"%i for i in range(300)), setup=manyI)
if __name__=="__main__":
    h.run_all("inc2", items)
