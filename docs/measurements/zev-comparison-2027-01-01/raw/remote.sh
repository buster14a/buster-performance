set -e
cd ~/buster-fast-bench/zev-compare-claude
[ -d e ] || zstd -q -d --long=27 -c e.tar.zst | tar xf -
export EXCLUSIVE_OWNER=claude-zev-compare EXCLUSIVE_TITLE="Zev comparison: 12 small programs, buster-opt against gcc, clang and Zev" EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnsx7g7Kf6Pg1a2Ye7Q"
X=~/buster-fast-bench/exclusive.sh
case $1 in
a) $X timeout 150 python3 e/run.py e 5 2 a.json "" zev,bc,bo3,gcc,gcc3,cl2,cl3 ;;
b) $X timeout 150 python3 - <<'PY'
import subprocess,sys,json
g={"collatz":"s0,sR,sD,sDR","lists":"s0,sR,sD,sDR,sDRF4","vecsum":"s0,sR,sD,sDR,sDRF4","floyd":"s0,sR,sE,sC,sCR,sDRF4","sieve":"s0,sR,sB,sBR","loop":"s0,sR","lru-cache":"s0,sR,sD,sDR","trees":"bo3,gcc3,sA,gccA,zev"}
for p,v in g.items():
    print(subprocess.run([sys.executable,"e/run.py","e","7","2",f"b-{p}.json",p,v],capture_output=True,text=True).stdout,flush=True)
PY
;;
esac
if [ $1 = c ]; then $X timeout 120 python3 - <<"PY"
import subprocess,sys
g={"trees":"sA,sAW,gccA,gccAni,gccAWni,cl2A,zev","floyd":"sCR,sDRF4,cl3,cl4,gcc4","vecsum":"sDRF4,cl3,cl4,gcc4","lists":"sDRF4,cl3,cl4,gcc4"}
for p,v in g.items(): print(subprocess.run([sys.executable,"e/run.py","e","7","2",f"c-{p}.json",p,v],capture_output=True,text=True).stdout,flush=True)
PY
fi
