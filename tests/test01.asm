; test01.asm
; Test basic instructions, labels, forward references, unused labels
; Expected: No errors, warnings for unused label and missing HALT

label: ; an unused label
        ldc 0
        ldc -5 
        ldc +5
loop: br loop  ; infinite loop 
br next        ; branch forward - offset should be 0
next:
    ldc loop  ; load code address of loop
    ldc var1  ; forward reference to data label
var1: data 0   ; a data variable 