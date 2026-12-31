typedef int Row[2];
const Row row = { 1, 2 };
int main(void) {
    return _Generic(row, const int *: 0, int *: 1, default: 2);
}
