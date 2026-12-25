"""How far relinks through a daemon scatter, by file: python3 daemons.py RAW... (raw samples of wf_bench --linker)"""
import math
import statistics
import sys

print("| Samples | Daemons | Relink, ms | SD of a relink inside a daemon | SD between daemons | SD of a round's ratio |")
print("| --- | ---: | ---: | ---: | ---: | ---: |")
for name in sys.argv[1:]:
    rounds, inside, middles, times = {}, [], [], []
    for line in open(name):
        if line.startswith("daemon "):
            words = dict(w.split("=") for w in line.split()[1:])
            logs = sorted(math.log(int(t)) for t in words["wall_ns"].split(","))
            middle = statistics.mean(logs[1:4])  # without the shortest and the longest, as the tool
            rounds.setdefault(words["round"], {})[int(words["run"])] = middle
            inside.append(statistics.pvariance(logs))
            middles.append(middle)
            times += logs
    ratios = [(r[1] + r[3] - r[0] - r[2]) / 2 for r in rounds.values() if len(r) == 4]
    print("| %s | %d | %.3f | %.1f%% | %.1f%% | %.1f%% |" % (name.split("/")[-1].replace(".raw", ""), len(middles), math.exp(statistics.median(times)) / 1e6,
                                                100 * statistics.mean(inside) ** 0.5, 100 * statistics.pstdev(middles), 100 * statistics.pstdev(ratios)))
