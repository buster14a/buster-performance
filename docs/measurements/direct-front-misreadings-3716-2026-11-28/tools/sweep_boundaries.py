# sweep_boundaries.py DIR: texts that put a construct at a window's span and capacity boundaries, and names longer than
# a window's span (#3716).
import os, sys
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
os.chdir(out)
# A window's capacity (2,048 tokens): every line's prefix ends 64, 128 or 192 bytes after the last literal's end, so
# the window that fills up ends at a block between a `u8` and its quote.
for d in (64, 128, 192):
    lines = []
    for i in range(6000):
        head = 'int a%05d; const char* s%05d = ' % (i, i)
        need = d - 2 - len(head) - len('u8')
        fill = ''
        while len(fill) + 4 <= need - 1:
            fill += 'c + '
        fill = fill + ' ' * (need - len(fill))
        lines.append(head + fill + 'u8"x";\n')
    open('cap-u8-%d.c' % d, 'w').write('int c;\n' + ''.join(lines))
# A window's span (65,472 bytes from its first): sparse text, the prefix's quote at the span's end, give or take.
for k in range(-4, 5):
    pre = 'int a;\n'
    at = 65470 + k
    pad = at - len(pre) - len('const char* s = ')
    body = pre + (' ' * 1000 + '\n') * (pad // 1001)
    body += ' ' * (at - len(body) - len('const char* s = '))
    body += 'const char* s = u8"abc"; int t = __LINE__;\n' + 'int z;\n' * 30
    assert body.find('u8"') == at
    open('span%+d.c' % k, 'w').write(body)
# Names longer than a window's span.
name = 'n' * 70000
open('long-ident.c', 'w').write('int a;\nint %s;\nint b;\n' % name)
open('long-define.c', 'w').write('#define %s 1\nint b;\n' % name)
open('long-arg.c', 'w').write('#define M(x) x\nint M(%s);\nint b;\n' % name)
open('long-ident-65500.c', 'w').write('int a;\nint %s;\nint b = 2;\n' % ('n' * 65500))
