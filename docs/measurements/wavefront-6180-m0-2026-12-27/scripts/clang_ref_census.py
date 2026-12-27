#!/usr/bin/env python3
"""Clang 23.1.4 -O0 -g reference census across benchpress corpora for #6180 M0.
Measures exact plain vs -g .o size, .text size, .debug_* sizes, debug relocation counts,
and llvm-dwarfdump line-row / DIE counts for direct comparison with wavefront real-engine census.
"""
import os
import re
import subprocess
import sys
import tempfile


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True, check=True)


def inspect_obj(clang_bin, obj_path):
    llvm_dir = os.path.dirname(clang_bin)
    dwarfdump = os.path.join(llvm_dir, 'llvm-dwarfdump')
    readelf = 'readelf'
    r_sec = run([readelf, '-SW', obj_path]).stdout
    secs = {}
    for line in r_sec.splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)', line)
        if m:
            secs[m.group(1)] = int(m.group(2), 16)
    r_rel = run([readelf, '-rW', obj_path]).stdout
    dbg_relocs = 0
    in_dbg = False
    for line in r_rel.splitlines():
        if line.startswith("Relocation section '"):
            sec = line.split("'")[1]
            in_dbg = sec.startswith('.rela.debug_')
        elif in_dbg and re.match(r'^[0-9a-f]{8,}\s+', line):
            dbg_relocs += 1
    dbg_bytes = sum(v for k, v in secs.items() if k.startswith('.debug_') or k.startswith('.rela.debug_'))
    line_bytes = secs.get('.debug_line', 0)
    info_bytes = secs.get('.debug_info', 0)
    str_bytes = secs.get('.debug_str', 0) + secs.get('.debug_line_str', 0) + secs.get('.debug_str_offsets', 0)
    addr_bytes = secs.get('.debug_addr', 0)
    eh_bytes = secs.get('.eh_frame', 0)
    text_bytes = secs.get('.text', 0)
    obj_size = os.path.getsize(obj_path)

    # Count line rows via llvm-dwarfdump --debug-line (fast on single large unit)
    rows = 0
    is_stmt_rows = 0
    if line_bytes > 0 and os.path.exists(dwarfdump):
        dl = run([dwarfdump, '--debug-line', obj_path]).stdout
        for line in dl.splitlines():
            if line.startswith('0x') and 'end_sequence' not in line:
                rows += 1
                if 'is_stmt' in line:
                    is_stmt_rows += 1
    return {
        'obj_size': obj_size,
        'text': text_bytes,
        'eh_frame': eh_bytes,
        'dbg_total': dbg_bytes,
        'debug_line': line_bytes,
        'debug_info': info_bytes,
        'debug_str': str_bytes,
        'debug_addr': addr_bytes,
        'dbg_relocs': dbg_relocs,
        'line_rows': rows,
        'is_stmt_rows': is_stmt_rows,
    }


def compile_and_measure(clang_bin, name, src, extra_flags, tmpdir):
    o_plain = os.path.join(tmpdir, f'{name}_plain.o')
    o_dbg = os.path.join(tmpdir, f'{name}_dbg.o')
    base = [clang_bin, '-O0', '-c', '-w'] + extra_flags + [src]
    run(base + ['-o', o_plain])
    run(base + ['-g', '-gdwarf-5', '-o', o_dbg])
    p_sz = os.path.getsize(o_plain)
    p_sec = inspect_obj(clang_bin, o_plain)
    d_sec = inspect_obj(clang_bin, o_dbg)
    return {
        'name': name,
        'plain_o': p_sz,
        'dbg_o': d_sec['obj_size'],
        'delta_o': d_sec['obj_size'] - p_sz,
        'text': d_sec['text'],
        'eh_frame': p_sec['eh_frame'],
        'dbg_total': d_sec['dbg_total'],
        'debug_line': d_sec['debug_line'],
        'debug_info': d_sec['debug_info'],
        'debug_str': d_sec['debug_str'],
        'debug_addr': d_sec['debug_addr'],
        'dbg_relocs': d_sec['dbg_relocs'],
        'line_rows': d_sec['line_rows'],
        'is_stmt_rows': d_sec['is_stmt_rows'],
    }


def main():
    clang_bin = sys.argv[1]
    inp = sys.argv[2]
    rad = f'{inp}/raddebugger'
    ft_flags = []
    try:
        ft_flags = subprocess.check_output(['pkg-config', '--cflags', 'freetype2'], text=True).split()
    except Exception:
        pass
    rad_common = [
        '-mcx16', '-DBUILD_DEBUG=1', '-D_GNU_SOURCE', '-D_USE_MATH_DEFINES',
        '-Dstrdup=_strdup', '-Dgnu_printf=printf', '-DLNX_WM_ICON=1',
        '-DBUILD_GIT_HASH="5b0d5f6"', '-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103',
        '-I', f'{rad}/src', '-I', f'{rad}/local',
    ] + ft_flags
    targets = [
        ('sqlite3', f'{inp}/corpus/sqlite/sqlite3.c', ['-DSQLITE_THREADSAFE=0', '-DSQLITE_OMIT_LOAD_EXTENSION=1']),
        ('shell', f'{inp}/corpus/sqlite/shell.c', ['-I', f'{inp}/corpus/sqlite', '-DSQLITE_THREADSAFE=0', '-DSQLITE_OMIT_LOAD_EXTENSION=1']),
        ('radbin', f'{rad}/src/radbin/radbin_main.c', rad_common),
        ('lnk', f'{rad}/src/linker/lnk.c', rad_common),
        ('raddbg', f'{rad}/src/raddbg/raddbg_main.c', rad_common),
    ]
    print(f'{"unit":10s} {"plain_KB":>9s} {"dbg_KB":>9s} {"delta_KB":>9s} {"text_KB":>8s} {"eh_KB":>7s} {"dline_KB":>9s} {"dinfo_KB":>9s} {"dstr_KB":>8s} {"relocs":>8s} {"rows":>9s} {"is_stmt":>8s}')
    with tempfile.TemporaryDirectory(prefix='m0-clang-ref-') as tmpdir:
        for name, src, flags in targets:
            if not os.path.exists(src):
                print(f'{name:10s} MISSING {src}')
                continue
            try:
                r = compile_and_measure(clang_bin, name, src, flags, tmpdir)
                print(f'{r["name"]:10s} {r["plain_o"]/1024:9.1f} {r["dbg_o"]/1024:9.1f} {r["delta_o"]/1024:9.1f} '
                      f'{r["text"]/1024:8.1f} {r["eh_frame"]/1024:7.1f} {r["debug_line"]/1024:9.1f} {r["debug_info"]/1024:9.1f} '
                      f'{r["debug_str"]/1024:8.1f} {r["dbg_relocs"]:8d} {r["line_rows"]:9d} {r["is_stmt_rows"]:8d}', flush=True)
            except subprocess.CalledProcessError as e:
                print(f'{name:10s} COMPILE_FAIL: {e.stderr[:200]}', flush=True)


if __name__ == '__main__':
    main()
