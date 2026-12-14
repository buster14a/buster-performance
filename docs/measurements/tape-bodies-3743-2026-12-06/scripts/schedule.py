#!/usr/bin/env python3
"""schedule.py: what a unit's compile would take with its function bodies on more than one thread, from the bodies
study's traces (events.py median): each window's front work, each piece of file-scope work, each body, the record
and the merge, as the 9700X measured them on one thread.

    schedule.py MARKS.json KEYED.json [--sigma S] [--process NS] [--wake NS]

MARKS.json is the unchanged compile's trace (BUSTER_STUDY=marks); KEYED.json the same unit's with every body recorded
and compiled late through the merge (BUSTER_STUDY=deferkeyed:0:x:1): it gives each body's record cost, its cost
away from its place, whether it is tied to its place, and the merge's cost.

The model. A thread works at speed 1 while its core's other thread is idle and at `sigma` while both work (fitted
on the measured pipe on one core; two whole compiles at once on one core measure 0.67). With more than one core at
work every thread is slower by `cross`, a factor by the number of cores at work, measured with whole compiles at
once on that many cores. A thread that finds nothing to do sleeps, and starts `wake` ns after there is something.
Stages:

  front    fills window j when the ring of four has room: the slowest reader has taken window j - 3
  walker   takes each window (its pairs), does the file-scope work, passes each body (the record's cost), compiles the
           bodies tied to their place itself, and at the end merges, runs the set-aside bodies, lays the object
           out and writes it
  bodies   compiled by whichever thread the schedule says, from the queue the walker fills

Schedules:
  one       one thread, everything in order (the trace itself, as a check of the model's inputs)
  pipe      the front on one thread, the unchanged generator on the other (c_tape_pipe.c; the model's validation)
  share2    two threads: the front, which compiles bodies whenever the ring is full or the unit is read; the
            walker, which compiles bodies whenever it waits for a window or has passed them all
  workers   the front and the walker each on a thread, and W more threads that only compile bodies; the front
            and the walker compile bodies too when they have nothing else
  replicas  the front on a thread, and K threads that each walk the whole unit (its file-scope work done K times),
            record every body as they pass it (a body's tokens must be seen to its end before anyone knows whether
            it is tied to its place) and compile their own from the record at its place: the bodies tied to their
            place are the first walker's, the others are dealt by their index
  inline2   two threads, replicas without a thread for the front: the first thread is today's one-thread path (the
            front called for each window) and publishes each window for the second, which is a second walker;
            the first compiles the bodies tied to their place and the second all the others
"""
import argparse
import heapq
import json


def load(marks_path, keyed_path):
    marks = json.load(open(marks_path))
    keyed = json.load(open(keyed_path)) if keyed_path else None
    unit = {"windows": [], "items": [], "bodies": {}, "tail": 0.0, "finish": 0.0, "write": 0.0, "open": 0.0, "merge": 0.0}
    for window in marks["windows"]:
        unit["windows"].append({"front": window["front_ns"], "pairs": window["pairs_ns"]})
    body_cost = {}
    for kind, which, ns, _ in marks["timeline"]:
        if kind == "open":
            unit["open"] += ns
        elif kind == "front":
            unit["items"].append(("take", which, 0.0))
        elif kind == "pairs":
            pass
        elif kind == "file":
            unit["items"].append(("file", -1, ns))
        elif kind == "body":
            if which not in body_cost:
                body_cost[which] = 0.0
            body_cost[which] += ns
            unit["items"].append(("piece", which, ns))
        elif kind == "tail":
            unit["tail"] += ns
        elif kind == "finish":
            unit["finish"] += ns
        elif kind == "write":
            unit["write"] += ns
    record = {}
    away = {}
    tied = {}
    if keyed is not None:
        for skip in keyed["skips"]:
            record[skip["index"]] = skip["ns"]
            tied[skip["index"]] = bool(skip["in_place"])
        for body in keyed["bodies"]:
            away[body["index"]] = body["ns"]
        unit["merge"] = keyed["merge"]["ns"] if keyed.get("merge") else 0.0
        unit["keyed_finish"] = keyed["parts_ns"]["finish"]
    for index, cost in body_cost.items():
        unit["bodies"][index] = {"here": cost, "record": record.get(index, 0.0), "away": away.get(index, cost), "tied": tied.get(index, False)}
    return unit


