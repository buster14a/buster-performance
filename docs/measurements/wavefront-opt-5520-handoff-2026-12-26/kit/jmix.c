int jmix0(int x, int y, int type) {
    static void *const target[] = { &&both, &&other };
    
    if (type == 0) { x += 8; goto both; }
    int v = x + y;
    x -= 3;
    y = y * 5 + v;
    goto *target[type & 1];
other:
    return x - y;
both:
    return x + y;
}

int jmix1(int x, int y, int type) {
    static void *const target[] = { &&both, &&other };
    
    if (type == 0) { x += 8; goto both; }
    int v = x + y;
    x -= 3;
    y = y * 5 + v;
    goto *target[type & 1];
other:
    return x - y;
both:
    return x;
}

int jmix2(int x, int y, int type) {
    static void *const target[] = { &&both, &&other };
    
    if (type == 0) { x += 8; goto both; }
    int v = x + y;
    x -= 3;
    y = y * 5 + v;
    goto *target[type & 1];
other:
    return x - y;
both:
    return y;
}

int jmix3(int x, int y, int type) {
    static void *const target[] = { &&both, &&other };
    
    if (type == 0) { x += 8; goto both; }
    int v = x + y;
    x -= 3;
    y = y * 5 + v;
    goto *target[type & 1];
other:
    return x - y;
both:
    return x + 7*y;
}

int jmix4(int x, int y, int type) {
    static void *const target[] = { &&both, &&other };
    
    if (type == 0) { x += 8; goto both; }
    int v = x + y;
    x -= 3;
    y = y * 5 + v;
    goto *target[type & 1];
other:
    return x - y;
both:
    return x + 7*y + 11*type;
}

int jmix5(int x, int y, int type) {
    static void *const target[] = { &&both, &&other };
    int declared = x ^ y; if((type & 4)) return declared;
    if (type == 0) { x += 8; goto both; }
    int v = x + y;
    x -= 3;
    y = y * 5 + v;
    goto *target[type & 1];
other:
    return x - y;
both:
    return x + 7*y + 11*type;
}

int jmix6(int x, int y, int type) {
    static void *const target[] = { &&both, &&other };
    int w = x*y + 7*y; int u = x^y;
    if (type == 0) { x += 8; goto both; }
    int v = x + y;
    x -= 3;
    y = y * 5 + v;
    goto *target[type & 1];
other:
    return x - y;
both:
    return x + w + u;
}

int jmix7(int x, int y, int type) {
    static void *const target[] = { &&both, &&other };
    int u = x*y;
    if (type == 0) { x += 8; goto both; }
    int v = x + y;
    x -= 3;
    y = y * 5 + v;
    goto *target[type & 1];
other:
    return x - y;
both:
    return x + 7*y + u + type;
}
