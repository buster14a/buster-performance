# GCC 16.2.0 and Clang 23.1.4 manual coverage

[Topic rows](topics.tsv) · [Pragma index](pragmas.tsv) ·
[Experimental C2y references](experimental.tsv) · [Pin hashes](manuals.sha256)
· [Driver inputs](options.sha256) · [Standards](../../standards/README.md)

There are 939 section headings and 105 distinct pragma prefixes here.
Of these 1,044 rows, 82 point to an existing observation or inventory and
962 still need an audit. Multiple rows can share an observation. A single
section can contain many separate rules. There is no overall implementation
percentage. The applicability hints include other languages, other targets,
shared syntax and implementation details. Check each mixed case against
the C front end and the Linux x86-64 ABI before excluding it.

Each section ID is the file name and one-based source line within the
pinned distribution. A pragma ID is the first spelling through at most
three words after the directive, with spaces changed to underscores.
A prefix can include an argument or be an incomplete example. Use the
[283 occurrences](pragma-mentions.tsv) to normalize the actual directive
before testing. A repeated prefix takes the first occurrence as a locator.
[Evidence](evidence.tsv) provides the editable links to both driver
columns. The candidate column identifies the source revision where
observed. Resolve evidence paths from the [record root](../../README.md).
An unaudited row has no support claim. Refusals, false query answers,
fallbacks, mismatched execution and absent diagnostics each require their
own disposition.

## Manual locators

The following files contain 28,689 locators. A row is a heading, index key,
definition signature, first table item spelling, pragma prefix, or technical
identifier occurrence. The section column points to the most recent heading
or zero for a preface or include fragment. Identifiers beginning with two
underscores or underscore and capital letter include examples and helper
names. Each line and spelling combination appears once per kind.
The [C2y file](experimental.tsv) separately locates 31 lines containing C2y
or GNU2y, including mentions in prose. A GNU extension can exist independently
of a proposal for a future edition.

| GCC source | Rows | Clang source | Rows |
| --- | ---: | --- | ---: |
| [extend.texi](extend.texi.tsv) | 12,850 | [LanguageExtensions.md](LanguageExtensions.md.tsv) | 1,992 |
| [invoke.texi](invoke.texi.tsv) | 9,996 | [UsersManual.md](UsersManual.md.tsv) | 242 |
| [md.texi](md.texi.tsv) | 2,238 | [BlockLanguageSpec.rst](BlockLanguageSpec.rst.tsv) | 34 |
| [cpp.texi](cpp.texi.tsv) | 933 | [OpenMPSupport.md](OpenMPSupport.md.tsv) | 15 |
| [cppopts.texi](cppopts.texi.tsv) | 166 | | |
| [cppdiropts.texi](cppdiropts.texi.tsv) | 54 | | |
| [cppwarnopts.texi](cppwarnopts.texi.tsv) | 21 | | |
| [cppenv.texi](cppenv.texi.tsv) | 11 | | |
| [standards.texi](standards.texi.tsv) | 71 | | |
| [implement-c.texi](implement-c.texi.tsv) | 54 | | |
| [compat.texi](compat.texi.tsv) | 12 | | |

Read this together with [builtin definitions](../../inventory),
[compiler header APIs](../../headers), [runtime functions](../../runtime),
[attributes](../attributes) and [diagnostic groups and query names](../query).
Examples of remaining work include spelling aliases, prose-only extensions,
conditional header definitions, language-specific variants, exact deltas by
edition, and ISA and runtime prerequisites for each function.

## Driver option records

* [GCC](gcc-options.tsv) has 2,048 option stanzas in the four named files.
  Of these 419 explicitly list C in c-family/c.opt, 265 other C-family
  entries do not, 230 are in the x86 table and 1,134 are common or parameter
  entries. Argument form, aliases, warnings, optimization, enum and negative
  flags come from the stanza. Verify language defaults and aliases before
  deciding applicability.
