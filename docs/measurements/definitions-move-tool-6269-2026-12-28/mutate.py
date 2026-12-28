import subprocess,os,sys,concurrent.futures as F,tempfile
S=open('src/buster/tools/ci/restructure.c').read(); CC=sys.argv[1]
M=[
("a lost static of a function is fine","const Text text = piece_text(code, piece, piece_is_bare(&place, piece), NULL);","const Text text = piece_text(code, piece, true, NULL);"),
("a declared function may keep its static","const Text text = piece_text(code, piece, piece_is_bare(&place, piece), NULL);","const Text text = piece_text(code, piece, place.header.length != 0u || cuts->is_old == false, NULL);"),
("static goes in every line","const bool in_head = bare && i <= head;","const bool in_head = bare;"),
("an #include of <tests/...> stays",' || slice_starts(bracket, slice_of("tests/"))',''),
("known files are named again","else if (pairs_find(&left->homeless, path) == NULL)","else"),
("a static stays",'static const char* const restructure_static[] = { "static", "BUSTER_MAYBE_UNUSED" };','static const char* const restructure_static[] = { "stat1c", "BUSTER_MAYBE_UNUSED" };'),
("no declaration is made","const bool declares = bare && piece_defines(&piece) && pairs_find(&declared, piece.name) == NULL;","const bool declares = false;"),
("a comment is lost","output_lines(output, code, lead, piece->first);\n    output->behind","output_lines(output, code, piece->first, piece->first);\n    output->behind"),
("words don't count in a merge","pairs_differ(&learned->lines, &dropped) + words_differ(&learned->words, &words)","pairs_differ(&learned->lines, &dropped)"),
("dropped lines don't count in a merge","pairs_differ(&learned->lines, &dropped) + words_differ(&learned->words, &words)","words_differ(&learned->words, &words)"),
("a staged list is in force","return there && !names->staged;","return there;"),
("check looks at a staged list","!names->staged && i < names->section_count","i < names->section_count"),
("check sees declarations as definitions","const bool left = gives_definition(piece->gives) &&","const bool left = true &&"),
("account: no texts",'wrong += lists_differ(names, &old_texts, &new_texts, &tops, &(Pairs){ 0 }, "text", "the text of");',''),
("account: no places",'wrong += lists_differ(names, &old_items, &new_items, &tops, &shown, slice_text(build), "in its place,");','(void)tops; (void)shown;'),
("account: no owners","wrong += owners_missing(names, &new_rows, &builds, &shared);",""),
("account: a declaration is a definition","return gives == GIVES_BODY || gives == GIVES_TYPE ||","return gives == GIVES_BODY || gives == GIVES_PROTOTYPE || gives == GIVES_EXTERN || gives == GIVES_TYPE ||"),
("the first branch of an open #if again","new->order >= code->branches[kept].order ? i : level","new->order == code->branches[kept].order ? i : level"),
("a later value of a condition","levels[depth - 1u].taken = levels[depth - 1u].taken || live;","levels[depth - 1u].taken = live;"),
("an unknown condition is false","truth = (Truth){ .number = value != NULL && value->is_defined ? value->number : 0, .known = value != NULL };","truth = (Truth){ .number = value != NULL && value->is_defined ? value->number : 0, .known = true };"),
("quotes in a comment count","else if (c == '/' && pair && (line.bytes[at + 1u] == '/' ||","else if (c == '/' && pair && (line.bytes[at + 1u] == '%' ||"),
("a second definition on a line goes unseen","at + 1u == tokens->count ? gives : GIVES_UNKNOWN;","at + 1u <= tokens->count ? gives : GIVES_UNKNOWN;"),
("the state goes with the rest","(object && place->state.length != 0u ? place->state : place->home)","(object ? place->home : place->home)"),
("users keep the old #include","const bool other = section != NULL &&","const bool other = section == NULL && section != NULL &&"),
("a sample is changed","is_source(path) && !is_sample(path) && section_of","is_source(path) && section_of"),
("a helper without a place is dropped","            wrong += 1u;\n        }\n        else\n        {\n            const Slice key","        }\n        else\n        {\n            const Slice key"),
("the owner may be anywhere","if (owners != 1u)","if (owners == 0u)"),
("a second run moves again","if (there != 0u && there == made)","if (there != 0u && there != made)"),
("the cut needn't agree",'wrong += cuts_agree(names, &old_cuts, &old_rows, &(Pairs){ 0 }, "before") + cuts_agree(names, &new_cuts, &new_rows, &tops, "after");',''),
]
def run(m):
    n,a,b=m
    if S.count(a)!=1: return n,'NOT PLANTED %d'%S.count(a)
    d=tempfile.mkdtemp(); open(d+'/r.c','w').write(S.replace(a,b))
    c=subprocess.run([CC,'-std=c17','-O1','-w','-o',d+'/r',d+'/r.c'],capture_output=True)
    if c.returncode: return n,'no build: '+c.stderr.decode()[:200]
    r=subprocess.run([d+'/r','--self-test'],capture_output=True,env={**os.environ,'TMPDIR':d}); subprocess.run(['rm','-rf',d])
    return n,'found' if r.returncode else 'MISSED'
M=[m for m in M if len(sys.argv)<3 or any(w in m[0] for w in sys.argv[2:])]
with F.ThreadPoolExecutor(4) as e:
    for n,x in e.map(run,M): print('%-48s %s'%(n,x))
