.data
.balign 8
.globl first_pointer
first_pointer:
.altmacro
.macro export_object number
    .globl exported_object_\number
    .type exported_object_\number,@object
exported_object_\number:
    .quad 0
    .size exported_object_\number,8
.endm
.set index,0
.rept count
    export_object %index
    .set index,index+1
.endr
.weak optional_hook
.type optional_hook,@function
.quad optional_hook
.globl last_pointer
last_pointer:
.section .note.GNU-stack,"",@progbits
