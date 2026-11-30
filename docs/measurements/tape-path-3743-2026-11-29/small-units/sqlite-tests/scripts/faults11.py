#!/usr/bin/env python3
# Plants one fault at a time in the SQLite test commands' harness (sqlite_test.c, sqlite_testfixture.c), rebuilds, and
# runs the inventory's cases that must catch it: the shell's row and the testfixture row's own (stand-in) cases.
# usage: faults11.py REPOSITORY SCRATCH CORPUS
import subprocess, sys, os
repo, scratch, corpus = sys.argv[1], sys.argv[2], sys.argv[3]
T = 'src/buster/compiler/sqlite_test.c'
F = 'src/buster/compiler/sqlite_testfixture.c'
faults = [
    ('A1 the shell: sqlite3.c left by the path is accepted', T, "        ok = ok && (taken || u != 1);\n", "        ok = ok && (taken || u != 7);\n", 'shell'),
    ('A2 every object reads as the tape path\'s', T, "            found = memmem(bytes, size, mark, sizeof(mark)) != NULL;\n", "            found = true;\n", 'both'),
    ('A3 the shell\'s files compiled without --tape', T, '        arguments[count++] = "--tape";\n', '', 'shell'),
    ('A4 the mark is the full pipeline\'s', T, '    static const char mark[] = "buster tape";\n', '    static const char mark[] = "buster";\n', 'both'),
    ('B1 the CC compiles without --tape', F, '-c --tape \\"${options[@]}\\"', '-c \\"${options[@]}\\"', 'fixture'),
    ('B2 sqlite3.c\'s object counts whoever wrote it', F, "*amalgamation |= tape && length >= 10", "*amalgamation |= length >= 10", 'fixture'),
    ('B3 every unit counts as the tape path\'s', F, "                *taken += tape;\n", "                *taken += 1;\n", 'fixture'),
    ('B4 the CC never splits a command', F, 'if [ \\"$links\\" = 0 ] || [ \\"$sources\\" = 0 ]; then\\n', 'if true; then\\n', 'fixture'),
    ('B5 an option that ends in .c is a source to compile', F, '    "        -*) arguments+=(\\"$a\\") ;;\\n"\n', '', 'fixture'),
    ('B6 an option that ends in .c is dropped', F, '    "        -*) options+=(\\"$a\\") ;;\\n"\n', '', 'fixture'),
    ('B8 the build passes whatever the count says', F, "    return same && amalgamation;\n", "    return same;\n", 'fixture'),
    ('B9 a run of no script passes', F, "    failed += !ran;\n", "    failed += 0;\n", 'fixture'),
    ('B10 the output\'s name stays among a compile\'s options', F, '-o|-rpath) skip=1 ;;', '-rpath) skip=1 ;;', 'fixture'),
    ('B12 a -c command is split too', F, '-c|-E|-S|-M|-MM|-fsyntax-only) links=0 ;;', '-E|-S|-M|-MM|-fsyntax-only) links=0 ;;', 'fixture'),
]
def run(command, **kw):
    return subprocess.run(command, cwd=repo, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, **kw)
def original(path):
    return subprocess.run(['git', 'show', 'HEAD:' + path], cwd=repo, stdout=subprocess.PIPE, check=True, text=True).stdout
def build():
    r = run(['./build.sh'], env=dict(os.environ, BUSTER_TOOLCHAIN='path'))
    return r.returncode == 0
def check(name):
    env = dict(os.environ, BUSTER_COMPILER='./build/compiler', BUSTER_CORPUS=corpus)
    r = run(['bash', '-e', os.path.join(scratch, 'row-sqlite.sh' if name == 'shell' else 'row-fixture-own.sh')], env=env)
    return r.returncode
caught = 0
for title, path, old, new, checks in faults:
    text = original(path)
    assert text.count(old) == 1, (title, text.count(old))
    open(os.path.join(repo, path), 'w').write(text.replace(old, new))
    built = build()
    results = []
    for name in (['shell', 'fixture'] if checks == 'both' else [checks]):
        status = check(name) if built else -1
        results.append('%s row %s' % (name, 'FAILS (caught)' if status != 0 else 'passes (MISSED)'))
    ok = built and all('caught' in r for r in results)
    caught += ok
    print('%s: %s%s' % (title, '' if built else 'DID NOT BUILD; ', ', '.join(results)), flush=True)
    open(os.path.join(repo, path), 'w').write(text)
print('%u of %u faults caught' % (caught, len(faults)), flush=True)
print('rebuilt clean' if build() else 'CLEAN REBUILD FAILED', flush=True)