* [Clang](clang-options.tsv) has 3,721 Option records. Of these 2,826 list
  DefaultVis and 1,333 list CC1Option. The sets overlap. Prefixes, aliases,
  argument count, form, flags, visibility and allowed values are recorded
  directly from the pinned TableGen model. Driver visibility does not
  imply a language feature or applicable target. Check assembler, linker,
  offload and other-language options separately.

Only invoke reviewed C conformance flags. These tables contain many
options unrelated to C translation and are never command lists.

## Reproduction and checks

Use a fresh directory with [topics.c](topics.c), [options.c](options.c)
and [evidence.tsv](evidence.tsv). Set GCCDIR to the gcc directory
under the GCC 16.2.0 source root and CLANGDIR to the clang directory
under llvm-project 23.1.4. Use absolute paths. Put LLVM 23.1.4 tools,
jq, GNU core utilities and awk on PATH. The inputs have the hashes linked
above. The generator uses Bash. The intermediate Options.json is local.
A second fresh build compared every TSV and both hash files byte for byte
and checked file names, row shapes, input ranges and anchor resolutions.

```bash
set -euo pipefail
export LC_ALL=C
gcc=("$GCCDIR"/doc/{standards,implement-c,compat,cpp,cppopts,cppdiropts,cppwarnopts,cppenv,extend,md,invoke}.texi)
clangdocs=("$CLANGDIR"/docs/{LanguageExtensions.md,UsersManual.md,BlockLanguageSpec.rst,OpenMPSupport.md})
clang -std=c17 -O2 -Wall -Wextra -Werror topics.c -o topics
for f in "${gcc[@]}" "${clangdocs[@]}"; do
    short=${f##*/}
    {
        printf 'file\tline\tsection\tkind\tscope\tanchor\n'
        ./topics "$f" | sort -t $'\t' -u -k2,2n -k4,4 -k6,6
    } > "$short.tsv"
done
sha256sum "${gcc[@]}" "${clangdocs[@]}" | sed -E 's#  .+/#  #' > manuals.sha256
{
    printf 'file\tline\tmention\n'
    for f in "${gcc[@]}" "${clangdocs[@]}"; do
        awk -v file="${f##*/}" 'tolower($0) ~ /c2y|gnu2y/ {
            printf "%s\t%d\t%s\n",file,NR,tolower($0) ~ /gnu2y/ ? "GNU2y" : "C2y"
        }' "$f"
    done
} > experimental.tsv
```

```bash
set -euo pipefail
export LC_ALL=C
OUT=$PWD
clang -std=c17 -O2 -Wall -Wextra -Werror options.c -o options
(
    cd "$GCCDIR"
    files=(common.opt c-family/c.opt config/i386/i386.opt params.opt)
    "$OUT/options" "${files[@]}" > "$OUT/gcc-options.tsv"
    sha256sum "${files[@]}" > "$OUT/options.sha256"
)
(
    cd "$CLANGDIR/.."
    files=(clang/include/clang/Options/{Options,FlangOptions}.td llvm/include/llvm/Option/OptParser.td)
    sha256sum "${files[@]}" >> "$OUT/options.sha256"
    llvm-tblgen -I clang/include -I clang/include/clang/Options -I llvm/include --dump-json \
        clang/include/clang/Options/Options.td -o "$OUT/Options.json"
)
jq -r '
    def defs: map(.def) | join(",") | if . == "" then "-" else . end;
    def names: if . == null or . == [] then "-" else join(",") end;
    ["name","record","source","prefixes","form","arity","group","visibility","flags","alias","alias_args","values"],
    (. as $r | .["!instanceof"].Option[] | $r[.] |
        [.Name, .["!name"], (.["!locs"] | names), (.Prefixes | names), .Kind.def, .NumArgs,
         (.Group.def // "-"), (.Visibility | defs), (.Flags | defs), (.Alias.def // "-"),
         (.AliasArgs | names), (if (.Values // "") == "" then "-" else .Values end)])
    | @tsv' Options.json > clang-options.tsv
```

