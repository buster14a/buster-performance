#!/usr/bin/env python3
"""Recounts behind the 2026-12-12 amendment of buster14a/buster#4961.

  recount.py interiors sqlite3.i   slice interiors, packed windows, the stream model
  recount.py operators sqlite3.i   operators in function bodies (against M0's recorded events)
  recount.py slashes  < sqlite3.c  comment starts and bare slashes in the source
  recount.py receipts FILE.json... running times of the counters in bench_ab.py receipts
  recount.py m1 RAW_DIR            M1's whole-input estimates from its raw counter files
  recount.py slots STAGES.txt      dispatch slots by stage from M0's --perf-stages output
  recount.py comments < sqlite3.c  lengths of the source's comments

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


def m1(raw_dir):
    import glob
    import statistics
    forms = {'C1-Q': 'c1_q', 'C1-Q-br': 'c1_q_br', 'C1-T2': 'c1_t2', 'C1-T2-br': 'c1_t2_br', 'C1-T4': 'c1_t4',
             'C1-T4-br': 'c1_t4_br', 'C1-V-pack': 'c1_v_pack', 'C1-V-pack-br': 'c1_v_pack_br'}
    by_corpus = {}
    rows = 0
    for path in sorted(glob.glob(raw_dir.rstrip('/') + '/*.json')):
        d = json.load(open(path))
        c = d['corpora'][0]
        name = path.split('/')[-1].rsplit('_p', 1)[0]
        covered, total, recs = c['covered_toks'], c['total_toks'], c['recs']
        c1 = {k: c[v]['cyc_per_tok'] for k, v in forms.items()}
        best_c1 = min(c1, key=c1.get)
        c23 = 'c23' if c['c23']['cyc_per_unit'] <= c['c23_br']['cyc_per_unit'] else 'c23_br'
        per_token = c['b3']['cyc_per_tok'] + c['b3b']['cyc_per_tok'] + c1[best_c1] + c[c23]['cyc_per_unit'] * recs / covered
        covered_m = per_token * covered / 1e6
        whole = 1.25 * covered_m + 49.2 * (total - covered) / 1e6
        selected = ['b3', 'b3b', forms[best_c1], c23]
        passes = [v for v in c.values() if isinstance(v, dict)]
        rows += len(passes)
        by_corpus.setdefault(name, []).append(dict(
            pad=d['pad_bytes'], whole=whole, reported=c['est_whole_m'], covered_m=covered_m, per_token=per_token, best_c1=best_c1,
            ops=sum(c[k]['ret_ops'] for k in selected) / 1e6, insns=sum(c[k]['insns'] for k in selected) / 1e6,
            c1_insns=c[forms[best_c1]]['insns'] / covered, c1q_insns=c['c1_q']['insns'] / covered,
            packed=c['pack_v_toks'], packed_reported=c['pack_v_share_pct'], covered=covered, total=total, recs=recs,
            win=c['c1_v_win']['cycles'] / max(1, c['pack_v_toks']), recorded=c['recorded_share_pct'],
            zero=sum(1 for v in passes if v['cycles'] == 0 or v['l1d_loads'] == 0 or v['ret_ops'] == 0),
            min_run=min(v['min_run_pct'] for v in passes)))
    for name, runs in by_corpus.items():
        runs.sort(key=lambda r: r['pad'])
        wholes = [r['whole'] for r in runs]
        print("%s: whole-input estimate at pad 0, 1024, 2048: %s M (the files say %s); median %.3f M" % (
            name, ', '.join('%.3f' % w for w in wholes), ', '.join('%.3f' % r['reported'] for r in runs), statistics.median(wholes)))
        for r in runs:
            print("   pad %-4d best C1 %-9s %.2f cycles a covered token; covered passes alone %.3f M; they retire %.2f M operations in %.2f M instructions;"
                  " that C1 spends %.1f instructions a token (the branch-free single stream %.1f)" % (
                      r['pad'], r['best_c1'], r['per_token'], r['covered_m'], r['ops'], r['insns'], r['c1_insns'], r['c1q_insns']))
        r = runs[0]
        print("   covered %d of %d body tokens; %d records, of which the recording holds %.2f%%; packed-window tokens %d:"
              " %.2f%% of body tokens, %.2f%% of covered (the file says %.2f%%); the window pass alone %.1f cycles a packed token" % (
                  r['covered'], r['total'], r['recs'], r['recorded'], r['packed'], 100 * r['packed'] / r['total'],
                  100 * r['packed'] / r['covered'], r['packed_reported'], r['win']))
    print("pass rows in all: %d; rows with zero cycles, loads or retired operations: %d; lowest running share: %.2f%%" % (
        rows, sum(r['zero'] for runs in by_corpus.values() for r in runs), min(r['min_run'] for runs in by_corpus.values() for r in runs)))


def slots(path):
    tables = {}
    header = None
    for line in open(path):
        parts = line.split()
        if not parts:
            continue
        if parts[0] == 'STAGE':
            header = parts[1:]
            continue
        if header and len(parts) == len(header) + 1:
            try:
                values = [float(x) for x in parts[1:]]
            except ValueError:
                continue
            tables.setdefault(parts[0], {}).update(dict(zip(header, values)))
    total = tables.pop('SUM_STAGES')
    print("%-11s %9s %9s %8s %8s %8s %8s %8s %8s" % ("stage", "cycles_M", "slots_M", "retired", "fe_empty", "be_stall", "other", "ops/cyc", "bm_K"))
    for name, t in list(tables.items()) + [('ALL', total)]:
        slots_m = 8.0 * t['CYCLES_M']
        if slots_m == 0:
            continue
        retired, fe, be = t['RETOPS_M'], t['FE_NOOP_M'], t['BE_STAL_M']
        print("%-11s %9.3f %9.1f %7.1f%% %7.1f%% %7.1f%% %7.1f%% %8.2f %8.1f" % (
            name, t['CYCLES_M'], slots_m, 100 * retired / slots_m, 100 * fe / slots_m, 100 * be / slots_m,
            100 * (slots_m - retired - fe - be) / slots_m, retired / t['CYCLES_M'], t['BMISS_K']))
    body = tables['FUNC_BODY']
    print("FUNC_BODY holds %.1f%% of the slots the front end left empty, %.1f%% of the L1I misses and %.1f%% of the op-cache misses;"
          " its %.2f M retired operations at eight a cycle are %.2f M cycles" % (
              100 * body['FE_NOOP_M'] / total['FE_NOOP_M'], 100 * body['L1I_MS_K'] / total['L1I_MS_K'],
              100 * body['OC_MISS_M'] / total['OC_MISS_M'], body['RETOPS_M'], body['RETOPS_M'] / 8.0))


def comments():
    data = sys.stdin.buffer.read()
    print("input sha256", hashlib.sha256(data).hexdigest(), "bytes", len(data))
    src = data.decode('latin-1')
    pattern = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\x27(?:\\.|[^\x27\\\n])*\x27', re.S)
    lens = sorted(len(m.group()) for m in pattern.finditer(src) if m.group()[0] == '/')
    count, total = len(lens), sum(lens)
    print("comments", count, "bytes", total, "mean %.0f" % (total / count), "median", lens[count // 2])
    low = 0
    for high in (16, 32, 64, 128, 256, 1 << 30):
        sel = [l for l in lens if low < l <= high]
        print("  %s: %d comments (%.1f%%), %d bytes (%.1f%%)" % (
            ("over %d" % low) if high == 1 << 30 else ("%d to %d" % (low + 1, high)), len(sel), 100 * len(sel) / count,
            sum(sel), 100 * sum(sel) / total))
        low = high
    long_ = [l for l in lens if l > 64]
    print("longer than 64 bytes: %d (%.1f%%) holding %d bytes (%.1f%%)" % (len(long_), 100 * len(long_) / count, sum(long_), 100 * sum(long_) / total))
    inside = sum(max(0, 62 - l) / 64.0 for l in lens if l <= 61)
    print("expected to close inside the 64-byte block they start in, at a uniform start offset: %.0f (%.1f%%)" % (inside, 100 * inside / count))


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
    elif command == 'm1':
        m1(sys.argv[2])
    elif command == 'slots':
        slots(sys.argv[2])
    elif command == 'comments':
        comments()
    else:
        sys.exit(__doc__)
