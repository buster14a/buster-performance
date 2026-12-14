set pagination off
set confirm off
python
import gdb, re
def memory():
    status = open("/proc/%d/status" % gdb.selected_inferior().pid).read()
    return re.search(r"VmRSS:\s+(\d+)", status).group(1), re.search(r"VmHWM:\s+(\d+)", status).group(1) + " anon " + re.search(r"RssAnon:\s+(\d+)", status).group(1) + " file " + re.search(r"RssFile:\s+(\d+)", status).group(1)
class Calls(gdb.Command):
    def __init__(self):
        super().__init__("print-call", gdb.COMMAND_USER)
    def invoke(self, argument, from_tty):
        rss, hwm = memory()
        number = int(gdb.parse_and_eval("$orig_rax"))
        name = {11: "munmap", 28: "madvise", 9: "mmap", 231: "exit_group"}.get(number, str(number))
        print("CALL", name, hex(int(gdb.parse_and_eval("$rdi")) & 0xffffffffffffffff), int(gdb.parse_and_eval("$rsi")) & 0xffffffffffffffff, int(gdb.parse_and_eval("$rdx")) & 0xffffffffffffffff, "rss", rss, "hwm", hwm)
Calls()
end
catch syscall munmap madvise exit_group
commands
silent
print-call
continue
end
run
