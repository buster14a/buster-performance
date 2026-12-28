# Part of the trial that README.md describes. run.sh calls it. A trial script, not a tool.
# Three faults in the current directory, a tree after split.py: a body becomes a prototype, a statement goes in a function that only
# sanitizer builds have, a variable becomes extern. Names, files and lines stay.
p="src/buster/arena.c"; t=open(p).read(); i=t.index("\nvoid arena_release(Arena* arena)\n{")+1; j=t.index("\n}\n",i)+2; body=t[i:j]; t=t[:i]+"void arena_release(Arena* arena);"+"\n"*body.count("\n")+t[j:]
k=t.index("arena_test_reservation_allowed(uint64_t"); k=t.index("{",k); e=t.index("\n",t.index(";",k)); t=t[:k+1]+"\n    // gone\n    "+t[e:].lstrip("\n"); open(p,"w").write(t)
p="src/buster/arena_state.c"; t=open(p).read(); assert t.count("\n_Thread_local uint64_t arena_small_floor;")==1; open(p,"w").write(t.replace("\n_Thread_local uint64_t arena_small_floor;","\nextern _Thread_local uint64_t arena_small_floor;"))
