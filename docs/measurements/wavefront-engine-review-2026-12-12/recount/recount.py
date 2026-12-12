#!/usr/bin/env python3
"""Recounts behind the 2026-12-12 amendment of buster14a/buster#4961.

  recount.py interiors sqlite3.i   slice interiors, packed windows, the stream model
  recount.py operators sqlite3.i   operators in function bodies (against M0's recorded events)
  recount.py slashes  < sqlite3.c  comment starts and bare slashes in the source
  recount.py receipts FILE.json... running times of the counters in bench_ab.py receipts

sqlite3.i is `clang -E -P` of sqlite3.c (SHA-256 in ../census/sqlite3.i.sha256). The
tokenizer is a regular expression, as in ../scripts/census.py, so counts are approximate.
"""
import hashlib
import json
import re
import sys

TOKEN = re.compile(r'''\s+|[A-Za-z_]\w*|(?:0[xX][0-9a-fA-F]+|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)[uUlLfF]*|(?:L|u8|u|U)?"(?:\\.|[^"\\])*"|(?:L|u|U)?'(?:\\.|[^'\\])*'|\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||\+=|-=|\*=|/=|%=|&=|\|=|\^=|[-+*/%&|^~!<>=?:;,.(){}\[\]\#]''')


def tokens_and_bodies(path):
    data = open(path, 'rb').read()
    print("input sha256", hashlib.sha256(data).hexdigest(), "bytes", len(data))
    src = data.decode('latin-1')
    toks = [m.group() for m in TOKEN.finditer(src) if not m.group().isspace()]
    count = len(toks)
    bodies = []
    depth = 0
    i = 0
    while i < count:
        t = toks[i]
        if t == '{':
            if depth == 0 and i > 0 and toks[i - 1] == ')':
                j = i
                inner = 0
                while j < count:
                    if toks[j] == '{':
                        inner += 1
                    elif toks[j] == '}':
                        inner -= 1
                        if inner == 0:
                            break
                    j += 1
                bodies.append((i, j))
                i = j + 1
                continue
            depth += 1
        elif t == '}':
            depth -= 1
        i += 1
    return toks, bodies


def interiors(path):
    toks, bodies = tokens_and_bodies(path)
    body_incl = sum(e - s + 1 for s, e in bodies)
    print("tokens", len(toks), "bodies", len(bodies), "body tokens with outer braces", body_incl,
          "without", body_incl - 2 * len(bodies))
    inter = []
    separators = 0
    for bi, (s, e) in enumerate(bodies):
        cur = 0
        for k in range(s + 1, e):
            if toks[k] in (';', '{', '}'):
                separators += 1
                if cur:
                    inter.append((bi, cur))
                cur = 0
            else:
                cur += 1
        if cur:
            inter.append((bi, cur))
    short = [(b, l) for b, l in inter if l <= 64]
    long_ = [(b, l) for b, l in inter if l > 64]
    long_fns = set(b for b, _ in long_)
    long_fn_tokens = sum(bodies[b][1] - bodies[b][0] + 1 for b in long_fns)
    tok_short = sum(l for _, l in short)
    tok_long = sum(l for _, l in long_)
    print("nonempty interiors", len(inter), "| at most 64 tokens:", len(short), "holding", tok_short,
          "| longer:", len(long_), "holding", tok_long, "in", len(long_fns), "functions of", long_fn_tokens, "tokens")
    print("shares of body tokens with outer braces: short interiors %.1f%%, long interiors %.1f%%, separators and outer braces %.1f%%" % (
        100 * tok_short / body_incl, 100 * tok_long / body_incl, 100 * (body_incl - tok_short - tok_long) / body_incl))
    print("one interior a window: windows", len(short), "occupancy %.1f%%" % (100 * tok_short / (64 * len(short))))
    wins = 0
    fill = 0
    prev_b = None
    for b, l in inter:
        if l > 64:
            if fill:
                wins += 1
            fill = 0
            prev_b = b
            continue
        if b != prev_b or fill + l > 64:
            if fill:
                wins += 1
            fill = 0
        fill += l
        prev_b = b
    if fill:
        wins += 1
    print("packed until full, stopping at a function's end or a long interior: windows", wins,
          "occupancy %.1f%%" % (100 * tok_short / (64 * wins)), "ratio %.1fx" % (len(short) / wins))
    print("coverage cap if a long interior sent its whole function away: %.1f%%" % (100 * (1 - long_fn_tokens / body_incl)))
    print("largest bodies", sorted((e - s + 1 for s, e in bodies), reverse=True)[:3])

    def model(target, lanes_count, largest_first=False):
        tiles = []
        start = 0
        cur = []
        for s, e in bodies:
            cur.append(e - s + 1)
            if e + 1 - start >= target:
                tiles.append(cur)
                cur = []
                start = e + 1
        if cur:
            tiles.append(cur)
        rounds = 0
        tok = 0
        for fl in tiles:
            fl = list(fl)
            if largest_first and fl:
                m = max(range(len(fl)), key=lambda q: fl[q])
                fl = [fl[m]] + fl[:m] + fl[m + 1:]
            lanes = [0] * lanes_count
            for l in fl:
                q = min(range(lanes_count), key=lambda z: lanes[z])
                lanes[q] += l
            rounds += max(lanes)
            tok += sum(fl)
        return rounds, 100 * tok / (lanes_count * rounds)

    print("stream model: a tile ends at the first function end at or past the target; each free stream takes the next whole function; one token a stream a round")
    for target in (4096, 24576, 49152, 98304):
        r2, o2 = model(target, 2)
        r4, o4 = model(target, 4)
        _, o4l = model(target, 4, True)
        print("target %6d: two %.1f%% (%d rounds) | four %.1f%% (%d rounds) | four, largest first %.1f%% | four win under %.2fx a two-stream round" % (
            target, o2, r2, o4, r4, o4l, r2 / r4))


