import json, os, subprocess, sys, time
sys.path.insert(0, '.')
from groups import G
filed = json.load(open('filed.json')) if os.path.exists('filed.json') else {}
limit = int(sys.argv[1]) if len(sys.argv) > 1 else 999
done = 0
for n, g in enumerate(G, 1):
    if g['key'] in filed: continue
    if done >= limit: break
    path = f"issues/{n:02d}-{g['key']}.md"
    r = subprocess.run(['gh', 'api', 'repos/buster14a/buster/issues', '-f', 'title=' + g['title'], '-F', 'body=@' + path, '--jq', '.number'], capture_output=True, text=True)
    if r.returncode != 0:
        print('FAILED', g['key'], r.stderr[:300]); break
    num = int(r.stdout.strip())
    filed[g['key']] = num
    json.dump(filed, open('filed.json', 'w'), indent=1)
    back = subprocess.run(['gh', 'api', f'repos/buster14a/buster/issues/{num}', '--jq', '.body'], capture_output=True, text=True).stdout
    want = open(path).read()
    import re
    norm = lambda t: re.sub(r'\n{2,}', '\n\n', t.replace('\r\n', '\n')).strip()
    same = norm(back) == norm(want)
    print(num, g['key'], 'readback', 'same' if same else 'DIFFERS')
    if not same:
        open(f'back-{num}.md', 'w').write(back)
    done += 1
    time.sleep(4)
