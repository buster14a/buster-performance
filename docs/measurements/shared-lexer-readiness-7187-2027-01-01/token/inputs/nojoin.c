#define STR(x) #x
#define NEVER(x) 4
#define NOTHING()
const char tight[] = STR(left\
right);
const char untouched[] = "left   right";
int unused_arg = NEVER(left  right);
int joint = 1 NOTHING() + NOTHING() + 2;
