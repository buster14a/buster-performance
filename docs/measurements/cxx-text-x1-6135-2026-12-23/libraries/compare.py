#!/usr/bin/env python3
"""Compares buster-wf-cxx with clang on whole libraries: the tokens and the declarations of units that include their headers.
usage: compare.py DRIVER first|second [NAME-PREFIX...]

first   208 units of 15 libraries, each library's headers together. The differences that they showed were fixed while X1 was
        being written, so now they are a regression test (results-1.txt).
second  66 units, one of each package in packages-2.txt and with the headers that units-2.txt lists. They were chosen by
        name once the first set passed (results-2-before.txt has what the driver made of them then, results-2.txt now).

WORK holds root1/ and root2/ (the packages of packages-1.txt and packages-2.txt unpacked), cxx14/ and cxx15/ (the two
libstdc++ packages of packages-1.txt), decls.so (../declarations/decls.cpp) and check (buster's
tools/wavefront/wf_cxx_check.c). Results go to WORK/out. A header that clang refuses is left out of its unit."""
import collections,concurrent.futures as cf,glob,os,re,subprocess,sys
W=os.environ['WORK']; H=W+'/root1/usr'; O=W+'/out'
res=subprocess.run(['clang','-print-resource-dir'],capture_output=True,text=True).stdout.strip()+'/include'
base=['-nostdinc','-nostdinc++']; tail=['-isystem',res,'-isystem','/usr/include/x86_64-linux-gnu','-isystem','/usr/include']
def lib(v): # libstdc++'s directories
    r={'13':'/usr','14':W+'/cxx14/usr','15':W+'/cxx15/usr'}[v]
    return sum([['-isystem',p] for p in (f'{r}/include/c++/{v}',f'{r}/include/x86_64-linux-gnu/c++/{v}',f'{r}/include/c++/{v}/backward')],[])
def std(v): # a standard library's headers without a suffix
    d={'13':'/usr/include/c++/13','14':W+'/cxx14/usr/include/c++/14','15':W+'/cxx15/usr/include/c++/15','libc++':H+'/lib/llvm-18/include/c++/v1'}[v]
    return sorted(f for f in os.listdir(d) if os.path.isfile(d+'/'+f) and re.fullmatch(r'[a-z_]+',f))
def under(root,*pats): return sorted({os.path.relpath(f,root) for p in pats for f in glob.glob(root+'/'+p,recursive=True)})

