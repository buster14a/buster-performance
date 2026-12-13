#!/bin/bash
# census12.sh: census.sh's prints (not for merge) for change12's form, whose batch check answers pass or fail in
# foreign_debug_check_mixed_batch.
f=src/buster/compiler/foreign_debug.c
python3 - "$f" <<'PY'
import sys
p=sys.argv[1]; s=open(p).read()
a=s.index("__attribute__((noinline)) static bool foreign_debug_check_mixed_batch(")
b=s.index("    return pass;\n", a)
s=s[:b]+'    fprintf(stderr, "census\\tmixed\\t%d\\t%u\\n", pass ? 1 : 0, count);\n'+s[b:]
c=s.index("    else if (first_index < limit)\n    {\n")
c2=c+len("    else if (first_index < limit)\n    {\n")
s=s[:c2]+'        fprintf(stderr, "census\\tsection\\t%llu\\n", (unsigned long long)(limit - first_index));\n'+s[c2:]
open(p,'w').write(s)
PY
