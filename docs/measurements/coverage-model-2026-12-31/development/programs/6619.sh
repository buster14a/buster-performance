# issue: 6619
# on: cc O2
# what: a declaration with no type specifier compiles without a message
. "$LIB"
printf 'const x;\n' > a.c
diagnosed a.c
