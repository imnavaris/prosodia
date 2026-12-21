.section .rodata
.global corredor_inicio
.global corredor_fin
corredor_inicio:
.incbin "binarios/corredor_obra"
corredor_fin:
.section .note.GNU-stack,"",@progbits
