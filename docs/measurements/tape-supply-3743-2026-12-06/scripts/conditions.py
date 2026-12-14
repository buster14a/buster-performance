#!/usr/bin/env python3
# conditions.py LOG...: what each log says of the machine around its runs: its first and last time stamps, the load
# averages it printed, and from its holds' "busy" lines (the three busiest processes before and after a hold's runs,
# psr %cpu pid seconds user name) the largest share of a CPU a process other than the runs' own had, and the largest
# one-minute load.
import re, sys
print('%-28s %-20s %-20s %6s %9s %9s  %s' % ('log', 'first stamp', 'last stamp', 'holds', 'max %cpu', 'max load', 'busiest process seen'))
for p in sys.argv[1:]:
    stamps = []; busiest = (0.0, ''); maxload = 0.0; holds = 0; loads = []
    for l in open(p, errors='replace'):
        stamps += re.findall(r'\d{4}-\d\d-\d\dT\d\d:\d\d:\d\dZ', l)
        if re.match(r'\d+\.\d\d \d+\.\d\d \d+\.\d\d \d+/\d+ \d+', l): loads.append(float(l.split()[0]))
        if ' busy ' in l or l.lstrip().startswith('busy'):
            if 'before:' in l: holds += 1
            m = re.search(r'load ([0-9.]+)', l)
            if m: maxload = max(maxload, float(m.group(1)))
            for cpu, pcpu, pid, secs, user, name in re.findall(r'(\d+) ([0-9.]+) (\d+) (\d+) (\S+) ([^;]+);', l):
                if float(pcpu) > busiest[0]: busiest = (float(pcpu), '%s (%s, cpu %s, %s s old)' % (name.strip(), user, cpu, secs))
    print('%-28s %-20s %-20s %6d %9.1f %9.2f  %s' % (p.split('/')[-1], stamps[0] if stamps else '-', stamps[-1] if stamps else '-', holds, busiest[0], max([maxload] + loads), busiest[1]))
