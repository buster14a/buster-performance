# conds.py SEED FUNCTIONS: a C program of random conditions with side effects, in every place that takes one
import random,sys
R=random.Random(int(sys.argv[1])); N=int(sys.argv[2]); SMALL=len(sys.argv)>3
MEM=['g','v','s.b','s.f','k','(*q)','r[a&1]']
vars_i=['a','b','c','d']
def leaf(num=True):
    k=R.randrange(16)
    if num and k==8: k=3
    v=R.choice(vars_i); n=R.randrange(8)
    return [f't({R.randrange(1,9)},{v}&{1<<R.randrange(3)})',f'{v}>{n-4}',f'{v}=={n-3}',f't({R.randrange(1,9)},{v})',f'{v}',f'!{v}',f'(l={v}*3,l>{n})',
            f'(x={v}*1.5)<{n}.25',f'p',f'{R.randrange(2)}',f'u<{n}u',f'({v}&{n})',f'(char){v}',f'(l>{n}L)',f'(m={v}+{n},{R.randrange(2)})',f'(x=u,{v}>{n-4})'][k]
# NUM: its value is used as a number, so it can't be a pointer.
def cond(d,num=False):
    if d==0 or R.randrange(9)==0: return leaf(num)
    k=R.randrange(15); A=lambda:cond(d-1); V=lambda:cond(d-1,True)
    if k==0 and R.randrange(4)==0: return f'({R.choice(MEM)} = {V()})'
    if k==4 and R.randrange(3)==0:
        j=R.randrange(8)
        if j<1: return '('+R.choice([' && ',' || ']).join(leaf() for _ in range(R.randrange(11,17)))+')'
        if j<2: return f'(a > 100 ? (die(), {R.randrange(2)}) : {V()})'
        if j<3: return f'({A()} && (a < 100 || (die(), {R.randrange(2)})) ? {V()} : {V()})'
        if j<4: return f'(({V()}) || (a > 100 && (die(), 1)))'
        if j<5: return f'__builtin_expect({V()}, {R.randrange(2)})'
        if j<6: return f'__builtin_expect(!!({V()}), {R.randrange(2)})'
        if j<7: return f'({{ if ({A()}) goto OUT; {V()}; }})'
        return f'({{ switch ((int)({V()})) {{ case 0: m++; break; default: l--; }} {V()}; }})'
    if k<3: return f'({A()} && {A()})'
    if k<6: return f'({A()} || {A()})'
    if k<7: return f'{A()} && {A()} && ({A()})' if R.randrange(2) else f'({A()} || {A()} || {A()})'
    if k<9: return f'({A()} ? {V()} : {V()})'
    if k<11: return f'({A()} ? ({R.choice("mlx")}={leaf()}+1,{R.randrange(2)}) : {R.choice([V(),"0","1"])})'
    if k<12: return f'({A()} ? {V()} : ({R.choice("ml")}={leaf()},{R.randrange(2)}))'
    if k<13: return f'!({A()})'
    if k<14: return f'(({V()}) ?: {V()})' if R.randrange(2) else f'!!({A()})'
    return R.choice([f'(({V()}) != 0)',f'(int)({V()})',f'({A()}, {V()})',f'((m = {V()}))',f'(({R.choice(MEM)} = {V()}))',f'!({R.choice(MEM)} = {V()})',f'(({R.choice(MEM)} = {V()}) ? {V()} : {V()})',f'(({R.choice(MEM)} {R.choice(["^","+","|"])}= (int)({V()})) > 1)',f'(({V()}) == ({V()}))',f'({{ int o = {V()}; o; }})',f'({{ if ({A()}) m += 2; {V()}; }})',f'({A()} ? 5L : {V()})',f'({A()} ? 0.0 : x)'])
def use(i):
    if SMALL: return R.choice([f'if ({cond(3)}) m += 5; else l -= 7;',f'if ({cond(3)}) m += 5;',f'l += {cond(3,True)};'])
    c=lambda:cond(R.randrange(1,5)); k=R.randrange(12); r=R.randrange(1,99)
    if k<3: return f'if ({c()}) m += {r}; else l -= {r};'
    if k<4: return f'if ({c()}) m += {r};'
    if k<5: return f'if ({c()}) {{ m += {r}; }} else if ({c()}) l += 3; else {{ x += 1; }}'
    if k<6: return f'for (int i = 0; i < 3 && ({c()}); i++) {{ m += i; a ^= i; }}'
    if k<7: return f'{{ int n = 3; while (n-- > 0 && ({c()})) {{ l += n; if ({c()}) continue; b++; }} }}'
    if k<8: return f'{{ int n = 0; do {{ l ^= n; double y; if (({c()}) ? (y = n, 1) : (y = 2, 0)) x += y; }} while (++n < 3 && ({c()})); }}'
    if k<9: return f'm += ({c()}) ? {r} : {r+3};'
    if k<10: return f'l += {cond(R.randrange(1,5),True)};'
    if k<11: return f'if ({c()}) {{ if (!({c()})) goto out{i}; m++; }}'
    return f'switch (a & 3) {{ case 1: if ({c()}) break; m ^= 5; default: x -= ({cond(R.randrange(1,5),True)}); }}'
print('''int printf(const char*, ...);
static unsigned long long h; int zero;
int g; volatile int v; struct { unsigned b : 3; int f; } s; short r[2]; static long gl;
__attribute__((noreturn)) void exit(int); static __attribute__((noreturn)) void die(void) { exit(3); }
static int t(int k, int v) { h = h * 31 + k * 7 + v; return v; }''')
for i in range(N):
    body='\n    '.join(use(i) for _ in range(1 if SMALL else R.randrange(1,4)))
    if R.randrange(6)==0: body='if (!('+cond(2)+' || a < 100)) __builtin_unreachable();\n    '+body
    body=body.replace('OUT',f'out{i}')
    out=f'\n    if (zero) goto out{i};\nout{i}:' 
    print(f'''long f{i}(int a, int b, int c, int d, unsigned u, char* p)
{{
    int m2 = d;
    long l = 1; int m = 2; double x = 0.5; _Bool k = b; int* q = &m2; (void)q;
    {body}{out}
    return l * 1000003 + m * 31 + (long)(x * 8) + a * 7 + b * 3 + c + d + m2 * 11 + k;
}}''')
print('typedef long F(int, int, int, int, unsigned, char*);\nstatic F* const fs[] = {'+','.join(f'f{i}' for i in range(N))+'};')
print('''int main(void)
{
    for (int i = 0; i < (int)(sizeof fs / sizeof *fs); i++)
    {
        unsigned long long sum = 0;
        for (int k = 0; k < 48; k++) { h = k; g = v = s.b = s.f = r[0] = r[1] = 0; long w = fs[i]((k & 7) - 3, (k * 5 & 7) - 2, (k * 3 >> 2 & 7) - 4, k % 5 - 1, k & 6, k & 8 ? (char*)&h : 0); sum = sum * 1000003 + (unsigned long long)w * 31 + h + g * 3 + v * 5 + s.b * 7 + s.f * 9 + r[0] * 13 + r[1] * 17; }
        printf("%d %llx\\n", i, sum);
    }
}''')
