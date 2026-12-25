import subprocess,os,sys,shutil
from concurrent.futures import ThreadPoolExecutor
R='/home/user/buster'
N='src/buster/compiler/c_wavefront_integer.c'; C='src/buster/compiler/c_wavefront_constant.c'; T='src/buster/compiler/c_wavefront_type.c'
M=[
(N,'const uint32_t count = size >= bits ? bits - 1u : (uint32_t)size;','const uint32_t count = (uint32_t)size & (bits - 1u);'),
(N,'if (left != opposite)','if (left)'),
(N,'lost = !is_unsigned && (a < 0 || (*out >> count) != a);','lost = !is_unsigned && (*out >> count) != a;'),
(N,'lost = !is_unsigned && (a < 0 || (*out >> count) != a);','lost = false;'),
(N,'case WF_TOK_LE: value = !wf_int_less(b, a, is_unsigned); break;','case WF_TOK_LE: value = !wf_int_less(b, a, false); break;'),
(N,'outcome = WF_INT_BY_ZERO;','outcome = WF_INT_FITS;'),
(N,'outcome = over ? WF_INT_DIVIDE_OVERFLOWS : WF_INT_FITS;','outcome = WF_INT_FITS;'),
(N,'else if (is_unsigned)\n            {\n                value = (__int128)(op','else if (false)\n            {\n                value = (__int128)(op'),
(N,'outcome == WF_INT_FITS && !is_unsigned && (over || wrapped != value)','outcome == WF_INT_FITS && !is_unsigned && wrapped != value'),
(N,'    _mm_setcsr(UINT32_C(0x1f80));\n','    _mm_setcsr(saved.mxcsr);\n'),
(N,'fnstcw %0\\n\\tfldcw %1','fnstcw %0'),
(N,'    _mm_setcsr(saved.mxcsr);\n}','}'),
(N,'"fnclex\\n\\tfldcw %0"','"fnclex"'),
(N,'case WF_REAL_F32: result.f32 = (float)wide; break;','case WF_REAL_F32: result.f32 = (float)(double)wide; break;'),
(N,'result.f32 = is_unsigned ? (float)u : (float)a;','result.f32 = is_unsigned ? (float)(double)u : (float)(double)a;'),
(N,'result.f80 = is_unsigned ? (WfF80)u : (WfF80)a;','result.f80 = (WfF80)a;'),
(N,'const unsigned __int128 taken = is_nan ? 0u : (fits ? whole : limit);','const unsigned __int128 taken = is_nan ? 0u : whole;'),
(N,'const unsigned __int128 taken = is_nan ? 0u : (fits ? whole : limit);','const unsigned __int128 taken = fits ? whole : limit;'),
(N,'const bool fits = in_range && whole <= limit;','const bool fits = in_range && whole < limit;'),
(N,'from_a ? a : (from_b ? b : wf_real_infinity(format))','from_b ? b : (from_a ? a : wf_real_infinity(format))'),
(N,'result = wf_real_quiet(format, from_a','result = (format, from_a'),
(N,'if (wf_real_is_nan(format, result))','if (false)'),
(N,'case WF_REAL_F32: result.f32 = strtof(text, end); break;','case WF_REAL_F32: result.f32 = (float)strtod(text, end); break;'),
(N,'const WfRealBits bits = wf_real_bits(format, a);\n    for','WfRealBits bits; memcpy(&bits, &a, 16u);\n    for'),
(N,'if (infinite[side] || infinite[side + 1u])','if (infinite[side])'),
(N,'v[2u + i % 2u]','v[2u]'),
(N,'const int32_t exponent = wf_real_is_finite(format, largest) ? wf_real_exponent(format, largest) : 0;','const int32_t exponent = 0;'),
(N,'if (wf_real_is_zero(format, square) &&','if (false &&'),
(N,'else if (x_infinite && divisor_finite)','else if (false)'),
(N,'else if (divisor_infinite && wf_real_is_finite(format, x.re)','else if (false && wf_real_is_finite(format, x.re)'),
(N,'bias += 200;','bias += 199;'),
(C,'.integer = wf_ty_is_bool(type.word) ? value != 0 : wf_int_wrap','.integer = wf_int_wrap'),
(C,'wf_const_real(value, type, wf_real_is_finite(format, value));\n}','wf_const_real(value, type, true);\n}'),
(C,'const bool written = to_int && (a.facts & BUSTER_WF_FACT_WRITTEN) != 0u;','const bool written = to_int;'),
(C,'r.facts &= (uint8_t)~BUSTER_WF_FACT_WRITTEN;','r.facts &= 0xffu;'),
(C,'r.facts = (uint8_t)(wf_facts_at_most(r.facts, WF_ANSWER_NOT_EVALUATED, WF_ANSWER_NOT_EVALUATED) | BUSTER_WF_FACT_OVERFLOWED);\n        }\n    }','}\n    }'),
(C,'&& a.address.designates && wf_const_same_target(a.type, to)','&& a.address.designates'),
(C,'r.address.designates = false;','(void)r;'),
(C,'const __int128 number = wf_type_int_unsigned(a.type) || !from_int ?','const __int128 number = wf_type_int_unsigned(a.type) ?'),
(C,'const bool keeps = to_int && !wf_ty_is_i128(to.word) && (size == 2u || (size == 3u && wf_type_int_bits(a.type) == 64u));','const bool keeps = to_int && !wf_ty_is_i128(to.word) && size >= 2u;'),
(C,'r.real.im = to_complex ? wf_real_convert(from, format, a.real.im) : wf_real_zero(WF_REAL_F64);','r.real.im = wf_real_convert(from, format, a.real.im);'),
(C,'& ~(BUSTER_WF_FACT_WRITTEN | BUSTER_WF_FACT_ASKS));\n    WfConst r = a;','& ~(BUSTER_WF_FACT_WRITTEN));\n    WfConst r = a;'),
(C,'& ~(BUSTER_WF_FACT_WRITTEN | BUSTER_WF_FACT_ASKS));\n    WfConst r = a;','& ~(BUSTER_WF_FACT_ASKS));\n    WfConst r = a;'),
(C,'r.real.im = is_complex ? wf_real_negate(format, a.real.im) : a.real.im;','r.real.im = a.real.im;'),
(C,'r.real.im = wf_real_negate(format, a.real.im); // GNU C','r.real.re = wf_real_negate(format, a.real.re); // GNU C'),
(C,'r.facts = outcome == WF_INT_FITS ? facts :','r.facts = true ? facts :'),
(C,'const bool same = order == WF_REAL_EQUAL && wf_real_compare(format, a->real.im, b->real.im) == WF_REAL_EQUAL;','const bool same = order == WF_REAL_EQUAL;'),
(C,'(a_real ? (operation == WF_REAL_SUBTRACT ? wf_real_negate(format, y.im) : y.im)','(a_real ? (y.im)'),
(C,'wf_real_binary(format, operation, y.re, x.re);','wf_real_binary(format, operation, x.re, y.re);'),
(C,'address.designates && index >= 0 && index <= (__int128)address.elements;','address.designates && index >= 0 && index < (__int128)address.elements;'),
(C,'address.designates && index >= 0 && index <= (__int128)address.elements;','address.designates && index <= (__int128)address.elements;'),
(C,'const __int128 index = (__int128)address.index + count;','const __int128 index = (uint32_t)(address.index + count);'),
(C,'bytes / wf_const_step(eng, a->type)','bytes'),
(C,'else if (compares && one_symbol)','else if (compares && addresses)'),
(C,'reason = a->address.storage == WF_BASE_WEAK || b->address.storage == WF_BASE_WEAK ? WF_REASON_WEAK : reason;','(void)reason;'),
(C,'else if (c->address.storage == WF_BASE_WEAK)','else if (false)'),
(C,'answers[i] = out ? WF_ANSWER_NO : wf_answer_weaker(c, t);','answers[i] = wf_answer_weaker(c, t);'),
(C,'const bool decided = a_reason == WF_REASON_NONE && a_true == either;','const bool decided = a_reason == WF_REASON_NONE && a_true;'),
(C,'if (a_reason != WF_REASON_NONE || (!decided && b_reason != WF_REASON_NONE))','if (a_reason != WF_REASON_NONE || b_reason != WF_REASON_NONE)'),
(C,'wf_facts_both(a.facts, b.facts), WF_ANSWER_NOT_EVALUATED, WF_ANSWER_NOT_EVALUATED);\n        r = b;','wf_facts_both(a.facts, b.facts), WF_ANSWER_YES, WF_ANSWER_YES);\n        r = b;'),
(C,'const WfConst y = shift ? b : wf_const_cast(eng, b, type);','const WfConst y = wf_const_cast(eng, b, type);'),
(C,'if (outcome == WF_INT_OVERFLOWS)','if (false)'),
(C,'r = outcome == WF_INT_BY_ZERO ? wf_const_fail(&a, &b, type, r.facts, WF_REASON_BY_ZERO) : r;','(void)r;'),
(C,'r.facts |= nan ? BUSTER_WF_FACT_OVERFLOWED : 0u;','(void)nan;'),
(C,'const uint8_t outer = wf_facts_at_most(condition, WF_ANSWER_NOT_EVALUATED, WF_ANSWER_NOT_EVALUATED);','const uint8_t outer = condition;'),
(C,'if ((c.facts & BUSTER_WF_FACT_ASKS) != 0u && !gnu)','if ((c.facts & BUSTER_WF_FACT_ASKS) != 0u)'),
(C,'if ((c.facts & BUSTER_WF_FACT_ASKS) != 0u && !gnu)','if (false)'),
(C,'integers && !gnu ? WF_ANSWER_YES : WF_ANSWER_NO);','integers ? WF_ANSWER_YES : WF_ANSWER_NO);'),
(C,'r = wf_const_cast(eng, taken, type);','r = taken;'),
(C,'x.address.designates = x.address.designates && x.address.index < x.address.elements;\n        x.address.object = element;','x.address.object = element;'),
(C,'x.address.designates = x.address.designates && x.address.index < x.address.elements;\n        x.address.object = type;','x.address.object = type;'),
(C,'return wf_const_known(x) && x->kind == WF_CONST_ADDRESS && x->address.designates && x->address.index < x->address.elements &&','return wf_const_known(x) && x->kind == WF_CONST_ADDRESS && x->address.designates &&'),
(C,'const bool takes = (operands & (BUSTER_WF_FACT_KNOWN | BUSTER_WF_FACT_OVERFLOWED)) == BUSTER_WF_FACT_KNOWN;','const bool takes = true;'),
(C,'(operation == WF_REAL_SUB ? wf_real_negate(format, y[1]) : y[1])','y[1]'),
(C,'const WfReal* const real = a_real ? x : y;','const WfReal* const real = a_real ? y : x;'),
(C,'else if (b_real && operation == WF_REAL_DIV)','else if (false)'),
(C,'else if (a_real != b_real && operation == WF_REAL_MUL)','else if (false)'),
(C,'if ((a_real && b_real) || sum)','if (a_real && b_real)'),
(C,'return wf_real_kind(format, a) == WF_SOFT_ZERO;','return false;'),
(C,'return wf_real_kind(format, a) == WF_SOFT_NAN;','return false;'),
(C,'return wf_real_kind(format, a) <= WF_SOFT_FINITE;','return true;'),
(C,'return wf_soft_unpack(format, a).negative;','return false;'),
]
def run(i):
    f,a,b=M[i]; d=f'/tmp/mtn/{i}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/buster/compiler')
    s=open(f'{R}/{f}').read()
    if s.count(a)!=1: return i,f'BADPATTERN {s.count(a)}'
    open(d+'/'+f[4:],'w').write(s.replace(a,b))
    H=open('/tmp/hostflags').read().split()
    c=subprocess.run(['clang','-std=c17','-O0',*H,'-fno-strict-aliasing','-w','-I'+d,'-Isrc','-Itools/wavefront','tools/wavefront/wf_opt_test.c','-o',d+'/t','-lm'],cwd=R,capture_output=True,text=True)
    if c.returncode: return i,'NOBUILD '+c.stderr[:200]
    try: p=subprocess.run([d+'/t','--const',R+'/tests/wavefront/constants'],capture_output=True,text=True,timeout=60).returncode
    except subprocess.TimeoutExpired: p='timeout'
    r=f'const={p}'
    if p==0:
        q=subprocess.run([d+'/t','--const-random','clang','10000','1'],capture_output=True,text=True).returncode; r+=f' random={q}'+('' if q else '  <-- SURVIVES')
    shutil.rmtree(d); return i,r
sel=[int(x) for x in sys.argv[1:]] or [i for i in range(len(M)) if not (9<=i<=30 or i in(47,48,64))]
with ThreadPoolExecutor(4) as ex:
    for i,r in ex.map(run,sel): print(i,r,'|',M[i][1][:70].replace('\n',' ') if 'const=0' in r or 'BAD' in r or 'NOB' in r else '',flush=True)
