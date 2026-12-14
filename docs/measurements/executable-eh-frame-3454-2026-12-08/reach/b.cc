#include <stdexcept>
#include <string>
int thrower(int x) { if (x & 1) { throw std::runtime_error("odd " + std::to_string(x)); } return x; }
int leaf(int x) { return x + 1; }
