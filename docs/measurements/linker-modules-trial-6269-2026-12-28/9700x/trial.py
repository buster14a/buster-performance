# trial.py SET ROUND: one hold's builds. The directory of this script has: today/ (the tree as it is), tree/ (the linker as modules),
# system2.h, unity.py, irstep.c, lists. Each line: set, round, what, wall seconds, CPU seconds, exit status.
import os
import shutil
import subprocess
import sys
import time

R = os.path.dirname(os.path.abspath(__file__))
which, number = sys.argv[1], int(sys.argv[2])
JOBS = '8'
ENV = dict(os.environ, BUSTER_TOOLCHAIN='path', BUSTER_HOST_ARCH='znver5')
OUT = open(R + '/results.txt', 'a')


def run(what, command, cwd, log='/log.txt'):
    os.sync()
    with open(R + log, 'w') as f:
        begin = time.time()
        child = subprocess.Popen(command, cwd=cwd, stdout=f, stderr=f, env=ENV)
        _, status, usage = os.wait4(child.pid, 0)
        wall = time.time() - begin
        child.returncode = status
    line = '%-9s %d %-24s %7.2f %7.2f %d' % (which, number, what, wall, usage.ru_utime + usage.ru_stime, status >> 8)
    print(line, flush=True)
    OUT.write(line + '\n')
    OUT.flush()
    if status:
        print(open(R + log).read()[-3000:])
        sys.exit(1)


def ninja(name):
    return ['ninja', '-f', R + '/' + name + '/build.ninja', '-j', JOBS]


def make(name, scheme, opt):
    shutil.rmtree(R + '/' + name, ignore_errors=True)
    subprocess.run([sys.executable, '-I', R + '/ninja.py', R, name, scheme, opt], check=True)


EDITS = {
    'base': ('src/buster/base.h', '#define BUSTER_UNUSED(value) ((void)(value))\n', '#define BUSTER_UNUSED(value) ((void)(value))\nint buster_build_edit(int value);\n'),
    'arena': ('src/buster/arena.h', 'void arena_release(Arena* arena);\n', 'void arena_release(Arena* arena);\nvoid arena_build_edit(Arena* arena);\n'),
    'import': ('src/buster/linker/import.c', ' && header->sh_size % entry_size == 0;', ' && header->sh_size % entry_size == 0 && header->sh_size != 1;'),
}


def middle(tree, path):
    lines = open(tree + '/' + path).read().split('\n')
    at = [i for i in range(1, len(lines)) if lines[i] == '{' and lines[i - 1].endswith(')') and not lines[i - 1].startswith((' ', '#'))]
    i = at[len(at) // 2]
    return '\n'.join(lines[:i + 1] + ['    __asm__ volatile("");'] + lines[i + 1:])


def edited(tree, edit):
    if edit in EDITS:
        path, old, new = EDITS[edit]
        text = open(tree + '/' + path).read()
        assert text.count(old) == 1, path
        return path, text, text.replace(old, new)
    path = {'write_impl': 'src/buster/linker/write_impl.c', 'resolve': 'src/buster/linker/resolve.c', 'convert': 'src/buster/linker/convert.c',
            'driver-test': 'src/tests/linker/driver.c'}[edit]
    return path, open(tree + '/' + path).read(), middle(tree, path)


SIDES = {'today': (R + '/today', ['./build.sh', '--config', 'Develop']), 'ir-O3': (R + '/tree', ninja('ir-O3')), 'ir-O1': (R + '/tree', ninja('ir-O1')),
         'plain-O3': (R + '/tree', ninja('plain-O3')), 'plain-O1': (R + '/tree', ninja('plain-O1'))}
order = ['today', 'ir-O3', 'ir-O1']
if number % 2:
    order.reverse()
if which == 'develop':
    for side in (order if number else order + ['plain-O3', 'plain-O1']):
        if side == 'today':
            shutil.rmtree(R + '/today/build', ignore_errors=True)
            run('today configure', ['./build.sh', 'configure', '--config', 'Develop'], R + '/today')
            run('today', SIDES[side][1], SIDES[side][0])
        else:
            make(side, side.split('-')[0], '-' + side.split('-')[1])
            run(side, SIDES[side][1], SIDES[side][0])
elif which == 'edits' or which == 'big':
    for edit in (['base', 'arena', 'import'] if which == 'edits' else ['write_impl', 'resolve', 'convert', 'driver-test']):
        for side in order:
            tree, command = SIDES[side]
            path, old, new = edited(tree, edit)
            for text, label in ((new, 'in'), (old, 'out')):
                with open(tree + '/' + path, 'w') as f:
                    f.write(text)
                run('%s %s %s' % (side, edit, label), command, tree)
elif which == 'release':
    if number % 2 == 0:
        shutil.rmtree(R + '/today/build', ignore_errors=True)
        run('today configure', ['./build.sh', 'configure', '--config', 'Release'], R + '/today')
        run('today', ['./build.sh', '--config', 'Release'], R + '/today')
    shutil.rmtree(R + '/release', ignore_errors=True)
    subprocess.run([sys.executable, '-I', R + '/release.py', R, 'release'], check=True)
    run('modules', ninja('release'), R + '/tree')
    if number % 2:
        shutil.rmtree(R + '/today/build', ignore_errors=True)
        run('today configure', ['./build.sh', 'configure', '--config', 'Release'], R + '/today')
        run('today', ['./build.sh', '--config', 'Release'], R + '/today')
elif which == 'tests':
    for side in order:
        program = R + '/today/build/compiler' if side == 'today' else R + '/' + side + '/compiler'
        for command in ('test-foreign', 'test-import', 'test-lanes', 'test-inflate', 'test-executable'):
            os.sync()
            begin = time.time()
            with open(R + '/log-%s-%s.txt' % (side, command), 'w') as f:
                p = subprocess.run([program, command], cwd=SIDES[side][0], stdout=f, stderr=f, env=ENV)
            line = '%-9s %d %-24s %7.2f %7.2f %d' % (which, number, side + ' ' + command, time.time() - begin, 0.0, p.returncode)
            print(line, flush=True)
            OUT.write(line + '\n')
