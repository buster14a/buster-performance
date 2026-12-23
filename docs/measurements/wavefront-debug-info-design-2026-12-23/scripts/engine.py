# The engine built from a checkout of buster, its object for sqlite3.c, and clang's: instructions, sizes, homes in
# callee-saved registers, and what the two drivers do with -g today.
#   python3 -I engine.py BUSTER_CHECKOUT
import collections
import filecmp
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import OBJDUMP, SIZE, SQLITE_DEFS, must, path, put, run, sqlite

root = sys.argv[1]
print('buster', run(['git', '-C', root, 'log', '-1', '--format=%h %cI']).strip())
FLAGS = ['-march=native', '-O1', '-fno-strict-aliasing', '-fno-pie', '-w', '-I%s/src' % root, '-c']
LINK = ['-fuse-ld=bfd', '-static', '-Wl,--wrap=__register_frame_info', '-Wl,--wrap=__deregister_frame_info']
must(['clang', *FLAGS, '%s/tools/wavefront/wf_cc.c' % root, '-o', path('wf_cc.o')])
must(['clang', *LINK, '-Wl,-e,wf_cc_start', path('wf_cc.o'), '-o', path('wf-cc')])
source = put('sqlite3.c', sqlite())
SAVED = {'%rbx', '%r12', '%r13', '%r14', '%r15'}


def look(name, obj):
    functions, instructions = [], 0
    for l in run([OBJDUMP, '-d', '--no-show-raw-insn', obj]).splitlines():
        if l.endswith('>:'):
            functions.append(0)
        m = re.match(r'\s*[0-9a-f]+:\s+(\S+)(?:\s+(.*))?$', l)
        if m and functions:
            instructions += 1
            functions[-1] += m.group(1).startswith('push') and (m.group(2) or '').strip() in SAVED
    text = re.search(r'\.text\s+(\d+)', run([SIZE, '-A', obj])).group(1)
    print('  %-9s object %d bytes, .text %s, functions %d, instructions %d; callee-saved registers pushed: %d, by function %s' % (
        name, os.path.getsize(obj), text, len(functions), instructions, sum(functions), dict(sorted(collections.Counter(functions).items()))))
    return instructions


for title, defs in (("with the census's options", SQLITE_DEFS), ('without options', [])):
    print(title)
    must([path('wf-cc'), '-c', '-w', *defs, source, '-o', path('w.o')])
    must(['clang', '-O0', '-c', '-w', *defs, source, '-o', path('c.o')])
    a, b = look('wavefront', path('w.o')), look('clang', path('c.o'))
    print('  instructions, wavefront to clang: %.3f' % (a / b))


def driver(exe, *args):
    """The driver's exit status and first line, and its object."""
    out = path('d.o')
    if os.path.exists(out):
        os.unlink(out)
    text = run([exe, *args, '-c', '-w', put('one.c', 'int main(int argc, char **argv) { int s = argc; return s; }\n'), '-o', out])
    with open(out, 'rb') if os.path.exists(out) else open(os.devnull, 'rb') as f:
        return f.read(), text.strip().split('\n')[0]


must([path('wf-cc'), '-c', '-w', '-g', source, '-o', path('g.o')])
print('buster-wf-cc -g on sqlite3.c: the object is %s' % ('the same as without, byte for byte' if filecmp.cmp(path('w.o'), path('g.o'), False) else 'DIFFERENT'))
must(['clang', *FLAGS, '%s/tools/wavefront/wf_opt_cc.c' % root, '-o', path('wf_opt_cc.o')])
must(['clang', *LINK, '-Wl,-e,wf_cc_start', path('wf_opt_cc.o'), '-o', path('buster-wf-opt')])
for level in ('-O0', '-O1', '-O2'):
    for option in ('-g', '-g1', '-ggdb', '-gdwarf-5', '-ggdb3', '-gline-tables-only', '-g0'):
        plain, _ = driver(path('buster-wf-opt'), level)
        obj, text = driver(path('buster-wf-opt'), level, option)
        print('buster-wf-opt %s %-19s %s' % (level, option, 'the same object as without' if obj and obj == plain else 'another object' if obj else 'refused: ' + text))
