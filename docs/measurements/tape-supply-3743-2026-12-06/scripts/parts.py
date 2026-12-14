#!/usr/bin/env python3
# parts.py TOTALS PROFILE...: per-function sample counts of several events (perf report --stdio --sort sym -n) joined
# into one table, each event's samples scaled to that event's whole-compile total (TOTALS: event=count,...), and
# summed by the part of the tape path each function belongs to.
import re, sys
def part(sym):
    if sym.startswith('front_lex') or sym in ('front_number', 'front_ident_slow', 'tape_ident_insert', 'front_number_end', 'front_lex_literal'): return 'front: lexing'
    if sym.startswith('front_skip'): return 'front: skipped groups'
    if sym.startswith(('front_engine', 'front_substitute', 'front_paste', 'front_macro', 'front_plan', 'front_expand', 'front_context', 'front_stringify', 'front_argument', 'front_raw_token', 'front_emit')): return 'front: macro expansion'
    if sym.startswith(('front_line', 'front_define', 'front_condition', 'front_evaluate', 'front_directive', 'front_include', 'front_file', 'front_info', 'front_identify', 'front_undef', 'front_pragma')): return 'front: directives and files'
    if sym in ('tape_cc_refill', 'front_segment', 'front_window_fill', 'front_resolve', 'tape_refill') or sym.startswith('front_'): return 'front: segments, resolution, the rest'
    if sym in ('tape_cc_census',): return 'generator: homes census'
    if sym.startswith(('tape_cc_decl', 'tape_cc_plain_declarator', 'tape_cc_spec', 'tape_cc_type', 'tape_cc_enum', 'tape_cc_record', 'tape_cc_attributes', 'tape_cc_array_of', 'tape_cc_const_int', 'tape_cc_parameters', 'tape_cc_member_add', 'tape_cc_bind', 'tape_cc_global_symbol', 'tape_cc_init', 'tape_cc_types_compatible', 'tape_cc_function_type', 'tape_cc_pointer_to', 'tape_cc_struct')): return 'generator: declarations, types, initializers'
    if sym.startswith(('tape_x_', 'tape_imm', 'tape_emit', 'tape_code')): return 'generator: instruction bytes'
    if sym in ('tape_cc_function', 'tape_cc_compile', 'tape_cc_statement_end', 'tape_cc_condition', 'tape_cc_expression_statement', 'tape_cc_for_head', 'tape_cc_return_value', 'tape_cc_scope_close', 'tape_cc_switch', 'tape_cc_case', 'tape_cc_label', 'tape_cc_goto', 'tape_cc_spill_before_branch', 'c_tape_compile', 'tape_cc_defer', 'tape_cc_deferred_compile', 'tape_cc_stmt_expr_statements'): return 'generator: statements, control, functions'
    if sym.startswith(('tape_cc_', 'tape_expr_', 'tape_seq_', 'tape_f80', 'tape_asm')): return 'generator: expressions and values'
    if sym.startswith(('tape_elf', 'tape_object', 'tape_arena', 'tape_')): return 'object, arena, the rest of the path'
    if sym.startswith('__mem') or sym.startswith('mem') or sym.startswith('__str'): return 'libc memory and strings'
    return 'other'
if __name__ == '__main__':
    totals = dict((k, float(v)) for k, v in (kv.split('=') for kv in sys.argv[1].split(',')))
    events = []
    table = {}
    for path in sys.argv[2:]:
        event = path.split('/')[-1].split('.', 1)[1].rsplit('.txt', 1)[0]
        events.append(event)
        for line in open(path):
            m = re.match(r'\s*([0-9.]+)%\s+(\d+)\s+\[(.)\]\s+(\S+)', line)
            if m:
                table.setdefault(m.group(4), {})[event] = table.setdefault(m.group(4), {}).get(event, 0) + int(m.group(2))
    sums = {e: sum(v.get(e, 0) for v in table.values()) for e in events}
    def scaled(v, e): return v.get(e, 0) / sums[e] * totals.get(e, sums[e]) if sums[e] else 0.0
    parts = {}
    for sym, v in table.items():
        p = parts.setdefault(part(sym), {})
        for e in events: p[e] = p.get(e, 0.0) + scaled(v, e)
    print('totals (M):', ' '.join('%s=%.2f' % (e, totals.get(e, sums[e]) / 1e6) for e in events), '| samples:', ' '.join('%s=%d' % (e, sums[e]) for e in events))
    print('%-46s' % 'part' + ''.join('%22s' % e[:21] for e in events))
    for name, p in sorted(parts.items(), key=lambda kv: -kv[1].get(events[0], 0)):
        print('%-46s' % name + ''.join('%14.2f M %4.1f%%' % (p.get(e, 0) / 1e6, 100 * p.get(e, 0) / (totals.get(e, sums[e]) or 1)) for e in events))
    print()
    print('%-34s' % 'function' + ''.join('%22s' % e[:21] for e in events))
    for sym, v in sorted(table.items(), key=lambda kv: -scaled(kv[1], events[0]))[:int(totals.get('top', 45))]:
        print('%-34s' % sym[:33] + ''.join('%14.2f M %4.1f%%' % (scaled(v, e) / 1e6, 100 * scaled(v, e) / (totals.get(e, sums[e]) or 1)) for e in events))
