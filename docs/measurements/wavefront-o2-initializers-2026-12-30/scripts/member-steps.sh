S=/tmp/claude-0/s/848741719886/scratchpad; L=$1; d=/dev/shm/ct$L; rm -rf $d; mkdir -p $d; cp -r $S/wt-o2/src $d/src; cd $d
sed -i "s/#define BUSTER_WF_MEMB_SHIFT 15u/#define BUSTER_WF_MEMB_SHIFT ${L}u/" src/buster/compiler/engine.h
python3 - <<'P'
p='src/tests/compiler/driver.c'; s=open(p).read()
i=s.index('static bool wf_test_member_work(void)'); j=s.index('\n}\n',i); t=s[i:j]
t=t.replace('    enum\n    {\n        MEMBERS = 40000,\n    };\n','    const uint32_t MEMBERS = (uint32_t)atoi(getenv("MEMBERS"));\n').replace('bool ok = MEMBERS > start &&','bool ok =')
a='        // Once for all of them, and four'; assert t.count(a)==1
t=t.replace(a,'        printf("COUNT %u %s %s %llu %s\\n", MEMBERS, automatic ? "automatic" : "static", backwards ? "backwards" : "in-order", (unsigned long long)census.member_steps, eng.fail_reason ? eng.fail_reason : "");\n'+a,1)
t=t.replace('        ok = ok && census.member_steps >= MEMBERS && census.member_steps <= MEMBERS + 16u && eng.memb_used > start;\n','')
s=s[:i]+t+s[j:]
k=s.rindex('\nint main('); b=s.index('{',k); s=s[:b+1]+'\n    if (getenv("MEMBERS") != NULL) { return !wf_test_member_work(); }\n'+s[b+1:]
open(p,'w').write(s)
P
cd $S/wt-o2; mapfile -d '' -t z < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags); cd $d; clang "${z[@]}" -O1 -w -fno-strict-aliasing -fsigned-char -ffp-contract=off -Isrc src/tests/compiler/driver.c -o wf -lm
for n in 8192 16384 32768 36864 40960 49152; do MEMBERS=$n timeout 100 ./wf | grep COUNT | awk '{printf "%s %s/%s %s %s; ",$2,$3,$4,$5,$6}'; echo; done
