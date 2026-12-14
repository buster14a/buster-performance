#!/usr/bin/env python3
"""events.py: the bodies study's event traces (c_tape_study_early.h's study_dump) read and summed.

A trace is a header of eight 64-bit words (magic, events, ns at start, ns at end, the TSC at the end, whether the
counter was read, tokens skipped, tokens recorded) and then the events, 48 bytes each: TSC, counter, the unit's token
index, kind, and five numbers. Between two events the time and the counter's count belong to what the generator was
doing: the front (inside a refill), the window's pairs, a body, a skip, file scope, the unit's end.

    events.py summary TRACE...          one line a trace: each part's counter total and wall time
    events.py bodies TRACE              a line a body
    events.py windows TRACE             a line a refill
    events.py median OUT.json TRACE...  the traces of one unit and mode joined: each part's and each body's median
"""
import json
import os
import statistics
import struct
import sys

KINDS = ["", "start", "opened", "refill_begin", "refill_end", "pairs_end", "body_begin", "body_end", "skip_begin", "skip_end",
         "flush_begin", "flush_end", "eof", "deferred_end", "finish_end", "write_end", "merge_begin", "merge_end", "merge_text_end", "merge_strings_end"]
MAGIC = 0x3359445554530A0A


def read(path):
    data = open(path, "rb").read()
    header = struct.unpack_from("<8Q", data, 0)
    assert header[0] == MAGIC, path
    count = header[1]
    events = [struct.unpack_from("<QQQ6I", data, 64 + 48 * i) for i in range(count)]
    return {"count": count, "ns": header[3] - header[2], "tsc_end": header[4], "counter": header[5] != 0, "skipped": header[6], "recorded": header[7]}, events