```bash
set -euo pipefail
export LC_ALL=C
docs=(*.md.tsv *.rst.tsv *.texi.tsv)
awk -F '\t' '
    BEGIN {OFS="\t"; print "id","file","line","kind","scope","label"}
    FNR>1 && $4 ~ /^(h[1-6]|chapter|section|subsection|subsubsection|subheading|subsubheading|heading|appendix|unnumbered)$/ {
        if(NF!=6||$2!=$3||!$2||!$6)exit 1
        print $1 ":" $2,$1,$2,$4,$5,$6
    }
    FNR>1 && $4=="pragma" {
        id=$6
        gsub(/[[:space:]]+/, "_",id)
        if (!seen[id]++) print id,$1,$2,$4,$5,$6
    }
' "${docs[@]}" > anchors.tsv
awk -F '\t' '
    BEGIN {OFS="\t"}
    NR==FNR {
        if (FNR==1) next
        if(NF!=7) {print "bad evidence line " FNR > "/dev/stderr"; failed=1; next}
        n=split($1,keys," ")
        for(j=1;j<=n;j++){
            id=keys[j]
            if(id in m)failed=1
            m[id]=$2 OFS $3 OFS $4 OFS $5 OFS $6 OFS $7
        }
        next
    }
    FNR==1 {print $0,"issue","candidate","cc","opt","evidence","next";next}
    {
        if(used[$1]++)failed=1
        action="Split into observable cases and check both drivers"
        if ($4=="pragma") action="Normalize operands and verify preprocessing, scope and effects"
        if ($5=="experimental") action="Track separately against the C2y pin"
        if ($5~/^other-|^(mixed|clang-cl|x86-windows|backend)$/) action="Check C and supported target applicability"
        if ($5=="parallel") action="Determine C and runtime requirements"
        if ($1 in m) print $0,m[$1]
        else print $0,6739,"-","unaudited","unaudited","-",action
    }
    END {
        for(i in m)if(!used[i]){print "no such anchor: " i > "/dev/stderr"; failed=1}
        if(failed)exit 1
    }
' evidence.tsv anchors.tsv > topics.tsv
awk -F '\t' 'NR==1||($4=="pragma"){print}' topics.tsv > pragmas.tsv
awk -F '\t' 'NR>1 && $4=="pragma"{print $1,$2,$3,$5,$6}' OFS='\t' "${docs[@]}" > pragma-mentions.tsv
awk -F '\t' 'NR>1 && $4=="pragma"{n++} END{if(n!=NR-1)exit 1}' pragmas.tsv
awk -F '\t' 'NR>1{if(NF!=12)exit 1; if ($9!="unaudited")covered++; else left++}END{print covered,left,NR-1}' topics.tsv
sed -n '1,4p' manuals.sha256;wc -l *.sha256; awk -F '\t' 'NF!=13{bad++}NR>1 {s[$4]++} END{for(i in s)print i,s[i];print NR-1,bad+0}' gcc-options.tsv
awk -F '\t' 'NF!=12{bad++}NR>1{if($8~/DefaultVis/)dv++;if($8~/CC1Option/)cc++}END{print NR-1,bad+0,dv,cc}' clang-options.tsv
for file in *.texi.tsv *.md.tsv *.rst.tsv;do
    ref=${file%.tsv}
    if [[ "$ref" = *.texi ]];then path="$GCCDIR/doc/$ref"; else path="$CLANGDIR/docs/$ref";fi
    awk -v ref="$ref" -F '\t' 'NR==FNR{lines=NR;next}FNR!=1{if(NF!=6||$1!=ref||$2>lines||$2<=0||$3>$2||$2<last)exit 1;last=$2}' "$path" "$file"
done
awk -F '\t' 'NR>1 && $9!="unaudited"{print $1,$6}' topics.tsv|tail -8
wc -lc *.texi.tsv *.md.tsv *.rst.tsv|tail -1
wc -l experimental.tsv
echo verified
```
