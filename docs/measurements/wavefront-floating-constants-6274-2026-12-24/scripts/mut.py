# plants faults in c_wavefront_number.c, one at a time: wf_number_test has to find each
import subprocess,os,concurrent.futures as cf
R='/tmp/w2'; W='/dev/shm/mut'; s=open(R+'/src/buster/compiler/c_wavefront_number.c').read()
M=[('tie to odd','(more || (significand & 1u) != 0u) ? 1u : 0u','(more || (significand & 1u) == 0u) ? 1u : 0u'),
('sticky ignores low','(a.high & (half - 1u)) != 0u || a.low != 0u','(a.high & (half - 1u)) != 0u'),
('jam lost in <128','a.high << (128u - count) | (lost ? 1u : 0u)','a.high << (128u - count)'),
('jam lost in >=128','result.low = a.high >> shift | (lost ? 1u : 0u);','result.low = a.high >> shift;'),
('jam lost in >=256','result.low = 1u;','result.low = 0u;'),
('subnormal carry','else if (exponent == 0 && significand == first)','else if (false)'),
('carry to next power','significand == first << 1','false'),
('missing off by one','1 - bias - a.exponent : 0','2 - bias - a.exponent : 0'),
('x - x negative','result.kind == WF_SOFT_FINITE && x.negative','x.negative'),
('-0 + -0','a.negative && b.negative : result.negative','false : result.negative'),
('second NaN first','result = a.kind == WF_SOFT_NAN ? a : b;','result = b.kind == WF_SOFT_NAN ? b : a;'),
('NaN not quiet','| first | first >> 1;','| first;'),
('cross carry','(cross >> 64) + (other >> 64) + (middle >> 64)','(cross >> 64) + (other >> 64)'),
('quotient sticky','.low = rest != 0u ? 1u : 0u','.low = 0u'),
('borrow','(x.low < y.low ? 1u : 0u)','0u'),
('sum carry','(result.low < x.low ? 1u : 0u)','0u'),
('division digit','(digit > UINT32_MAX || digit * b[count - 2u] > (left << 32 | rest[count - 2u]))','digit > UINT32_MAX'),
('no add back','if (difference >> 63 != 0u)','if (false)'),
('remainder ignored','more = more || top[i] != 0u;','(void)top;'),
('dropped digits ignored','more = more || (!room && digit != 0u);\n            if (!leading','if (!leading'),
('hex sticky','more = more || (!room && digit != 0u);\n            power += (room ? 0 : 4)','power += (room ? 0 : 4)'),
('limbs lost','|| more;\n                unsigned __int128 integer','&& more;\n                unsigned __int128 integer'),
('int limit','most + 1u);','most);'),
('int -0.5 to unsigned','value.kind == WF_SOFT_FINITE && value.exponent >= 0','value.kind == WF_SOFT_FINITE && value.exponent >= (value.negative ? -1 : 0)'),
('unordered zero','y.kind == WF_SOFT_ZERO ? 0 :','false ? 0 :'),
('power of 13','UINT32_C(1220703125)','UINT32_C(1220703124)'),
('spell half','next == 5u && (more ||','next == 5u && (false ||'),
('spell nine','digits[i] = \'0\';\n            }\n            if (i != 0u)','digits[i] = \'0\';\n            }\n            if (true)'),
('complex order','out[1] = wf_real_complex_sum(format, WF_REAL_ADD, x[0], x[3], x[1], x[2]);\n    if','out[1] = wf_real_complex_sum(format, WF_REAL_ADD, x[1], x[2], x[0], x[3]);\n    if'),
('complex scale','const int32_t scale = larger->kind == WF_SOFT_FINITE ? larger->exponent : 0;','const int32_t scale = 0;'),
('complex box','value.kind == WF_SOFT_INFINITE ? WF_SOFT_FINITE : WF_SOFT_ZERO','WF_SOFT_FINITE'),
('store padding','format == WF_REAL_F32 ? 4u : (format == WF_REAL_F64 ? 8u : 16u)','format == WF_REAL_F32 ? 4u : (format == WF_REAL_F64 ? 8u : 10u)'),
('exponent letter kept','*at = p;\n        }\n    }\n    return result;','}\n        *at = p;\n    }\n    return result;'),
]
def run(j):
    i,(n,a,b)=j
    if s.count(a)!=1: return n,'NOT PLANTED (%d places)'%s.count(a)
    d='%s/%d/buster/compiler'%(W,i); os.makedirs(d,exist_ok=True)
    open(d+'/c_wavefront_number.c','w').write(s.replace(a,b))
    r=subprocess.run(['clang','-O2','-w','-I%s/%d'%(W,i),'-I'+R+'/src',R+'/tools/wavefront/wf_number_test.c','-o','%s/%d/t'%(W,i),'-lm'],capture_output=True,text=True)
    if r.returncode: return n,'BUILD '+r.stderr[:200]
    try: r=subprocess.run(['%s/%d/t'%(W,i)],capture_output=True,text=True,timeout=60)
    except subprocess.TimeoutExpired: return n,'found (hangs)'
    f=[l for l in r.stderr.split('\n') if 'FAIL' in l and 'hash' not in l]
    return n,('found: '+f[0][:110] if f else ('found (crash)' if r.returncode<0 else 'MISSED'))
with cf.ThreadPoolExecutor(4) as ex:
    for n,r in ex.map(run,enumerate(M)): print('%-24s %s'%(n,r))
