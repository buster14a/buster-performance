# issue: 6654
# on: cc
# what: a carriage return without a line feed does not end a // comment
. "$LIB"
printf 'int a = 1; // c\rint b = 2;\nint c = sizeof b;\n' > a.c
compiles a.c
