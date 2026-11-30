#!/usr/bin/env python3
# dfault.py: each fault in the driver's order (and in the tape entry's reason) applied in turn to the working copy,
# the product built and its test-tape run: a fault is caught where test-tape fails. A line a fault.
import subprocess, sys, os
R='/tmp/claude-0/next'; D=R+'/src/buster/compiler/'
faults=[
("D1","c_checker_driver.c","                if (direct_status == 1 && (!tape_path || direct_req.dependencies != NULL))","                if (direct_status == 1)"),
("D2","c_checker_driver.c","                const char* direct_bails = direct_tried ? getenv(\"BUSTER_TEST_DIRECT_BAILS\") : NULL;","                const char* direct_bails = getenv(\"BUSTER_TEST_DIRECT_BAILS\");"),
("D3","c_tape.c","            *request->out_bail_reason = \"a dependency rule's records, which the path doesn't write\";","            (void)0;"),
("D4","c_checker_driver.c","                if (direct_status == 1 && (!tape_path || direct_req.dependencies != NULL))","                if (direct_status == 1 && !tape_path)"),
]
env=dict(os.environ, BUSTER_TOOLCHAIN='path')
for name,fname,old,new in faults:
    p=D+fname; text=open(p).read()
    if text.count(old)!=1:
        print(name,'the text occurs',text.count(old),'times'); continue
    open(p,'w').write(text.replace(old,new))
    try:
        b=subprocess.run(['./build.sh'],cwd=R,env=env,capture_output=True,text=True)
        if b.returncode!=0: res='BUILD FAILED: '+(b.stdout+b.stderr)[-300:]
        else:
            r=subprocess.run(['./build/compiler','test-tape'],cwd=R,capture_output=True,text=True)
            lines=(r.stdout+r.stderr).strip().splitlines()
            res=('caught: exit %d; %s'%(r.returncode,[l for l in lines if 'the driver' in l][:1] or lines[-1:])) if r.returncode!=0 else 'MISSED (test-tape passes)'
    finally:
        open(p,'w').write(text)
    print('%-4s %s'%(name,res)); sys.stdout.flush()
subprocess.run(['./build.sh'],cwd=R,env=env,capture_output=True,text=True)
