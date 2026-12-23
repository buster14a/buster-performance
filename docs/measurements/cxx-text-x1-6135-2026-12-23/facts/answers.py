"""clang's answers to every feature query, in twelve dialects -> answers.json: key -> 12 values. BUSTER is a checkout of buster."""
import os,re,subprocess,json,concurrent.futures as cf
F='/usr/lib/llvm-23/include/clang/Basic/'
feat=re.findall(r'^(?:FEATURE|EXTENSION)\((\w+)',open(F+'Features.def').read(),re.M)
inc=open(F+'AttrHasAttributeImpl.inc').read()
gnu=re.search(r'case AttributeCommonInfo::Syntax::AS_GNU:(.*?)(?=case AttributeCommonInfo::Syntax::)',inc,re.S).group(1)
attrs=set(re.findall(r'Case\("(\w+)"',gnu))
cxx=re.search(r'case AttributeCommonInfo::Syntax::AS_CXX11:(.*?)(?=case AttributeCommonInfo::Syntax::)',inc,re.S).group(1)
scoped=set(); scope=''
for line in cxx.splitlines():
    m=re.search(r'ScopeName == "(\w*)"',line)
    if m: scope=m.group(1)
    m=re.search(r'Case\("(\w+)"',line)
    if m: scoped.add((scope+'::' if scope else '')+m.group(1))
import subprocess as sp
macros='__building_module __has_attribute __has_builtin __has_constexpr_builtin __has_cpp_attribute __has_declspec_attribute __has_embed __has_extension __has_feature __has_include __has_include_next __has_warning __is_identifier __is_target_arch __is_target_environment __is_target_os __is_target_variant_environment __is_target_variant_os __is_target_vendor __has_c_attribute __VA_ARGS__ __VA_OPT__ defined'.split()
words=[l.split('"')[1] for l in open(os.environ['BUSTER']+'/src/buster/compiler/cxx_words.h') if l.startswith('    { "')]
names=sorted((set(open('names.txt').read().split())|set(words))-set(macros))
warns=open('warn.txt').read().split()
norm=lambda n: re.sub(r'^__(\w+?)__$',r'\1',n)
asked=[]
for n in sorted(set(feat)|{norm(x) for x in names if '::' not in x}): asked+=[('f','__has_feature',n),('e','__has_extension',n)]
for n in sorted(attrs|{norm(x) for x in names if '::' not in x}): asked.append(('a','__has_attribute',n))
for n in sorted(scoped|{'::'.join(norm(p) for p in x.split('::')) for x in names}): asked.append(('c','__has_cpp_attribute',n))
for n in sorted(x for x in names if '::' not in x): asked.append(('b','__has_builtin',n))
for n in warns: asked.append(('w','__has_warning','"%s"'%n))
for n in open('cexpr.txt').read().split(): asked.append(('x','__has_constexpr_builtin',n))
for q,l,ns in (('__is_target_arch','t','x86_64 x86 i386 amd64 aarch64 arm64 arm wasm32 wasm64 riscv64'),('__is_target_vendor','v','unknown pc apple'),('__is_target_os','o','linux darwin macos macosx ios windows win32 freebsd android'),('__is_target_environment','n','gnu musl android simulator msvc gnux32')):
    for n in ns.split(): asked.append((l,q,n))
S='c++11 gnu++11 c++14 gnu++14 c++17 gnu++17 c++20 gnu++20 c++23 gnu++23 c++26 gnu++26'.split()
text=''.join(f'@{i}@ {o}({n})\n' for i,(k,o,n) in enumerate(asked))
def run(s):
    r=subprocess.run(['clang++','-std='+s,'-x','c++','-E','-P','-w','-'],input=text,capture_output=True,text=True)
    got=dict(re.findall(r'@\s*(\d+)\s*@\s*(\d+)L?',r.stdout))
    if len(got)!=len(asked): print(s,[asked[i] for i in range(len(asked)) if str(i) not in got][:6])
    assert len(got)==len(asked),(s,len(got),len(asked),r.stderr[:500])
    return [int(got[str(i)]) for i in range(len(asked))]
with cf.ThreadPoolExecutor(4) as ex: cols=list(ex.map(run,S))
table={}
for i,(k,o,n) in enumerate(asked): table[k+n.strip('"')]=[c[i] for c in cols]
json.dump(table,open('answers.json','w'))
nz={k:v for k,v in table.items() if any(v)}
print(len(asked),'asked',len(nz),'not 0'); import collections
print(collections.Counter(k[0] for k in nz)); print('that vary:',sum(1 for v in nz.values() if len(set(v))>1))
