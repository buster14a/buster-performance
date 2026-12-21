#!/usr/bin/env python3
"""Configurations of the optimization-family lattice.

A configuration is a string of family letters plus backend settings; it maps to
  - front-end flags (clang -O2 -Xclang -disable-llvm-passes, so the IR is unoptimized but not optnone),
  - an opt pipeline: clang 23's default<O2> text with the passes of every disabled family deleted,
  - backend flags (clang -O2 -Xclang -disable-llvm-passes on the bitcode, plus -mllvm toggles).

Mid-end families (letters):
  P  promotion: sroa, mem2reg
  S  local scalar folding and value numbering: instcombine, early-cse, reassociate, sccp, bdce, adce, ...
  C  control flow: simplifycfg, jump threading, speculative execution, tail-call elimination
  G  global redundancy and memory: gvn, dse, memcpyopt, mldst-motion, loop-load-elim
  I  inlining and unit IPA: inline, function-attrs, ipsccp, globalopt, deadargelim
  L  scalar loop passes: licm, rotate, unswitch, indvars, idiom, deletion, unroll, interchange, distribute, sink
  V  vectorizers: loop-vectorize, slp-vectorizer, vector-combine
Backend families:
  K  SelectionDAG instruction selection (off: FastISel)
  R  global register allocation, greedy (off: fast, block-local); "b" selects the basic allocator
  M  machine-level optimization: CodeGenPrepare, LSR, machine CSE/LICM/sink, peephole, tail duplication,
     branch folding, block placement, shrink wrapping, stack slot coloring, ...
"""
import re
import sys

O2 = None

FAMILY = {
    # P
    'sroa': 'P', 'mem2reg': 'P',
    # S
    'instcombine': 'S', 'aggressive-instcombine': 'S', 'instsimplify': 'S', 'early-cse': 'S', 'reassociate': 'S',
    'sccp': 'S', 'bdce': 'S', 'adce': 'S', 'constraint-elimination': 'S', 'correlated-propagation': 'S',
    'float2int': 'S', 'div-rem-pairs': 'S', 'libcalls-shrinkwrap': 'S', 'expand-memcmp': 'S', 'mergeicmps': 'S',
    # C
    'simplifycfg': 'C', 'jump-threading': 'C', 'dfa-jump-threading': 'C', 'speculative-execution': 'C',
    'jump-table-to-switch': 'C', 'tailcallelim': 'C',
    # G
    'gvn': 'G', 'dse': 'G', 'memcpyopt': 'G', 'mldst-motion': 'G', 'loop-load-elim': 'G', 'move-auto-init': 'G',
    # I
    'inline': 'I', 'function-attrs': 'I', 'ipsccp': 'I', 'called-value-propagation': 'I', 'globalopt': 'I',
    'deadargelim': 'I', 'rpo-function-attrs': 'I',
    # L
    'loop-instsimplify': 'L', 'loop-simplifycfg': 'L', 'licm': 'L', 'loop-rotate': 'L',
    'simple-loop-unswitch': 'L', 'loop-idiom': 'L', 'indvars': 'L', 'extra-simple-loop-unswitch-passes': 'L',
    'loop-deletion': 'L', 'loop-unroll-full': 'L', 'loop-interchange': 'L', 'loop-distribute': 'L',
    'loop-unroll': 'L', 'loop-sink': 'L',
    # V
    'loop-vectorize': 'V', 'slp-vectorizer': 'V', 'vector-combine': 'V', 'inject-tli-mappings': 'V',
}
ADAPTORS = ('function', 'cgscc', 'loop', 'loop-mssa', 'devirt', 'module')
DROP = {'BitcodeWriterPass', 'verify'}

