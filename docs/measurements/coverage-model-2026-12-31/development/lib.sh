# Sourced by programs/NNNN.sh (PROTOCOL.md, B2). scripts/run-programs.py runs each script in an empty directory of its own with
#   T           the compiler under test and its level, as in "/path/cc" or "/path/opt -O2":  $T FLAGS -c FILE.c -o FILE.o
#   LD          the linker under test, a program that takes GNU ld's options
#   CLANG, GCC  the references
# A script ends with right, wrong or unsure and a few words about what it saw. What is right never comes from Buster.
right() { echo "right: $*"; exit 0; }
wrong() { echo "wrong: $*"; exit 1; }
unsure() { echo "unsure: $*"; exit 2; }

# limited COMMAND...: at most $LIMIT seconds (10). A time-out is status 124, a crash 128 and the signal.
limited() { timeout "${LIMIT:-10}" "$@"; }

# built COMPILER NAME FILES -- FLAGS: compiles each file and links them with clang into ./NAME; the messages are in NAME.log.
built() {
    compiler=$1; name=$2; shift 2
    files=; while [ $# -gt 0 ] && [ "$1" != -- ]; do files="$files $1"; shift; done
    [ $# -eq 0 ] || shift
    objects=
    : > "$name.log"
    for f in $files; do
        o="$name.$(basename "$f" .c).o"
        limited $compiler "$@" -c "$f" -o "$o" >> "$name.log" 2>&1 || return 1
        [ -s "$o" ] || { echo "no object" >> "$name.log"; return 1; }
        objects="$objects $o"
    done
    $CLANG $objects ${LIBS:-} -lm -o "$name" >> "$name.log" 2>&1 || return 2
}

# answer NAME: what ./NAME prints, and its status.
answer() { limited "./$1" > "$1.out" 2>&1; echo "status $?" >> "$1.out"; }

# same FILES... [-- FLAGS]: our program prints and ends as clang's and gcc's, both at -O0. Where the two differ, the script can't say, unless
# EXPECT has the output and status that C17 asks for, as in EXPECT="8
# status 0".
same() {
    built "$CLANG -O0 -w" by_clang "$@" || unsure "clang doesn't build it: $(tail -1 by_clang.log)"
    answer by_clang
    if [ -z "${EXPECT:-}" ]; then
        built "$GCC -O0 -w" by_gcc "$@" || unsure "gcc doesn't build it: $(tail -1 by_gcc.log)"
        answer by_gcc
        cmp -s by_clang.out by_gcc.out || unsure "clang and gcc differ"
    else
        printf '%s\n' "$EXPECT" > by_clang.out
    fi
    built "$T" ours "$@"
    case $? in
    1) wrong "refused or crashed: $(head -1 ours.log)" ;;
    2) wrong "doesn't link: $(grep -m1 -E 'undefined|error' ours.log)" ;;
    esac
    answer ours
    cmp -s ours.out by_clang.out || wrong "$(tr '\n' ' ' < ours.out | cut -c1-120) instead of $(tr '\n' ' ' < by_clang.out | cut -c1-120)"
    right "$(tr '\n' ' ' < ours.out | cut -c1-120)"
}

# diagnosed FILE [FLAGS]: C17 asks for a message (5.1.1.3). clang -pedantic-errors and gcc -pedantic-errors give one; ours must as well.
diagnosed() {
    f=$1; shift
    $CLANG -std=c17 -pedantic-errors "$@" -c "$f" -o ref.o > ref.log 2>&1 && unsure "clang accepts it"
    $GCC -std=c17 -pedantic-errors "$@" -c "$f" -o ref.o > ref2.log 2>&1 && unsure "gcc accepts it"
    limited $T -std=c17 "$@" -c "$f" -o ours.o > ours.log 2>&1
    st=$?
    [ $st -lt 124 ] || wrong "crash or time-out, status $st"
    [ -s ours.log ] || wrong "no message, status $st"
    right "status $st, $(head -1 ours.log | cut -c1-120)"
}

# compiles FILE [FLAGS]: clang and gcc accept it, so ours must.
compiles() {
    f=$1; shift
    $CLANG -w "$@" -c "$f" -o ref.o > ref.log 2>&1 || unsure "clang refuses it: $(head -1 ref.log)"
    $GCC -w "$@" -c "$f" -o ref.o > ref2.log 2>&1 || unsure "gcc refuses it: $(head -1 ref2.log)"
    limited $T "$@" -c "$f" -o ours.o > ours.log 2>&1
    st=$?
    [ $st -eq 0 ] && [ -s ours.o ] || wrong "status $st, $(head -1 ours.log | cut -c1-120)"
    right "compiles"
}

# undefined_like_clang FILE [FLAGS]: our object leaves no name undefined that clang's -O0 object doesn't.
undefined_like_clang() {
    f=$1; shift
    $CLANG -O0 -w "$@" -c "$f" -o ref.o 2> ref.log || unsure "clang refuses it"
    limited $T "$@" -c "$f" -o ours.o > ours.log 2>&1 || wrong "refused or crashed: $(head -1 ours.log)"
    nm -u ref.o | awk '{ print $NF }' | sort -u > ref.names
    nm -u ours.o | awk '{ print $NF }' | sort -u > ours.names
    more=$(comm -13 ref.names ours.names | tr '\n' ' ')
    [ -z "$more" ] || wrong "undefined and not in clang's object: $more"
    right "no name that clang's object doesn't have"
}