def walk(header, events):
    """Each part's totals, each body and each refill. Times are in TSC ticks until `scale` makes them ns."""
    parts = {}
    bodies = []
    windows = []
    skips = []
    stack = ["open"]
    open_bodies = []
    open_skips = []
    window = None
    merge = None
    counts = {}
    first_tsc = events[0][0]
    last_tsc = events[-1][0]
    # ns a TSC tick. The header's clock covers study_open to study_dump and its TSC reading comes after the trace's
    # file is created, which took milliseconds on a busy disk: so the machine's own rate where it is given
    # (STUDY_TSC_MHZ; the 9700X's is 3794.63, half its BogoMIPS), else the clock over the events' own span.
    if os.environ.get("STUDY_TSC_MHZ"):
        scale = 1000.0 / float(os.environ["STUDY_TSC_MHZ"])
    else:
        scale = header["ns"] / (last_tsc - first_tsc) if last_tsc > first_tsc else 0.0
    previous = events[0]

    def add(part, tsc, pmc):
        entry = parts.setdefault(part, [0, 0])
        entry[0] += tsc
        entry[1] += pmc

    timeline = []
    for event in events[1:]:
        tsc, pmc, token, kind, a, b, c, d, e = event
        d_tsc = tsc - previous[0]
        d_pmc = pmc - previous[1]
        top = stack[-1]
        add(top, d_tsc, d_pmc)
        # The pieces in order: [part, which body or window (or -1), ticks, count].
        which = open_bodies[-1]["index"] if top == "body" and open_bodies else len(windows) if top in ("front", "pairs") else open_skips[-1]["index"] if top == "skip" and open_skips else -1
        if timeline and timeline[-1][0] == top and timeline[-1][1] == which:
            timeline[-1][2] += d_tsc
            timeline[-1][3] += d_pmc
        else:
            timeline.append([top, which, d_tsc, d_pmc])
        if top == "body" and open_bodies:
            open_bodies[-1]["tsc"] += d_tsc
            open_bodies[-1]["pmc"] += d_pmc
        elif top in ("front", "pairs") and open_bodies:
            open_bodies[-1]["nested_tsc"] += d_tsc
            open_bodies[-1]["nested_pmc"] += d_pmc
        elif top == "skip" and open_skips:
            open_skips[-1]["tsc"] += d_tsc
            open_skips[-1]["pmc"] += d_pmc
        if top == "front" and window is not None:
            window["front_tsc"] += d_tsc
            window["front_pmc"] += d_pmc
        elif top == "pairs" and window is not None:
            window["pairs_tsc"] += d_tsc
            window["pairs_pmc"] += d_pmc
        elif top.startswith("merge") and merge is not None:
            merge["tsc"] += d_tsc
            merge["pmc"] += d_pmc
        name = KINDS[kind]
        if name == "opened":
            stack = ["file"]
        elif name == "refill_begin":
            window = {"token": token, "kept": a, "front_tsc": 0, "front_pmc": 0, "pairs_tsc": 0, "pairs_pmc": 0, "tokens": 0, "at_tsc": previous[0] - first_tsc,
                      "inside": stack[-1]}
            stack.append("front")
        elif name == "refill_end":
            window["tokens"] = a
            stack[-1] = "pairs"
        elif name == "pairs_end":
            stack.pop()
            windows.append(window)
            window = None
        elif name == "body_begin":
            open_bodies.append({"index": a, "sym": b, "token": token, "tsc": 0, "pmc": 0, "nested_tsc": 0, "nested_pmc": 0, "begin_tsc": tsc - first_tsc,
                                "late": stack[-1] in ("flush", "tail")})
            stack.append("body")
        elif name == "body_end":
            body = open_bodies.pop()
            body.update({"tokens": token - body["token"], "text_end": a, "relocs_end": b, "fixups_end": c, "syms_end": d, "strings_end": e})
            bodies.append(body)
            stack.pop()
        elif name == "skip_begin":
            open_skips.append({"index": a, "sym": b, "token": token, "tsc": 0, "pmc": 0})
            stack.append("skip")
        elif name == "skip_end":
            skip = open_skips.pop()
            skip.update({"tokens": a, "in_place": b})
            skips.append(skip)
            stack.pop()
        elif name == "flush_begin":
            stack.append("flush")
        elif name == "flush_end":
            stack.pop()
        elif name == "eof":
            counts["bodies"] = a
            counts["tokens"] = token
            stack = ["tail"]
        elif name == "deferred_end":
            stack = ["finish"]
        elif name == "merge_begin":
            merge = {"tsc": 0, "pmc": 0, "in_place_bodies": a, "in_place_tokens": b, "call_fixups": c, "strings": d}
            stack.append("merge")
        elif name == "merge_text_end":
            stack[-1] = "merge_strings"
        elif name == "merge_strings_end":
            stack[-1] = "merge_symbols"
        elif name == "merge_end":
            merge.update({"moved_functions": a, "moved_symbols": b, "string_relocs": c, "fixups": d, "string_bytes": e})
            stack.pop()
        elif name == "finish_end":
            counts.update({"symbols": a, "text_relocs": b, "fixups": c, "functions": d, "string_bytes": e})
            stack = ["write"]
        previous = event
    total = [last_tsc - first_tsc, events[-1][1] - events[0][1]]
    return {"parts": parts, "bodies": bodies, "windows": windows, "skips": skips, "merge": merge, "counts": counts, "total": total, "scale": scale, "timeline": timeline,
            "ns": header["ns"], "counter": header["counter"], "skipped": header["skipped"], "recorded": header["recorded"], "events": header["count"]}


ORDER = ["open", "front", "pairs", "file", "body", "skip", "flush", "tail", "finish", "merge", "merge_strings", "merge_symbols", "write"]


def summary(paths):
    print("trace\tevents\tns\ttotal\t" + "\t".join(ORDER) + "\t(counter)\t" + "\t".join(part + "_ns" for part in ORDER))
    for path in paths:
        header, events = read(path)
        result = walk(header, events)
        parts = result["parts"]
        counter = [parts.get(part, [0, 0])[1] for part in ORDER]
        wall = [round(parts.get(part, [0, 0])[0] * result["scale"]) for part in ORDER]
        print(f"{path.split('/')[-1]}\t{result['events']}\t{result['ns']}\t{result['total'][1]}\t" + "\t".join(map(str, counter)) + "\t\t" + "\t".join(map(str, wall)))


def bodies(path):
    header, events = read(path)
    result = walk(header, events)
    print("index\tsym\ttoken\ttokens\tcounter\tns\tnested_counter\tlate\ttext_end")
    for body in result["bodies"]:
        print(f"{body['index']}\t{body['sym']}\t{body['token']}\t{body['tokens']}\t{body['pmc']}\t{round(body['tsc'] * result['scale'])}\t{body['nested_pmc']}\t{int(body['late'])}\t{body['text_end']}")


