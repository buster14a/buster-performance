#!/usr/bin/env python3
"""buster#6135, X0.5: what kind of work each of X0.3's pauses interrupts, and with what.

usage: turns.py UNIT FACTS [UNIT FACTS ...]   (requests/facts.sh's graphs)

It runs requests/simulate.py's order of work again and counts each pause by the code that is running and the code that is
asked for: the reader (declarations, classes written out, bodies written out), copying (template instances from the template
tape: classes, bodies, and substitutions), and evaluation (constants and constraints)."""
import collections
import importlib.util
import os
import sys

here = os.path.dirname(os.path.abspath(__file__))
argv, sys.argv = sys.argv, ["simulate.py"]
source = open(os.path.join(here, "../requests/simulate.py")).read()
source = source[:source.rindex("\nmain()")]
simulate = {}
exec(compile(source, "simulate.py", "exec"), simulate)
Graph, Run, needed = simulate["Graph"], simulate["Run"], simulate["needed"]

GROUPS = ("reader", "copying", "evaluation", "tables")


def group(g, i):
    kind = g.kind[i]
    if kind in "VK":
        return "evaluation"
    if kind == "O":
        return "tables"
    return "copying" if kind == "S" or (kind in "CBT" and g.made.get(i)) else "reader"


class Turns(Run):
    def __init__(self, graph):
        super().__init__(graph)
        self.turns = collections.Counter()

    def ask(self, first):
        g = self.g
        if self.state.get(first) == 2:
            return
        self.state[first] = 1
        stack = [(first, iter(g.needs.get(first, ())))]
        while stack:
            at, needs = stack[-1]
            for to, rule in needs:
                if self.state.get(to, 0) == 0:
                    self.turns[group(g, at), group(g, to)] += 1
                    self.pauses[g.kind[to]] += 1
                    self.state[to] = 1
                    stack.append((to, iter(g.needs.get(to, ()))))
                    break
            else:
                self.state[at] = 2
                stack.pop()


def main():
    print("unit\trun\tpauses\t" + "\t".join(f"{a}_to_{b}" for a in GROUPS[:3] for b in GROUPS))
    for unit, facts in zip(argv[1::2], argv[2::2]):
        g = Graph(facts)
        checked = Turns(g)
        for _, i, _ in sorted(g.declared, key=lambda d: d[0]):
            checked.ask(i)
        needed(g, checked, g.roots)
        needed(g, checked, sorted(set(g.bodies)), templates_only=True)
        unchecked = Turns(g)
        needed(g, unchecked, g.roots)
        for name, run in (("checked", checked), ("unchecked", unchecked)):
            print(f"{unit}\t{name}\t{sum(run.pauses.values())}\t" + "\t".join(str(run.turns[a, b]) for a in GROUPS[:3] for b in GROUPS))


main()