def cross_speed(cross, cores):
    """A thread's speed with `cores` cores at work: 1 alone; between the measured counts, a straight line."""
    if not cross or cores <= 1:
        return 1.0
    known = sorted(cross.items())
    if cores >= known[-1][0]:
        return known[-1][1]
    below = (1, 1.0)
    for count, value in known:
        if count >= cores:
            return below[1] + (value - below[1]) * (cores - below[0]) / (count - below[0])
        below = (count, value)
    return known[-1][1]


class Thread:
    def __init__(self, name, core):
        self.name = name
        self.core = core
        self.task = None       # [label, work left in ns at speed 1, what to do when it ends]
        self.ready_at = 0.0    # a thread that slept starts no sooner than this
        self.busy = 0.0
        self.asleep = True


def simulate(unit, schedule, sigma, wake, workers=0, replicas=0, ring=4, cores=None, sigma_front=None, cross=None):
    """Returns the time from the front's start to the object written, and each thread's busy time."""
    windows = unit["windows"]
    count = len(windows)
    state = {"published": 0, "front_next": 0, "queue": [], "queued": 0, "bodies_left": len(unit["bodies"]), "walk_done": False, "done": False}
    threads = []
    readers = []

    def reader(items):
        return {"items": items, "at": 0, "taken": -1}

    if schedule == "one":
        threads = [Thread("only", 0)]
    elif schedule in ("pipe", "share2"):
        threads = [Thread("front", 0), Thread("walker", 0 if sigma < 1.0 else 1)]
    elif schedule == "workers":
        threads = [Thread("front", 0), Thread("walker", 1)] + [Thread(f"worker{i}", 2 + i) for i in range(workers)]
    elif schedule == "replicas":
        threads = [Thread("front", 0)] + [Thread(f"replica{i}", 1 + i) for i in range(replicas)]
    elif schedule == "inline2":
        threads = [Thread("replica0", 0), Thread("replica1", 0 if sigma < 1.0 else 1)]
        replicas = 2

    if cores is not None:
        # The threads' cores, given: threads on the same core share it.
        for thread, core in zip(threads, cores):
            thread.core = core
    if sigma_front is None:
        sigma_front = sigma

    # Each reader's stream of items.
    def walker_items(compile_all, own=None, share=1):
        items = []
        open_body = None
        for kind, which, ns in unit["items"]:
            if kind == "take":
                items.append(("take", which, windows[which]["pairs"]))
            elif kind == "file":
                items.append(("file", -1, ns))
            elif kind == "piece":
                body = unit["bodies"][which]
                if compile_all:
                    items.append(("work", which, ns))
                elif own is not None:
                    if open_body != which:
                        # With the front inline the first walker has the front's work: the free bodies are the second's.
                        owner = 0 if body["tied"] else (1 if schedule == "inline2" else which % share)
                        items.append(("own" if owner == own else "skip", which, body["record"] + (body["away"] if owner == own else 0.0)))
                else:
                    if open_body != which:
                        items.append(("pass", which, body["record"]))
                open_body = which
        return items

    tail = unit["tail"] + unit["finish"] + unit["write"]
    if schedule in ("one", "pipe"):
        readers = [reader(walker_items(True))]
        state["bodies_left"] = 0
    elif schedule in ("share2", "workers"):
        readers = [reader(walker_items(False))]
        tail += unit["merge"]
    elif schedule in ("replicas", "inline2"):
        readers = [reader(walker_items(False, own=i, share=replicas)) for i in range(replicas)]
        tail += unit["merge"]
        state["bodies_left"] = 0
    reader_of = {}
    if schedule == "one":
        reader_of["only"] = readers[0]
    elif schedule in ("replicas", "inline2"):
        for i in range(replicas):
            reader_of[f"replica{i}"] = readers[i]
    else:
        reader_of["walker"] = readers[0]
    state["tail_left"] = 1

    def front_task():
        j = state["front_next"]
        slowest = min(r["taken"] for r in readers)
        if j < count and j <= slowest + (ring - 1):
            state["front_next"] = j + 1

            def publish():
                state["published"] = j + 1
            return [f"front {j}", windows[j]["front"], publish]
        return None

    def body_task():
        if state["queue"]:
            _, index = heapq.heappop(state["queue"])

            def finished():
                state["bodies_left"] -= 1
            return [f"body {index}", unit["bodies"][index]["away"], finished]
        return None

    def reader_task(r, thread_name):
        while r["at"] < len(r["items"]):
            kind, which, ns = r["items"][r["at"]]
            if kind == "take":
                if schedule == "one":
                    # One thread: the front's work for the window is the reader's own.
                    r["at"] += 1
                    r["taken"] = which
                    return [f"window {which}", windows[which]["front"] + ns, lambda: None]
                if schedule == "inline2" and thread_name == "replica0":
                    # The first thread fills the window itself, when the ring has room for it, and publishes it.
                    if which > readers[1]["taken"] + (ring - 1):
                        return None
                    r["at"] += 1
                    r["taken"] = which

                    def publish(which=which):
                        state["published"] = which + 1
                    return [f"window {which}", windows[which]["front"] + ns, publish]
                if state["published"] <= which:
                    return None
                r["at"] += 1
                r["taken"] = which
                return [f"take {which}", ns, lambda: None]
            r["at"] += 1
            if kind == "pass":
                body = unit["bodies"][which]
                if body["tied"]:
                    def tied_done():
                        state["bodies_left"] -= 1
                    return [f"tied {which}", ns + body["away"], tied_done]

                def queue_it(which=which):
                    heapq.heappush(state["queue"], (which, which))
                return [f"pass {which}", ns, queue_it]
            if ns > 0.0:
                return [kind, ns, lambda: None]
        return None

    def reader_finished(r):
        return r["at"] >= len(r["items"])

    def next_task(thread):
        if thread.name == "front":
            task = front_task()
            if task is None and schedule in ("share2", "workers"):
                task = body_task()
            return task
        if thread.name.startswith("worker"):
            return body_task()
        r = reader_of[thread.name]
        task = reader_task(r, thread.name)
        if task is None and schedule in ("share2", "workers"):
            task = body_task()
        if task is None and all(reader_finished(x) for x in readers) and state["bodies_left"] == 0 and state["tail_left"] == 1 and thread.name in ("walker", "only", "replica0"):
            # Every thread's work is in: the merge, the set-aside bodies, the layout and the file, alone.
            if all(t.task is None for t in threads if t is not thread):
                state["tail_left"] = 0

                def end():
                    state["done"] = True
                return ["tail", tail, end]
        return task

    now = 0.0
    guard = 0
    while not state["done"]:
        guard += 1
        if guard > 5_000_000:
            raise RuntimeError("the schedule doesn't end")
        # Idle threads look for work.
        for thread in threads:
            if thread.task is None:
                task = next_task(thread)
                if task is not None:
                    thread.task = task
                    if thread.asleep:
                        thread.ready_at = now + wake
                        thread.asleep = False
                else:
                    thread.asleep = True
        running = [t for t in threads if t.task is not None]
        if not running:
            raise RuntimeError("every thread waits")
        active = [t for t in running if t.ready_at <= now]
        if not active:
            now = min(t.ready_at for t in running)
            continue

        # A core is slower while other cores work too (their caches, the memory, the kernel's page work): `cross`
        # gives a thread's speed by the number of cores at work, as whole compiles at once on that many measured it.
        at_work = len({t.core for t in active})
        among = cross_speed(cross, at_work)

        def speed(thread):
            shared = any(o is not thread and o.core == thread.core and o.task is not None and o.ready_at <= now for o in threads)
            if not shared:
                return among
            return among * (sigma_front if thread.task[0].startswith("front") else sigma)

        speeds = {t.name: speed(t) for t in active}
        step = min(t.task[1] / speeds[t.name] for t in active)
        pending = [t.ready_at - now for t in running if t.ready_at > now]
        if pending:
            step = min(step, min(pending))
        for t in active:
            t.task[1] -= step * speeds[t.name]
            t.busy += step
        now += step
        for t in active:
            if t.task[1] <= 1e-6:
                finish = t.task[2]
                t.task = None
                finish()
    return now, {t.name: t.busy for t in threads}


