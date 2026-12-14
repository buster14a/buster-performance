# Writes drawn.yml's fuzz steps (draw-1's, anchors resolved) as one script per step, with their env and if, in order.
import sys, yaml, os, json
workflow, out = sys.argv[1], sys.argv[2]
steps = yaml.safe_load(open(workflow))['jobs']['draw-1']['steps']
index = []
for i, step in enumerate(steps):
    gate = str(step.get('if', ''))
    if "inputs.row == 'fuzz'" not in gate or 'run' not in step and 'uses' not in step:
        continue
    name = f'{i:02d}'
    if 'run' in step:
        open(os.path.join(out, name + '.sh'), 'w').write(step['run'])
    index.append({'file': name, 'name': step['name'], 'id': step.get('id', ''), 'if': gate, 'env': step.get('env', {}), 'uses': step.get('uses', ''), 'with': step.get('with', {})})
json.dump(index, open(os.path.join(out, 'index.json'), 'w'), indent=1)
for s in index:
    print(s['file'], s['name'], '|', 'uses' if s['uses'] else 'run', '|', s['env'])
