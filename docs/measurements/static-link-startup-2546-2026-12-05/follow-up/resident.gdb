set pagination off
set confirm off
set debuginfod enabled off
set disable-randomization off
set startup-with-shell off
python
import os, re, gdb
from collections import Counter
observed = []
fields = ["snapshot", "anonymous", "stack", "compiler", "other-file", "special"]
class Resident(gdb.Breakpoint):
    def __init__(self):
        super().__init__("*check_clock_mark", internal=True)
        self.debug = int(gdb.parse_and_eval("CHECK_STAGE_DEBUG"))
        self.executable = int(gdb.parse_and_eval("CHECK_STAGE_EXECUTABLE"))
    def stop(self):
        stage = int(gdb.parse_and_eval("$esi"))
        if stage not in (self.debug, self.executable): return False
        caller = gdb.newest_frame().older()
        if caller is None or caller.name() != "check_driver_executable":
            return False
        mark = "before" if stage == self.debug else "after"
        pid = gdb.selected_inferior().pid
        exe = os.readlink("/proc/%d/exe" % pid)
        sums = Counter()
        for row in open("/proc/%d/smaps" % pid):
            if re.match(r"^[0-9a-f]+-[0-9a-f]+ ", row):
                cols = row.rstrip().split(maxsplit=5)
                path = cols[5] if len(cols) > 5 else ""
                if path.endswith(".snapshot"): kind = "snapshot"
                elif path == exe: kind = "compiler"
                elif path.startswith("[stack"): kind = "stack"
                elif not path or path == "[heap]" or path.startswith("[anon:"): kind = "anonymous"
                elif path.startswith("/"): kind = "other-file"
                else: kind = "special"
            elif row.startswith("Rss:"):
                sums[kind] += int(row.split()[1])
        observed.append(mark)
        print("smaps-kib\t" + mark + "\t" + "\t".join(str(sums[k]) for k in fields))
        return False
Resident()
end
run
python
if observed != ["before", "after"] or int(gdb.parse_and_eval("$_exitcode")) != 0:
    raise gdb.GdbError("missing, repeated or out-of-order stage boundary " + repr(observed))
end
