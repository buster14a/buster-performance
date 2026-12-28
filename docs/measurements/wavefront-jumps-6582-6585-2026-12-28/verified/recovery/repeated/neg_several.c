int id(int);
int f(int n) {
    return id(n)+({
        if(n) goto x;
        if(!n) goto y;
        x: a: a: x: y: n;
    });
y: return n;
}
