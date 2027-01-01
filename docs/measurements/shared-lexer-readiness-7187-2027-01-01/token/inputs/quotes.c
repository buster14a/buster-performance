#define STR(x) #x
const char quoted[] = STR("escaped \"a  b\"\\");
const char literal[] = "/* x  y */"  "//" "\t";
const char adjacent[] = "a" "  b" "c";
int ch = '\n';
const char utf[] = u8"alpha";
