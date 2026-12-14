#!/usr/bin/env python3
"""spread.py TRACES [UNIT...]: where in a unit its work is, from the marks traces' medians (tables.py makes them):
the front's, the file scope's and the bodies' time window by window, the first window that holds a body, and the
share of each behind a given window. One thread's times, as measured."""
import json
import os
import sys

UNITS = ["sqlite3", "metagen_main", "raddbg_server_main", "radbin_main", "lnk", "raddbg_main"]
traces = sys.argv[1]
for name in sys.argv[2:] or UNITS:
    path = os.path.join(traces, f"{name}.marks.cycles.json")
    if not os.path.exists(path):
        continue
    marks = json.load(open(path))
    windows = [{"front": w["front_ns"], "file": 0.0, "body": 0.0, "bodies": 0} for w in marks["windows"]]
    at = -1
    seen = set()
    for kind, which, ns, _ in marks["timeline"]:
        if kind == "front":
            at += 1
        elif kind in ("file", "body") and at >= 0:
            windows[at][kind] += ns
            if kind == "body" and which not in seen:
                seen.add(which)
                windows[at]["bodies"] += 1
    count = len(windows)
    front = sum(w["front"] for w in windows)
    file_scope = sum(w["file"] for w in windows)
    body = sum(w["body"] for w in windows)
    first = next((j for j, w in enumerate(windows) if w["bodies"] != 0), count)
    print(f"== {name}: {count} windows; front {front / 1e6:.3f} ms, file scope {file_scope / 1e6:.3f} ms, bodies {body / 1e6:.3f} ms; first body in window {first}")
    print(f"   before the first body: front {sum(w['front'] for w in windows[:first]) / 1e6:.3f} ms, file scope {sum(w['file'] for w in windows[:first]) / 1e6:.3f} ms")
    for cut in sorted(set([8, count // 4, count // 2, 3 * count // 4, count - 41 if count > 41 else count])):
        if 0 < cut < count:
            head = windows[:cut]
            tail = windows[cut:]
            print(f"   windows 0..{cut - 1}: front {sum(w['front'] for w in head) / 1e6:.3f}, file {sum(w['file'] for w in head) / 1e6:.3f}, bodies {sum(w['body'] for w in head) / 1e6:.3f} ms"
                  f" | the other {count - cut}: front {sum(w['front'] for w in tail) / 1e6:.3f} ({sum(w['front'] for w in tail) / len(tail) / 1e6:.3f} a window), "
                  f"file {sum(w['file'] for w in tail) / 1e6:.3f}, bodies {sum(w['body'] for w in tail) / 1e6:.3f} ({sum(w['body'] for w in tail) / len(tail) / 1e6:.3f} a window)")
    # The front's running lead: when the front (alone, never waiting) has made window j against when one thread's generator needs it.
    ahead = 0.0
    done = 0.0
    worst = 0.0
    for j, w in enumerate(windows):
        done += w["front"]
        ahead += w["file"] + w["body"]
    print(f"   generator work per ms of front work: {(file_scope + body) / front:.2f}")
