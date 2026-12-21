.section .rodata
.global semilla_inicio
.global semilla_fin
semilla_inicio:
.incbin "binarios/prosodia_semilla"
semilla_fin:
.section .note.GNU-stack,"",@progbits
