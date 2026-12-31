# issue: 6591
# on: cc O2
# what: a table repeating one macro string literal 8,193 times exhausts the string buffer instead of reusing it
. "$LIB"
{
    printf '#define T0 "'
    printf '%01023d' 0 | tr 0 x
    printf '"\n'
    i=1
    while [ $i -le 13 ]; do
        j=$((i - 1))
        printf '#define T%d T%d,T%d\n' "$i" "$j" "$j"
        i=$((i + 1))
    done
    echo 'const char *table[] = {T13,T0};'
    echo "int main(void){for(unsigned i=0;i<8193;i++){if(table[i][1022]!='x'||table[i][1023])return 1;}return 0;}"
} > a.c
LIMIT=30
same a.c -- -std=c17
