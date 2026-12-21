#!/usr/bin/env python3
# buster#5702: compile + link + run of real workloads on the 9700X, one job a lock hold.
#   frontier.py plan WORKLOAD            print the jobs of a workload, one a line, with a timeout
#   frontier.py prep WORKLOAD            untimed: lists, reference outputs, which units every point builds
#   frontier.py compile WORKLOAD ITEM GROUP
#   frontier.py link WORKLOAD
#   frontier.py run WORKLOAD ITEM
# Every timed measurement is `taskset -c 2 perf stat` over `runlist LIST`, so a build of many processes is one count.
import concurrent.futures
import glob
import hashlib
import json
import os
import shlex
import shutil
import subprocess
import sys
import time

B = os.path.expanduser('~/buster-fast-bench/5702-claude')
W = '/dev/shm/5702-claude'
BIN = B + '/bin'
WF = BIN + '/buster-wf-cc'
TAPE = BIN + '/compiler-tape'
LD = BIN + '/buster-ld'
RUNLIST = BIN + '/runlist'
CLANG = '/usr/bin/clang'
# CI's staged clang 23.1.4, for compile-time controls only (points s0, s1, s2): it has no opt or llc for the rungs.
STAGED = os.path.expanduser('~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang')
OPT = '/usr/bin/opt'
LLC = '/usr/bin/llc'
CORPUS = '/var/lib/buster-9700x/corpora/preprocessor-391e729af658'
IN = B + '/inputs'
LISTS = B + '/lists'
RAW = B + '/results/raw.jsonl'
STATE = B + '/results/state'
POINTS = ['wf', 'tape', 'c0', 'c1', 'c2', 'rb', 'rf']
GROUPS = {'fast': ['wf', 'tape'], 'c0': ['c0'], 'c1': ['c1'], 'c2': ['c2'], 'rb': ['rb'], 'rf': ['rf'], 's0': ['s0'], 's1': ['s1'], 's2': ['s2'], 'staged': ['s0', 's1', 's2']}
PLANNED = ['fast', 'c0', 'c1', 'c2', 'rb', 'rf']
EVENTS = 'task-clock,cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults'
CPU = '2'
# The host's clang (Arch's 23.1.1) turns -fstack-protector-strong on by default; upstream's and CI's staged clang do not, and
# neither wavefront nor the tape emits canaries, so every host-clang point turns it off (revision 2 of the flags).
NO_SSP = '-fno-stack-protector'
REVISION = 2
RUN_ID = time.time()
RUNG_LLC = {'rb': ['-O2', '-regalloc=basic'], 'rf': ['-O2', '-regalloc=fast']}


def log(*words, end='\n'):
    print(*words, end=end, flush=True)


def machine(tag):
    load = open('/proc/loadavg').read().strip()
    busy = subprocess.run('ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6', shell=True, capture_output=True, text=True).stdout
    log(f'-- machine {tag} {time.strftime("%H:%M:%S", time.gmtime())} loadavg {load}\n{busy}', end='')


def cc_cmds(point, flags, src, obj):
    if point == 'wf':
        result = [[WF, '-w', *flags, '-c', src, '-o', obj]]
    elif point == 'tape':
        result = [[TAPE, '-w', *flags, '-c', src, '-o', obj]]
    elif point in ('c0', 'c1', 'c2'):
        result = [[CLANG, '-O' + point[1], NO_SSP, '-w', *flags, '-c', src, '-o', obj]]
    elif point in ('s0', 's1', 's2'):
        result = [[STAGED, '-O' + point[1], '-w', *flags, '-c', src, '-o', obj]]
    else:
        raw = obj[:-2] + '.raw.bc'
        promoted = obj[:-2] + '.sroa.bc'
        result = [
            [CLANG, '-O1', NO_SSP, '-w', '-Xclang', '-disable-llvm-passes', '-emit-llvm', *flags, '-c', src, '-o', raw],
            [OPT, '-passes=sroa', raw, '-o', promoted],
            [LLC, *RUNG_LLC[point], '-relocation-model=pic', '-filetype=obj', promoted, '-o', obj],
        ]
    return result


