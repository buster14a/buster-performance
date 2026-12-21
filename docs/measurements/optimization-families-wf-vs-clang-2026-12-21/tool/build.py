#!/usr/bin/env python3
"""Build every workload for lattice configurations and reference compilers.

usage: build.py STUDY_DIR [--jobs N] [--only NAME,...] [--refs] [--workloads st,lua,rad,al,t2]

Outputs STUDY_DIR/bin/<cfg>/{speedtest1,lua,radbin,al,t2} and STUDY_DIR/bin/<cfg>/build.json.
"""
import concurrent.futures as cf
import hashlib
import json
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cfg as C  # noqa: E402

CLANG = 'clang'
OPT = 'opt-23'
REPO = '/home/user/buster'
WF = REPO + '/build/buster-wf-cc'

LUA_UNITS = ('lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex '
             'lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua '
             'lundump lutf8lib lvm lzio').split()
RAD_DEFS = ['-DBUILD_DEBUG=1', '-D_GNU_SOURCE', '-D_USE_MATH_DEFINES', '-Dstrdup=_strdup', '-Dgnu_printf=printf',
            '-DLNX_WM_ICON=1', '-DBUILD_GIT_HASH="5b0d5f6"',
            '-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103']


def run(cmd, cwd=None, log=None):
    p = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if p.returncode != 0:
        raise RuntimeError('FAILED (%d): %s\n%s' % (p.returncode, ' '.join(cmd), p.stdout[-3000:]))
    return p.stdout


