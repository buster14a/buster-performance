#!/usr/bin/env python3
# Random C functions with many local variables alive around loops, branches, switches and calls: for the homes of #5601.
# Every operation is defined (unsigned arithmetic, masked shifts and indices, guarded conversions).
import random, sys
def gen(seed, fns):
    R = random.Random(seed)
    out = ['#include <stdio.h>', '#include <string.h>', 'typedef unsigned vec4 __attribute__((vector_size(16)));',
           'long ext(long); double extd(double, double); extern int garr[8];']
    protos = []
    kinds_all = ['i', 'u', 'l', 'ul', 'sh', 'uc', 'b', 'd', 'f', 'p', 'dp', 'c', 'ld', 'v', 'x']
    ctype = {'i':'int','u':'unsigned','l':'long','ul':'unsigned long','sh':'short','uc':'unsigned char','b':'_Bool','d':'double','f':'float','p':'const int*','dp':'const double*','c':'const char*','ld':'long double','v':'vec4','x':'unsigned __int128'}
    ints = ['i','u','l','ul','sh','uc','b']
    for fi in range(fns):
        name = f's{seed}_{fi}'
        rich = R.random()
        weights = {'i':6,'u':3,'l':5,'ul':3,'sh':1,'uc':1,'b':1,'d':4,'f':2,'p':4,'dp':1,'c':0.5,'ld':0.15,'v':0.3,'x':0.3}
        if rich < 0.35: weights = {'i':5,'l':5,'p':5}
        elif rich < 0.5: weights = {'d':8,'f':3,'i':2,'l':2}
        elif rich < 0.6: weights = {'p':8,'dp':3,'c':2,'i':3}
        ks = list(weights); ws = [weights[k] for k in ks]
        nv = R.choice([3,4,6,8,10,14,18])
        vs = [('n','i'),] ; decl = []
        def pick(kind):
            c = [v for v,k in vs if k == kind]
            return R.choice(c) if c else None
        def pick_in(kinds):
            c = [(v,k) for v,k in vs if k in kinds]
            return R.choice(c) if c else None
        def intval(depth=0):
            r = R.random()
            if r < 0.5 or depth > 1:
                p = pick_in(ints)
                if p: return f'(unsigned long){p[0]}'
            if r < 0.62:
                return R.choice(['1ul','2ul','3ul','7ul','31ul','1000ul','0x123456789abcul','0xfffffffful','5ul'])
            if r < 0.72:
                p = pick('p')
                if p: return f'(unsigned long)*{p}'
            if r < 0.76:
                p = pick('c')
                if p: return f'(unsigned long)*{p}'
            if r < 0.8:
                return f'(unsigned long)a[{intval(depth+1)} & 7]'
            op = R.choice(['+','-','*','^','&','|','+','-'])
            if r < 0.86: return f'(({intval(depth+1)}) {R.choice(["<<",">>"])} ({intval(depth+1)} & 7))'
            return f'({intval(depth+1)} {op} {intval(depth+1)})'
        def fpval(depth=0):
            r = R.random()
            if r < 0.55 or depth > 1:
                p = pick_in(['d','f'])
                if p: return f'(double){p[0]}'
            if r < 0.65: return R.choice(['0.5','1.0','-2.25','3.0','0.0','1e3'])
            if r < 0.75:
                p = pick('dp')
                if p: return f'*{p}'
            if r < 0.8:
                p = pick_in(['i','sh','uc','b'])
                if p: return f'(double){p[0]}'
            op = R.choice(['+','-','*','+','-'])
            return f'({fpval(depth+1)} {op} 0.5 * {fpval(depth+1)})'
        def value(k):
            same = pick(k)
            r = R.random()
            if same and r < 0.4: return same
            if k in ('i','u','l','ul','sh','uc'):
                if r < 0.55: return str(R.choice([0,1,2,5,7,100,-1 if k in('i','l','sh') else 9]))
                if r < 0.6: return '('+ctype[k]+')0x1234567' if k in ('i','u','l','ul') else '3'
                return f'({ctype[k]})({intval()})'
            if k == 'b': return cond()
            if k == 'd': return fpval() if r < 0.85 else R.choice(['1.5','2.5','0.0'])
            if k == 'f': return f'(float)({fpval()})' if r < 0.85 else R.choice(['1.5f','0.0f'])
            if k == 'p':
                q = pick('p')
                if r < 0.7: return R.choice(['here','&here[1]','there','&there[2]','&there[1]','garr','&garr[3]','a','&a[2]'])
                return f'&{R.choice(["there","garr","a"])}[{intval()} & 3]'
            if k == 'dp': return R.choice(['dhere','&dhere[1]','&dhere[2]',f'&dhere[{intval()} & 3]'])
            if k == 'c': return R.choice(['"hello"','"abc"','text','&text[2]'])
            if k == 'ld': return R.choice(['1.25L','(long double)'+fpval()])
            if k == 'v':
                q = pick('v')
                return R.choice(['(vec4){1,2,3,4}', f'(vec4){{(unsigned){intval()},7,8,9}}'] + ([f'{q} + {q}', f'{q} ^ (vec4){{5,6,7,8}}'] if q else []))
            if k == 'x':
                q = pick('x')
                return R.choice(['(unsigned __int128)5', f'(unsigned __int128)({intval()}) << 40'] + ([f'{q} * 3 + 1', f'{q} ^ ({intval()})'] if q else []))
        def cond():
            r = R.random()
            if r < 0.15:
                a, b = pick_in(['d','f']), pick_in(['d','f'])
                if a and b: return f'{a[0]} {R.choice(["<",">","<=",">=","==","!="])} {b[0]}'
            if r < 0.25:
                a, b = pick('p'), pick('p')
                if a and b: return f'{a} {R.choice(["==","!="])} {b}'
            if r < 0.4: return f'({intval(1)} & {R.choice([1,2,3,4])}) {R.choice(["==","!="])} 0'
            a, b = pick_in(ints), pick_in(ints)
            if r < 0.7 and a and b: return f'{a[0]} {R.choice(["<",">","<=",">=","==","!="])} {b[0]}'
            if r < 0.8 and a: return f'{a[0]}'
            if r < 0.9: return f'({cond()}) && ({cond()})'
            return f'({cond()}) || ({cond()})'
        for i in range(nv):
            k = R.choices(ks, ws)[0]; v = f'v{i}'
            decl.append(f'    {ctype[k]} {v} = {value(k)};'); vs.append((v,k))
            if R.random() < 0.1 and i + 1 < nv: pass
        lab = [0]; cnt = [0]
        def assign(ind):
            v,k = R.choice(vs[1:]) if len(vs) > 1 else vs[0]
            r = R.random()
            if r < 0.12:
                w = [x for x,kk in vs[1:] if kk == k and x != v]
                if w:
                    z = R.choice(w); return [f'{ind}{v} = {z} = {value(k)};'] if r < 0.06 else [f'{ind}{{ {ctype[k]} t = {v}; {v} = {z}; {z} = t; }}']
            if r < 0.2 and k in ('i','l','u','ul','sh','uc'): return [f'{ind}{v} = ({ctype[k]})((unsigned long){v} {R.choice(["+","-"])} 1ul);']
            if r < 0.25 and k in ints: return [f'{ind}{v} = ({ctype[k]})ext((long)({intval()} & 1023));']
            if r < 0.28 and k in ('d',): return [f'{ind}{v} = extd({fpval()}, 2.0);']
            return [f'{ind}{v} = {value(k)};']
        def fold(ind):
            # everything that is alive goes into the sum
            v,k = R.choice(vs)
            return [ind + folded(v,k)]
        def folded(v,k):
            if k in ints: return f's = s * 31 + (unsigned long){v};'
            if k in ('d','f'): return f's = s * 31 + bits((double){v});'
            if k in ('p','c'): return f's = s * 31 + (unsigned long)*{v};'
            if k == 'dp': return f's = s * 31 + bits(*{v});'
            if k == 'ld': return f's = s * 31 + bits((double){v});'
            if k == 'v': return f's = s * 31 + {v}[1] + {v}[3];'
            if k == 'x': return f's = s * 31 + (unsigned long){v} + (unsigned long)({v} >> 64);'
        dc = [0]
        def declare(ind, guard):
            # a new variable of the block, with an initializer; most are never written again
            k = R.choices(ks, ws)[0]; v = f'w{dc[0]}'; dc[0] += 1
            const = R.random() < 0.3 and k not in ('p','dp','c')
            o = [f"{ind}{'const ' if const else ''}{ctype[k]} {v} = {value(k)};"]
            if guard: o.append(f'{ind}seen{guard} |= 1u << {(dc[0] - 1) % 32};')
            return o, v, k
        def use(ind, v, k, guard, n):
            f = folded(v, k)
            return [f'{ind}if (seen{guard} >> {n % 32} & 1u) {{ {f} }}'] if guard else [ind + f]
        def scope(ind, depth, loops, budget):
            # { T w = ...; ...; label: ...; if (w was declared) use(w); }
            o = []; lab[0] += 1; g = lab[0]; L = f'L{lab[0]}'
            o.append(f'{ind}unsigned seen{g} = 0;')
            jumps = R.random() < 0.6
            if jumps: o.append(f'{ind}if ({cond()}) {{ goto {L}; }}')
            o.append(ind + '{')
            mine = []
            for _ in range(R.randint(1, 3)):
                n = dc[0]; d, v, k = declare(ind + '    ', g); o += d; mine.append((v, k, n))
                if R.random() < 0.5: o += block(ind + '    ', depth + 1, loops, budget)
                if R.random() < 0.6: o += use(ind + '    ', v, k, 0, n)
            if jumps: o.append(f'{ind}    {L}:;')
            if jumps and R.random() < 0.3:
                n = dc[0]; d, v, k = declare(ind + '    ', 0); o += d; o += use(ind + '    ', v, k, 0, n)
            if R.random() < 0.4: o += block(ind + '    ', depth + 1, loops, budget)
            for v, k, n in mine:
                if R.random() < 0.8: o += use(ind + '    ', v, k, g if jumps else 0, n)
            o.append(ind + '}')
            return o
        def cases(ind, depth, loops, budget):
            # a switch whose cases share a scope with declarations
            o = []; lab[0] += 1; g = lab[0]
            o.append(f'{ind}unsigned seen{g} = 0;'); o.append(f'{ind}switch ({intval(1)} & 3)'); o.append(ind + '{')
            mine = []
            for cs in R.sample(range(4), R.randint(2, 4)):
                o.append(f'{ind}    case {cs}:;')
                for v, k, n in mine:
                    if R.random() < 0.6: o += use(ind + '        ', v, k, g, n)
                if R.random() < 0.7:
                    n = dc[0]; d, v, k = declare(ind + '        ', g); o += d; mine.append((v, k, n))
                    if R.random() < 0.5: o += use(ind + '        ', v, k, 0, n)
                if R.random() < 0.4: o += block(ind + '        ', depth + 1, loops, budget)
                if R.random() < 0.4: o.append(f'{ind}        break;')
            o.append(f'{ind}    default:;')
            for v, k, n in mine: o += use(ind + '        ', v, k, g, n)
            o.append(ind + '}')
            return o
        def block(ind, depth, loops, budget):
            o = []
            for _ in range(R.randint(1, 4 if depth else 6)):
                if depth < 4 and R.random() < 0.22:
                    o += scope(ind, depth, loops, budget) if R.random() < 0.6 else cases(ind, depth, loops, budget)
                    continue
                r = R.random()
                if r < 0.5 or depth >= 4: o += assign(ind)
                elif r < 0.6: o += fold(ind)
                elif r < 0.78:
                    o.append(f'{ind}if ({cond()})'); o.append(ind+'{'); o += block(ind+'    ', depth+1, loops, budget); o.append(ind+'}')
                    if R.random() < 0.55: o.append(ind+'else'); o.append(ind+'{'); o += block(ind+'    ', depth+1, loops, budget); o.append(ind+'}')
                elif r < 0.88 and loops < 3:
                    c = f'i{cnt[0]}'; cnt[0] += 1
                    lim = R.choice(['n','3','4','n & 3','2'])
                    kind = R.random()
                    if kind < 0.6:
                        o.append(f'{ind}for (int {c} = 0; {c} < ({lim}); {c} += 1)'); o.append(ind+'{')
                        vs.append((c,'i')); mark = len(vs)
                        body = block(ind+'    ', depth+1, loops+1, budget)
                        vs.remove((c,'i'))
                        # the counter must not be changed
                        body = [l for l in body if not l.strip().startswith(f'{c} = ') and f'= {c} = ' not in l and f'{c} = t;' not in l and f'; {c} = ' not in l]
                        o += body; o.append(ind+'}')
                    elif kind < 0.8:
                        o.append(f'{ind}int {c} = {lim};'); o.append(f'{ind}while ({c}-- > 0)'); o.append(ind+'{'); o += block(ind+'    ', depth+1, loops+1, budget); o.append(ind+'}')
                    else:
                        o.append(f'{ind}int {c} = 0;'); o.append(f'{ind}do'); o.append(ind+'{'); o += [l for l in block(ind+'    ', depth+1, loops+1, budget) if l.strip() != 'continue;' and 'continue;' not in l]; o.append(ind+f'}} while (++{c} < ({lim}));')
                elif r < 0.92:
                    o.append(f'{ind}switch ({intval(1)} & 7)'); o.append(ind+'{')
                    for cs in R.sample(range(8), R.randint(2,6)):
                        o.append(f'{ind}    case {cs}:'); o += [l for l in block(ind+'        ', depth+1, loops, budget)]
                        if R.random() < 0.75: o.append(f'{ind}        break;')
                    if R.random() < 0.6: o.append(f'{ind}    default:'); o += block(ind+'        ', depth+1, loops, budget)
                    else: o.append(f'{ind}    default: break;')
                    o.append(ind+'}')
                elif r < 0.95 and loops > 0: o.append(f'{ind}if ({cond()}) {{ {R.choice(["break;","continue;"])} }}')
                elif r < 0.965: o.append(f'{ind}if ({cond()}) {{ goto end; }}')
                elif r < 0.99: o.append(f'{ind}s += ext((long)({intval()} & 255));')
                else: o += assign(ind)
            return o
        body = block('    ', 0, 0, 0)
        c = 'k'
        lim = R.choice(['n','n + 1','5'])
        inner = block('        ', 1, 1, 0)
        tail = []
        order = vs[1:]; R.shuffle(order)
        for v,k in order[:R.randint(max(1,len(order)//2), len(order))]: tail.append('    '+folded(v,k))
        intail = []
        for v,k in R.sample(vs, min(len(vs), R.randint(1,len(vs)))): intail.append('        '+folded(v,k))
        fn = [f'__attribute__((noinline)) unsigned long {name}(int n, const int* a)', '{', '    unsigned long s = 1;',
              '    const int here[2] = { 5, 6 };', '    const int there[4] = { 7, 8, 9, 10 };', '    const double dhere[4] = { 0.25, 1.5, -3.0, 8.0 };', '    const char text[8] = "wxyzuvt";'] + decl + \
             (body if R.random() < 0.6 else []) + [f'    for (int {c} = 0; {c} < {lim}; {c} += 1)', '    {'] + inner + intail + ['    }'] + ['    goto end;', 'end:;'] + tail + ['    (void)here; (void)there; (void)dhere; (void)text;', '    return s;', '}']
        out += fn; protos.append(name)
    out.insert(4, 'static inline unsigned long bits(double d) { unsigned long u; memcpy(&u, &d, 8); return d != d ? 77ul : u; }')
    return '\n'.join(out) + '\n', protos
if __name__ == '__main__':
    seed, fns, base = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
    text, names = gen(seed, fns)
    open(base + '.c', 'w').write(text)
    m = ['#include <stdio.h>', 'int garr[8] = { 11, 22, 33, 44, 55, 66, 77, 88 };',
         '__attribute__((noinline)) long ext(long x) { __asm__ volatile("" ::: "rcx","rdx","rsi","r8","r9","r10","r11","xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7","xmm8","xmm9","xmm10","xmm11","xmm12","xmm13","xmm14","xmm15"); static unsigned long c; c = c * 3 + (unsigned long)x; return (long)((c >> 3) & 65535); }',
         '__attribute__((noinline)) double extd(double x, double y) { __asm__ volatile("" ::: "rcx","rdx","rsi","rdi","r8","r9","r10","r11","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7","xmm8","xmm9","xmm10","xmm11","xmm12","xmm13","xmm14","xmm15"); return x * 0.5 + y; }']
    m += [f'unsigned long {n}(int, const int*);' for n in names]
    m += ['int main(void)', '{', '    const int a[8] = { 3, 9, 4, 6, 1, 12, 7, 2 };', '    for (int n = 0; n < 6; n++)', '    {']
    m += [f'        printf("{n} %d %lx\\n", n, {n}(n, a)); fflush(stdout);' for n in names]
    m += ['    }', '    return 0;', '}']
    open(base + '_main.c', 'w').write('\n'.join(m) + '\n')
