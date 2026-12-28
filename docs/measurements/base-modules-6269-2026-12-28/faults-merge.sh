#!/bin/bash
# faults-merge.sh BUSTER PARENT HEAD MODULES RESTRUCTURE CLEAN CONFLICTING: plants mistakes that account.sh and open.sh have to find, and shows what
# they say. CLEAN and CONFLICTING are the numbers of two open pull requests, one that merges with PARENT and one that doesn't. "MISSED" would be a
# script that says nothing. The planted commits stand in a copy of the repository alone.
set -uo pipefail
here=$(dirname "$(realpath "$0")") work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
modules=$(realpath "$4") tool=$(realpath "$5"); cd "$1"; parent=$(git rev-parse "$2") head=$(git rev-parse "$3")
git clone -q -s --no-checkout . "$work/r"; for n in $6 $7; do git -C "$work/r" fetch -q origin "refs/remotes/origin/pr-$n:refs/remotes/origin/pr-$n"; done
cd "$work/r"; git config user.name a; git config user.email a@a; git config core.hooksPath /dev/null; mkdir -p "$work/r/build" && cp "$tool" build/restructure
says() { # NAME, WORDS, COMMAND...
    name=$1 words=$2; shift 2; "$@" > "$work/out" 2>&1; status=$?
    if [ $status -ne 0 ] && grep -qE "$words" "$work/out"; then echo "$name: refused (exit $status): $(grep -m1 -E "$words" "$work/out" | cut -c1-230)"; else echo "$name: MISSED (exit $status): $(tail -3 "$work/out" | cut -c1-300)"; fi
}
plant() { git diff --quiet && echo "NOT PLANTED"; git add -A; }
drop() { python3 -I - "$1" "$2" <<'P'
import re,sys
t=open(sys.argv[1]).read(); m=re.search(r'\n(?:static )?[^\n;{}]*\b'+sys.argv[2]+r'\([^;{]*\)\n\{\n.*?\n\}\n',t,re.S); open(sys.argv[1],'w').write(t[:m.start()]+t[m.end():])
P
}
account() { "$here/account.sh" "$work/r" "$parent" "$1" "$modules" "$tool"; }
git checkout -q --detach "$head"
if [ "$(git rev-parse "$head^2" 2>/dev/null)" = "$parent" ]; then
    drop src/buster/arena.c arena_untouched; plant
    evil=$(git commit-tree "$(git write-tree)" -p "$head^1" -p "$parent" -m "the merge, with a function lost")
    says "the merge of main has lost a function" "arena_untouched" account "$evil"
    says "  and its tree isn't the repeated move's" "src/buster/arena.c" account "$evil"
    git reset -q --hard
fi
drop src/buster/arena.c arena_untouched; plant; git commit -qm "a later commit loses a function"
says "a later commit has lost a function" "arena_untouched" account HEAD
git checkout -q --detach "$head"; other=$(git commit-tree "$parent^{tree}" -p "$parent" -m "a newer main")
says "the parent is a main that the head hasn't merged" "hasn't merged" "$here/account.sh" "$work/r" "$other" "$head" "$modules" "$tool"
# main changes a line of a file that the tool moves things out of, and a later commit of 3b changes the same line. A merge has resolved that by hand, for
# better or worse, and account.sh may not take its word for such a file.
moved=$(git log --no-merges --format=%H -1 --grep="^Move the base's definitions into modules" "$head") file= text=
for later in $(git rev-list --no-merges --reverse "$parent..$head" "^$moved"); do
    for f in $(comm -12 <(git diff --no-renames --name-only "$moved^" "$moved" | sort) <(git diff --name-only --diff-filter=M "$later^" "$later" -- 'src/*.c' 'src/*.h' | sort)); do
        while IFS= read -r l; do
            if [ -z "$text" ] && [ "$(git show "$parent:$f" 2> /dev/null | grep -cxF -- "$l")" = 1 ]; then file=$f text=$l; fi
        done < <(git diff -U0 "$later^" "$later" -- "$f" | sed -n 's/^-\([^-].*[a-z].*\)/\1/p')
    done
done
[ -n "$text" ] || echo "NOT PLANTED: no line that both change"
git checkout -q --detach "$parent"; python3 -I - "$file" "$text" <<'P'
import sys
t=open(sys.argv[1]).read(); assert t.count(sys.argv[2]+'\n')==1; open(sys.argv[1],'w').write(t.replace(sys.argv[2]+'\n',sys.argv[2]+' // as main has it now\n'))
P
plant; git commit -qm "a newer main changes a line"; newer=$(git rev-parse HEAD)
by_hand=$(git commit-tree "$head^{tree}" -p "$head" -p "$newer" -m "the merge, by hand")
says "a merge that resolved a file of the move by hand" "conflicts in $file, which the tool moves" "$here/account.sh" "$work/r" "$newer" "$by_hand" "$modules" "$tool"
git checkout -q --detach "$head"
# A line that 3b changes too, on top of each of the two branches, in a file that PARENT hasn't changed since the branch.
for n in $6 $7; do
    file= line=
    for f in $(git diff --name-only --diff-filter=M "$parent" "$head"); do
        if git diff --quiet "$(git merge-base "$parent" "refs/remotes/origin/pr-$n")" "$parent" -- "$f" && git diff --quiet "refs/remotes/origin/pr-$n" "$parent" -- "$f"; then
            line=$(git diff -U0 "$parent" "$head" -- "$f" | sed -n 's/^@@ -\([0-9]*\)[ ,].*/\1/p' | head -1); text=$(git show "$parent:$f" | sed -n "${line}p")
            [ "$(git show "$parent:$f" | grep -cxF -- "$text")" = 1 ] && [ -n "$text" ] && { file=$f; break; }
        fi
    done
    says "pull request $n as it is" "." "$here/open.sh" "$work/r" "$head" "$parent" "$n" > "$work/before"; grep -q "exit 0" "$work/before" || cat "$work/before"
    git checkout -q --detach "refs/remotes/origin/pr-$n"
    python3 -I - "$file" "$text" <<'P'
import sys
t=open(sys.argv[1]).read(); assert t.count(sys.argv[2]+'\n')==1; open(sys.argv[1],'w').write(t.replace(sys.argv[2]+'\n','A line that both have changed.\n'))
P
    plant; git commit -qm "a line that 3b changes too"; git update-ref "refs/remotes/origin/pr-$n" HEAD
    says "pull request $n with one conflict more" "DIFFERENT|OTHER CONFLICTS" "$here/open.sh" "$work/r" "$head" "$parent" "$n"
done
