# Sweep generator: writes files that put a construct at a window boundary, one file per offset.
import sys, os
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
n = 0
def w(name, text):
    global n
    with open(os.path.join(out, name), 'w', newline='') as f:
        f.write(text)
    n += 1
# A: the tail. A literal's prefix, a spliced name, a number's separator near the file's last 79 bytes.
tails = {
    'u8s': 'const char* s = u8"abcdefghijklmn";\n',
    'Ls': 'const int* s = (const int*)L"abcdefghijklmn";\n',
    'us': 'const void* s = u"abcdefghijklmn";\n',
    'Uc': 'int s = U\'x\';\n',
    'u8c': 'int s = u8\'x\';\n',
    'splice': 'int abc\\\ndef = 1;\n',
    'line': 'int x =\n"ab\\\ncd" [0] + __LINE__;\n',
}
for key, t in tails.items():
    for k in range(0, 150):
        w('tail-%s-%03d.c' % (key, k), 'int a0; int a1; int a2;\n' + ' ' * k + '\n' + t + '/* ' + 'p' * 40 + ' */\n')
# B: a window's span (65,472 bytes from its first): the prefix's last byte at the span's end, give or take.
for k in range(0, 80):
    body = ''
    line = 0
    while len(body) < 65400 - 60 + k:
        body += 'int v%05d;\n' % line
        line += 1
    body += ' ' * (65470 - len(body) + k - 40) if 65470 - len(body) + k - 40 > 0 else ''
    w('span-%03d.c' % k, body + '\nconst char* s = u8"abcdefghijklmn"; int t = __LINE__;\n' + 'int z;\n' * 40)
print(n)
