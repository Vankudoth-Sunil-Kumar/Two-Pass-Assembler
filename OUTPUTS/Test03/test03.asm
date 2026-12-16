; test03.asm
; Test SET pseudo-instruction
; Expected: No errors, val=75 (0x4B), val2=66 (0x42)
; SET assigns a constant value to a label, emits NO machine word

val: SET 75       ; set label 'val' to decimal 75
ldc val           ; should load 75 (0x4B) into accumulator
adc val2          ; should add 66 (0x42) - forward reference to SET label
val2: SET 66      ; set label 'val2' to decimal 66
HALT