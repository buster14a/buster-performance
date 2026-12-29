.inner[] | select((.kind=="FunctionDecl" and any(.inner[]?; .kind=="CompoundStmt" or .kind=="AliasAttr")) or .kind=="VarDecl") |
    select(.name != null and .storageClass!="static" and (.loc.includedFrom // null)==null) |
    [.name,$src, (.loc.line // .loc.expansionLoc.line // .loc.spellingLoc.line // "-"),
    .kind, (.type.qualType // "-"), (.type.desugaredQualType // "-"),
    ([.inner[]? | select(.kind=="ParmVarDecl") | (.name // "_")+":"+(.type.desugaredQualType // .type.qualType // "-")] | join(","))] |
    map(if .=="" then "-" else . end) | @tsv
