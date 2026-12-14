.text
.La: .skip 5
.Lb: .skip 83
.Lc: jmp .La
.Ld: .skip 300
.Le: jmp .Lf
.skip 200
.Lf: ret
.data
.byte 0xaa
.sleb128 .Lb-.La
.byte 0xaa
.sleb128 .Lc-.Lb
.byte 0xaa
.sleb128 .Ld-.Lc
.byte 0xaa
.sleb128 .Le-.Ld
.byte 0xaa
.sleb128 .Lf-.Le
.byte 0xaa
.sleb128 .La-.Lf
.byte 0xaa
.sleb128 .Lf-.La
.byte 0xaa
.sleb128 .Lc-.La+40
.byte 0xaa
.sleb128 .Lc-.La-30
.byte 0xaa
.sleb128 .Lb-.La+58
.byte 0xaa
.sleb128 .Lb-.La+59
.byte 0xaa
.uleb128 .Lf-.La
.byte 0xaa
