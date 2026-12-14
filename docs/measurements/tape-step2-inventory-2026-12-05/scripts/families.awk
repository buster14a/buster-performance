# The family of a reason the tape path gives for leaving a unit (#3817's list 1, step 2's issue): the families #3817
# named, and the groups of the rest. Reads census.sh's lines; with -v list1=1 only the units the full pipeline compiles
# silently and the path leaves. Prints: family TAB reason TAB file.
# usage: awk -F'\t' -v list1=1 -f families.awk CORPUS.tsv
function family(r)
{
    if (r == "a name that isn't declared" || r == "an atomic builtin the path doesn't make" || r == "a builtin macro the front doesn't expand" || r == "a feature query the front can't answer") return "builtins"
    if (r ~ /#pragma|_Pragma/) return "pragmas"
    if (r ~ /inside a type's constant|in a constant$|where one is needed|^sizeof of a type that has no size|^an array size out of range|^a label's address in a constant/) return "type constants"
    if (r ~ /inline assembly|^expected \( after asm|^cpuid or xgetbv|^assembly at file scope/) return "inline asm"
    if (r ~ /^typeof |^__auto_type/) return "typeof, __auto_type"
    if (r ~ /_Generic|statement expression/) return "_Generic, statement expressions"
    if (r ~ /transparent/) return "transparent unions"
    if (r ~ /identifier list/) return "identifier lists"
    if (r == "an attribute the path doesn't know" || r ~ /^a multiversioned function|^a section the path doesn't place|^a typedef with an alignment|^an alias of a name|^a fallthrough attribute/) return "attributes"
    if (r ~ /type the path doesn't (lay out|pass|return|store|compute with|fetch|class)|doesn't return$|^a parameter of an incomplete record|^a member of a type that has no objects|^an array of a type that has no objects|^a value of a type|^declaration specifiers repeated|^a bit-field the path doesn't lay out|^a packed bit-field|^an enumerator past/) return "types (_Complex, __int128, _BitInt, _Float16, __float128, _Atomic)"
    if (r ~ /vector/) return "vectors"
    if (r ~ /^a number or literal|^a wide string literal|^a universal character name|^a directive the front|^a macro's arguments without|^a raw string literal|^a macro redefined|^a macro's body the front/) return "the front (literals, directives, macros)"
    if (r ~ /^expected |^a declaration without a name|^a record or enum defined inside|^a pointer type more than|^a variadic parameter list|^a case range|^__func__ outside|^a cast to a type that isn't scalar|^an operator on operands that aren't scalar|^a conditional between different record|^an array designator|^an array without a size|^statements nested too deep|^a static assertion that fails|^a static function is used but never defined|^an enumerator that redefines|^a member the value's type doesn't have|^a record argument of another type/) return "declarations and expressions (the rest)"
    if (r ~ /\(-W|clang questions|a truth clang knows|the full pipeline questions/) return "checks wider than the full pipeline's"
    return "other"
}
{
    silent = ($2 == 0 && $3 == 0)
    if ($6 == 0 && (!list1 || silent))
    {
        print family($7) "\t" $7 "\t" $1
    }
}
