#!/usr/bin/env python3
# two-steps.py TREE LEVEL FILE...: whether Develop's two steps (C to LLVM's text, and that to an object) give the object of one command, at LEVEL
# (-O1, -O3). TREE is the trial's tree, configured (`./build.sh configure`). The commands are those that Ninja has for Develop there: only the level is
# another one, the files go to a directory of its own, and one command stands for two by leaving out what stops clang before the optimizer.
# For each FILE it prints the first 32 digits of both objects' SHA-256. Of a pair that differs it says which names do, and whether anything else does.
# Exit status: 0 if every pair is the same file or differs in names of private symbols alone, else 1.
import concurrent.futures, glob, hashlib, os, re, shlex, shutil, struct, subprocess, sys, tempfile
tree, level, files = os.path.abspath(sys.argv[1]), sys.argv[2], sys.argv[3:]
build = os.path.dirname(glob.glob(tree + '/build/cmake/*/build-Develop.ninja')[0])
work = tempfile.mkdtemp(prefix='two-steps-')
def run(arguments, data=None, directory=build):
    done = subprocess.run(arguments, input=data, cwd=directory, capture_output=True)
    if done.returncode != 0:
        sys.exit('%s: %s' % (arguments[:4], done.stderr.decode()[-800:]))
    return done.stdout
commands = {}
for line in run(['ninja', '-f', 'build-Develop.ninja', '-t', 'commands', 'all', 'buster-ld']).decode().splitlines():
    # What CMake puts around a compile, `cd` and a change of its dependency file, isn't needed.
    words = next((w for w in map(shlex.split, line.split(' && ')) if any(os.path.basename(x) == 'clang' for x in w)), [])
    for w in words:
        if w.endswith('.ll') or w.endswith('.ll.o') or w.endswith('.pch'):
            kind = 'pch' if '-emit-pch' in words or '-x' in words and 'c-header' in words else 'object' if '-x' in words and 'ir' in words else 'text'
            commands.setdefault((kind, os.path.relpath(w, build) if os.path.isabs(w) else w), words)
pch = next(words for (kind, name), words in commands.items() if kind == 'pch' and 'Develop' in name and 'test' not in os.path.basename(name))
def at_level(words):
    return [level if re.fullmatch(r'-O[0-3sz]', w) else w for w in words]
own = work + '/system.pch'
words = at_level(pch)
words[words.index('-o') + 1] = own
run(words)
def zero(text):
    # As build/irstep.c does: the places of inline assembly, which are offsets in all that clang has read.
    places = set(re.findall(rb'!srcloc !(\d+)', text))
    return re.sub(rb'(?m)^!(\d+) = !\{(i64 [^}]*)\}', lambda m: m.group(0) if m.group(1) not in places else b'!%s = !{%s}' % (m.group(1), re.sub(rb'i64 \d+', b'i64 0', m.group(2))), text)
def sections(path):
    # An ELF object's sections, without the table of names and without its size, and its symbols: name, type and binding, section, value, size.
    # A relocation names a symbol by its number, so equal relocations of equal symbols mean the same.
    data = open(path, 'rb').read()
    table, count, names = struct.unpack_from('<Q', data, 40)[0], struct.unpack_from('<H', data, 60)[0], struct.unpack_from('<H', data, 62)[0]
    headers = [struct.unpack_from('<IIQQQQIIQQ', data, table + 64 * i) for i in range(count)]
    def text(section, at):
        start = headers[section][4] + at
        return data[start:data.index(b'\0', start)].decode()
    out, symbols = [], []
    for name, kind, flags, address, offset, size, link, info, align, entry in headers:
        content = b'' if kind == 8 else data[offset:offset + size]
        if kind == 2:
            for value in struct.iter_unpack('<IBBHQQ', content):
                symbols.append((text(link, value[0]),) + value[1:])
            content = b''
        title = text(names, name)
        out.append((title, kind, flags, address, link, info, align, entry) + ((size, content) if title != '.strtab' else ()))
    return out, symbols
def one(file):
    name = file[len('src/'):-len('.c')]
    # A file that this build doesn't have, as string.c, which only CI's tools use, takes the commands of one that it has.
    like = name if ('text', 'Develop/objects/' + name + '.ll') in commands else 'buster/linker/place'
    first = [w.replace('/src/' + like + '.c', '/src/' + name + '.c') for w in at_level(commands['text', 'Develop/objects/' + like + '.ll'])]
    second = at_level(commands['object', 'Develop/objects/' + like + '.ll.o'])
    clang = next(i for i, w in enumerate(first) if os.path.basename(w).startswith('clang'))
    kept, skip = [], False
    for w in first[clang:]:
        if skip or w in ('-MD',):
            skip = False
        elif w in ('-MF', '-MT', '-o'):
            skip = True
        else:
            kept.append(w)
    kept[kept.index('-include-pch') + 1] = own
    text = zero(run(kept + ['-o', '-']))
    whole = [w for i, w in enumerate(kept) if w not in ('-emit-llvm', '-S', '-disable-llvm-passes') and not (w == '-Xclang' and kept[i + 1] == '-disable-llvm-passes')]
    base = work + '/' + name.replace('/', '.')
    run(whole + ['-c', '-o', base + '.one.o'])
    second = [w for w in second if not w.endswith('.ll')]
    second[second.index('-o') + 1] = base + '.two.o'
    run(second[:second.index('-c')] + ['-c', '-', '-o', base + '.two.o'], text)
    a, b = (hashlib.sha256(open(base + suffix, 'rb').read()).hexdigest() for suffix in ('.one.o', '.two.o'))
    lines, good = ['%s %s %s %s' % ('same     ' if a == b else 'DIFFERENT', a[:32], b[:32], file)], a == b
    if a != b:
        (x, first_symbols), (y, second_symbols) = sections(base + '.one.o'), sections(base + '.two.o')
        renamed = [(p[0], q[0]) for p, q in zip(first_symbols, second_symbols) if p[0] != q[0]]
        private = all(p.startswith('.L') and q.startswith('.L') for p, q in renamed)
        same = x == y and [s[1:] for s in first_symbols] == [s[1:] for s in second_symbols]
        good = private and same and len(renamed) != 0
        lines.append('          %d private names: %s. All sections, relocations and symbols are otherwise %s' %
                     (len(renamed), ', '.join('%s and %s' % p for p in renamed[:3]) + (' ...' if len(renamed) > 3 else ''), 'the same' if same and private else 'NOT the same'))
    return good, lines
with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
    results = list(pool.map(one, files))
shutil.rmtree(work)
print('clang: %s' % run(['clang', '--version']).decode().splitlines()[0])
sources = sorted(glob.glob(tree + '/src/buster/**/*.[ch]', recursive=True))
print('sources: %d files, %s' % (len(sources), hashlib.sha256(b''.join(os.path.relpath(s, tree).encode() + b'\0' + open(s, 'rb').read() + b'\0' for s in sources)).hexdigest()[:32]))
print('level: %s. one command, two steps' % level)
for good, lines in results:
    print('\n'.join(lines))
print('%d of %d are the same file, %d differ in private names alone' % (sum(1 for g, l in results if len(l) == 1), len(results), sum(1 for g, l in results if g and len(l) != 1)))
sys.exit(0 if all(g for g, l in results) and results else 1)