def windows(path):
    header, events = read(path)
    result = walk(header, events)
    print("token\tkept\ttokens\tfront_counter\tfront_ns\tpairs_counter\tpairs_ns\tat_ns\tinside")
    for window in result["windows"]:
        print(f"{window['token']}\t{window['kept']}\t{window['tokens']}\t{window['front_pmc']}\t{round(window['front_tsc'] * result['scale'])}\t{window['pairs_pmc']}\t"
              f"{round(window['pairs_tsc'] * result['scale'])}\t{round(window['at_tsc'] * result['scale'])}\t{window['inside']}")


def median(out, paths):
    """The traces of one unit in one mode joined: the median of each part, each body, each refill and each skip."""
    results = [walk(*read(path)) for path in paths]
    first = results[0]
    joined = {"traces": len(results), "counts": first["counts"], "events": first["events"], "skipped": first["skipped"], "recorded": first["recorded"]}
    joined["ns"] = statistics.median(result["ns"] for result in results)
    joined["total_counter"] = statistics.median(result["total"][1] for result in results)
    joined["parts_counter"] = {part: statistics.median(result["parts"].get(part, [0, 0])[1] for result in results) for part in ORDER}
    joined["parts_ns"] = {part: statistics.median(result["parts"].get(part, [0, 0])[0] * result["scale"] for result in results) for part in ORDER}
    count = len(first["bodies"])
    assert all(len(result["bodies"]) == count for result in results)
    by_index = [sorted(result["bodies"], key=lambda body: body["index"]) for result in results]
    joined["bodies"] = [{"index": by_index[0][i]["index"], "token": by_index[0][i]["token"], "tokens": by_index[0][i]["tokens"], "late": by_index[0][i]["late"],
                         "counter": statistics.median(bodies_[i]["pmc"] for bodies_ in by_index),
                         "ns": statistics.median(bodies_[i]["tsc"] * result["scale"] for bodies_, result in zip(by_index, results))}
                        for i in range(count)]
    count = len(first["windows"])
    if all(len(result["windows"]) == count for result in results):
        joined["windows"] = [{"token": first["windows"][i]["token"], "kept": first["windows"][i]["kept"], "tokens": first["windows"][i]["tokens"], "inside": first["windows"][i]["inside"],
                              "front_counter": statistics.median(result["windows"][i]["front_pmc"] for result in results),
                              "front_ns": statistics.median(result["windows"][i]["front_tsc"] * result["scale"] for result in results),
                              "pairs_counter": statistics.median(result["windows"][i]["pairs_pmc"] for result in results),
                              "pairs_ns": statistics.median(result["windows"][i]["pairs_tsc"] * result["scale"] for result in results)}
                             for i in range(count)]
    count = len(first["skips"])
    if all(len(result["skips"]) == count for result in results):
        joined["skips"] = [{"index": first["skips"][i]["index"], "token": first["skips"][i]["token"], "tokens": first["skips"][i]["tokens"], "in_place": first["skips"][i].get("in_place", 0),
                            "counter": statistics.median(result["skips"][i]["pmc"] for result in results),
                            "ns": statistics.median(result["skips"][i]["tsc"] * result["scale"] for result in results)}
                           for i in range(count)]
    if all(len(result["timeline"]) == len(first["timeline"]) and all(a[:2] == b[:2] for a, b in zip(result["timeline"], first["timeline"])) for result in results):
        joined["timeline"] = [[piece[0], piece[1], statistics.median(result["timeline"][i][2] * result["scale"] for result in results),
                               statistics.median(result["timeline"][i][3] for result in results)] for i, piece in enumerate(first["timeline"])]
    if first["merge"] is not None:
        joined["merge"] = dict(first["merge"])
        joined["merge"]["counter"] = statistics.median(result["merge"]["pmc"] for result in results)
        joined["merge"]["ns"] = statistics.median(result["merge"]["tsc"] * result["scale"] for result in results)
        del joined["merge"]["tsc"], joined["merge"]["pmc"]
    json.dump(joined, open(out, "w"))
    parts = joined["parts_counter"]
    total = joined["total_counter"] or 1
    print(f"{out}: {len(results)} traces, {joined['ns'] / 1e6:.3f} ms, counter {total:.0f}: " + ", ".join(f"{part} {parts[part] / total * 100:.1f}%" for part in ORDER if parts[part]))


if __name__ == "__main__":
    command = sys.argv[1]
    if command == "summary":
        summary(sys.argv[2:])
    elif command == "bodies":
        bodies(sys.argv[2])
    elif command == "windows":
        windows(sys.argv[2])
    elif command == "median":
        median(sys.argv[2], sys.argv[3:])
