# forms.py INSTRUCTIONS.XML OUT.json: the measured Zen 4 and Zen 5 costs of each instruction form (uops.info).
import sys, json, xml.etree.ElementTree as ET
d = {}
for ev, el in ET.iterparse(sys.argv[1]):
    if el.tag != 'instruction': continue
    r = {}
    for a in el.findall('architecture'):
        if a.get('name') not in ('ZEN4', 'ZEN5'): continue
        for m in a.findall('measurement'):
            lat = [int(l.get('cycles') or l.get('max_cycles') or 0) for l in m.findall('latency')]
            r[a.get('name')] = [float(m.get('TP_loop') or m.get('TP_unrolled') or 0), int(m.get('uops') or 1), m.get('ports') or '', max(lat or [0])]
    if len(r) == 2: d[el.get('string')] = r
    el.clear()
json.dump(d, open(sys.argv[2], 'w')); print(len(d), 'forms')
