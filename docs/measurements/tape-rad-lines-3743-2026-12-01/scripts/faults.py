#!/usr/bin/env python3
# Faults planted in the line comments' mask, one at a time on a committed tree: each built and test-tape run, which must
# fail. Usage: faults.py CHECKOUT LOG
import subprocess, sys
root, log = sys.argv[1], sys.argv[2]
F = 'src/buster/compiler/c_tape_front.c'
faults = [
    ('opens inside', F, "if (((opens & line_comment) | splices | (backslashes >> 63) | run_out) != 0)", "if ((splices | (backslashes >> 63) | run_out) != 0)"),
    ('splices', F, "const uint64_t splices = (uint64_t)landings & ~blanks & newlines;", "const uint64_t splices = (uint64_t)landings & ~blanks & newlines & 0;"),
    ('backslash last', F, "if (((opens & line_comment) | splices | (backslashes >> 63) | run_out) != 0)", "if (((opens & line_comment) | splices | run_out) != 0)"),
    ('run out', F, "const unsigned char run_out = _addcarry_u64(0, backslashes << 1, blanks, &landings);", "const unsigned char run_out = (unsigned char)(0 & _addcarry_u64(0, backslashes << 1, blanks, &landings));"),
    ('text end', F, "const uint64_t stops = newlines | ((uint64_t)(end - p) < 64u ? UINT64_C(1) << (end - p) : 0u);", "const uint64_t stops = newlines | (0 & (uint64_t)(end - p));"),
    ('settle on carry', F, "line_settle = carry.line_comment != 0;", "line_settle = false && carry.line_comment != 0;"),
    ('carry out', F, "carry.line_comment = line_comment >> 63;", "carry.line_comment = 0 & (line_comment >> 63);"),
    ('settle function', F, "    if (carry->line_comment != 0)\n    {\n        // A line comment goes on", "    if (false && carry->line_comment != 0)\n    {\n        // A line comment goes on"),
    ('budget settle', F, "if ((carry.in_comment | carry.line_comment | carry.word | carry.cover) != 0 && !F->bailed)", "if ((carry.in_comment | carry.word | carry.cover) != 0 && !F->bailed)"),
    ('first per line', F, "const uint64_t line_firsts = line_events & ~(line_events - ((stops << 1) | 1u)) & line_starts;", "const uint64_t line_firsts = line_starts | (line_events & 0);"),
    ('stops kept out', F, "line_comment = (stops - line_firsts) & ~stops;", "line_comment = (stops - line_firsts);"),
    ('blanks without newlines', F, "const uint64_t blanks = _mm512_testn_epi8_mask(code, code) & ~newlines;", "const uint64_t blanks = _mm512_testn_epi8_mask(code, code) | (newlines & 0);"),
    ('words in comments', F, "const uint64_t ident_all = _mm512_test_epi8_mask(code, code_letter) & ~commented;", "const uint64_t ident_all = _mm512_test_epi8_mask(code, code_letter) & ~comment;"),
    ('opens outside block comments', F, "const uint64_t line_opens = slash & next_slash & ~comment;", "const uint64_t line_opens = slash & next_slash;"),
    ('carry in', F, "const uint64_t line_starts = line_opens | carry.line_comment;", "const uint64_t line_starts = line_opens;"),
]
results = []
for name, path, old, new in faults:
    full = root + '/' + path
    text = open(full).read()
    if text.count(old) != 1:
        results.append((name, 'NOT PLANTED (%d matches)' % text.count(old)))
        continue
    open(full, 'w').write(text.replace(old, new))
    b = subprocess.run(['./build.sh', '--config', 'Release'], cwd=root, capture_output=True, text=True)
    if b.returncode != 0:
        verdict = 'BUILD FAILED'
    else:
        try:
            t = subprocess.run(['./build/compiler', 'test-tape'], cwd=root, capture_output=True, text=True, timeout=900)
            verdict = 'caught' if t.returncode != 0 else 'SURVIVED'
            detail = (t.stderr.strip().split('\n') or [''])[0][:160]
        except subprocess.TimeoutExpired:
            verdict, detail = 'caught (timeout)', ''
    subprocess.run(['git', 'checkout', '--', path], cwd=root, check=True)
    results.append((name, verdict + ('' if verdict.startswith('BUILD') else ': ' + detail)))
    with open(log, 'a') as f:
        f.write('%s: %s\n' % results[-1])
print('\n'.join('%s: %s' % r for r in results))
