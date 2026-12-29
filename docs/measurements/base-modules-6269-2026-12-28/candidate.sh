#!/bin/bash
# candidate.sh BUSTER TIMED-BASE TIMED-HEAD PARENT CANDIDATE [TIMES]: whether build times that were taken of TIMED-BASE and TIMED-HEAD still hold for
# CANDIDATE against PARENT, the main that it would be merged into. Each of the six builds of `wf_bench --build-times` has a verdict of its own.
#
# PARENT is compared with TIMED-BASE and CANDIDATE with TIMED-HEAD, never one side's difference with the other's: a change that both sides
# share can still make more work on one of them (an attribute in a file that only the parent's edit optimizes again). A build's evidence is
#   - the commands that Ninja has for each program that ships: all of them for a clean build, for an edit those of the programs that it changes;
#   - the text after the preprocessor of each compile in them, with its line markers: without the edit, and with it where it reads the file;
#   - every other file of the repository that they read, and for a clean build what configures it (build.sh, cmake/, CMakeLists.txt, drivers.flags);
#   - of the units in parts, which parts the edit changes, and their bitcode.
# What isn't the same, or can't be shown, is stale. One thing more is allowed, for the C compiler's programs alone (buster-cc, buster-opt, buster-cxx), whose
# code 3b doesn't change: another text is no harm if, for each of these programs that the build compiles,
#   - both sides make the same object from the same command, in the timed pair and in the pair of now, without the edit and with it. Then the optimizer has
#     the same work on both sides, whatever main has changed;
#   - the texts of the two sides differ by the same lines as in the timed pair, so that 3b's own share of reading is the same;
#   - on each side the commands and what configures the build are the timed ones.
# Everything else, a change that both sides share too, stays stale. The edits and the commands of the C compiler's programs are bench_times.c's own.
# The builds here are with PATH's clang, the pinned one. TIMES is the comparison's directory, as `wf_bench --build-times report` leaves it. With it only the builds that
# it has timed get a verdict, and the script also asks the 9700X whether its
# toolchain is still the one that timed, by the harness's hash of it (a few files are read there, nothing is built or timed).
# CANDIDATE_CACHE names a directory that keeps each commit's evidence for the next run, as long as this script and the harness are the same.
# Exit status: 0 every build's times still hold, 1 some are stale, 2 it can't say.
set -euo pipefail
cd "$1"; shift
script=$(realpath "$0") work=$(mktemp -d "${TMPDIR:-/tmp}/candidate-XXXXXX"); trap 'rm -rf "$work"' EXIT
fail() { echo "candidate: $*" >&2; exit 2; }
# Whatever ends the script early has no verdict.
set -E; trap 'fail "line $LINENO failed"' ERR
clang=$(command -v clang) || fail "no clang on PATH"
timed_base=$(git rev-parse "$1^{commit}") timed_head=$(git rev-parse "$2^{commit}") parent=$(git rev-parse "$3^{commit}") candidate=$(git rev-parse "$4^{commit}")
# Every revision's tree stands at the same place, so that no path differs.
cache=${CANDIDATE_CACHE:-$work/cache}; mkdir -p "$cache"; cache=$(realpath "$cache"); tree=$cache/tree
version=$({ sha256sum < "$script"; git ls-tree "$candidate" src/buster/tools/dev/ | grep 'bench.*\.c$'; readlink -f "$clang"; } | sha256sum | cut -c1-12)
cat > "$work/times.c" <<'C'
#define main bench_main
#include "src/buster/tools/dev/bench.c"
#undef main
int main(int count, char** arguments)
{
    int status = 2;
    if (count == 2 && strcmp(arguments[1], "names") == 0)
    {
        for (size_t i = 0u; i < BUSTER_TIMES_SCENARIOS; i += 1u)
        {
            printf("%s %s %s\n", times_scenarios[i].name, times_scenarios[i].config, times_scenarios[i].old_text != NULL ? "edit" : "clean");
        }
        status = 0;
    }
    else if (count == 2 && strcmp(arguments[1], "toolchain") == 0)
    {
        puts(times_toolchain());
        status = 0;
    }
    else if (count == 3)
    {
        // Up to where it starts to build.
        char* const text = (char*)times_command(arguments[1], arguments[2], true);
        char* const end = strstr(text, "p=; if ");
        if (end != NULL)
        {
            *end = '\0';
            puts(text);
            status = 0;
        }
    }
    else if (count == 4)
    {
        for (size_t i = 0u; i < BUSTER_TIMES_SCENARIOS; i += 1u)
        {
            const char* path = NULL;
            if (strcmp(times_scenarios[i].name, arguments[2]) == 0 && times_text(arguments[1], &times_scenarios[i], &path) != NULL)
            {
                puts(path);
                status = times_edit(arguments[1], &times_scenarios[i], strcmp(arguments[3], "in") == 0) ? 0 : 2;
            }
        }
    }
    return status;
}
C
# The harness that takes the times now is the candidate's.
mkdir -p "$work/harness" && git archive "$candidate" | tar -x -C "$work/harness" && (cd "$work/harness" && clang -O1 -w -I. -o "$work/times" "$work/times.c" -lm) || fail "the harness of $candidate"
evidence() { # REVISION NAME
    local out=$cache/$1-$version config
    ln -sfn "$out" "$work/$2"
    [ ! -e "$out/done" ] || return 0
    rm -rf "$tree" "$out" && mkdir -p "$tree" "$out" && git archive "$1" | tar -x -C "$tree"
    # The archive's own times would be the commit's, which is all that a build here needs.
    sh -c "$("$work/times" "$tree" Develop)" > /dev/null
    (cd "$tree" && for config in Develop Release; do BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5 ./build.sh configure --config $config > "$work/configure" 2>&1 || { tail -5 "$work/configure"; exit 1; }; done) || fail "configuring $1"
    python3 -I "$work/evidence.py" "$tree" "$work/times" "$out" "$clang" || fail "the evidence of $1"
    touch "$out/done"
}
cat > "$work/evidence.py" <<'P'
import concurrent.futures, glob, hashlib, os, re, shlex, subprocess, sys
tree, times, out, clang = sys.argv[1:5]
ninja_directory = next(iter(glob.glob(tree + '/build/cmake/*/build-Develop.ninja')))
ninja_directory = os.path.dirname(ninja_directory)
sha = lambda b: hashlib.sha256(b).hexdigest()[:16]
def run(arguments, directory):
    done = subprocess.run(arguments, cwd=directory, capture_output=True)
    if done.returncode != 0:
        sys.exit('candidate: %s: %s' % (arguments[:6], done.stderr.decode()[-600:]))
    return done.stdout
