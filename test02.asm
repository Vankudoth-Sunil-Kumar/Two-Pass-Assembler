; test02.asm
; Expected: Multiple errors, no object file produced

label:
label:         ;  duplicate label definition
br nonesuch    ;  no such label referenced
ldc 08ge       ;  invalid number (not decimal, hex or octal)
ldc            ;  missing operand for ldc
add 5          ;  unexpected operand for add (takes no operand)
ldc 5, 6       ;  extra text at end of line
0def:          ;  bogus label name (starts with digit)
fibble         ;  unknown mnemonic
0def           ;  bogus mnemonic (starts with digit)