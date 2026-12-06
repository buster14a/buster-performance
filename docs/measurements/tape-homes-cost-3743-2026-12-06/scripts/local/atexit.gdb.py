import gdb, subprocess, os
gdb.execute("set pagination off")
gdb.execute("set follow-fork-mode parent")
gdb.execute("catch syscall exit_group")
gdb.execute("run")
pid = gdb.selected_inferior().pid
subprocess.run([os.environ["RESIDENT"], str(pid), os.environ["RESIDENT_OUT"]])
gdb.execute("kill")
