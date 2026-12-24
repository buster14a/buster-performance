import shutil,sys,os
src='/home/user/buster/src'; out=sys.argv[1]
F='buster/compiler/foreign.c'; D='buster/compiler/buster_ld_daemon.c'
M={'parent':(F,"            while (at < length && pattern[at] != '/')\n            {\n                at += 1;\n            }\n        }\n    }\n}","            at = length;\n        }\n    }\n}"),
'input':(D,"(uint64_t)st.st_size == in->size && daemon_times_hold(in->times, &st)","(uint64_t)st.st_size == in->size && daemon_same_times(in->times, foreign_file_times(&st, INT64_MAX))"),
'cache':(D,"(!found->times.young || daemon_file_cache_linking(cache, found))","true"),
'output':(D,"            entry->out_ino = 0;","            BUSTER_UNUSED(entry);"),
'small':(D,"#define BUSTER_LD_FILE_CACHE_BYTES (2ull << 30)","#define BUSTER_LD_FILE_CACHE_BYTES (8ull << 10)")}
for n,(f,a,b) in M.items():
    d=os.path.join(out,n); shutil.rmtree(d,ignore_errors=True); shutil.copytree(src,d+'/src'); p=d+'/src/'+f; s=open(p).read(); assert s.count(a)==1,(n,s.count(a)); open(p,'w').write(s.replace(a,b))
