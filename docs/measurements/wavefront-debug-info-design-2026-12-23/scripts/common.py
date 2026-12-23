# Shared by this record's scripts: temporary files, commands, SQLite's source and clang's object of it.
# Run the scripts with `python3 -I`; each adds its own directory to the module path.
import atexit
import hashlib
import io
import os
import re
import shutil
import ssl
import subprocess
import tempfile
import urllib.request
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
WORK = tempfile.mkdtemp(prefix='wfdbg-')
atexit.register(shutil.rmtree, WORK, True)

DWARFDUMP = os.environ.get('DWARFDUMP', 'llvm-dwarfdump-23')
OBJDUMP = os.environ.get('OBJDUMP', 'llvm-objdump-23')
READELF = os.environ.get('LLVM_READELF', 'llvm-readelf-23')
SIZE = os.environ.get('LLVM_SIZE', 'llvm-size-23')
SYMBOLIZER = os.environ.get('SYMBOLIZER', 'llvm-symbolizer-23')

# SQLite 3.53.2's amalgamation, the unit every count here is about, and the options of the census.
SQLITE_ZIP = 'https://www.sqlite.org/2026/sqlite-amalgamation-3530200.zip'
SQLITE_C_SHA256 = '0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d'
SQLITE_DEFS = ['-DSQLITE_OMIT_LOAD_EXTENSION', '-DSQLITE_THREADSAFE=0', '-DSQLITE_ENABLE_MEMSYS5', '-DSQLITE_ENABLE_RTREE']
# The vector code of the prototypes: the host features host_isa.h asks for that they use.
VECTOR = ['-march=x86-64-v4', '-mavx512vbmi', '-mavx512vbmi2', '-mavx512vpopcntdq', '-mavx512bitalg', '-mgfni', '-mbmi2', '-mtune=znver5', '-fno-strict-aliasing']


def path(name):
    return os.path.join(WORK, name)


def put(name, data):
    p = path(name)
    with open(p, 'wb') as f:
        f.write(data if isinstance(data, bytes) else data.encode())
    return p


def run(cmd, inp=None, **kw):
    """The command's output and errors as text."""
    if isinstance(inp, str):
        inp = inp.encode()
    return subprocess.run(cmd, input=inp, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **kw).stdout.decode(errors='replace')


def must(cmd, inp=None, **kw):
    """The command's output as bytes; the script stops when it fails."""
    if isinstance(inp, str):
        inp = inp.encode()
    p = subprocess.run(cmd, input=inp, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **kw)
    if p.returncode:
        raise SystemExit('%s\n%s' % (' '.join(cmd), p.stderr.decode(errors='replace')[:2000]))
    return p.stdout


def sqlite():
    """sqlite3.c's bytes, from $WFDBG_SQLITE or the release archive."""
    given = os.environ.get('WFDBG_SQLITE')
    if given:
        with open(given, 'rb') as f:
            text = f.read()
    else:
        ca = '/root/.ccr/ca-bundle.crt'
        ctx = ssl.create_default_context(cafile=ca if os.path.exists(ca) else None)
        z = zipfile.ZipFile(io.BytesIO(urllib.request.urlopen(SQLITE_ZIP, context=ctx).read()))
        text = z.read([n for n in z.namelist() if n.endswith('/sqlite3.c')][0])
    if hashlib.sha256(text).hexdigest() != SQLITE_C_SHA256:
        raise SystemExit('sqlite3.c is not the one this record was made with')
    return text


def sqlite_object(*flags):
    """clang -O0's object of sqlite3.c."""
    p = path('sqlite3%s.o' % ''.join(flags))
    if not os.path.exists(p):
        must(['clang', '-O0', *flags, '-w', '-c', '-x', 'c', *SQLITE_DEFS, '-', '-o', p], sqlite())
    return p


def line_rows(obj):
    """(address, line, column, flags) of every row of an object's line table, end_sequence rows left out."""
    text = run([DWARFDUMP, '--debug-line', obj])
    rows = re.findall(r'^0x([0-9a-f]+)\s+(\d+)\s+(\d+)\s+\d+\s+\d+\s+\d+\s+\d+(.*)$', text, re.M)
    return [(int(a, 16), int(l), int(c), f.split()) for a, l, c, f in rows if 'end_sequence' not in f]


def jumps(obj):
    """(address of the jump, address it goes to) of every direct jump, and of every entry of a switch's table."""
    code = re.findall(r'^\s*([0-9a-f]+):\s+(j\S+)[ \t]*(?:0x)?([0-9a-f]+)\b', run([OBJDUMP, '-d', '--no-show-raw-insn', obj]), re.M)
    out = [(int(a, 16), int(t, 16)) for a, _, t in code]
    direct = len(out)

    # A table holds target - table for each case, so an entry's relocation adds the entry's own place in the table.
    def relocated(section):
        text = run([READELF, '-rW', obj]).split("'.rela%s'" % section, 1)[-1].split('Relocation section')[0]
        return re.findall(r'^([0-9a-f]+)\s+[0-9a-f]+ R_X86_64_PC32\s+[0-9a-f]+ (\S+) ([+-]) ([0-9a-f]+)', text, re.M)

    entries = {int(a, 16): int(x, 16) for a, s, _, x in relocated('.rodata') if s == '.text'}
    tables = {(int(x, 16) if sign == '+' else -int(x, 16)) + 4: int(a, 16) for a, s, sign, x in relocated('.text') if s == '.rodata'}
    tables = {t: a - 3 for t, a in tables.items() if t in entries}  # the lea that names the table
    for table, lea in tables.items():
        e = table
        while e in entries and (e == table or e not in tables):
            out.append((lea, entries[e] - (e - table)))
            e += 4
    return out, direct, len(tables)


def assemble(text, name, *flags):
    p = path(name)
    must(['clang', '-c', '-x', 'assembler', '-', '-o', p, *flags], text)
    return p


def compile_c(source, name, *flags):
    p = path(name)
    must(['clang', *flags, source, '-o', p])
    return p