class Study:
    def __init__(self, root):
        self.root = root
        self.inputs = root + '/inputs'
        self.o2 = open(root + '/o2_pipeline.txt').read()
        self.ob = REPO + '/tests/wavefront/opt_bench'
        self.sq = self.inputs + '/corpus/sqlite'
        self.lua = self.inputs + '/lua/src'
        self.rad_build = self.inputs + '/raddebugger/build'
        self.rad_inc = open(root + '/rad/inc.txt').read().split()
        self.b3 = [root + '/rad/b3_%s.o' % n for n in ('sse2', 'sse41', 'avx2', 'avx512')]

    def units(self, workloads):
        """(workload, unit name, source, flags, cwd, lattice-only extra flags)"""
        u = []
        sqd = ['-w', '-DSQLITE_OMIT_LOAD_EXTENSION', '-DSQLITE_THREADSAFE=0', '-DSQLITE_ENABLE_MEMSYS5',
               '-DSQLITE_ENABLE_RTREE', '-I' + self.sq]
        if 'st' in workloads:
            u.append(('st', 'sqlite3', self.sq + '/sqlite3.c', sqd, None))
            u.append(('st', 'speedtest1', self.root + '/src/speedtest1.c', sqd, None))
        if 'lua' in workloads:
            for n in LUA_UNITS:
                u.append(('lua', n, '%s/%s.c' % (self.lua, n),
                          ['-w', '-std=gnu99', '-DLUA_COMPAT_5_3', '-DLUA_USE_LINUX'], None))
        if 'rad' in workloads:
            u.append(('rad', 'radbin', '../src/radbin/radbin_main.c',
                      ['-w', '-mcx16'] + RAD_DEFS + self.rad_inc, self.rad_build))
        if 'al' in workloads:
            u.append(('al', 'array_loops', self.ob + '/array_loops.c', ['-I' + self.ob], None))
        if 't2' in workloads:
            u.append(('t2', 't2_plain', self.ob + '/track2_plain.c', ['-I' + self.ob], None))
            u.append(('t2', 't2_plain_nf', self.ob + '/track2_plain.c',
                      ['-I' + self.ob, '-ffp-contract=off', '-DBUSTER_T2_NOFMA=1'], None))
            u.append(('t2', 't2_leg', self.ob + '/track2_legality.c', ['-I' + self.ob], None))
            u.append(('t2', 't2_c17', self.ob + '/track2_c17_static.c', ['-I' + self.ob], None))
        return u

    # -- shared objects (harnesses, hand kernels), built once ------------------------------------------------
    def shared(self):
        d = self.root + '/shared'
        os.makedirs(d, exist_ok=True)
        jobs = [
            ('al_h.o', ['-O2', '-march=znver5', '-I' + self.ob, '-c', self.ob + '/array_loops_harness.c']),
            ('t2_hand.o', ['-O3', '-march=znver5', '-I' + self.ob, '-c', self.ob + '/track2_hand.c']),
            ('t2_hand_nf.o', ['-O3', '-march=znver5', '-ffp-contract=off', '-DBUSTER_T2_NOFMA=1', '-I' + self.ob,
                              '-c', self.ob + '/track2_hand.c']),
            ('t2_h_c17.o', ['-O2', '-march=znver5', '-DBUSTER_T2_HAVE_C17_STATIC=1', '-I' + self.ob, '-c',
                            self.ob + '/track2_harness.c']),
            ('t2_h_noc17.o', ['-O2', '-march=znver5', '-DBUSTER_T2_HAVE_C17_STATIC=0', '-I' + self.ob, '-c',
                              self.ob + '/track2_harness.c']),
        ]
        for out, args in jobs:
            if not os.path.exists(d + '/' + out):
                run([CLANG] + args + ['-o', d + '/' + out])
        return d

    # -- one unit ---------------------------------------------------------------------------------------------
    def fe_bitcode(self, conf, unit):
        wl, name, src, flags, cwd = unit
        d = '%s/fe/%s' % (self.root, conf.fe_key())
        os.makedirs(d, exist_ok=True)
        bc = '%s/%s.bc' % (d, name)
        if not os.path.exists(bc):
            tmp = bc + '.tmp%d' % os.getpid()
            # The RAD unit takes wavefront's source configuration: no __clang__, no __SSE2__ (portable C paths).
            extra = ['-U__clang__', '-U__SSE2__'] if wl == 'rad' else []
            run([CLANG] + conf.fe_flags() + extra + flags + ['-emit-llvm', '-c', src, '-o', tmp], cwd=cwd)
            os.replace(tmp, bc)
        return bc

    def lattice_unit(self, conf, unit, outdir):
        name = unit[1]
        obj = '%s/%s.o' % (outdir, name)
        if os.path.exists(obj):
            return obj, 0.0, 0.0
        bc = self.fe_bitcode(conf, unit)
        mid = '%s/%s.mid.bc' % (outdir, name)
        t0 = time.time()
        run([OPT, '-passes=' + conf.pipeline(self.o2), bc, '-o', mid])
        t1 = time.time()
        run([CLANG] + conf.be_flags() + ['-c', mid, '-o', obj + '.tmp'])
        t2 = time.time()
        os.replace(obj + '.tmp', obj)
        os.unlink(mid)
        return obj, t1 - t0, t2 - t1

    def ref_unit(self, ref, unit, outdir):
        wl, name, src, flags, cwd = unit
        obj = '%s/%s.o' % (outdir, name)
        if os.path.exists(obj):
            return obj, 0.0, 0.0
        t0 = time.time()
        if ref == 'wf':
            if name == 't2_c17':
                return None, 0.0, 0.0
            wf_flags = [f for f in flags if not f.startswith('-ffp-contract')]
            run([WF, '-c'] + wf_flags + [src, '-o', obj + '.tmp'], cwd=cwd)
        else:
            # ref names: clang-O2, clang-O2-x64, clang-O2-intr (RAD with its clang/SSE2 paths)
            parts = ref.split('-')
            opt = '-' + parts[1]
            march = '-march=x86-64' if 'x64' in parts[2:] else '-march=znver5'
            extra = ['-U__clang__', '-U__SSE2__'] if (wl == 'rad' and 'intr' not in parts[2:]) else []
            if 'nofp' in parts[2:]:
                extra = extra + ['-fomit-frame-pointer']
            if 'remat' in parts[2:] or 'rspaddr' in parts[2:]:
                # clang's assembly with the frame pointer recomputed after every call (remat.py).
                asm = '%s/%s.s' % (outdir, name)
                run([CLANG, opt, march] + extra + flags + ['-S', src, '-o', asm], cwd=cwd)
                counts = run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'remat.py')] +
                             (['--rsp'] if 'rspaddr' in parts[2:] else []) + [asm, asm + '.r.s'])
                with open(outdir + '/remat.log', 'a') as f:
                    f.write('%s %s' % (name, counts))
                run([CLANG, '-c', asm + '.r.s', '-o', obj + '.tmp'], cwd=cwd)
                os.remove(asm)
                os.remove(asm + '.r.s')
            else:
                run([CLANG, opt, march] + extra + flags + ['-c', src, '-o', obj + '.tmp'], cwd=cwd)
        os.replace(obj + '.tmp', obj)
        return obj, 0.0, time.time() - t0

    # -- link -------------------------------------------------------------------------------------------------
    def link(self, name, outdir, objs, workloads):
        sh = self.shared()
        o = lambda n: '%s/%s.o' % (outdir, n)  # noqa: E731
        if 'st' in workloads:
            run([CLANG, '-no-pie', o('sqlite3'), o('speedtest1'), '-o', outdir + '/speedtest1', '-lm', '-ldl'])
        if 'lua' in workloads:
            run([CLANG, '-no-pie'] + [o(n) for n in LUA_UNITS] + ['-o', outdir + '/lua', '-lm', '-ldl'])
        if 'rad' in workloads:
            run([CLANG, '-no-pie', '-Wl,--start-group', o('radbin')] + self.b3 +
                ['-latomic', '-Wl,--end-group', '-lpthread', '-lm', '-lrt', '-ldl', '-o', outdir + '/radbin'])
        if 'al' in workloads:
            run([CLANG, '-no-pie', sh + '/al_h.o', o('array_loops'), '-o', outdir + '/al', '-lm'])
        if 't2' in workloads:
            if name == 'wf':
                run([CLANG, '-no-pie', sh + '/t2_h_noc17.o', o('t2_plain'), o('t2_plain_nf'), o('t2_leg'),
                     sh + '/t2_hand.o', sh + '/t2_hand_nf.o', '-o', outdir + '/t2', '-lm'])
            else:
                run([CLANG, '-no-pie', sh + '/t2_h_c17.o', o('t2_plain'), o('t2_plain_nf'), o('t2_leg'), o('t2_c17'),
                     sh + '/t2_hand.o', sh + '/t2_hand_nf.o', '-o', outdir + '/t2', '-lm'])