def ninja(config, *arguments):
    return run(['ninja', '-f', 'build-%s.ninja' % config, *arguments], ninja_directory).decode()
# What build.sh builds is one group here: build/compiler, in Release buster-ld too, and what they need.
# The C compiler's programs have a file of their own.
def programs(config):
    products = ['all'] + ['buster-ld'] * (config == 'Release')
    result = {'linker': (ninja_directory, ninja(config, '-t', 'commands', *products).splitlines(), ninja(config, '-t', 'inputs', *products).splitlines())}
    if os.path.exists(tree + '/build/drivers.ninja'):
        for name in ('cc', 'opt', 'cxx'):
            t = 'build/drivers/buster-' + name
            ask = lambda tool: run(['ninja', '-f', 'build/drivers.ninja', '-t', tool, t], tree).decode().splitlines()
            result['buster-' + name] = (tree, ask('commands'), ask('inputs'))
    return result
source = re.compile(r'\.(c|cpp|cc)$')
# The preprocessor's command of each compile in a command line, and the directory where it runs.
def compiles(directory, line):
    for part in line.split(' && '):
        words = shlex.split(part)
        if words[:1] == ['cd'] and len(words) == 2:
            directory = os.path.join(directory, words[1])
        if words and re.match(r'clang(\+\+)?$', os.path.basename(words[0])) and any(source.search(w) for w in words[1:]):
            full, skip = [], False
            for w in words:
                if skip or w in ('-MD', '-MMD'):
                    skip = False
                elif w in ('-o', '-MF', '-MT', '-MQ'):
                    skip = True
                else:
                    full.append(w)
            kept, skip = [], False
            for w in words:
                if skip or w in ('-c', '-MD', '-MMD', '-emit-llvm', '-S'):
                    skip = False
                elif w in ('-o', '-MF', '-MT', '-MQ'):
                    skip = True
                else:
                    kept.append(w)
            job = directory, tuple([kept[0], '-E'] + [w for w in kept[1:] if not re.match(r'-(l|L|Wl,)', w)])
            whole[job] = full
            yield job
whole, texts = {}, {}
def preprocess(job):
    text = run(list(job[1]), job[0])
    texts[job] = text
    read = {os.path.normpath(os.path.join(job[0], os.fsdecode(m))) for m in re.findall(rb'^# \d+ "([^"<]+)"', text, re.M)}
    return sha(text), read
