# layouts.py TREE NAME COUNT SEED TOOLCHAIN: TREE's buster-ld linked COUNT times by build.sh's own line, each with pads of random sizes (16 to 256
# bytes, by 16) in front of the start order's functions, one before every fourth, and one of up to a page before all of the code and the constants.
import os,random,subprocess,sys
tree,name,count,seed,L=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),sys.argv[5]
O=os.getcwd(); os.chdir(tree+'/build/cmake/znver5-g0'); order=open('ld-start-order.symbols').read().split(); rng=random.Random(seed)
for n in range(count):
    s='.section .rodata.pad,"aR",@progbits\n.p2align 4\n.fill %d,1,1\n'%(16*rng.randrange(1,256)); out=[]
    def pad(k,size):
        global s
        s+='.section .text.pad%d,"axR",@progbits\n.p2align 4\n.globl pad%d\n.type pad%d,@function\npad%d:\n.fill %d,1,0xcc\n.size pad%d, . - pad%d\n'%(k,k,k,k,size,k,k); out.append('pad%d'%k)
    pad(0,16*rng.randrange(1,256))
    for i,f in enumerate(order):
        if i%4==0: pad(i+1,16*rng.randrange(1,17))
        out.append(f)
    pad(len(order)+1,16*rng.randrange(1,17))
    open(O+'/p.s','w').write(s+'.section .note.GNU-stack,"",@progbits\n'); open(O+'/order','w').write('\n'.join(out)+'\n')
    subprocess.run([L+'/clang','-c',O+'/p.s','-o',O+'/p.o'],check=True)
    subprocess.run([L+'/clang','-Wno-unused-command-line-argument','-no-pie','-static','-Wl,--wrap=__register_frame_info,--wrap=__deregister_frame_info','--ld-path='+L+'/ld.lld','-Wl,-O0','-Wl,-z,max-page-size=0x200000','-Wl,--symbol-ordering-file='+O+'/order','-Wl,--no-warn-symbol-ordering','-Wl,-e,buster_ld_entry',O+'/p.o','CMakeFiles/buster-ld.dir/Release/src/buster/compiler/buster_ld.c.o','-o','%s/%s-%02d'%(O,name,n),'-Wl,--push-state,--as-needed','-lm','-Wl,--pop-state','-ldl'],check=True)
