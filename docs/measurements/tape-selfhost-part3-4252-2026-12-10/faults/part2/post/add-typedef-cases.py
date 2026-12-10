#!/usr/bin/env python3
# Refusal cases for a typedef named memset (#4252): the planted fault 'memset: any binding kind' (wip-h:1) survived the
# head's cases; a typedef's binding has an undecorated function type the library row accepts, the one binding of
# another kind tape_cc_library_compatible doesn't refuse.
import sys
path = sys.argv[1] + '/src/buster/compiler/c_tape_test.c'
s = open(path).read()
anchor = '''        .name = "__builtin_memset beside an object named memset, which -ffreestanding lets go (#4252)",
        .source = "typedef unsigned long size_t;\\nint memset;\\nlong run(long x)\\n{\\n    long a[2];\\n    __builtin_memset(a, (int)x, sizeof a);\\n    return a[0];\\n}\\n",
        .reason = "a name that isn't declared",
    },
'''
add = '''    {
        .name = "__builtin_memset beside a typedef of memset's prototype named memset (#4252)",
        .source = "typedef unsigned long size_t;\\ntypedef void* memset(void*, int, size_t);\\nlong run(long x)\\n{\\n    long a[2];\\n    __builtin_memset(a, (int)x, sizeof a);\\n    return a[0];\\n}\\n",
        .reason = "a name that isn't declared",
    },
    {
        .name = "__builtin_memset where a block's typedef of memset's prototype hides memset (#4252)",
        .source = "typedef unsigned long size_t;\\nvoid* memset(void* s, int c, size_t n);\\nlong run(long x)\\n{\\n    long a[2];\\n    typedef void* memset(void*, int, size_t);\\n    __builtin_memset(a, (int)x, sizeof a);\\n    return a[0];\\n}\\n",
        .reason = "a name that isn't declared",
    },
'''
assert s.count(anchor) == 1
s = s.replace(anchor, anchor + add)
open(path, 'w').write(s)
print('added')