MACHINE_OFF = [
    '-disable-cgp', '-disable-lsr', '-disable-constant-hoisting', '-disable-partial-libcall-inlining',
    '-disable-select-optimize', '-disable-machine-licm', '-disable-machine-cse', '-disable-machine-sink',
    '-disable-peephole', '-disable-early-taildup', '-disable-tail-duplicate', '-disable-early-ifcvt',
    '-disable-copyprop', '-disable-postra-machine-licm', '-disable-postra-machine-sink', '-disable-branch-fold',
    '-disable-block-placement', '-disable-ssc', '-enable-shrink-wrap=false', '-disable-x86-lea-opt',
    '-tail-dup-placement=false',
]
# Knock-outs of one part of M, at an otherwise full backend.
MACHINE_PARTS = {
    'layout': ['-disable-block-placement', '-disable-branch-fold', '-disable-early-taildup',
               '-disable-tail-duplicate', '-tail-dup-placement=false'],
    'lsr': ['-disable-lsr'],
    'cgp': ['-disable-cgp'],
    'mcse': ['-disable-machine-cse', '-disable-machine-licm', '-disable-postra-machine-licm',
             '-disable-machine-sink', '-disable-postra-machine-sink', '-disable-peephole', '-disable-copyprop'],
    'shrink': ['-enable-shrink-wrap=false'],
    'place': ['-disable-block-placement', '-tail-dup-placement=false'],
    'fold': ['-disable-branch-fold'],
    'taildup': ['-disable-early-taildup', '-disable-tail-duplicate', '-tail-dup-placement=false'],
}


def split_top(text):
    """Split a pipeline on commas outside parentheses and angle brackets."""
    parts, depth, cur = [], 0, []
    for ch in text:
        if ch in '(<':
            depth += 1
        elif ch in ')>':
            depth -= 1
        if ch == ',' and depth == 0:
            parts.append(''.join(cur))
            cur = []
        else:
            cur.append(ch)
    if cur:
        parts.append(''.join(cur))
    return parts


def pass_name(item):
    return re.match(r'[A-Za-z0-9_-]+', item).group(0)


def adaptor_body(item):
    """(head, body) for 'head(body)' where head may carry <params>; None for a plain pass."""
    m = re.match(r'([A-Za-z0-9_-]+(?:<[^()]*?>)?)\((.*)\)$', item, re.S)
    if m and pass_name(item) in ADAPTORS:
        return m.group(1), m.group(2)
    return None


def filter_pipeline(text, enabled):
    out = []
    for item in split_top(text):
        ab = adaptor_body(item)
        if ab is not None:
            head, body = ab
            inner = filter_pipeline(body, enabled)
            if inner:
                out.append('%s(%s)' % (head, inner))
            continue
        name = pass_name(item)
        if name in DROP:
            continue
        fam = FAMILY.get(name)
        if fam is None or fam in enabled:
            out.append(item)
    return ','.join(out)


def midend_pipeline(o2_text, letters):
    return filter_pipeline(o2_text.strip(), set(letters))


class Config:
    """name grammar: MID[.be][+extra...]
       MID: subset of 'PSCGILV' in that order, or '0' for none
       be : backend letters among 'KRM' (R may be written 'b' for basic); '0' for none; default 'KRM'
       extras: fp (keep frame pointers), nsa (-fno-strict-aliasing), x64 (-march=x86-64),
               nolayout, nolsr, nocgp, nomcse, noshrink, noplace, nofold, notaildup (parts of M off),
               nosroa (mem2reg in sroa's place: scalars are promoted, aggregates are not split),
               layout (with M off: keep block placement, branch folding and tail duplication),
               fe0 (the front end at -O0 without optnone: no lifetime markers, no TBAA),
               be0 (the back end at -O0 itself: FastISel, the fast allocator and no optimizing machine pass at all)
    """

    def __init__(self, name):
        self.name = name
        parts = name.split('+')
        core = parts[0]
        self.extras = parts[1:]
        mid, _, be = core.partition('.')
        if not be:
            be = 'KRM'
        self.mid = '' if mid == '0' else mid
        self.be = '' if be == '0' else be
        assert all(c in 'PSCGILV' for c in self.mid), name
        assert all(c in 'KRMb' for c in self.be), name

    def fe_key(self):
        """Front-end variant: the bitcode depends on these alone."""
        k = []
        if 'x64' in self.extras:
            k.append('x64')
        if 'nsa' in self.extras:
            k.append('nsa')
        if 'fp' in self.extras:
            k.append('fp')
        if 'fe0' in self.extras:
            k.append('fe0')
        return '-'.join(k) or 'base'

    def fe_flags(self):
        f = ['-O2', '-Xclang', '-disable-llvm-passes']
        if 'fe0' in self.extras:
            f = ['-O0', '-Xclang', '-disable-O0-optnone']
        f.append('-march=x86-64' if 'x64' in self.extras else '-march=znver5')
        if 'nsa' in self.extras:
            f.append('-fno-strict-aliasing')
        if 'fp' in self.extras:
            f += ['-fno-omit-frame-pointer', '-mno-omit-leaf-frame-pointer']
        return f

    def pipeline(self, o2_text):
        text = midend_pipeline(o2_text, self.mid)
        if 'nosroa' in self.extras:
            text = re.sub(r'\bsroa(<[^>]*>)?', 'mem2reg', text)
        return text

    def be_flags(self):
        f = ['-O2', '-Xclang', '-disable-llvm-passes']
        if 'be0' in self.extras:
            return ['-O0']
        ml = []
        if 'K' not in self.be:
            ml.append('-fast-isel')
        if 'b' in self.be:
            ml.append('-regalloc=basic')
        elif 'R' not in self.be:
            ml.append('-optimize-regalloc=false')
        if 'M' not in self.be:
            keep = MACHINE_PARTS['layout'] if 'layout' in self.extras else []
            ml += [x for x in MACHINE_OFF if x not in keep]
        for e in self.extras:
            if e.startswith('no') and e[2:] in MACHINE_PARTS:
                ml += MACHINE_PARTS[e[2:]]
        for x in ml:
            f += ['-mllvm', x]
        return f


