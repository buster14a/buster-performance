#!/bin/bash
# footprint.sh NAME: the hot code's footprint: cycles:u sampled over 100 compiles, each sample's address to its
# 64-byte line; how many lines hold 50, 80, 90, 95 and 99% of the samples, for the whole compile and for the
# front's and the generator's functions apart (by symbol), and the lines of the heaviest functions.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1
perf record -q -e cycles:u -c 20011 -o /dev/shm/3743-int-foot.data ./run.sh $name --repeat 100 -o /dev/shm/3743-int-foot.o > /dev/null 2>&1
perf script -i /dev/shm/3743-int-foot.data -F ip,sym 2>/dev/null | awk '
  { ip = strtonum("0x" $1); line = int(ip / 64); f = $2; stage = (f ~ /^front_/ || f ~ /^tape_intern/ || f ~ /^tape_ident/ || f == "tape_refill" || f == "tape_cc_refill") ? "front" : (f ~ /^tape_/ || f ~ /^c_tape/) ? "generator" : "other";
    n[stage] += 1; all += 1; key = stage " " line; c[key] += 1; fl[f " " line] += 1; fn[f] += 1 }
  END {
    for (s in n) {
      m = 0; for (k in c) { split(k, p, " "); if (p[1] == s) { m += 1; v[m] = c[k] } }
      # sort descending (insertion on a small array is too slow for thousands: use asort)
      cnt = asort(v, sorted); total = n[s]; acc = 0; t50 = t80 = t90 = t95 = t99 = 0
      for (i = cnt; i >= 1; i -= 1) { acc += sorted[i]; lines = cnt - i + 1;
        if (!t50 && acc >= 0.50 * total) t50 = lines; if (!t80 && acc >= 0.80 * total) t80 = lines; if (!t90 && acc >= 0.90 * total) t90 = lines; if (!t95 && acc >= 0.95 * total) t95 = lines; if (!t99 && acc >= 0.99 * total) t99 = lines }
      printf "%-10s %5.1f%% of samples; lines of 64 bytes holding 50/80/90/95/99%% of them: %d %d %d %d %d (of %d touched)\n", s, 100 * total / all, t50, t80, t90, t95, t99, cnt
      delete v; delete sorted
    }
    for (f in fn) { if (fn[f] > 0.012 * all) { m = 0; for (k in fl) { split(k, p, " "); if (p[1] == f) m += 1 } printf "  %-28s %5.2f%% of samples on %d lines\n", f, 100 * fn[f] / all, m } }
  }' | sort -k2,2 -r
rm -f /dev/shm/3743-int-foot.data /dev/shm/3743-int-foot.o
