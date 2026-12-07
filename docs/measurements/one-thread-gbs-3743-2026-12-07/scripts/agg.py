#!/usr/bin/env python3
# Stage shares of a profile (perf report --sort symbol lines: "  12.34%  [.] symbol").
import re, sys
def bucket(s):
    if s.startswith(('front_lex', 'front_ident', 'front_number', 'tape_ident', 'front_places', 'front_hash', 'front_names')): return '1 front: text to tokens and names'
    if s.startswith(('front_skip', 'front_mark', 'front_quiet')): return '2 front: skipped groups'
    if s.startswith(('front_engine', 'front_substitute', 'front_macro', 'front_plan', 'front_define', 'front_condition', 'front_line', 'front_raw', 'front_directive', 'front_include', 'front_file', 'front_open', 'front_lazy', 'front_if', 'front_expand', 'front_paste', 'front_arg', 'front_identify', 'front_search', 'front_enter', 'front_predef', 'front_undef', 'front_pragma', 'front_use', 'front_kept', 'front_list')): return '3 front: directives, macros, files'
    if s.startswith('front_'): return '4 front: segments and windows'
    if s in ('tape_cc_census', 'tape_cc_scan', 'tape_cc_pairs_of') or 'home' in s: return '5 generator: window scan, pairs, homes'
    if s.startswith(('tape_cc_declarat', 'tape_cc_spec', 'tape_cc_plain_declarator', 'tape_cc_type', 'tape_cc_record', 'tape_cc_enum', 'tape_cc_param', 'tape_cc_struct', 'tape_cc_typedef', 'tape_cc_global', 'tape_cc_initializer', 'tape_cc_init', 'tape_cc_static', 'tape_cc_attribute', 'tape_cc_layout', 'tape_cc_member_add', 'tape_cc_field')): return '6 generator: declarations, types, initializers'
    if s.startswith(('tape_cc_', 'tape_x_', 'tape_expr', 'tape_f80', 'tape_vector', 'tape_asm', 'tape_seq', 'tape_value', 'tape_reg', 'tape_emit', 'tape_code')): return '7 generator: statements, expressions, code'
    if s.startswith(('c_tape', 'tape_elf', 'tape_')): return '8 tape: entry, object, the rest'
    return '9 outside the path (libc, driver, startup)'
tot = {}; rows = []
for line in open(sys.argv[1]):
    m = re.match(r'\s*([\d.]+)%\s+\[.\]\s+(\S+)', line)
    if m:
        b = bucket(m.group(2)); tot[b] = tot.get(b, 0) + float(m.group(1)); rows.append((float(m.group(1)), m.group(2), b))
scale = float(sys.argv[2]) if len(sys.argv) > 2 else 0
for b in sorted(tot): print('%6.2f%% %s %s' % (tot[b], ('%7.2f M' % (tot[b] * scale / 100)) if scale else '', b[2:]))
print('%6.2f%% total' % sum(tot.values()))
if len(sys.argv) > 3:
    for b in sorted(tot):
        print(b, ' '.join('%s %.2f' % (n, p) for p, n, bb in rows if bb == b and p >= float(sys.argv[3])))
