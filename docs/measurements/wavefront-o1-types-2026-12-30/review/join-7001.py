# join7001.py: resolves the conflicts of O1 (already joined with #7004) with #7001 in the tree at argv[1], whose files have diff3 markers. O1 is "ours".
import sys,re
R=sys.argv[1]+'/'; C='src/buster/compiler/'
def blocks(f):
    s=open(R+f).read(); return s,[(m.start(),m.end(),m[1],m[2],m[3]) for m in re.finditer(r'<<<<<<< [^\n]*\n(.*?)\|\|\|\|\|\|\| [^\n]*\n(.*?)=======\n(.*?)>>>>>>> [^\n]*\n',s,re.S)]
def res(f,fs):
    s,b=blocks(f); assert len(b)==len(fs),(f,len(b))
    for (a,e,o,_,t),g in reversed(list(zip(b,fs))): s=s[:a]+g(o,t)+s[e:]
    open(R+f,'w').write(s)
ours=lambda o,t:o
theirs=lambda o,t:t
def ed(f,*rs):
    s=open(R+f).read()
    for a,b in rs:
        assert s.count(a)==1,(f,s.count(a),a[:90]); s=s.replace(a,b)
    open(R+f,'w').write(s)
res(C+'engine.h',[theirs])
helper=lambda o,t:o[:o.index('// Restores the file')]+t
res(C+'lower.c',[helper,theirs,theirs])
res(C+'lower_constant.c',[theirs,theirs])
res(C+'opt/capture.c',[ours,lambda o,t:o.replace('hidden.no_room','hidden.rows.no_room'),ours])
# The notes about `const` objects go aside with their names' rows, from any mark on.
ed(C+'engine.h',
("    uint32_t name_mark;\n    uint32_t tag_mark;\n    bool no_room;\n","    uint32_t name_mark;\n    uint32_t tag_mark;\n    uint32_t consts;  // const_local_first\n    bool consts_wait; // const_locals_wait\n    bool no_room;\n"),
("    uint32_t const_local_first; // those before are of a function whose scopes are hidden (wf_hide_scopes)\n","    uint32_t const_local_first; // those before were there when rows went aside, and stay until these are back (wf_hide_rows_cold)\n    uint32_t const_local_level; // how many times rows are aside now\n"),
("    uint16_t undo;         // its entry in the undo log\n","    uint16_t undo;         // its entry in the undo log\n    uint16_t hidden;       // which const_local_level put that aside, or 0\n"))
ed(C+'lower.c',
("    eng->const_local_first = eng->const_local_count;\n    eng->const_locals_wait = false;\n    return was;\n}\n","    if (!was.no_room)\n    {\n        wf_hide_consts_cold(eng, &was, names);\n    }\n    return was;\n}\n"),
("// Puts the rows of the two undo logs from the marks NAMES and TAGS on aside,","""// Puts the notes about the `const` objects whose names have the rows from NAMES on aside, for WAS. Whoever reads meanwhile adds its own behind all of
// them. Those that can be seen are in the order of their rows, so the search ends at the first one before NAMES.
BUSTER_WF_COLD
static void wf_hide_consts_cold(WfEngine* eng, WfHiddenRows* was, uint32_t names)
{
    WfConstLocal* const locals = eng->constants->const_locals;
    was->consts = eng->const_local_first;
    was->consts_wait = eng->const_locals_wait;
    eng->const_local_first = eng->const_local_count;
    eng->const_local_level += 1u;
    for (uint32_t i = eng->const_local_count; i > 0u && (locals[i - 1u].hidden != 0u || locals[i - 1u].undo >= names); i -= 1u)
    {
        locals[i - 1u].hidden = locals[i - 1u].hidden != 0u ? locals[i - 1u].hidden : (uint16_t)eng->const_local_level;
    }
}

BUSTER_WF_COLD
static void wf_show_consts_cold(WfEngine* eng, WfHiddenRows was)
{
    WfConstLocal* const locals = eng->constants->const_locals;
    eng->const_local_count = eng->const_local_first;
    for (uint32_t i = eng->const_local_count; i > 0u && locals[i - 1u].hidden != 0u; i -= 1u)
    {
        locals[i - 1u].hidden = locals[i - 1u].hidden == eng->const_local_level ? 0u : locals[i - 1u].hidden;
    }
    eng->const_local_level -= 1u;
    eng->const_local_first = was.consts;
    eng->const_locals_wait = was.consts_wait;
}

// Puts the rows of the two undo logs from the marks NAMES and TAGS on aside,"""))
s=open(R+C+'lower.c').read()
a="    eng->undo_count = names + was.names;\n    eng->tag_undo_count = (uint16_t)(tags + was.tags);\n}\n"; assert s.count(a)==1
s=s.replace(a,"    eng->undo_count = names + was.names;\n    eng->tag_undo_count = (uint16_t)(tags + was.tags);\n    if (!was.no_room)\n    {\n        wf_show_consts_cold(eng, was);\n    }\n}\n"); open(R+C+'lower.c','w').write(s)
ed(C+'lower_constant.c',
("    for (uint32_t i = eng->const_local_first; i < eng->const_local_count; i += 1u)\n    {\n        if (locals[i].state == WF_CONST_LOCAL_WAITS && locals[i].tile == eng->tile)\n","    for (uint32_t i = 0u; i < eng->const_local_count; i += 1u)\n    {\n        if (locals[i].state == WF_CONST_LOCAL_WAITS && locals[i].hidden == 0u && locals[i].tile == eng->tile)\n"),
("    for (uint32_t i = eng->const_local_count; i > eng->const_local_first && number == 0u; i -= 1u)\n    {\n        number = locals[i - 1u].undo == undo ? i : 0u;\n","    for (uint32_t i = eng->const_local_count; i > 0u && number == 0u; i -= 1u)\n    {\n        number = locals[i - 1u].undo == undo && locals[i - 1u].hidden == 0u ? i : 0u;\n"))
ed(C+'unit.c',("    eng->const_local_first = 0u;\n","    eng->const_local_first = 0u;\n    eng->const_local_level = 0u;\n"))
