typedef int Fn(int);
typedef Fn *FP;
int id(int x) { return x; }
const FP fp = id;
int main(void) {
    return _Generic(&fp, const FP *: 0, FP *: 1, default: 2);
}
