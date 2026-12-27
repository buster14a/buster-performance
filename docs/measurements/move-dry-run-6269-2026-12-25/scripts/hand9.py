# The optimizer's guide was 58 bytes below its limit of 60,000, and the longer paths took more. Its prose leaves out src/ and src/buster/; its commands don't.
import re
p='/home/user/wt-mod2/docs/commands/wavefront-optimizer.md'; t=open(p).read(); before=len(t.encode())
out=[]; fence=False
for l in t.split('\n'):
    if l.lstrip().startswith('```'): fence=not fence
    elif not fence: l=re.sub(r'`src/(?:buster/)?((?:app|compiler|linker|tools|tests|samples)/[A-Za-z0-9_./*]*`)',r'`\1',l)
    out.append(l)
t='\n'.join(out); assert not fence; after=len(t.encode()); assert after<59942,after
open(p,'w').write(t); print('the optimizer guide: %d -> %d bytes'%(before,after))
# The build's regressions: a unit reaches isa.h by two spellings now, <buster/isa.h> and one through .., so Ninja lists it twice for one object.
p='/home/user/wt-mod2/src/buster/tools/ci/build_regression.c'; t=open(p).read()
a='''                *dot = 0;
            }
            count += 1;
        }
    }
    qsort(found, count, sizeof(found[0]), compare_names);
    names[0] = 0;
    for (uint32_t i = 0; i < count; i += 1)
    {
        strncat(names, found[i], size - strlen(names) - 2);
        strcat(names, " ");
    }
    free(deps.data);
'''
assert t.count(a)==1
t=t.replace(a,a.replace('''            count += 1;
        }
    }
    qsort''','''            count += 1;
            // Once for an object, however many ways it includes the file.
            object = 0;
        }
    }
    qsort'''))
open(p,'w').write(t)