def operators(path):
    toks, bodies = tokens_and_bodies(path)
    keywords = {'if', 'while', 'for', 'switch', 'sizeof', 'return', 'do', 'else', 'case', 'default', 'goto', 'break',
                'continue', '__attribute__', '__extension__', '__builtin_offsetof', '__alignof__', '_Alignof',
                'typeof', '__typeof__'}
    assigns = {'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>='}
    binary = {'/', '%', '<<', '>>', '<', '>', '<=', '>=', '==', '!=', '|', '^'}
    ident = re.compile(r'[A-Za-z_]\w*$')
    c = dict(body=0, arrow=0, dot=0, bracket=0, call=0, assign=0, binary_unambiguous=0, land=0, lor=0, ternary=0,
             incdec=0, kw_if=0, kw_return=0)
    for s, e in bodies:
        c['body'] += e - s - 1
        for k in range(s + 1, e):
            t = toks[k]
            if t == '->':
                c['arrow'] += 1
            elif t == '.':
                c['dot'] += 1
            elif t == '[':
                c['bracket'] += 1
            elif t == '(' and ident.match(toks[k - 1]) and toks[k - 1] not in keywords:
                c['call'] += 1
            elif t in assigns:
                c['assign'] += 1
            elif t in binary:
                c['binary_unambiguous'] += 1
            elif t == '&&':
                c['land'] += 1
            elif t == '||':
                c['lor'] += 1
            elif t == '?':
                c['ternary'] += 1
            elif t in ('++', '--'):
                c['incdec'] += 1
            elif t == 'if':
                c['kw_if'] += 1
            elif t == 'return':
                c['kw_return'] += 1
    print("bodies", len(bodies))
    for k, v in c.items():
        print("%-20s %d" % (k, v))
    print("binary_unambiguous counts / % << >> < > <= >= == != | ^ only; + - * & are left out, being unary too.")
    print("bracket counts array declarators too; assign counts initializers too; dot counts designators too.")


def slashes():
    data = sys.stdin.buffer.read()
    print("input sha256", hashlib.sha256(data).hexdigest(), "bytes", len(data))
    src = data.decode('latin-1')
    pattern = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\x27(?:\\.|[^\x27\\\n])*\x27', re.S)
    state = dict(comments=0, comment_bytes=0)

    def replace(m):
        s = m.group()
        if s[0] == '/':
            state['comments'] += 1
            state['comment_bytes'] += len(s)
            return ' ' + '\n' * s.count('\n')
        return '""'

    code = pattern.sub(replace, src)
    lines = code.split('\n')
    in_directives = sum(l.count('/') for l in lines if l.lstrip().startswith('#'))
    elsewhere = sum(l.count('/') for l in lines if not l.lstrip().startswith('#'))
    print("comment starts, active and skipped text alike:", state['comments'], "holding", state['comment_bytes'], "bytes")
    print("bare slashes outside comments and literals: in directive lines", in_directives, "| in other lines", elsewhere)


def receipts(paths):
    software = {'task-clock', 'page-faults'}
    for path in paths:
        values = 0
        over = 0
        passes = 0
        equal = 0
        with_software = 0
        with_software_equal = 0
        low = None
        high = None

        def walk(o):
            nonlocal values, over, passes, equal, with_software, with_software_equal, low, high
            if isinstance(o, dict):
                events = {k: v for k, v in o.items() if isinstance(v, dict) and 'run_pct' in v and 'value' in v}
                if events:
                    runs = [v['run_pct'] for v in events.values() if v['run_pct'] is not None]
                    passes += 1
                    values += len(runs)
                    over += sum(1 for r in runs if r > 100)
                    if runs:
                        low = min(runs) if low is None else min(low, min(runs))
                        high = max(runs) if high is None else max(high, max(runs))
                    same = len(set(runs)) == 1
                    equal += same
                    if any(k in software for k in events):
                        with_software += 1
                        with_software_equal += same
                for v in o.values():
                    walk(v)
            elif isinstance(o, list):
                for x in o:
                    walk(x)

        walk(json.load(open(path)))
        print("%s: run_pct values %d, over 100: %d, range %s to %s | passes %d, every event the same running time in %d | passes with task-clock or page-faults %d, the same in %d" % (
            path.split('/')[-1], values, over, low, high, passes, equal, with_software, with_software_equal))


if __name__ == '__main__':
    command = sys.argv[1] if len(sys.argv) > 1 else ''
    if command == 'interiors':
        interiors(sys.argv[2])
    elif command == 'operators':
        operators(sys.argv[2])
    elif command == 'slashes':
        slashes()
    elif command == 'receipts':
        receipts(sys.argv[2:])
    else:
        sys.exit(__doc__)
