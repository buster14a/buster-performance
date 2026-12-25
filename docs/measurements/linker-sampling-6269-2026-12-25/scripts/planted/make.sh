S=$S; A=$S/aa3; P=$S/planted/dirs; mkdir -p $P
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
while read -r name only spin; do
  D=$P/$name; rm -rf $D; mkdir -p $D
  cp -r $A/base $A/head $A/base.host $A/base.path $A/base.tree $A/head.host $A/head.path $A/head.tree $A/sources.sha256 $A/owner $A/revisions $A/wf_bench $A/manifest $D/
  $S/planted/place $D $only $spin > $D.log 2>&1 || { echo "$name failed"; tail -3 $D.log; continue; }
  echo "$name: $(head -1 $D/manifest | cut -c1-60) $(cmp -s $D/base/p0/buster-ld $D/head/p0/buster-ld && echo SAME || echo differ)"
done
