#!/usr/bin/env python3
# oracle.py: the front's token stream against clang -E's, both as normalized tokens (#3743).
#   oracle.py check [--features FILE] [--front-arg ARG]... -- CLANG_AND_FRONT_OPTIONS... SOURCE
# The options are given once, in the front harness's spelling (--predefines FILE, -isystem DIR, -IDIR, -DNAME[=V],
# -UNAME, -include FILE); clang gets -undef -nostdinc -include PREDEFINES and the same directories and macros.
import os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
FRONT = os.environ.get('FRONT', os.path.join(HERE, 'front'))

tok_re = re.compile(r'''
 (?P<ws>\s+)
|(?P<str>(?:u8|L|u|U)?"(?:\\.|[^"\\\n])*")
|(?P<chr>(?:L|U)?'(?:\\.|[^'\\\n])*')
|(?P<id>[A-Za-z_$][\w$]*)
|(?P<num>\.?\d(?:[eEpP][+-]|[\w.])*)
|(?P<punct>\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\#\#|[][(){}.&*+\-~!/%<>^|?:;=,\#])
''', re.X)

def keywords(strict, c23):
    table = {}
    for line in subprocess.run([FRONT, '--keywords'], capture_output=True, text=True).stdout.splitlines():
        text, canon, when = line.split()
        when = int(when)
        if when == 0 or (when == 1 and not strict) or (when == 2 and c23) or (c23 and canon == '__typeof__'):
            table[text] = canon
    return table

simple_escapes = {'n': 10, 't': 9, 'r': 13, 'a': 7, 'b': 8, 'f': 12, 'v': 11, '\\': 92, "'": 39, '"': 34, '?': 63, 'e': 27}

def units(body, width):
    # a wide literal's body: code units as bytes, little endian
    raw = body.encode('latin-1')
    out = bytearray()
    i = 0
    def put(v, is_unit):
        if width == 2 and v > 0xffff and not is_unit:
            v -= 0x10000
            out.extend(struct.pack('<HH', 0xd800 + (v >> 10), 0xdc00 + (v & 0x3ff)))
        else:
            out.extend(struct.pack('<H' if width == 2 else '<I', v & (0xffff if width == 2 else 0xffffffff)))
    while i < len(raw):
        c = raw[i]
        if c == 92:
            e = chr(raw[i + 1])
            if e in 'uU':
                n = 4 if e == 'u' else 8
                put(int(raw[i + 2:i + 2 + n].decode(), 16), False); i += 2 + n
            elif e == 'x':
                i += 2; v = 0
                while i < len(raw) and chr(raw[i]) in '0123456789abcdefABCDEF':
                    v = v * 16 + int(chr(raw[i]), 16); i += 1
                put(v, True)
            elif e in '01234567':
                i += 1; v = 0; n = 0
                while i < len(raw) and n < 3 and chr(raw[i]) in '01234567':
                    v = v * 8 + int(chr(raw[i])); i += 1; n += 1
                put(v, True)
            else:
                put(simple_escapes[e], True); i += 2
        else:
            n = 1 if c < 0x80 else 2 if c < 0xe0 else 3 if c < 0xf0 else 4
            put(ord(raw[i:i + n].decode('utf-8')), False); i += n
    return bytes(out)

def decode(body):
    out = bytearray()
    i = 0
    raw = body.encode('latin-1')
    while i < len(raw):
        c = raw[i]
        if c != 92:
            out.append(c); i += 1; continue
        i += 1
        e = chr(raw[i])
        if e in 'uU':
            n = 4 if e == 'u' else 8
            out.extend(chr(int(raw[i + 1:i + 1 + n].decode(), 16)).encode('utf-8')); i += 1 + n
        elif e == 'x':
            i += 1; v = 0
            while i < len(raw) and chr(raw[i]) in '0123456789abcdefABCDEF':
                v = v * 16 + int(chr(raw[i]), 16); i += 1
            out.append(v & 255)
        elif e in '01234567':
            v = 0; n = 0
            while i < len(raw) and n < 3 and chr(raw[i]) in '01234567':
                v = v * 8 + int(chr(raw[i])); i += 1; n += 1
            out.append(v & 255)
        else:
            out.append(simple_escapes[e]); i += 1
    return bytes(out)

