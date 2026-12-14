#!/usr/bin/env python3
# fresh.py LIST RESULT ROUNDS: each configuration of a linkbench list (name, CPUs, directory, command...) linked ROUNDS
# times after a warm-up, in rotating order, its output removed before each link (outside the timed part), so that every
# link creates its file: a clean build's link. Wall time of the process from its start to its exit, as this script sees
# it (a vfork and an exec more than linkbench's, the same for every configuration). TSV: name, round, wall_us, status.
import os, subprocess, sys, time
rows = [line.rstrip("\n").split("\t") for line in open(sys.argv[1]) if line.strip()]
rounds = int(sys.argv[3])
def link(fields):
    command = fields[3:]
    output = command[command.index("-o") + 1]
    if os.path.exists(output):
        os.unlink(output)
    if fields[1] != "all":
        command = ["taskset", "-c", fields[1]] + command
    begin = time.perf_counter()
    status = subprocess.run(command, cwd=fields[2], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
    return (time.perf_counter() - begin) * 1e6, status
for fields in rows:
    link(fields)
with open(sys.argv[2], "w") as out:
    out.write("name\tround\twall_us\tstatus\n")
    for r in range(rounds):
        for k in range(len(rows)):
            fields = rows[(r + k) % len(rows)]
            wall, status = link(fields)
            out.write("%s\t%d\t%.1f\t%d\n" % (fields[0], r, wall, status))
            time.sleep(0.05)
for fields in rows:
    command = fields[3:]
    output = command[command.index("-o") + 1]
    if os.path.exists(output):
        os.unlink(output)