def report(unit, sigma, process, wake, label="", sigma_front=None):
    rows = []

    def row(name, schedule, s, **more):
        t, busy = simulate(unit, schedule, s, wake, sigma_front=sigma_front, **more)
        rows.append((name, t, busy))

    one, _ = simulate(unit, "one", 1.0, 0.0)
    rows.append(("one thread (the trace's own order)", one, {}))
    row("the pipe, one core's two threads", "pipe", sigma)
    row("the pipe, two cores", "pipe", 1.0)
    row("A. bodies on both threads, one core", "share2", sigma)
    row("A. bodies on both threads, two cores", "share2", 1.0)
    row("A. two cores' four threads (front, walk, 2 body threads)", "workers", sigma, workers=2, cores=[0, 1, 0, 1])
    for workers in (1, 2, 6):
        row(f"A. front, walk and {workers} body thread{'s' if workers > 1 else ''}, a core each: {workers + 2} cores", "workers", 1.0, workers=workers)
    row("A. eight cores' sixteen threads", "workers", sigma, workers=14, cores=list(range(8)) * 2)
    row("B. two walkers, the first with the front inline, one core", "inline2", sigma)
    row("B. two walkers, the first with the front inline, two cores", "inline2", 1.0)
    row("B. two cores' four threads (front, 3 walkers)", "replicas", sigma, replicas=3, cores=[0, 0, 1, 1])
    for replicas in (1, 2, 3, 7):
        row(f"B. front and {replicas} walker{'s' if replicas > 1 else ''}, a core each: {replicas + 1} cores", "replicas", 1.0, replicas=replicas)
    row("B. eight cores' sixteen threads", "replicas", sigma, replicas=15, cores=list(range(8)) * 2)
    print(f"{label} open {unit['open'] / 1e6:.3f} ms; outside the trace {process / 1e6:.3f} ms; sigma {sigma}{'' if sigma_front is None else f' (front {sigma_front})'}; wake {wake / 1e3:.1f} us")
    for name, t, busy in rows:
        print(f"  {name:64s} {(t + unit['open'] + process) / 1e6:7.3f} ms   busy: {', '.join(f'{thread} {ns / 1e6:.2f}' for thread, ns in list(busy.items())[:4])}")
    return rows


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("marks")
    parser.add_argument("keyed", nargs="?")
    parser.add_argument("--sigma", type=float, default=0.63)
    parser.add_argument("--process", type=float, default=0.0, help="ns of the whole process outside the trace (exec, the reservation, exit)")
    parser.add_argument("--wake", type=float, default=2000.0)
    parser.add_argument("--sigma-front", type=float, default=None, help="the front's speed beside a busy sibling, where it differs from the generator's")
    arguments = parser.parse_args()
    unit = load(arguments.marks, arguments.keyed)
    front = sum(w["front"] for w in unit["windows"])
    pairs = sum(w["pairs"] for w in unit["windows"])
    file_scope = sum(ns for kind, _, ns in unit["items"] if kind == "file")
    here = sum(b["here"] for b in unit["bodies"].values())
    away = sum(b["away"] for b in unit["bodies"].values())
    record = sum(b["record"] for b in unit["bodies"].values())
    tied = sum(b["here"] for b in unit["bodies"].values() if b["tied"])
    print(f"front {front / 1e6:.3f} ms in {len(unit['windows'])} windows; pairs {pairs / 1e6:.3f}; file scope {file_scope / 1e6:.3f}; bodies {here / 1e6:.3f} ({len(unit['bodies'])}), "
          f"away {away / 1e6:.3f}, tied to their place {tied / 1e6:.3f}; record {record / 1e6:.3f}; merge {unit['merge'] / 1e6:.3f}; "
          f"set-aside bodies {unit['tail'] / 1e6:.3f}; layout {unit['finish'] / 1e6:.3f}; write {unit['write'] / 1e6:.3f}")
    report(unit, arguments.sigma, arguments.process, arguments.wake, sigma_front=arguments.sigma_front)
