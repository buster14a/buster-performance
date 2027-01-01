#define STR(x) #x
const char a[] = STR(   alpha
                   beta   );
const char b[] = STR(one/**/+/**/two);
const char c[] = STR("a   b"   'c');
