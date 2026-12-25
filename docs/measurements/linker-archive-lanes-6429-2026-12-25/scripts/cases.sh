# cases.sh SUITE DIR: writes DIR/cases, with hello of this machine and archives of the suite's Clang link
set -eu
suite=$1; dir=$2; mkdir -p "$dir"; cd "$dir"
printf '#include <stdio.h>\nint main(void)\n{\n    puts("hello");\n    return 0;\n}\n' > hello.c && clang -O2 -c hello.c
line() { clang "$@" -### 2>&1 | tail -1 | sed 's/"//g; s/^ *[^ ]* //; s/ -o a.out / /'; }
hello=$(line hello.o | sed "s|hello.o|$dir/hello.o|"); fixed=$(line -static hello.o | sed "s|hello.o|$dir/hello.o|")
c=$suite/clang-release
echo "hello $dir $hello" > cases
echo "hello-static $dir $fixed" >> cases
# the link's archives with the size of their index, small ones first
tr -s ' \n' '\n\n' < "$c/rsp" | grep '\.a$' | sort -u | while read -r a; do echo "$(head -c 68 "$c/$a" | tail -c 12 | head -c 10 | tr -d ' ') $a"; done | sort -n > archives
for size in 100 250 500 1000 2000 4000 8000 30000; do
    list=$(awk -v most=$((size * 1000)) '{ if (sum + $1 <= most) { sum += $1; print $2 } }' archives | tr '\n' ' ')
    index=$(awk -v most=$((size * 1000)) '{ if (sum + $1 <= most) sum += $1 } END { print int(sum / 1000) }' archives)
    echo "sparse-${index}k $c $hello $list" >> cases
    [ $size -gt 8000 ] || echo "dense-${index}k $c -shared --whole-archive $list" >> cases
done
for l in clang godot blender; do echo "$l $suite/$l-release @rsp" >> cases; done
