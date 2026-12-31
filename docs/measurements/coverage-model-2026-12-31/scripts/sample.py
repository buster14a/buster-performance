#!/usr/bin/env python3
"""sample.py ISSUES.json classes.tsv FROM TO: the issues FROM to TO of the 100 that PROTOCOL.md (B1) draws, with their class and text."""
import json
import random
import re
import sys

issues = {i["number"]: i for i in json.load(open(sys.argv[1]))}
classes = {int(l.split("\t")[0]): l.split("\t")[3] for l in open(sys.argv[2]).read().splitlines()[1:]}
drawn = random.Random(20261231).sample(sorted(issues), 100)
for number in drawn[int(sys.argv[3]):int(sys.argv[4])]:
    text = re.sub(r"(?s)## Classification.*?(?=\n## |\n\*\*|\Z)", "", issues[number]["body"] or "")
    text = re.sub(r"(?s)\n---\s*\n(Agent session|_Generated).*\Z", "", text)
    text = re.sub(r"https://github.com/\S+", "(link)", text)
    text = re.sub(r"\s+", " ", text).strip()
    print("#%d [%s] %s\n    %s\n" % (number, classes[number], issues[number]["title"], text[:760]))
