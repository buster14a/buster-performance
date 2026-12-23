#!/usr/bin/env python3
"""buster#6135, X0.5: the text that has to be read, with the default check and with --unchecked.

usage: needed.py UNIT FACTS [UNIT FACTS ...]   (requests/facts.sh's graphs, with their W rows)

It runs requests/simulate.py's order of work and adds up, once each, the tokens of what is reached: declarations and classes
without the function bodies in them, the definitions of templates whose bodies are instantiated, and plain bodies."""
import os
import sys

here = os.path.dirname(os.path.abspath(__file__))
argv, sys.argv = sys.argv, ["simulate.py"]
source = open(os.path.join(here, "../requests/simulate.py")).read()
simulate = {}
exec(compile(source[:source.rindex("\nmain()")], "simulate.py", "exec"), simulate)
Graph, Run, needed = simulate["Graph"], simulate["Run"], simulate["needed"]


def union(ranges):
    marks = set()
    for a, b in ranges:
        marks.update(range(a, b + 1))
    return marks


def main():
    print("unit\trun\tdeclaration_tokens\ttemplate_body_tokens\tplain_body_tokens\tclass_instances\tbody_instances\tinstance_body_tokens\tdeclarations\tclasses\tsubstitutions\tconstants\tconstraints")
    for unit, facts in zip(argv[1::2], argv[2::2]):
        g = Graph(facts)
        place = {}
        for line in open(facts, errors="replace"):
            if line.startswith("W "):
                _, i, a, b = line.split()
                place[int(i)] = (int(a), int(b))
        checked = Run(g)
        for _, i, _ in sorted(g.declared, key=lambda d: d[0]):
            checked.ask(i)
        needed(g, checked, g.roots)
        needed(g, checked, sorted(set(g.bodies)), templates_only=True)
        unchecked = Run(g)
        needed(g, unchecked, g.roots)
        # Functions' bodies, wherever they stand. An initializer is part of its declaration.
        kinds = {}
        for i, k in g.kind.items():
            kinds.setdefault(k, []).append(i)
        for name, run in (("checked", checked), ("unchecked", unchecked)):
            done = {k: set(run.done(k)) for k in "TCBVSK"}
            all_bodies = union(place[i] for i in kinds["B"] if i in place)
            texts = union(place[i] for k in "TCSVK" for i in done[k] if i in place) - all_bodies
            patterns = union(place[i] for i in done["B"] if i in place and g.made[i])
            plain = union(place[i] for i in done["B"] if i in place and not g.made[i]) - patterns
            made = [i for i in done["B"] if g.made[i]]
            print("\t".join(map(str, (unit, name, len(texts), len(patterns), len(plain), sum(1 for i in done["C"] if g.made[i]), len(made), sum(g.tokens[i] for i in made), len(done["T"]), len(done["C"]),
                                      len(done["S"]), len(done["V"]), len(done["K"])))))


main()
