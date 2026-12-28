import subprocess,os,tempfile,concurrent.futures as F
S=open('src/buster/tools/ci/module-tests.c').read(); CC='clang'
M=[
("later modules are linked too","modules_ordered(table, test->module, file->module))","true)"),
("one set of flags","for (uint32_t set = 0u; set < table->alone_count; set += 1u)","for (uint32_t set = 0u; set < 1u; set += 1u)"),
("the other form is never built","if (form != 0u)\n    {\n        plan_module","if (false)\n    {\n        plan_module"),
("no warning is an error",'"-Werror", ',''),
("prototypes needn't be there",'"-Wmissing-prototypes", ',''),
("a module without a test is fine","if (area && code && !tested)","if (false && area && code && !tested)"),
("another form counts as the test","&& table->tests[t].flags[0] == NULL);",");"),
("the command's flags go nowhere","    job_words(job, plan->flags);\n    job_words(job, (char*[]){ \"-c\"","    job_words(job, (char*[]){ \"-c\""),
("a sanitizer has both forms","sanitized = sanitized || strncmp","sanitized = false && strncmp"),
("a missing test passes","const bool complete = plan_complete(&table);","const bool complete = plan_complete(&table) || true;"),
("no test line is fine","if (table.test_count == 0u || table.alone_count == 0u)","if (false)"),
("an unknown module is fine",'            if (module == BUSTER_MODULES_NONE)\n            {\n                modules_die("%s has no test of a module','            if (false)\n            {\n                modules_die("%s has no test of a module'),
]
def run(m):
    n,a,b=m
    if S.count(a)!=1: return n,'NOT PLANTED %d'%S.count(a)
    d=tempfile.mkdtemp(dir='build'); f='src/buster/tools/ci/mt-%s.c'%os.path.basename(d); open(f,'w').write(S.replace(a,b))
    c=subprocess.run([CC,'-std=c17','-O1','-w','-o',d+'/t',f],capture_output=True); os.remove(f)
    if c.returncode: return n,'no build '+c.stderr.decode()[:200]
    os.mkdir(d+'/o'); r=subprocess.run(['timeout','40',d+'/t','--self-test',d+'/o'],capture_output=True,text=True); subprocess.run(['rm','-rf',d])
    return n,('found' if r.returncode else 'MISSED')
with F.ThreadPoolExecutor(2) as e:
    for n,x in e.map(run,M): print('%-46s %s'%(n,x))
