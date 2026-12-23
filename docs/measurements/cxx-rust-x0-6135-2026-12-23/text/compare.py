"""Compares the engine's expanded tokens with clang's. usage: compare.py UNIT ENGINE_TOKENS CLANG_TOKENS.gz

Both sides become one line a token. Where the two lexers cut or keep tokens differently, clang's side is mapped:
  ::  <=>  ->*  .*  ...     are cut as C's lexer cuts them (the C++ reader joins them again)
  "..."sv                   a string's suffix is a name of its own to C's lexer (a C++ lexer has to join them)
  integer and floating constants, and characters, are compared by value, since the engine keeps values and C's
                            characters are integers (a C++ lexer has to keep them apart)
  __LINE__                  in a macro call that spans lines is the first line to the engine and gcc, the last to clang:
                            a difference is accepted, and counted, only if the engine's number is exactly the line
                            where the call starts and clang's is a later one
  negative characters       such as '\\xEF' are compared modulo 2^64
  #pragma tokens            are left out on both sides
Prints the counts, the digests, whether they are equal and the accepted __LINE__ differences; when the digests differ,
also the first difference with its neighbours, and the exit status is 1.
"""
import ctypes
import gzip
import hashlib
import re
import struct
import sys

SPLIT = {'::': [':', ':'], '<=>': ['<=', '>'], '->*': ['->', '*'], '.*': ['.', '*'], '...': ['.', '.', '.']}
SCRATCH = re.compile(r':(\d+):\d+ <Spelling=<scratch space>')
ESCAPES = {'n': 10, 't': 9, 'r': 13, '0': 0, '\\': 92, "'": 39, '"': 34, 'a': 7, 'b': 8, 'f': 12, 'v': 11, '?': 63, 'e': 27}


def integer(text):
    digits = re.sub(r"(?i)(?:u|l|z)+$", '', text.replace("'", ''))
    if re.fullmatch(r'0[xX][0-9a-fA-F]+', digits):
        return int(digits, 16)
    if re.fullmatch(r'0[bB][01]+', digits):
        return int(digits, 2)
    if re.fullmatch(r'0[0-7]*', digits):
        return int(digits, 8)
    return int(digits) if re.fullmatch(r'[1-9][0-9]*', digits) else None


libc = ctypes.CDLL('libc.so.6')
libc.strtold.restype = ctypes.c_longdouble
libc.strtof.restype = ctypes.c_float
libc.strtod.restype = ctypes.c_double


def number(text):
    value = integer(text)
    if value is not None:
        return f'i {value}'
    m = re.fullmatch(r"([0-9a-fA-FxX.'pPeE+-]*?[0-9.])([fFlL]?)", text)
    if not m:
        return f'q {text}'
    body = m.group(1).replace("'", '').encode()
    kind = m.group(2).lower()
    if kind == 'f':
        return 'f ' + struct.pack('<f', libc.strtof(body, None)).hex()
    if kind == 'l':
        return 'l ' + bytes(ctypes.string_at(ctypes.addressof(ctypes.c_longdouble(libc.strtold(body, None))), 10)).hex()
    return 'd ' + struct.pack('<d', libc.strtod(body, None)).hex()


def character(text):
    m = re.fullmatch(r"(?:u8|u|U|L)?'(.*)'", text, re.S)
    body = m.group(1)
    if body.startswith('\\'):
        if body[1] == 'x':
            value = int(body[2:], 16)
        elif body[1] in 'uU':
            value = int(body[2:], 16)
        elif body[1].isdigit():
            value = int(body[1:], 8)
        else:
            value = ESCAPES[body[1]]
        value = value - 256 if text[0] == "'" and 127 < value < 256 else value
    elif len(body) == 1:
        value = ord(body)
    else:
        return f'c? {text}'
    return f'i {value % 2**64}'


def engine_lines(path):
    out = []
    for line in open(path, errors='surrogateescape', newline='\n'):
        kind, _, text = line.rstrip('\n').partition(' ')
        if kind == '#':
            continue
        if kind == 'f':
            text = struct.pack('<f', float.fromhex(text)).hex()
        elif kind == 'd':
            text = struct.pack('<d', float.fromhex(text)).hex()
        elif kind == 'l':
            text = bytes(ctypes.string_at(ctypes.addressof(ctypes.c_longdouble(libc.strtold(text.encode(), None))), 10)).hex()
        elif kind == 'q':
            line = number(text)
            kind, _, text = line.partition(' ')
        elif kind == 'c':
            kind = 'i'
        out.append(f'{kind} {text}')
    return out


def clang_lines(path):
    out = []
    lines = {}  # a number that clang made up (__LINE__, a paste) and the line where its outermost call starts
    row = re.compile(r"(\w+) +'(.*)' +Loc=<(.*)", re.S)
    held = ''
    for line in gzip.open(path, 'rt', errors='surrogateescape', newline='\n'):
        held += line
        if 'Loc=<' not in held or ("[UnClean='" in held and not held.endswith("']\n")):
            continue  # a spelling with a newline in it: the token's own, or the unclean one after its place
        m = row.match(held)
        held = ''
        if not m or m.group(1) == 'eof' or m.group(1).startswith('annot_'):
            continue
        kind = m.group(1)
        # clang prints a spelling with its backslashes and double quotes escaped.
        spelling = re.sub(r'\\([\\"])', r'\1', m.group(2)).replace('\\\n', '')
        if kind == 'numeric_constant':
            at = SCRATCH.search(m.group(3))
            if at and re.fullmatch(r'[0-9]+', spelling):
                lines[len(out)] = int(at.group(1))
            out.append(number(spelling))
        elif kind.endswith('char_constant'):
            out.append(character(spelling))
        elif kind.endswith('string_literal'):
            end = spelling.rindex('"') + 1
            out.append(f's {spelling[:end]}')
            out += [f'n {spelling[end:]}'] if spelling[end:] else []
        elif re.match(r'[A-Za-z_$]', spelling):
            out.append(f'n {spelling}')
        else:
            out += [f'p {p}' for p in SPLIT.get(spelling, [spelling])]
    return out, lines


def main():
    unit, ours, theirs = sys.argv[1:4]
    a = engine_lines(ours)
    b, lines = clang_lines(theirs)
    later = 0
    for i, line in lines.items():
        if i < len(a) and a[i] != b[i] and a[i] == f'i {line}' and int(b[i][2:]) > line:
            b[i] = a[i]
            later += 1
    digest = [hashlib.sha256('\n'.join(x).encode(errors='surrogateescape')).hexdigest()[:16] for x in (a, b)]
    same = digest[0] == digest[1]
    print(f'{unit}\t{len(a)}\t{len(b)}\t{digest[0]}\t{digest[1]}\t{"equal" if same else "DIFFERENT"}\t{later}')
    if not same:
        at = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
        print(f'  first difference at {at}\n    engine {a[max(0, at - 8):at + 6]}\n    clang  {b[max(0, at - 8):at + 6]}')
    return 0 if same else 1


sys.exit(main())
