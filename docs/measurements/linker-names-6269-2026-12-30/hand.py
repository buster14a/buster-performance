# hand.py TREE: what the list can't say, so that each file compiles alone. Mod 4b makes these changes by hand.
import sys,os; os.chdir(sys.argv[1])
SYS='assert.h ctype.h cpuid.h dirent.h elf.h errno.h fcntl.h fnmatch.h glob.h inttypes.h limits.h linux/futex.h linux/magic.h math.h poll.h pthread.h sched.h signal.h spawn.h stdarg.h stdbool.h stddef.h stdint.h stdio.h stdlib.h string.h sys/auxv.h sys/file.h sys/inotify.h sys/ioctl.h sys/mman.h sys/prctl.h sys/ptrace.h sys/random.h sys/resource.h sys/sendfile.h sys/socket.h sys/stat.h sys/statfs.h sys/syscall.h sys/time.h sys/types.h sys/uio.h sys/un.h sys/utsname.h sys/vfs.h sys/wait.h time.h unistd.h x86intrin.h'
open('src/buster/system.h','w').write('#pragma once\n#ifndef _GNU_SOURCE\n#define _GNU_SOURCE\n#endif\n'+''.join('#include <%s>\n'%h for h in SYS.split()))
def end(p,t):
    if t not in open(p).read(): open(p,'a').write(t)
end('src/buster/string.h','''
#define BUSTER_COMPILE_TIME_STRING_LENGTH(literal) (sizeof(literal) - 1)
#define BUSTER_S8_INIT(literal) { .pointer = (char*)(literal), .length = BUSTER_COMPILE_TIME_STRING_LENGTH(literal) }
#define BUSTER_S8(literal) ((String8)BUSTER_S8_INIT(literal))
''')
end('src/tests/paths.h','''
// The compiler driver the tests run as their reference: clang, which also builds this compiler.
#define BUSTER_TEST_CC "clang"
''')
