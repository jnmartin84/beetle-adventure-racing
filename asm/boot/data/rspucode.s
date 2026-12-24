.include "macro.inc"

.section .text, "ax"

glabel __rspucode_textbin
.incbin "assets/rspucode.textbin.bin"
