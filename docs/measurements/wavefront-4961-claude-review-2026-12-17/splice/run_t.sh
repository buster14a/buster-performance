#!/bin/sh
# usage: sh run_t.sh WF_CC ; prints each splice case's value under both compilers
WF=$1
check() # file decl expr
{
    f=$1; printf '#include <stdio.h>\n%s\nint main(void) { %s; return 0; }\n' "$2" "$3" > h_${f%.c}.c
    clang -O0 -c h_${f%.c}.c -o h_${f%.c}.o
    for v in wf cl; do
        if [ $v = wf ]; then "$WF" -std=c17 -c $f -o ${f%.c}_$v.o 2>/dev/null; else clang -std=c17 -c $f -o ${f%.c}_$v.o 2>/dev/null; fi
        if clang h_${f%.c}.o ${f%.c}_$v.o -o r_${f%.c}_$v 2>/dev/null; then r=$(./r_${f%.c}_$v); else r="(link fails)"; fi
        eval "out_$v=\"\$r\""
    done
    printf '%-22s buster-wf-cc %-14s clang %-14s %s\n' "$f" "$out_wf" "$out_cl" "$( [ "$out_wf" = "$out_cl" ] || echo DIFFERS)"
}
check t01_string.c 'extern const char *good;' 'puts(good)'
check t02_char.c 'extern int good;' 'printf("%d\n", good)'
check t04_arrow.c 'struct S { int a; }; int good(struct S *p);' 'struct S s = { 5 }; printf("%d\n", good(&s))'
check t05_plus_eq.c 'int good(int a);' 'printf("%d\n", good(1))'
check t07_hex.c 'extern int good;' 'printf("%d\n", good)'
check t08_float.c 'extern double good;' 'printf("%g\n", good)'
check t09_shift.c 'int good(int a);' 'printf("%d\n", good(1))'
check t10_macro_arg.c 'extern int good;' 'printf("%d\n", good)'
check t11_keyword.c 'int good(int a);' 'printf("%d\n", good(0))'
check s04_active_define.c 'extern int good;' 'printf("%d\n", good)'
check s05_macro_name.c 'extern int good;' 'printf("%d\n", good)'
check s08_number.c 'extern int good;' 'printf("%d\n", good)'
check t06_ident_mid.c 'extern int good;' 'printf("%d\n", good)'
check s07_ident.c 'extern int good;' 'printf("%d\n", good)'
