import os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
root='/home/user/sweep'; src=open(root+'/tools/wavefront/wf_bench_sweep.c').read()
M=[
 ("round not checked", "round == count / slots + 1 && ", ""),
 ("slot not checked", "slot == count % slots && ", ""),
 ("copy not checked", "copy == slot / 2 / (int)BUSTER_WFS_ARMS && ", "copy >= 0 && copy < copies && "),
 ("arm not checked", "strcmp(label, wfs_labels[arm]) == 0 && ", ""),
 ("state not checked", " && strcmp(state, self ? \"self\" : \"other\") == 0;", ";"),
 ("number of runs not checked", " && count == rounds * slots && ", " && "),
 ("stream error ignored", " && ferror(file) == 0;", ";"),
 ("receipt ignored", "complete = strcmp(line, receipt) == 0;", "complete = true;"),
 ("receipt anywhere", "complete = strcmp(line, receipt) == 0;", "complete = complete || strcmp(line, receipt) == 0;"),
 ("unreadable runs skipped", "count += 1;\n        }\n    }", "count += expected;\n expected = true;\n        }\n    }"),
 ("a file that exists is a finished cell", "cell.left = wanted && !wfs_ratio(directory, settings, cell).read;", "cell.left = wanted && access(wfb_text(\"%s/raw/%s.raw\", directory, wfs_name(settings, cell)), F_OK) != 0;"),
 ("receipt without the sweep", "\"complete sweep=%s cell=%s copies=%d rounds=%d\", settings->identity,", "\"complete cell=%s copies=%d rounds=%d\","),
 ("directory by head alone", "wfs_plain(owner), settings->identity);", "wfs_plain(owner), settings->head);"),
 ("retest without more copies", "return cell.again ? BUSTER_WFS_COPIES_AGAIN : BUSTER_WFS_COPIES;", "return BUSTER_WFS_COPIES + 0 * cell.again;"),
 ("no retest", "!next.left && i < 2u * count;", "!next.left && i < count;"),
 ("the first two arms alone", "(sums[1] + sums[2]) / (sums[0] + sums[3])", "sums[1] / sums[0]"),
 ("the last pad left out", "const uint32_t count = BUSTER_WFS_PADS * settings->corpus_count;", "const uint32_t count = (BUSTER_WFS_PADS - 1u) * settings->corpus_count;"),
 ("the limit at 2%", "#define BUSTER_WFS_LIMIT 1.01", "#define BUSTER_WFS_LIMIT 1.02"),
]
def run(k):
    name,a,b=M[k]
    if src.count(a)!=1: return f"NOT APPLIED ({src.count(a)}): {name}"
    d=f'm{k}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    for f in os.listdir(root+'/tools/wavefront'):
        if f.startswith('wf_bench') : shutil.copy(root+'/tools/wavefront/'+f,d)
    open(d+'/wf_bench_sweep.c','w').write(src.replace(a,b))
    c=subprocess.run(['clang','-O1','-Wno-everything',d+'/wf_bench.c','-I'+root+'/tools/wavefront','-o',d+'/x','-lm'],capture_output=True,text=True)
    if c.returncode: return f"NO BUILD: {name}: {c.stderr[:200]}"
    r=subprocess.run([d+'/x','--self-test'],capture_output=True,text=True)
    why=[l for l in r.stderr.split('\n') if '--sweep' in l][:1]
    return ("caught  " if r.returncode and '--sweep FAIL' in r.stdout else "MISSED  ")+name+(": "+why[0].split('FAIL: ')[1] if why else '')
with ThreadPoolExecutor(4) as e:
    for l in e.map(run,range(len(M))): print(l)