def first():
    U={}
    for v in ('13','14','15'):
        for s in ('gnu++11','c++14','gnu++17','c++20','gnu++23','c++26'): U[f'std{v}-{s}']=(s,base+lib(v)+tail,std(v))
        d={'13':'/usr/include/c++/13','14':W+'/cxx14/usr/include/c++/14','15':W+'/cxx15/usr/include/c++/15'}[v]
        U[f'std{v}-experimental']=('gnu++20',base+lib(v)+tail,under(d,'experimental/[a-z]*','ext/*.h','tr1/[a-z]*','tr2/[a-z]*','ext/pb_ds/*.hpp','decimal/decimal','parallel/*'))
    for s in ('c++14','gnu++17','c++20','gnu++23'): U[f'libcxx18-{s}']=(s,base+['-isystem',H+'/lib/llvm-18/include/c++/v1']+tail,std('libc++'))
    g=base+lib('13')+['-isystem',H+'/include','-isystem',H+'/include/eigen3']+tail
    for b in '''asio.hpp beast.hpp spirit/include/qi.hpp spirit/include/karma.hpp phoenix.hpp hana.hpp fusion/include/std_pair.hpp proto/proto.hpp graph/adjacency_list.hpp geometry.hpp
     multiprecision/cpp_int.hpp regex.hpp xpressive/xpressive.hpp units/systems/si.hpp variant.hpp variant2/variant.hpp json.hpp log/trivial.hpp thread.hpp intrusive/list.hpp
     multi_index_container.hpp accumulators/accumulators.hpp statechart/state_machine.hpp coroutine2/all.hpp safe_numerics/safe_integer.hpp yap/yap.hpp mp11.hpp math/special_functions.hpp
     random.hpp date_time.hpp ptr_container/ptr_container.hpp lambda/lambda.hpp lexical_cast.hpp format.hpp filesystem.hpp process.hpp program_options.hpp signals2.hpp heap/fibonacci_heap.hpp
     icl/interval_map.hpp polygon/polygon.hpp numeric/ublas/matrix.hpp numeric/odeint.hpp gil.hpp wave.hpp contract.hpp type_erasure/any.hpp poly_collection/base_collection.hpp outcome.hpp
     leaf.hpp stl_interfaces/iterator_interface.hpp url.hpp unordered_map.hpp container/flat_map.hpp mpl/vector.hpp bimap.hpp property_tree/json_parser.hpp algorithm/string.hpp
     range/adaptors.hpp tokenizer.hpp describe.hpp pfr.hpp lockfree/queue.hpp uuid/uuid.hpp local_function.hpp parameter.hpp msm/back/state_machine.hpp nowide/fstream.hpp static_string.hpp
     cobalt.hpp'''.split():
        if os.path.exists(H+'/include/boost/'+b): U['boost-'+re.sub(r'\W+','-',b[:-4])]=('gnu++17' if 'cobalt' not in b else 'c++20',g,['boost/'+b])
    U['eigen']=('gnu++14',g,['Eigen/Dense','Eigen/Sparse','Eigen/Geometry','unsupported/Eigen/CXX11/Tensor','unsupported/Eigen/FFT','unsupported/Eigen/AutoDiff'])
    U['absl']=('gnu++17',g,[h for h in under(H+'/include','absl/**/*.h') if '/internal/' not in h and 'testing' not in h and 'win32' not in h])
    U['gtest']=('gnu++14',g,['gtest/gtest.h','gmock/gmock.h'])
    U['catch2']=('gnu++14',g,['catch2/catch_all.hpp'])
    U['range-v3']=('c++17',g,['range/v3/all.hpp']); U['range-v3-20']=('c++20',g,['range/v3/all.hpp'])
    U['spdlog']=('c++17',g,['spdlog/spdlog.h','spdlog/async.h','spdlog/sinks/basic_file_sink.h','spdlog/fmt/bundled/ranges.h'])
    U['tbb']=('c++17',g,['oneapi/tbb.h','oneapi/tbb/flow_graph.h'])
    L='/usr/lib/llvm-23/include'; l=base+['-D_GNU_SOURCE','-D__STDC_CONSTANT_MACROS','-D__STDC_FORMAT_MACROS','-D__STDC_LIMIT_MACROS','-I'+L]+lib('13')+tail
    for d in '''llvm/ADT llvm/Support llvm/IR llvm/Analysis llvm/CodeGen llvm/CodeGen/GlobalISel llvm/CodeGen/PBQP llvm/MC llvm/Object llvm/ObjectYAML llvm/DebugInfo/** llvm/ExecutionEngine/**
     llvm/Transforms/** llvm/Target llvm/TargetParser llvm/LTO llvm/Passes llvm/ProfileData llvm/Bitcode llvm/Bitstream llvm/Frontend/** llvm/Option llvm/Remarks llvm/TableGen llvm/MCA/**
     llvm/XRay llvm/Demangle llvm/DWARFLinker/** llvm/FuzzMutate llvm/WindowsResource clang/AST clang/ASTMatchers/** clang/Analysis/** clang/Basic clang/CodeGen clang/CrossTU clang/Driver
     clang/Format clang/Frontend clang/Index clang/Interpreter clang/Lex clang/Parse clang/Rewrite/** clang/Sema clang/Serialization clang/StaticAnalyzer/** clang/Tooling/** clang/APINotes
     clang/DependencyScanning clang/ExtractAPI clang/InstallAPI clang/CIR/** clang-tidy/**'''.split():
        hs=under(L,d+'/*.h')
        for i in range(0,len(hs),45): U[re.sub(r'[/*]+','-',d).strip('-')+(f'-{i//45}' if len(hs)>45 else '')]=('gnu++17',l,hs[i:i+45])
    return U

def second():
    inc=W+'/root2/usr/include'; arch=inc+'/x86_64-linux-gnu'
    dirs=[inc,arch]+[inc+'/'+d for d in ('opencv4','vtk-9.1','pcl-1.14','bullet','OGRE','OGRE/RTShaderSystem','sigc++-3.0')]+[W+'/root2/usr/lib/x86_64-linux-gnu/sigc++-3.0/include']
    dirs+=[inc+'/'+d for d in ('gdal','Imath','OpenEXR','wx-3.2')]+[arch+'/qt6']+[arch+'/qt6/'+d for d in sorted(os.listdir(arch+'/qt6'))]+[H+'/include',H+'/include/eigen3']
    flags=base+lib('13')+sum([['-isystem',p] for p in dirs if os.path.isdir(p)],[])+tail+['-I/usr/include/python3.12']
    return {l.split()[0]:('gnu++17',flags,l.split()[1:]) for l in open(os.path.dirname(os.path.abspath(__file__))+'/units-2.txt')}

