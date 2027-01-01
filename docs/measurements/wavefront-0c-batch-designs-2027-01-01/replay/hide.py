#!/usr/bin/env python3
"""hide.py IN.i OBJECT OUT.i: makes the static functions that OBJECT lacks `static inline` in the preprocessed text. OBJECT is what the compiler makes
of the original file. It leaves out unused static functions that come from an #include, and lowers them all when the text is one file."""
import re, subprocess, sys

sys.dont_write_bytecode = True
from copies import definitions

src = open(sys.argv[1]).read()
have = {l.split()[-1] for l in subprocess.run(['llvm-nm', '--defined-only', sys.argv[2]], capture_output=True, text=True, check=True).stdout.splitlines()}
out, at, hidden = [], 0, 0
for start, name, ns, ne, body, end in definitions(src):
    word = re.search(r'\bstatic\b', src[start:ns])
    if name not in have and word and not re.search(r'\binline\b|\b__inline', src[start:ns]):
        out.append(src[at:start + word.start()] + 'inline ')
        at = start + word.start()
        hidden += 1
out.append(src[at:])
open(sys.argv[3], 'w').write(''.join(out))
print(hidden, 'unused functions hidden', file=sys.stderr)
