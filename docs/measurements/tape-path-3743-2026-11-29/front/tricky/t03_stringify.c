#define str(s) # s
#define xstr(s) str(s)
#define debug(s, t) printf("x" # s "= %d, x" # t "= %s", x ## s, x ## t)
#define INCFILE(n) vers ## n
#define X 1 + 2
str(  a   +   b  ) str(a+b) str("a\n" 'x' '\'' "\"q\"") xstr(X) str(X) xstr( X  X ) str(/* c */ a /* d */ b)
debug(1, 2);
fputs(str(strncmp("abc\0d", "abc", '\4') == 0) str(: @\n), s);
xstr(INCFILE(2).h) str((a,b)) str((a , b)) xstr(__FILE__) xstr(__LINE__) str(__LINE__)
#define E
#define e2(a, b) a b
xstr(a E b) xstr(a E+b) xstr(E a) xstr(a E) xstr(e2(,x)) xstr(e2(x,)) xstr(x e2(,) y) xstr(x e2(,)y)
#define S2(a, b) #a #b
S2(1 , 2) S2(, ) S2(  x  , )
#define showlist(...) # __VA_ARGS__
showlist(The first, second, and third items.) showlist() showlist(a,b) showlist(  a ,  b  )
str(0x10) str(1.0f) str(.5e+3) str(a ## b) str(# x)
