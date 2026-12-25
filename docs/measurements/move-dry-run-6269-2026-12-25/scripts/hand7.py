# the receipt's tool: it reads the base's inventory too, which has its old place
p='src/buster/tools/ci/receipt.c'; t=open(p).read()
def sub(a,b):
    global t
    assert t.count(a)==1,(p,t.count(a),a[:100]); t=t.replace(a,b)
sub('static const char* const inventory_paths[] = { "src/tests/inventory.txt", "src/tests/inventory.txt" };','static const char* const inventory_paths[] = { "tests/" "inventory.txt", "src/tests/inventory.txt" }; // in two parts, so that nothing moves the old one')
sub('static const char* const cxx_directories[] = { "src/samples/compiler/cxx", "src/samples/compiler/cxx" };','static const char* const cxx_directories[] = { "src/samples/compiler/cxx" };')
open(p,'w').write(t); print("receipt: done")
# the generated programs' source is a file of the tests now, and all four units use it
p='src/buster/tools/ci/build_regression.c'; t=open(p).read()
a='''    { "src/tests/process.c", "main_unit_link.c main_unit_executable.c",'''
sub(a,'''    { "src/tests/linker/link_program.c", ownership_main_units, "the generated programs that the linker's tests and benchmarks link, which clang assembles", UINT64_C(0xec2f81eca31e8236) },
'''+a)
# and the paths in the shared files' includes are new, which is all that changed in their fingerprints (mod2/fingerprints.sh)
sub('UINT64_C(0x777f351d3a3a5c75) },','UINT64_C(0xc806085fba463eae) },')
sub('UINT64_C(0x663656d5b0c937f5) },','UINT64_C(0xf432d58bc9d5859e) },')
open(p,'w').write(t); print("shared program source: done")
