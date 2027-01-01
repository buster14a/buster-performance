#!/usr/bin/env python3
"""same.py OBJECT [ORIGINAL]: whether each lowered copy that copies.py made has as many bytes of code as its original. With ORIGINAL: whether OBJECT,
whose copies are all kept, has the functions of ORIGINAL with their sizes. main may differ: its implicit return 0. So may a few others: a function
that uses thread-local data keeps its whole prologue when a flush falls into it, which depends on what stands in front. Up to a tenth is let pass."""
import re, subprocess, sys


def sizes(path):
    size = {}
    for line in subprocess.run(['llvm-nm', '-S', '--defined-only', path], capture_output=True, text=True, check=True).stdout.splitlines():
        part = line.split()
        if len(part) == 4 and part[2] in 'tT':
            size[part[3]] = int(part[1], 16)
    return size


size = sizes(sys.argv[1])
if len(sys.argv) > 2:
    want = sizes(sys.argv[2])
    other = [(n, size.get(n), want[n]) for n in want if size.get(n) != want[n]]
    extra = len(set(size) - set(want))
    print(len(want), 'functions,', extra, 'too many,', len(other), 'of another size', other[:3])
    sys.exit(1 if extra or not want or len(other) * 10 > len(want) else 0)
copies = [n for n in size if re.search(r'__r\d+$', n)]
other = [(n, size[n], size.get(re.sub(r'__r\d+$', '', n))) for n in copies]
other = [o for o in other if o[1] != o[2] and not o[0].startswith('main__r')]
print(len(size) - len(copies), 'originals,', len(copies), 'copies,', len(other), 'of another size', other[:3])
sys.exit(1 if not copies or len(other) * 10 > len(copies) else 0)
