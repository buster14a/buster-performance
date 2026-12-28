# Part of the trial that README.md describes. run.sh calls it. A trial script, not a tool.
# modules.c with a second output, on stderr: what each item contributes, and its linkage. Arguments: modules.c, the copy.
import sys
s=open(sys.argv[1]).read()
old="    if (asserted != BUSTER_MODULES_NONE)\n    {\n        modules_item("
new="""    {
        const enum CX_StorageClass storage = clang_Cursor_getStorageClass(cursor);
        const char* role = cursor_kind == CXCursor_StaticAssert ? "assert" : cursor_kind == CXCursor_TypedefDecl ? "typedef" : NULL;
        if (function || record) { role = clang_isCursorDefinition(cursor) != 0u ? "body" : function ? "prototype" : "forward"; }
        else if (cursor_kind == CXCursor_VarDecl) { role = !clang_Cursor_isNull(clang_Cursor_getVarDeclInitializer(cursor)) ? "initialized" : storage == CX_SC_Extern ? "extern" : "tentative"; }
        if (role != NULL && file != BUSTER_MODULES_NONE)
        {
            char* const spelled = modules_string(clang_getCursorSpelling(cursor));
            fprintf(stderr, "ROLE %s %u-%u %s %s %s\\n", walk->table->files[file].path, first, last, role, spelled[0] != 0 ? spelled : "-", clang_getCursorLinkage(cursor) == CXLinkage_External ? "external" : "internal");
            free(spelled);
        }
    }
"""+old
open(sys.argv[2],"w").write(s.replace(old,new))
