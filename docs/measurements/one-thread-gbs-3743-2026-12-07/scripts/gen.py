#!/usr/bin/env python3
# Inputs for the byte-class ladder: what one thread of the tape path does with each kind of byte of sqlite3.c.
# usage: gen.py SQLITE3_C PREPROCESSED_C OUTDIR
import re, sys, os
src = open(sys.argv[1], 'rb').read()
pre = open(sys.argv[2], 'rb').read()
out = sys.argv[3]
os.makedirs(out, exist_ok=True)
size = len(src)

def write(name, data):
    open(os.path.join(out, name), 'wb').write(data)
    print(name, len(data))

# 1. comments: the file's own block comments, one after another, to the file's size.
comments = re.findall(rb'/\*.*?\*/', src, re.S)
body = b'\n'.join(comments)
while len(body) < size: body += b'\n' + body
write('comments.c', body[:body.rfind(b'*/', 0, size) + 2] + b'\nint ladder_comments;\n')

# 2. skipped: the whole file in a group that is never read.
write('skipped.c', b'#if 0\n' + src + b'\n#endif\nint ladder_skipped;\n')

# 3. the preprocessed text as it is (lexing, names and the generator, no directive and no macro).
write('preprocessed.c', pre)

# 4. top-level pieces of the preprocessed text, for the repetitive and the declaration inputs.
pieces = []
depth = 0; start = 0; i = 0; n = len(pre); body = False
while i < n:
    c = pre[i]
    if c == 0x22 or c == 0x27:
        j = i + 1
        while pre[j] != c:
            j += 2 if pre[j] == 0x5c else 1
        i = j + 1; continue
    if c == 0x7b or c == 0x28:
        if depth == 0 and c == 0x7b:
            j = i - 1
            while pre[j] in b' \t\r\n': j -= 1
            body = pre[j] == 0x29
            opened = i
        depth += 1
    elif c == 0x7d or c == 0x29:
        depth -= 1
        if depth == 0 and c == 0x7d and body:
            pieces.append((start, i + 1, opened)); start = i + 1; body = False
    elif c == 0x3b and depth == 0:
        pieces.append((start, i + 1, False)); start = i + 1
    i += 1
functions = [(a, b) for a, b, f in pieces if f is not False]
print('pieces', len(pieces), 'functions', len(functions), 'function bytes', sum(b - a for a, b in functions))

# 5. declarations: the file scope without any function body (a definition becomes its prototype).
decl = bytearray(); 
for a, b, f in pieces:
    if f is False:
        text = pre[a:b]
        if re.search(rb'\)\s*;$', text) and b'=' not in text and b'typedef' not in text: text = re.sub(rb'\b(static|inline|__inline|__inline__)\b', b'', text)
        decl += text
    else:
        decl += re.sub(rb'\b(static|inline|__inline|__inline__)\b', b'', pre[a:f]) + b';'
write('declarations.c', bytes(decl))

# 6. repetitive: one function of median size, renamed, to the preprocessed text's size.
#    Every branch of the generator repeats with a period of one function.
def renamable(a, b):
    text = pre[a:b]
    m = re.match(rb'\s*static\s+[A-Za-z_][A-Za-z_0-9 \*]*?\b(sqlite3[A-Za-z_0-9]*|[a-z][A-Za-z_0-9]*)\s*\(', text)
    return m
sized = sorted((b - a, a, b) for a, b in functions)
names = None
for want in (0.5, 0.9):
    k = int(len(sized) * want)
    while k < len(sized):
        _, a, b = sized[k]
        m = renamable(a, b)
        if m and pre[a:b].count(m.group(1)) == 1:
            text = pre[a:b]; name = m.group(1)
            copies = []
            total = 0; c = 0
            while total < len(pre):
                t = text.replace(name, name + b'_r%d' % c, 1)
                copies.append(t); total += len(t); c += 1
            tag = 'median' if want == 0.5 else 'large'
            write('repeat-%s.c' % tag, bytes(decl) + b'\n' + b'\n'.join(copies) + b'\n')
            print(' ', tag, 'function', name.decode(), len(text), 'bytes x', c)
            break
        k += 1

# 7. a table: bytes as an initializer, the file's size.
row = b','.join(b'0x%02x' % ((i * 37 + 11) & 255) for i in range(16)) + b',\n'
write('table.c', b'unsigned char ladder_table[] = {\n' + row * (size // len(row)) + b'};\n')