def batch_cmd(point, flags, srcs):
    if point == 'wf':
        result = [WF, '-w', *flags, '-c', *srcs]
    else:
        result = [TAPE, '--lanes', '1', '-w', *flags, '-c', *srcs]
    return result


def entry(argv, cwd='', stdin='', stdout=''):
    return {'cwd': cwd, 'stdin': stdin, 'stdout': stdout, 'argv': argv}


def write_list(path, entries):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w') as file:
        for item in entries:
            fields = [item['cwd'], item['stdin'], item['stdout'], *item['argv']]
            assert all('\t' not in field and '\n' not in field for field in fields)
            file.write('\t'.join(fields) + '\n')


def measure(list_path):
    out = W + '/perf.csv'
    done = subprocess.run(['taskset', '-c', CPU, 'perf', 'stat', '-x', ',', '-e', EVENTS, '-o', out, '--', RUNLIST, list_path], capture_output=True, text=True)
    result = None
    if done.returncode == 0:
        result = {}
        for line in open(out):
            fields = line.strip().split(',')
            if len(fields) >= 3 and fields[2] in EVENTS.split(','):
                try:
                    result[fields[2]] = float(fields[0])
                except ValueError:
                    result[fields[2]] = None
        for line in done.stderr.splitlines():
            if line.startswith('runlist_ns '):
                result['duration_time'] = float(line.split()[1])
    else:
        log('measure failed:', list_path, done.stderr[-2000:])
    return result


def record(job, workload, item, point, rep, events, extra=None):
    row = {'job': job, 'workload': workload, 'item': item, 'point': point, 'rep': rep, 'events': events, 'time': time.time(), 'revision': REVISION, 'run_id': RUN_ID}
    if extra:
        row.update(extra)
    with open(RAW, 'a') as file:
        file.write(json.dumps(row) + '\n')
    if events:
        wall = events.get('duration_time') or 0
        cycles = (events.get('cycles:u') or 0) + (events.get('cycles:k') or 0)
        log(f'{job} {workload} {item} {point} rep {rep}: {wall / 1e6:.3f} ms, {cycles / 1e6:.2f} M cycles, {(events.get("instructions:u") or 0) / 1e6:.2f} M insns')
    else:
        log(f'{job} {workload} {item} {point} rep {rep}: FAILED')


def reps_for(first_ns):
    seconds = first_ns / 1e9
    if seconds < 0.3:
        result = 11
    elif seconds < 3:
        result = 5
    elif seconds < 20:
        result = 3
    elif seconds < 60:
        result = 1
    else:
        result = 0
    return result


def state_path(workload, name):
    return f'{STATE}/{workload}.{name}.json'


def save_state(workload, name, value):
    os.makedirs(STATE, exist_ok=True)
    json.dump(value, open(state_path(workload, name), 'w'), indent=1)


def load_state(workload, name, default=None):
    path = state_path(workload, name)
    return json.load(open(path)) if os.path.exists(path) else default