def number(text, unsigned_char=False):
    t = text
    low = t.lower()
    is_hex = low.startswith('0x')
    is_bin = low.startswith('0b')
    floating = ('.' in t) or (is_hex and 'p' in low) or (not is_hex and not is_bin and 'e' in low)
    if floating:
        suffix = ''
        if low.endswith('f16') and not is_hex:
            try:
                return 'N:float16:%016x' % struct.unpack('<Q', struct.pack('<d', float(t[:-3])))[0]
            except ValueError:
                return 'N:bad:' + text
        if low[-1] in 'fl' and not (is_hex and 'p' not in low):
            suffix = low[-1]; t = t[:-1]
        try:
            value = float.fromhex(t) if is_hex else float(t)
        except ValueError:
            return 'N:bad:' + text
        if suffix == 'f':
            try:
                import numpy
                bits = struct.unpack('<I', struct.pack('<f', numpy.float32(t) if not is_hex else value))[0]
            except Exception:
                bits = struct.unpack('<I', struct.pack('<f', value))[0]
            return 'N:float:%016x' % bits
        bits = struct.unpack('<Q', struct.pack('<d', value))[0]
        return 'N:%s:%016x' % ('ldouble' if suffix == 'l' else 'double', bits)
    m = re.match(r'^(0[xX][0-9a-fA-F]+|0[bB][01]+|[0-9]+)([uUlL]*)$', t)
    if not m:
        return 'N:bad:' + text
    digits, suffix = m.group(1), m.group(2).lower()
    if is_hex: value = int(digits, 16)
    elif is_bin: value = int(digits[2:], 2)
    elif digits.startswith('0') and len(digits) > 1:
        if any(c not in '01234567' for c in digits): return 'N:bad'
        value = int(digits, 8)
    else: value = int(digits)
    decimal = not (is_hex or is_bin or (digits.startswith('0') and len(digits) > 1))
    u = 'u' in suffix
    longs = suffix.count('l')
    fits_int = value <= 0x7fffffff; fits_uint = value <= 0xffffffff; fits_long = value <= 0x7fffffffffffffff
    if longs == 0 and not u:
        ty = 'int' if fits_int else 'uint' if (not decimal and fits_uint) else 'long' if fits_long else 'ulong'
    elif longs == 0:
        ty = 'uint' if fits_uint else 'ulong'
    elif not u:
        ty = ('long' if longs == 1 else 'llong') if fits_long else ('ulong' if longs == 1 else 'ullong')
    else:
        ty = 'ulong' if longs == 1 else 'ullong'
    return 'N:%s:%d' % (ty, value)

def normalize(text, table, unsigned_char=False):
    out = []
    lines = [l for l in text.split('\n') if not l.lstrip().startswith('#')]
    src = '\n'.join(lines)
    pos = 0
    n = len(src)
    while pos < n:
        m = tok_re.match(src, pos)
        if not m:
            out.append('?:' + repr(src[pos])); pos += 1; continue
        pos = m.end()
        k = m.lastgroup
        t = m.group()
        if k == 'ws': continue
        if k == 'id':
            out.append('K:' + table[t] if t in table else 'I:' + t)
        elif k == 'num':
            out.append(number(t))
        elif k == 'str':
            body = t[t.index('"') + 1:-1]
            prefix = t[:t.index('"')]
            try:
                if prefix in ('L', 'u', 'U'):
                    out.append('S:' + prefix + ':' + units(body, 2 if prefix == 'u' else 4).hex())
                else:
                    out.append('S:' + decode(body).hex())
            except Exception:
                out.append('S:bad:' + t)
        elif k == 'chr':
            if t[0] in 'LU':
                try:
                    u = struct.unpack('<I', units(t[2:-1], 4))[0]
                except Exception:
                    u = None
                if u is None: out.append('N:bad:' + t)
                elif t[0] == 'U': out.append('N:uint:%d' % u)
                else: out.append('N:int:%d' % (u if u <= 0x7fffffff else (u | 0xffffffff00000000)))
                continue
            try:
                b = decode(t[1:-1])
            except Exception:
                b = b'??'
            v = b[0] if len(b) == 1 else -999999
            if not unsigned_char and v >= 128: v -= 256
            out.append('N:int:%d' % (v & 0xffffffffffffffff))
        else:
            out.append('P:' + t)
    return out

