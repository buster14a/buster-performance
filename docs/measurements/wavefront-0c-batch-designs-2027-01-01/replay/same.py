#!/usr/bin/env python3
"""same.py OBJECT: whether each lowered copy that copies.py made has as many bytes of code as its original. main may differ: its implicit return 0."""
import re, subprocess, sys
size = {}
for line in subprocess.run(['llvm-nm', '-S', '--defined-only', sys.argv[1]], capture_output=True, text=True, check=True).stdout.splitlines():
    part = line.split()
    if len(part) == 4 and part[2] in 'tT':
        size[part[3]] = int(part[1], 16)
copies = [n for n in size if re.search(r'__r\d+$', n)]
other = [(n, size[n], size.get(re.sub(r'__r\d+$', '', n))) for n in copies]
other = [o for o in other if o[1] != o[2] and not o[0].startswith('main__r')]
print(len(size) - len(copies), 'originals,', len(copies), 'copies,', len(other), 'of another size', other[:6])
sys.exit(1 if other or not copies else 0)
