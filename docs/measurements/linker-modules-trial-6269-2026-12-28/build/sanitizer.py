# sanitizer.py OUT KIND: a Ninja file for the test program from modules under a sanitizer
import os, shutil, subprocess, sys
S = '/trial/mod4'
out, kind = sys.argv[1:3]
F = {'address': '-fsanitize=address,undefined,bounds -fsanitize-address-use-after-scope -fsanitize-address-use-after-return=always',
     'thread': '-fsanitize=thread', 'memory': '-fsanitize=memory -fsanitize-memory-track-origins=2'}[kind]
F += ' -fno-sanitize-recover=all -fno-sanitize-trap=all -fno-omit-frame-pointer -fno-optimize-sibling-calls'
pie = kind != 'address'
F += ' -fPIE' if pie else ''
subprocess.run([sys.executable, '-I', S + '/ninja.py', out, 'plain', '-O1', '-O0', '-gline-tables-only -mllvm -experimental-debug-variable-locations=false ' + F], check=True)
t = open(out + '/build.ninja').read()
t = t.replace('-DBUSTER_HOST_STATIC=1 ', '')
t = t.replace('clang -static -no-pie ', 'clang %s %s ' % ('-pie' if pie else '-no-pie', F)).replace('-Wl,--wrap=__register_frame_info,--wrap=__deregister_frame_info ', '')
open(out + '/build.ninja', 'w').write(t)