def clangs(name,st,flags,heads): # writes the unit and clang's list of its declarations. Gives an error, or None
    f=f'{O}/{name}.cpp'; key=f'{O}/{name}.clang'
    for t in range(60): # some errors show only once other headers are gone
        open(f,'w').write(''.join(f'#include <{h}>\n' for h in heads))
        env=dict(os.environ,CXX_DECLS=key+'.raw',CXX_HIDDEN='1')
        try: r=subprocess.run(['clang++','-std='+st]+flags+['-w','-ferror-limit=0','-fplugin='+W+'/decls.so','-fsyntax-only',f],capture_output=True,text=True,env=env,timeout=300)
        except subprocess.TimeoutExpired: return 'clang takes too long'
        if r.returncode==0:
            raw=sorted(open(key+'.raw',errors='replace').read().split('\n')[:-1],key=lambda l:(int(l.split()[0]),l)); os.remove(key+'.raw')
            open(key,'w').write('\n'.join(raw)+'\n')
            return None
        bad=set(); cur=None
        for l in r.stderr.split('\n'):
            m=re.match(r'In file included from '+re.escape(f)+r':(\d+)',l) or re.match(re.escape(f)+r':(\d+):\d+: (?:fatal )?error',l)
            cur=int(m.group(1)) if m else cur
            if 'error:' in l and cur: bad.add(cur)
        heads=[h for i,h in enumerate(heads,1) if i not in bad]
        if not bad or not heads: return 'clang refuses it' if not bad else 'clang refuses every header'
    return 'clang refuses it'

def one(name):
    st,flags,heads=U[name]; f=f'{O}/{name}.cpp'; key=f'{O}/{name}.clang'
    if not (os.path.exists(key) and os.path.getmtime(key)>os.path.getmtime(W+'/decls.so')):
        error=clangs(name,st,flags,list(heads))
        if error: return name,error
    try: a=subprocess.run([drv,'-std='+st]+flags+['--declarations',f],capture_output=True,text=True,errors='replace',timeout=60)
    except subprocess.TimeoutExpired: return name,'OURS HANGS'
    ours=[l for l in a.stdout.split('\n')[:-1] if not l.startswith('refused')]
    theirs=[l for l in open(key).read().split('\n') if l]
    # `struct B` that a class's body names first has no row, by design, so the next mention of it has one here and none there
    hidden={l.split()[3] for l in theirs if l.split()[1]=='hidden'}; theirs=[l for l in theirs if l.split()[1]!='hidden']
    x,y=collections.Counter(theirs),collections.Counter(ours); m=list((x-y).elements()); e=list((y-x).elements())
    named=[l for l in e if re.match(r'\d+ class - ',l) and l.split()[3] in hidden]; e=[l for l in e if l not in named]
    # names that a macro ended with __LINE__, in a call over several lines: clang gives its last line, gcc and buster its first
    cut=lambda l: re.sub(r'\d+$','',l); lines=collections.Counter(map(cut,m))&collections.Counter(map(cut,e)); lines=collections.Counter({k:v for k,v in lines.items() if re.search(r'[A-Za-z_]$',k)})
    for part in (m,e):
        left=collections.Counter(lines)
        for l in list(part):
            if left[cut(l)]>0: left[cut(l)]-=1; part.remove(l)
    open(f'{O}/{name}.diff','w').write(''.join('< '+l+'\n' for l in m)+''.join('> '+l+'\n' for l in e)+a.stderr)
    t=subprocess.run([W+'/check','--unit',drv,'clang','-std='+st]+flags+[f],capture_output=True,text=True,errors='replace',timeout=300).stdout.strip().split('\n')
    open(f'{O}/{name}.tokens','w').write('\n'.join(t))
    count=lambda n,what: f', {n} {what}' if n else ''
    refused=re.search(r'refused (\d+)',a.stdout)
    return name,f'{len(theirs)} declarations, missing {len(m)}, extra {len(e)}{count(int(refused.group(1)) if refused else 0,"refused")}{" (exit "+str(a.returncode)+")" if a.returncode else ""}{count(len(named),"named in a class first")}{count(sum(lines.values()),"with line numbers")}; {re.sub(r"^.*?: ","",t[-1])}; {open(f).read().count("#include")} headers'

if __name__=='__main__':
    drv=os.path.abspath(sys.argv[1]); U={'first':first,'second':second}[sys.argv[2]](); want=sys.argv[3:]
    os.makedirs(O,exist_ok=True)
    with cf.ThreadPoolExecutor(int(os.environ.get('JOBS','4'))) as ex:
        for n,r in ex.map(one,[n for n in U if not want or any(n.startswith(w) for w in want)]): print(f'{n:34} {r}',flush=True)