def preprocessed(jobs):
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        return dict(zip(jobs, pool.map(preprocess, jobs)))
# Of the C compiler's programs, in one state of the tree: each compile's object by its hash, and the lines that it reads, sorted.
def of_compiler(state, chosen):
    here = [(p, i, j) for p in sorted(built['Develop']) if p != 'linker' for i, j in enumerate(jobs['Develop'][p]) if j in chosen]
    os.makedirs('%s/compiler/%s' % (out, state), exist_ok=True)
    def one(item):
        p, i, j = item
        name = '%s/compiler/%s/%s-%d' % (out, state, p, i)
        if '-c' not in whole[j]:
            sys.exit('candidate: %s has a compile without -c' % p)
        run(whole[j] + ['-o', name + '.o'], j[0])
        open(name + '.object', 'w').write(sha(open(name + '.o', 'rb').read()) + '\n')
        os.remove(name + '.o')
        lines = [l for l in texts[j].split(b'\n') if l.strip() and not re.match(rb'# \d', l)]
        open(name + '.text', 'wb').write(b'\n'.join(sorted(lines)) + b'\n')
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        list(pool.map(one, here))
def parts():
    stamps = sorted({l.split(':')[0] for l in ninja('Develop', '-t', 'targets', 'all').splitlines() if re.match(r'\S*Develop/parts/\w+/split\.stamp:', l)})
    stamps = [s for s in stamps if not os.path.isabs(s)] or stamps
    if not stamps:
        sys.exit('candidate: Develop has no unit in parts')
    run(['ninja', '-f', 'build-Develop.ninja', *stamps], ninja_directory)
    return {os.path.relpath(p, ninja_directory): sha(open(p, 'rb').read()) for p in glob.glob(ninja_directory + '/Develop/parts/*/part*.bc')}
scenarios = [l.split() for l in run([times, 'names'], '/').decode().splitlines()]
built = {c: programs(c) for c in ('Develop', 'Release')}
jobs = {c: {p: [j for l in v[1] for j in compiles(v[0], l)] for p, v in built[c].items()} for c in built}
everything = sorted({j for c in jobs.values() for p in c.values() for j in p})
clean, clean_parts = preprocessed(everything), parts()
if jobs['Develop'].keys() != jobs['Release'].keys() or any(jobs['Develop'][p] != jobs['Release'][p] for p in jobs['Develop'] if p != 'linker'):
    sys.exit("candidate: the C compiler's programs are built in another way in Release")
of_compiler('clean', set(everything))
def show(job):
    return ' '.join(job[1]).replace(tree, 'TREE')
def of_program(config, name):
    directory, commands, inputs = built[config][name]
    lines = ['%s command %s %s' % (name, sha(c.encode()), c.replace(tree, 'TREE')[-90:]) for c in commands]
    lines += ['%s compile %s %s' % (name, clean[j][0], show(j)[-90:]) for j in jobs[config][name]]
    compiled = {os.path.normpath(os.path.join(j[0], w)) for j in jobs[config][name] for w in j[1] if source.search(w)}
    for i in sorted({os.path.normpath(os.path.join(directory, i)) for i in inputs}):
        if i.startswith(tree + '/') and not i.startswith(tree + '/build/') and i not in compiled:
            lines.append('%s input %s %s' % (name, sha(open(i, 'rb').read()) if os.path.isfile(i) else 'none', i[len(tree) + 1:]))
    return lines
for name, config, kind in scenarios:
    lines = []
    if kind == 'clean':
        for f in sorted([tree + '/build.sh', tree + '/CMakeLists.txt', tree + '/src/buster/app/drivers.flags'] + glob.glob(tree + '/cmake/**', recursive=True)):
            if os.path.isfile(f):
                lines.append('configure %s %s' % (sha(open(f, 'rb').read()), f[len(tree) + 1:]))
        for program in sorted(built[config]):
            lines += of_program(config, program)
    else:
        file = os.path.normpath(run([times, tree, name, 'in'], '/').decode().strip())
        reads = [j for j in everything if file in clean[j][1]]
        changed = [p for p in sorted(built[config]) if any(j in reads for j in jobs[config][p])]
        if not changed:
            sys.exit('candidate: no program reads %s' % file)
        edited, edited_parts = preprocessed([j for j in reads if any(j in jobs[config][p] for p in changed)]), parts()
        of_compiler(name, set(edited))
        run([times, tree, name, 'out'], '/')
        lines.append('the edit of %s changes %s' % (file[len(tree) + 1:], ' '.join(changed)))
        for program in changed:
            lines += of_program(config, program)
        owner = lambda j: next((p for p in changed if p != 'linker' and j in jobs[config][p]), 'linker')
        lines += ['%s with the edit %s %s' % (owner(j), edited[j][0], show(j)[-90:]) for j in sorted(edited)]
        lines += ['part %s %s' % (edited_parts[p], p) for p in sorted(edited_parts) if edited_parts[p] != clean_parts.get(p)]
    open('%s/%s.txt' % (out, name), 'w').write('\n'.join(lines) + '\n')
P
cat > "$work/judge.py" <<'P'
import glob, os, re, subprocess, sys
work, name = sys.argv[1:3]
sides = [side + '-' + when for side in ('base', 'head') for when in ('timed', 'now')]
lines = {s: open('%s/%s/%s.txt' % (work, s, name)).read().splitlines() for s in sides}
if not all(lines.values()):
    sys.exit(2)