query_spellings = ['__has_attribute', '__has_builtin', '__has_feature', '__has_extension', '__has_c_attribute', '__has_declspec_attribute', '__has_constexpr_builtin',
                   '__is_target_arch', '__is_target_vendor', '__is_target_os', '__is_target_environment', '__is_target_variant_os', '__is_target_variant_environment', '__building_module']

def answer(query, name, std):
    r = subprocess.run(['clang', '-E', '-P', '-std=' + std, '-x', 'c', '-'], input='%s(%s)\n' % (query_spellings[query], name), capture_output=True, text=True)
    try:
        return int(r.stdout.strip().split()[-1])
    except Exception:
        return 0

def main():
    args = sys.argv[1:]
    if args[0] != 'check':
        sys.exit('usage')
    args = args[1:]
    features = os.path.join(HERE, 'features-auto.txt')
    front_extra = []
    std = 'gnu17'
    quiet = False
    while args[0] != '--':
        if args[0] == '--features': features = args[1]; args = args[2:]
        elif args[0] == '--front-arg': front_extra.append(args[1]); args = args[2:]
        elif args[0] == '--std': std = args[1]; args = args[2:]
        elif args[0] == '--quiet': quiet = True; args = args[1:]
        else: sys.exit('bad option ' + args[0])
    opts = args[1:]
    clang = ['clang', '-E', '-P', '-undef', '-nostdinc', '-std=' + std, '-Wno-everything']
    i = 0
    unsigned_char = False
    while i < len(opts):
        o = opts[i]
        if o == '--predefines': clang += ['-include', opts[i + 1]]; i += 2
        elif o == '-isystem' or o == '-include': clang += [o, opts[i + 1]]; i += 2
        elif o == '-funsigned-char': clang.append(o); unsigned_char = True; i += 1
        else: clang.append(o); i += 1
    strict = not std.startswith('gnu')
    c23 = std.endswith('23') or std.endswith('2x')
    table = keywords(strict, c23)
    expected = subprocess.run(clang, capture_output=True)
    if expected.returncode != 0:
        # What clang refuses the front must not take.
        front = [FRONT] + front_extra + (['--strict'] if strict else []) + (['--c23'] if c23 else []) + opts
        got = subprocess.run(front, capture_output=True, env=dict(os.environ, FEATURES=features))
        if got.returncode == 0:
            print('ACCEPTS', opts[-1], '| clang:', expected.stderr.decode('latin-1').strip().splitlines()[0][:200]); sys.exit(4)
        sys.exit(3)
    want = normalize(expected.stdout.decode('latin-1'), table, unsigned_char)
    front = [FRONT, '--dump'] + front_extra + (['--strict'] if strict else []) + (['--c23'] if c23 else []) + opts
    env = dict(os.environ, FEATURES=features, FEATURE_LOG='1')
    for attempt in range(12):
        got = subprocess.run(front, capture_output=True, env=env)
        unknown = sorted(set(l for l in got.stderr.decode('latin-1').splitlines() if l.startswith('feature-query ')))
        if not unknown: break
        with open(features, 'a') as f:
            for l in unknown:
                _, q, name = l.split()
                f.write('%s %s %d\n' % (q, name, answer(int(q), name, std)))
    err = got.stderr.decode('latin-1').strip()
    have = got.stdout.decode('latin-1').split('\n')
    if have and have[-1] == '': have.pop()
    if got.returncode != 0:
        print('BAIL', opts[-1], '|', err.splitlines()[-1] if err else ''); sys.exit(2)
    if want == have:
        if not quiet: print('same', opts[-1], len(want), 'tokens')
        sys.exit(0)
    k = 0
    while k < len(want) and k < len(have) and want[k] == have[k]: k += 1
    print('DIFFER', opts[-1], 'at token', k, 'of', len(want), 'vs', len(have))
    print('  clang:', ' '.join(want[max(0, k - 8):k]), '>>>', ' '.join(want[k:k + 8]))
    print('  front:', ' '.join(have[max(0, k - 8):k]), '>>>', ' '.join(have[k:k + 8]))
    sys.exit(1)

main()
