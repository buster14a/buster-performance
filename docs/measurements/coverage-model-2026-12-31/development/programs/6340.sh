# issue: 6340
# on: cc O2
# what: a directive whose name is no identifier compiles without a message
. "$LIB"
printf '#@\nint x;\n' > a.c
diagnosed a.c
