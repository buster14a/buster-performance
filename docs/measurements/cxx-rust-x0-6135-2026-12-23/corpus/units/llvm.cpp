#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/PassManager.h"
using namespace llvm;
Value* f(IRBuilder<>& B, Value* a, Value* b){ SmallVector<Value*,8> v; v.push_back(a); v.push_back(b); DenseMap<Value*,int> m; m[a]=1; return B.CreateAdd(v[0],v[1]);}
