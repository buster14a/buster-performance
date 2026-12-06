import struct, sys
names = {0:"accepted",1:"refused: vectors",2:"refused: masks only",3:"refused: tail calls",4:"refused: too many entries",5:"refused: later in the scan",6:"(vectors and masks)",7:"(vectors/masks and tails)",9:"refused: invalid",10:"accepted plain tables",11:"accepted, scalar table helpers",12:" argument_sizes",13:" call_result_objects",14:" incoming_variadic",15:" aggregate result",16:" vector constants",17:" operations",20:"segments/volatiles"}
d = open(sys.argv[1],'rb').read()
v = struct.unpack("<64Q", d[:512])
for i in range(32):
    if v[2*i]: print(f"{names.get(i,i):34s} functions {v[2*i]:8d} entries {v[2*i+1]:10d}")
