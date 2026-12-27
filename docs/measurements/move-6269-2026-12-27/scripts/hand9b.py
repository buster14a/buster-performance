# /bench: a pull request from before the move is refused by name. Its changed files have names that the selection doesn't know, so it would find nothing to
# measure, or the wrong benchmark
R='/home/user/wt-mod2/'
def edit(p,subs):
    t=open(R+p).read()
    for a,b in subs:
        c=t.count(a)
        if c!=1: raise SystemExit('%s: %d of %r'%(p,c,a[:160]))
        t=t.replace(a,b)
    open(R+p,'w').write(t)
edit('src/buster/tools/ci/bench-request-worker.c',[
('''                free(epoch);
                proceed = false;
            }
            else
            {
                char* head = kv(facts_path, "head");
''','''                free(epoch);
                proceed = false;
            }
            else if (is_before_move(facts_path))
            {
                char rejected_path[4096];
                char result[4096];
                format_text(rejected_path, sizeof(rejected_path), "%s/rejected.md", worker.work);
                format_text(result, sizeof(result), "%s/rejected-comment.json", worker.work);
                write_text_file(rejected_path, "This pull request, or the commit that it starts from, is from before the repository's files got new places (#6269). Its benchmarks can't be chosen or "
                    "compared from here. Bring the branch over with `restructure merge origin/main`, as docs/commands/restructure.md says, and post a fresh command.\\n");
                post_body(pr, rejected_path, result);
                summary_file(rejected_path);
                free(observed_at);
                free(pinned_revision);
                free(mode);
                free(selector);
                free(epoch);
                proceed = false;
            }
            else
            {
                char* head = kv(facts_path, "head");
'''),
])
t=open(R+'src/buster/tools/ci/bench-request-worker.c').read()
i=t.index('static void fetch_commit(const char* commit)\n{'); j=t.index('\n}\n',i)+3
t=t[:j]+'''
// Whether the request's head or base is from before #6269's move of the files, whose map every later commit has. The selection names today's places: in an
// old revision it would find nothing to measure, or another benchmark than the change's own.
static bool is_before_move(const char* facts_path)
{
    static const char* const sides[] = { "head", "base" };
    bool before = false;
    for (size_t i = 0; i < sizeof(sides) / sizeof(sides[0]); i += 1)
    {
        char* commit = kv(facts_path, sides[i]);
        fetch_commit(commit);
        char object[512];
        format_text(object, sizeof(object), "%s:src/buster/tools/ci/restructure.map", commit);
        char* check[] = { "git", "-C", worker.root, "cat-file", "-e", object, NULL };
        before = run_argv(check, NULL, NULL, true) != 0 || before;
        free(commit);
    }
    return before;
}
'''+t[j:]
open(R+'src/buster/tools/ci/bench-request-worker.c','w').write(t)
edit('src/tests/tools/ci/bench-request.c',[
('''    request_case("typo", false, 0, "/bench lexre", 101);
''','''    before_move_cases();
    request_case("typo", false, 0, "/bench lexre", 101);
'''),
('''static void run_requests(void)
{
''','''// A commit of the control repository like COMMIT, on PARENT or on nothing, and without the map of #6269's move if `before`.
static char* moved_or_not(const char* commit, const char* parent, bool before)
{
    must(sh("GIT_INDEX_FILE=\\"$W/move.index\\" git -C \\"$CTRL\\" read-tree %s", commit), "read a tree");
    must(before ? sh("GIT_INDEX_FILE=\\"$W/move.index\\" git -C \\"$CTRL\\" rm -q --cached src/buster/tools/ci/restructure.map") : 0, "take the map away");
    char* tree = cap("GIT_INDEX_FILE=\\"$W/move.index\\" git -C \\"$CTRL\\" write-tree");
    char* made = cap("GIT_AUTHOR_NAME=Fixture GIT_AUTHOR_EMAIL=fixture@example.invalid GIT_COMMITTER_NAME=Fixture GIT_COMMITTER_EMAIL=fixture@example.invalid git -C \\"$CTRL\\" commit-tree %s %s %s -m move",
        tree, parent != NULL ? "-p" : "", parent != NULL ? parent : "");
    free(tree);
    return made;
}

// A branch that hasn't come over the move, one whose base alone is older, and one that went back behind it: each is refused, with the way over. The same
// commits with the map are accepted.
static void before_move_cases(void)
{
    static const char* const names[] = { "before-move", "base-before-move", "head-before-move", "after-move" };
    static const bool before[][2] = { { true, true }, { true, false }, { false, true }, { false, false } };
    const char* const now[2] = { base_sha, head_sha };
    const char* const now_trees[2] = { base_tree_sha, head_tree_sha };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i += 1)
    {
        char kept[2][sizeof(head_sha)];
        char kept_trees[2][sizeof(head_tree_sha)];
        char* base = moved_or_not(base_sha, NULL, before[i][0]);
        char* head = moved_or_not(head_sha, base, before[i][1]);
        char* const made[2] = { base, head };
        char* const made_trees[2] = { cap("git -C \\"$CTRL\\" rev-parse %s^{tree}", base), cap("git -C \\"$CTRL\\" rev-parse %s^{tree}", head) };
        must(sh("rm -rf \\"$W/api-kept\\" && cp -r \\"$FX\\" \\"$W/api-kept\\""), "keep the fixtures");
        for (size_t side = 0; side < 2; side += 1)
        {
            format_text(kept[side], sizeof(kept[side]), "%s", now[side]);
            format_text(kept_trees[side], sizeof(kept_trees[side]), "%s", now_trees[side]);
            must(sh("sed -i 's/%s/%s/g; s/%s/%s/g' \\"$FX/pr.json\\" \\"$FX/reviews.json\\" \\"$FX/head.json\\" \\"$FX/base.json\\"", now[side], made[side], now_trees[side], made_trees[side]), "name the older revision");
        }
        format_text(base_sha, sizeof(base_sha), "%s", made[0]);
        format_text(head_sha, sizeof(head_sha), "%s", made[1]);
        char pin[sizeof(probe_pin)];
        format_text(pin, sizeof(pin), "%s", probe_pin);
        must(sh("rm -rf \\"$W/probe\\""), "take the last probe away");
        run_probe_and_requests();
        const bool accepted = !before[i][0] && !before[i][1];
        request_case(names[i], accepted, 0, "/bench import", 101);
        format_text(probe_pin, sizeof(probe_pin), "%s", pin);
        char written[4096];
        format_text(written, sizeof(written), "%s/request-%s/written.json", work, names[i]);
        if (!accepted && sh("jq -e '.body | contains(\\"restructure merge origin/main\\")' \\"%s\\" > /dev/null", written) != 0)
        {
            fail_fixture("%s: a branch from before the move isn't told how to come over it", names[i]);
        }
        checked();
        format_text(base_sha, sizeof(base_sha), "%s", kept[0]);
        format_text(head_sha, sizeof(head_sha), "%s", kept[1]);
        must(sh("rm -rf \\"$FX\\" && mv \\"$W/api-kept\\" \\"$FX\\""), "put the fixtures back");
        for (size_t side = 0; side < 2; side += 1)
        {
            free(made[side]);
            free(made_trees[side]);
        }
    }
}

static void run_requests(void)
{
'''),
])
edit('docs/ci.md',[('''association
label in a webhook is insufficient. Fork PRs, drafts, closed PRs and PRs
retargeted away from `main` are refused before native admission.''','''association
label in a webhook is insufficient. Fork PRs, drafts, closed PRs and PRs
retargeted away from `main` are refused before native admission.

A PR whose head or base is from before the files moved (#6269) is refused too,
with the way to bring it over ([restructure](commands/restructure.md)). The
selection and the harness check below know today's places alone: in an older
revision they would find nothing to measure, or another benchmark. The tools that
you start yourself (`wf_bench --sweep`, `--linker` and `--build-times`,
`same-code`) and the nightly build revisions of either layout.''')])
t=open(R+'src/buster/tools/ci/bench-run-worker.c').read()
a='    result = result && glue_command((char*[]) { "git", "-C", (char*)control, "diff", "--exit-code", (char*)request->base, (char*)request->controller, "--", "src/buster/tools/dev/profile.c"'
assert t.count(a)==1
t=t.replace(a,'''    // The harness that measures is the base's own. Both have today's places: a request for a revision from before #6269's move isn't admitted
    // (bench-request-worker.c, is_before_move).
'''+a); open(R+'src/buster/tools/ci/bench-run-worker.c','w').write(t)
