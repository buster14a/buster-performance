#define STR(x) #x
#define EXPAND(x) STR(x)
#define NAME left right
const char fully_expanded[] = EXPAND(NAME);
const char once[] = STR(NAME);