def subsets(letters):
    n = len(letters)
    for mask in range(1 << n):
        yield ''.join(letters[i] for i in range(n) if mask >> i & 1)


def lattice():
    """Every configuration of the study, in build order."""
    names = []
    # Foundation: P x K x R x M with no other mid-end family.
    for p in ('0', 'P'):
        for be in subsets('KRM'):
            names.append('%s.%s' % (p, be or '0'))
    names += ['P.KbM', 'P.Kb']
    # Mid-end: every subset of S C G I L V on the full foundation.
    for s in subsets('SCGILV'):
        if s:
            names.append('P' + s)
    # The full mid-end on weaker backends.
    names += ['PSCGILV.KR', 'PSCGILV.RM', 'PSCGILV.KM', 'PSCGILV.KbM', 'PSCGILV.K', 'PSCGILV.0']
    # Parts of M, the frame pointer, strict aliasing and the target, off one at a time at both ends.
    for base in ('PSCGILV', 'P'):
        for e in ('nolayout', 'nolsr', 'nocgp', 'nomcse', 'noshrink', 'fp', 'nsa', 'x64'):
            names.append('%s+%s' % (base, e))
    names += ['PSCGIL+x64', 'PSCGILV+fp+nsa']
    # The lattice's origin against clang -O0: the front end's -O0 IR and the back end's -O0 pipeline, each alone and both.
    # (-O0's IR also marks every function noinline and keeps frame pointers, so it is not combined with I.)
    names += ['0.0+be0', '0.0+fe0', '0.0+fe0+be0', 'P.KRM+fe0']
    # The parts of "layout", and promotion without aggregate splitting.
    names += ['PSCGILV+noplace', 'PSCGILV+nofold', 'PSCGILV+notaildup', 'P+noplace', 'P+nofold', 'P+nosroa', 'PSCGILV+nosroa']
    # Portfolio candidates on cheaper back ends.
    names += ['PSCI.RM', 'PSCI.KbM', 'PSCI.bM', 'PSCI.KR', 'PSCI.R', 'PSCI.R+layout', 'PSCI.b+layout', 'PSCI.KR+layout',
              'PI.RM', 'PI.bM']
    seen, out = set(), []
    for n in names:
        if n not in seen:
            seen.add(n)
            out.append(n)
    return out


if __name__ == '__main__':
    o2 = open(sys.argv[1]).read()
    if len(sys.argv) > 2:
        c = Config(sys.argv[2])
        print(c.fe_flags())
        print(c.pipeline(o2))
        print(c.be_flags())
    else:
        for n in lattice():
            print(n)