says = {'base': 'parent', 'head': 'candidate'}
reading = re.compile(r'(buster-(?:cc|opt|cxx)) (?:compile|with the edit) ')
stale, other_text = [], False
for side in ('base', 'head'):
    a, b = lines[side + '-timed'], lines[side + '-now']
    differs = [l for l in a if l not in set(b)] + [l for l in b if l not in set(a)] + ([] if len(a) == len(b) else ['another number of lines'])
    strict = [l for l in differs if not reading.match(l)]
    other_text = other_text or len(strict) != len(differs)
    if strict:
        stale.append('the %s differs in %d lines, such as: %s' % (says[side], len(strict), strict[-1][:140]))
# The objects and the texts of the C compiler's programs, only where one of their texts isn't the timed one.
shown = 0
if other_text and not stale:
    of = lambda s, state: {os.path.basename(p) for p in glob.glob('%s/%s/compiler/%s/*' % (work, s, state))}
    states = [state for state in ('clean', name) if any(of(s, state) for s in sides)]
    if name not in ('release', 'develop') and name not in states:
        stale.append("no object of the C compiler's programs with the edit")
    for state in states:
        files = {s: of(s, state) for s in sides}
        if not files['base-now'] or any(f != files['base-now'] for f in files.values()):
            stale.append("the C compiler's programs have other compiles (%s)" % state)
            continue
        for f in sorted(files['base-now']):
            path = lambda s: '%s/%s/compiler/%s/%s' % (work, s, state, f)
            if f.endswith('.object'):
                for when in ('timed', 'now'):
                    if open(path('base-' + when)).read() != open(path('head-' + when)).read():
                        stale.append('%s (%s): the two sides make different objects (%s)' % (f[:-7], state, when))
                shown += 1
            else:
                extra = [subprocess.run(['comm', '-3', path('base-' + when), path('head-' + when)], env={'LC_ALL': 'C', 'PATH': os.environ['PATH']}, capture_output=True, check=True).stdout for when in ('timed', 'now')]
                if extra[0] != extra[1]:
                    stale.append('%s (%s): 3b has another share in what is read, %d lines instead of %d' % (f[:-5], state, extra[1].count(b'\n'), extra[0].count(b'\n')))
    for when in ('timed', 'now'):
        commands = [sorted(l for l in lines[side + '-' + when] if re.match(r'buster-(cc|opt|cxx) command ', l)) for side in ('base', 'head')]
        if commands[0] != commands[1]:
            stale.append("the two sides have other commands for the C compiler's programs (%s)" % when)
if stale:
    print('%s: STALE: %s' % (name, '; '.join(stale)))
    sys.exit(1)
print('%s: still holds (%d and %d lines of evidence%s)' % (name, len(lines['base-now']), len(lines['head-now']), ", and the C compiler's %d objects are the same on both sides" % shown if shown else ''))
P
evidence "$timed_base" base-timed; evidence "$timed_head" head-timed; evidence "$parent" base-now; evidence "$candidate" head-now
echo "Timed: ${timed_base:0:9} and ${timed_head:0:9}. Now: ${parent:0:9} and ${candidate:0:9}."
stale=0 only=all
if [ -n "${5:-}" ]; then
    results=$5; [ ! -d "$5/results" ] || results=$5/results
    # The harness's first line: which builds it timed, of which two commits. Those have to be the two that this is asked about.
    read -r only of_base of_head < "$5/manifest"
    [ "$of_base" = "$timed_base" ] && [ "$of_head" = "$timed_head" ] || fail "$5 has timed ${of_base:0:9} and ${of_head:0:9}"
    timed=$(cat "$results/raw/tools"); now=$(tailscale ssh "${BUSTER_SWEEP_HOST:-david@benchpress}" 'f=$(mktemp) && cat > "$f" && chmod +x "$f" && "$f" toolchain; rm -f "$f"' < "$work/times" 2> /dev/null || true)
    [ ${#timed} = 16 ] && [ ${#now} = 16 ] || fail "can't ask the 9700X for its toolchain ('$timed', '$now')"
    if [ "$timed" = "$now" ]; then echo "The 9700X's toolchain is the one that timed ($now)."; else echo "All six builds: STALE: the 9700X's toolchain is another one ($timed, now $now)"; stale=1; fi
fi
for name in $("$work/times" names | cut -d' ' -f1); do
    if [ "$only" != all ] && [[ ",$only," != *",$name,"* ]]; then echo "$name: not timed in this comparison"; continue; fi
    python3 -I "$work/judge.py" "$work" "$name" || { [ $? = 1 ] || fail "judging $name"; stale=1; }
done
exit $stale
