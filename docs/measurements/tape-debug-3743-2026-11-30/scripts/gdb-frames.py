# gdb-frames.py PROGRAM STOPS: gdb at each of the first STOPS calls of `stop` (the probe a program of
# c_tape_debug_test_cases.inc calls, linked from main.c): the caller's frame, its arguments and locals, the backtrace.
import subprocess, sys
cmds=["set debuginfod enabled off","set pagination off","set print frame-arguments all","break stop","run"]
for i in range(int(sys.argv[2])):
    cmds += ["up","info frame","info args","info locals","bt","continue"]
args=["gdb","-nx","-batch"]
for c in cmds: args += ["-ex",c]
args.append(sys.argv[1])
r=subprocess.run(args,capture_output=True,text=True,timeout=120)
import re
out=re.sub(r'0x[0-9a-f]{6,}','ADDR',r.stdout)
print(out); print("ERR:", r.stderr[-800:])