def text_size(path):
    out = subprocess.run(['size', path], stdout=subprocess.PIPE, text=True).stdout.splitlines()
    return int(out[1].split()[0]) if len(out) > 1 else -1


def build_one(study, name, workloads, pool):
    outdir = '%s/bin/%s' % (study.root, name)
    os.makedirs(outdir, exist_ok=True)
    is_ref = name == 'wf' or name.startswith('clang-')
    conf = None if is_ref else C.Config(name)
    units = study.units(workloads)
    futs = []
    for u in units:
        if is_ref:
            futs.append((u, pool.submit(study.ref_unit, name, u, outdir)))
        else:
            futs.append((u, pool.submit(study.lattice_unit, conf, u, outdir)))
    info = {'name': name, 'units': {}, 'error': None}
    for u, f in futs:
        try:
            obj, t_opt, t_be = f.result()
            if obj:
                info['units'][u[1]] = {'text': text_size(obj), 't_opt': round(t_opt, 2), 't_be': round(t_be, 2)}
        except Exception as e:  # noqa: BLE001
            info['error'] = str(e)[:4000]
    if info['error'] is None:
        try:
            study.link(name, outdir, None, workloads)
        except Exception as e:  # noqa: BLE001
            info['error'] = str(e)[:4000]
    if conf is not None:
        info['pipeline_sha'] = hashlib.sha256(conf.pipeline(study.o2).encode()).hexdigest()[:16]
        info['be_flags'] = conf.be_flags()
        info['fe_flags'] = conf.fe_flags()
    json.dump(info, open(outdir + '/build.json', 'w'), indent=1)
    return info


def main():
    root = sys.argv[1]
    args = sys.argv[2:]
    jobs = 4
    only = None
    workloads = ['st', 'lua', 'rad', 'al', 't2']
    refs = ['wf', 'clang-O0', 'clang-O1', 'clang-O2', 'clang-O3', 'clang-Os', 'clang-O0-x64', 'clang-O2-x64',
            'clang-O2-intr', 'clang-O0-intr']
    names = None
    i = 0
    while i < len(args):
        if args[i] == '--jobs':
            jobs = int(args[i + 1]); i += 2
        elif args[i] == '--only':
            only = args[i + 1].split(','); i += 2
        elif args[i] == '--workloads':
            workloads = args[i + 1].split(','); i += 2
        elif args[i] == '--refs':
            names = refs; i += 1
        else:
            raise SystemExit('unknown ' + args[i])
    study = Study(root)
    study.shared()
    if only:
        names = only
    elif names is None:
        names = refs + C.lattice()
    t0 = time.time()
    with cf.ThreadPoolExecutor(max_workers=jobs) as pool:
        for n in names:
            info = build_one(study, n, workloads, pool)
            tt = sum(u['t_opt'] + u['t_be'] for u in info['units'].values())
            print('%-22s %s cpu=%.0fs wall=%.0fs' % (n, 'OK' if info['error'] is None else 'ERROR ' + info['error'][:300],
                                                     tt, time.time() - t0), flush=True)


if __name__ == '__main__':
    main()