def sha(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest()


# The link command: clang -### -no-pie prints the GNU ld command its driver would run; buster-ld runs it instead.
def ld_template(objs, libs, exe):
    done = subprocess.run([CLANG, '-###', '-no-pie', *objs, *libs, '-o', exe], capture_output=True, text=True)
    lines = [line for line in done.stderr.splitlines() if line.lstrip().startswith('"')]
    assert done.returncode == 0 and len(lines) == 1, done.stderr
    argv = shlex.split(lines[0])
    return [LD, *argv[1:]]


def ld_apply(template, old_objs, old_exe, objs, exe):
    result = []
    placed = False
    for word in template:
        if word in old_objs:
            if not placed:
                result.extend(objs)
                placed = True
        elif word == old_exe:
            result.append(exe)
        else:
            result.append(word)
    return result


def run_quiet(argv, cwd=None, stdin=None, stdout=None, timeout=600):
    source = open(stdin, 'rb') if stdin else subprocess.DEVNULL
    sink = open(stdout, 'wb') if stdout else subprocess.DEVNULL
    try:
        done = subprocess.run(argv, cwd=cwd, stdin=source, stdout=sink, stderr=subprocess.PIPE, timeout=timeout)
        status = done.returncode
        errors = done.stderr.decode(errors='replace')[-600:]
    except subprocess.TimeoutExpired:
        status = -1
        errors = 'timeout'
    return status, errors


class Workload:
    name = ''
    flags = []
    libs = []

    def out(self, point, *parts):
        path = os.path.join(W, self.name, point, *parts)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        return path

    def compile_items(self):
        raise NotImplementedError

    def compile_entries(self, item, point):
        raise NotImplementedError

    def exes(self, point):
        raise NotImplementedError

    def run_items(self):
        raise NotImplementedError

    def run_entries(self, item, point):
        raise NotImplementedError

    def prep(self):
        pass

    def points_for(self, item):
        return POINTS + ['s0', 's1', 's2']

    def link_entries(self, point):
        result = []
        for exe, objs in self.exes(point):
            if all(os.path.exists(obj) for obj in objs):
                if self.one_shape:
                    if 'shape' not in self.templates:
                        self.templates['shape'] = (ld_template(objs, self.libs_for(exe), exe), objs, exe)
                    template, old_objs, old_exe = self.templates['shape']
                    result.append(entry(ld_apply(template, old_objs, old_exe, objs, exe)))
                else:
                    result.append(entry(ld_template(objs, self.libs_for(exe), exe)))
        return result

    def libs_for(self, exe):
        return self.libs

    templates = {}
    one_shape = False
    limit = 420


class Sqlite(Workload):
    name = 'sqlite'
    units = {'sqlite3': CORPUS + '/sqlite/sqlite3.c', 'shell': CORPUS + '/sqlite/shell.c', 'speedtest1': B + '/dl/speedtest1.c'}
    flags = ['-DSQLITE_THREADSAFE=0', '-DSQLITE_OMIT_LOAD_EXTENSION', '-I' + CORPUS + '/sqlite']
    libs = ['-lm', '-ldl', '-lpthread']
    bench_sql = B + '/scripts/bench.sql'
    # speedtest1's default set (mix1) without rtree/10, which needs SQLITE_ENABLE_RTREE, and without app, which opens files.
    testset = 'main,orm/25,cte/20,json,fp/3,parsenumber/25,star'

    def compile_items(self):
        return list(self.units)

    def compile_entries(self, item, point):
        return [entry(argv) for argv in cc_cmds(point, self.flags, self.units[item], self.out(point, item + '.o'))]

    def exes(self, point):
        return [
            (self.out(point, 'sqlite3'), [self.out(point, 'sqlite3.o'), self.out(point, 'shell.o')]),
            (self.out(point, 'speedtest1'), [self.out(point, 'sqlite3.o'), self.out(point, 'speedtest1.o')]),
        ]

    def run_items(self):
        return ['bench', 'st5', 'st25', 'st100']

    def run_entries(self, item, point):
        if item == 'bench':
            result = [entry([self.out(point, 'sqlite3'), ':memory:'], stdin=self.bench_sql, stdout=self.out(point, 'bench.out'))]
        else:
            result = [entry([self.out(point, 'speedtest1'), '--memdb', '--testset', self.testset, '--size', item[2:]])]
        return result

    def verify(self, item, point):
        if item == 'bench':
            result = sha(self.out(point, 'bench.out'))
        else:
            target = self.out(point, 'verify.out')
            status, errors = run_quiet([self.out(point, 'speedtest1'), '--memdb', '--testset', self.testset, '--verify', '--size', '5'], stdout=target)
            lines = [line for line in open(target, errors='replace') if 'erification' in line]
            result = f'{status} ' + ' '.join(line.strip() for line in lines)
        return result


class Lua(Workload):
    name = 'lua'
    flags = ['-std=gnu99', '-DLUA_COMPAT_5_3', '-DLUA_USE_LINUX']
    libs = ['-lm', '-ldl']
    scripts = ['arithmetic', 'calls', 'closures', 'strings', 'tables']

    def srcs(self):
        return [path for path in sorted(glob.glob(IN + '/lua/src/*.c')) if os.path.basename(path) != 'luac.c']

    def compile_items(self):
        return ['perproc', 'batch']

    def points_for(self, item):
        return ['wf', 'tape'] if item == 'batch' else POINTS + ['s0', 's1', 's2']

    def obj(self, point, src):
        return self.out(point, os.path.basename(src)[:-2] + '.o')

    def compile_entries(self, item, point):
        if item == 'batch':
            cwd = self.out(point, 'batch', 'x')[:-2]
            result = [entry(batch_cmd(point, self.flags, self.srcs()), cwd=cwd)]
        else:
            result = [entry(argv) for src in self.srcs() for argv in cc_cmds(point, self.flags, src, self.obj(point, src))]
        return result

    def exes(self, point):
        return [(self.out(point, 'lua'), [self.obj(point, src) for src in self.srcs()])]

    def run_items(self):
        return self.scripts

    def run_entries(self, item, point):
        return [entry([self.out(point, 'lua'), f'{B}/main/tests/wavefront/lua/{item}.lua'], stdout=self.out(point, item + '.out'))]

    def verify(self, item, point):
        return sha(self.out(point, item + '.out'))


class Ctest(Workload):
    name = 'ctest'
    flags = []
    libs = []
    one_shape = True

    def all_srcs(self):
        return sorted(glob.glob(IN + '/c-testsuite/tests/single-exec/*.c'))

    def srcs(self):
        common = load_state(self.name, 'common')
        return [path for path in self.all_srcs() if os.path.basename(path) in common] if common is not None else self.all_srcs()

    def stem(self, src):
        return os.path.basename(src)[:-2]

    def obj(self, point, src):
        return self.out(point, self.stem(src) + '.o')

    def exe(self, point, src):
        return self.out(point, self.stem(src))

    def compile_items(self):
        return ['perproc', 'batch']

    def points_for(self, item):
        return ['wf', 'tape'] if item == 'batch' else POINTS + ['s0', 's1', 's2']

    def compile_entries(self, item, point):
        if item == 'batch':
            cwd = self.out(point, 'batch', 'x')[:-2]
            result = [entry(batch_cmd(point, self.flags, self.srcs()), cwd=cwd)]
        else:
            result = [entry(argv) for src in self.srcs() for argv in cc_cmds(point, self.flags, src, self.obj(point, src))]
        return result

    def exes(self, point):
        return [(self.exe(point, src), [self.obj(point, src)]) for src in self.srcs()]

    def run_items(self):
        return ['suite']

    def run_entries(self, item, point):
        return [entry([self.exe(point, src)], cwd=os.path.dirname(src), stdout=self.out(point, self.stem(src) + '.out')) for src in self.srcs()]

    def verify(self, item, point):
        digest = hashlib.sha256()
        for src in self.srcs():
            digest.update(open(self.out(point, self.stem(src) + '.out'), 'rb').read())
        return digest.hexdigest()

    # Untimed: which units every point compiles, links and runs to the expected output. The timed lists take those.
    def prep(self):
        srcs = self.all_srcs()
        template_objs = None
        passed = {}
        failures = {}
        for point in POINTS:
            def one(src):
                reason = ''
                for argv in cc_cmds(point, self.flags, src, self.obj(point, src)):
                    if not reason:
                        status, errors = run_quiet(argv, timeout=60)
                        if status != 0:
                            reason = f'compile {status} {errors[-200:]}'
                if not reason:
                    template = ld_template([self.obj(point, src)], self.libs, self.exe(point, src))
                    status, errors = run_quiet(template, timeout=60)
                    if status != 0:
                        reason = f'link {status} {errors[-200:]}'
                if not reason:
                    target = self.out(point, self.stem(src) + '.out')
                    status, errors = run_quiet([self.exe(point, src)], cwd=os.path.dirname(src), stdout=target, timeout=20)
                    if status != 0:
                        reason = f'run {status}'
                    elif open(target, 'rb').read() != open(src + '.expected', 'rb').read():
                        reason = 'output differs'
                return os.path.basename(src), reason
            with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
                rows = list(pool.map(one, srcs))
            passed[point] = sorted(name for name, reason in rows if not reason)
            failures[point] = {name: reason for name, reason in rows if reason}
            log(f'ctest prep {point}: {len(passed[point])} of {len(srcs)} pass; failures: {json.dumps(failures[point])[:1500]}')
        common = sorted(set.intersection(*(set(names) for names in passed.values())))
        log(f'ctest prep: {len(common)} units pass at every point')
        save_state(self.name, 'passed', passed)
        save_state(self.name, 'failures', failures)
        save_state(self.name, 'common', common)


class Rad(Workload):
    name = 'rad'
    limit = 570
    tree = IN + '/raddebugger'
    build = tree + '/build'
    units = {'metagen': 'metagen/metagen_main', 'raddbg_server': 'raddbg_server/raddbg_server_main', 'radbin': 'radbin/radbin_main', 'radlink': 'linker/lnk', 'raddbg': 'raddbg/raddbg_main'}
    defines = ['-DBUILD_DEBUG=1', '-D_GNU_SOURCE', '-D_USE_MATH_DEFINES', '-Dstrdup=_strdup', '-Dgnu_printf=printf', '-DLNX_WM_ICON=1', '-DBUILD_GIT_HASH="5b0d5f6"', '-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103']
    includes = ['-nostdinc', '-I../src', '-I../local', '-I/usr/include/freetype2', '-I/usr/include/libpng16', '-isystem', '/usr/lib/clang/23/include', '-isystem', '/usr/include']
    flags = ['-mcx16', *defines, *includes]
    blake3 = ['sse2', 'sse41', 'avx2', 'avx512']
    tests = {
        't2': ('radbin', ['--rdi'], 'radbin', 'out.rdi'),
        't3': ('radbin', ['--rdi'], 'raddbg_server', 'out.rdi'),
        't4': ('radbin', ['--rdi'], 'raddbg', 'out.rdi'),
        't5': ('radbin', ['--breakpad'], 'raddbg_server', 'out.sym'),
        't6': ('raddbg', ['--bin', '--rdi'], 'raddbg_server', 'out.rdi'),
    }

    def shared(self, name):
        path = os.path.join(W, self.name, 'shared', name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        return path

    def compile_items(self):
        return list(self.units)

    def compile_entries(self, item, point):
        return [entry(argv, cwd=self.build) for argv in cc_cmds(point, self.flags, f'../src/{self.units[item]}.c', self.out(point, item + '.o'))]

    def link_args(self, name, obj):
        result = ['-Wl,--start-group', obj, *[self.shared(f'b3_{kind}.o') for kind in self.blake3], '-latomic', '-Wl,--end-group', '-lpthread', '-lm', '-lrt', '-ldl']
        if name == 'raddbg':
            result += ['-lX11', '-lXext', '-lXfixes', '-lXrandr', '-lGL', '-lEGL', '-lfreetype']
        return result

    def link_entries(self, point):
        result = []
        for name in self.units:
            obj = self.out(point, name + '.o')
            if os.path.exists(obj):
                result.append(entry(ld_template(self.link_args(name, obj), [], self.out(point, name))))
        return result

    def run_items(self):
        return list(self.tests)

    def run_entries(self, item, point):
        program, options, source, output = self.tests[item]
        run_dir = self.shared('run')
        os.makedirs(run_dir, exist_ok=True)
        return [entry(['/usr/bin/env', 'HOME=' + run_dir, self.out(point, program), *options, self.shared('ref_' + source), f'--out:{run_dir}/{output}', '--thread_count:1'], cwd=run_dir)]

    def verify(self, item, point):
        return sha(self.shared('run') + '/' + self.tests[item][3])

    # Untimed: the build directory, blake3's assembly objects and the clang -O0 -g executables the tests read.
    def prep(self):
        os.makedirs(self.build, exist_ok=True)
        for kind in self.blake3:
            status, errors = run_quiet([CLANG, '-c', f'{self.tree}/src/third_party/blake3/blake3_{kind}_x86-64_unix.S', '-o', self.shared(f'b3_{kind}.o')])
            log(f'rad prep blake3 {kind}: {status} {errors}')

        def reference(name):
            obj = self.shared(f'ref_{name}.o')
            status, errors = run_quiet([CLANG, '-c', '-w', '-O0', '-g', *self.flags, f'../src/{self.units[name]}.c', '-o', obj], cwd=self.build)
            if status == 0:
                status, errors = run_quiet([CLANG, '-no-pie', *self.link_args(name, obj), '-o', self.shared('ref_' + name)])
            return name, status, errors
        with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
            for name, status, errors in pool.map(reference, ['radbin', 'raddbg_server', 'raddbg']):
                log(f'rad prep reference {name}: {status} {errors}')
        for point in ('wf', 'tape'):
            status, errors = run_quiet(cc_cmds(point, self.flags, f'../src/{self.units["metagen"]}.c', self.out(point, 'probe.o'))[0], cwd=self.build)
            log(f'rad prep probe {point} metagen: {status} {errors}')


WORKLOADS = {'sqlite': Sqlite, 'lua': Lua, 'ctest': Ctest, 'rad': Rad}


def job_compile(workload, item, group):
    job = f'compile:{group}'
    points = [point for point in GROUPS[group] if point in workload.points_for(item)]
    lists = {}
    for point in points:
        lists[point] = f'{LISTS}/{workload.name}.compile.{item}.{point}.list'
        write_list(lists[point], workload.compile_entries(item, point))
    first = {}
    for point in points:
        first[point] = measure(lists[point])
        record(job, workload.name, item, point, 0, first[point], {'warm_up': True})
    alive = [point for point in points if first[point]]
    if alive:
        rounds = min(reps_for(first[point]['duration_time']) for point in alive)
        for rep in range(1, rounds + 1):
            order = alive if rep % 2 else list(reversed(alive))
            for point in order:
                record(job, workload.name, item, point, rep, measure(lists[point]))


def job_link(workload):
    lists = {}
    for point in POINTS:
        entries = workload.link_entries(point)
        if entries:
            lists[point] = f'{LISTS}/{workload.name}.link.{point}.list'
            write_list(lists[point], entries)
        else:
            log(f'link {workload.name} {point}: no objects')
    alive = []
    for point in lists:
        events = measure(lists[point])
        record('link', workload.name, 'all', point, 0, events, {'warm_up': True})
        if events:
            alive.append(point)
    for rep in range(1, 8):
        order = alive if rep % 2 else list(reversed(alive))
        for point in order:
            record('link', workload.name, 'all', point, rep, measure(lists[point]))
    save_state(workload.name, 'linked', alive)


def job_run(workload, item):
    linked = load_state(workload.name, 'linked', [])
    lists = {}
    for point in linked:
        lists[point] = f'{LISTS}/{workload.name}.run.{item}.{point}.list'
        write_list(lists[point], workload.run_entries(item, point))
    first = {}
    checks = {}
    for point in lists:
        first[point] = measure(lists[point])
        record('run', workload.name, item, point, 0, first[point], {'warm_up': True})
        if first[point]:
            checks[point] = workload.verify(item, point)
    reference = checks.get('c0')
    alive = []
    for point in lists:
        same = point in checks and checks[point] == reference
        log(f'verify {workload.name} {item} {point}: {"same as c0" if same else "DIFFERS"} {checks.get(point, "")[:120]}')
        if same:
            alive.append(point)
    save_state(workload.name, f'verify.{item}', {'checks': checks, 'alive': alive})
    if alive:
        slowest = max(first[point]['duration_time'] for point in alive)
        rounds = 7 if slowest < 1e9 else 5 if slowest < 3e9 else 3
        for rep in range(1, rounds + 1):
            order = alive[rep % len(alive):] + alive[:rep % len(alive)]
            for point in order:
                record('run', workload.name, item, point, rep, measure(lists[point]))


def plan(workload):
    log(f'{workload.limit} prep {workload.name}')
    for item in workload.compile_items():
        for group in PLANNED:
            if any(point in workload.points_for(item) for point in GROUPS[group]):
                log(f'{workload.limit} compile {workload.name} {item} {group}')
    log(f'{workload.limit} link {workload.name}')
    for item in workload.run_items():
        log(f'{workload.limit} run {workload.name} {item}')


def main():
    command = sys.argv[1]
    workload = WORKLOADS[sys.argv[2]]()
    os.makedirs(W, exist_ok=True)
    os.makedirs(os.path.dirname(RAW), exist_ok=True)
    if command == 'plan':
        plan(workload)
    else:
        os.sched_setaffinity(0, {4})
        machine('before')
        if command == 'prep':
            workload.prep()
        elif command == 'compile':
            job_compile(workload, sys.argv[3], sys.argv[4])
        elif command == 'link':
            job_link(workload)
        elif command == 'run':
            job_run(workload, sys.argv[3])
        machine('after')


main()
