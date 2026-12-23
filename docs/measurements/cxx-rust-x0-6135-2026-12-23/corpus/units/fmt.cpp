#include "fmt/format-inl.h"
std::string g(int a,double b,const char*c){ return fmt::format("{:08x} {:.3f} {}",a,b,c);}
