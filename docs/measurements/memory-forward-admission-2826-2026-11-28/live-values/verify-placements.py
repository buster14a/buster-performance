from hashlib import sha256
from pathlib import Path
from subprocess import run, PIPE
from tempfile import TemporaryDirectory
root = Path(__file__).resolve().parent
ref, = (root/'work').glob('measure-tier1-programs-*')
print('build\tpad\tworkload\tmain_address\texecutable_sha256\toracle')
for side in ('tier1', 'variant1'):
    for n in (0, 16, 32, 48):
        for name in ('sqlite', 'calls', 'tables', 'strings', 'arithmetic', 'closures'):
            app = 'sqlite' if name == 'sqlite' else 'lua'
            exe = root/'placements'/f'{app}-{side}-{n}'
            address = Path(str(exe)+'.address').read_text().split()[0]
            with TemporaryDirectory() as tmp:
                if app == 'sqlite':
                    args = ['--shrink-memory','--reprepare','--stats','--journal','wal','--size','5','--heap','40000000','64','--testset','mix1','--verify',tmp+'/check.db']
                    expected = b'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739'
                else:
                    args = [root.parent/'2826'/'scripts'/f'{name}.lua']
                    expected = (ref/f'{name}-clang0.out').read_bytes()
                runtime = root/'runtime'
                command = [runtime/'ld-linux-x86-64.so.2','--library-path',runtime,exe,*args] if runtime.is_dir() else [exe,*args]
                result = run(command, cwd=tmp, check=True, stdout=PIPE).stdout
                assert expected in result.splitlines() if app == 'sqlite' else expected == result
                print(side,n,name,address,sha256(exe.read_bytes()).hexdigest(),expected.decode().strip().replace('\n',' ').replace('\t',' '),sep='\t',flush=True)
