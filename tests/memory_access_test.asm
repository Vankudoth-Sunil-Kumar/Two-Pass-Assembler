; test03.asm
; memory access test

ldc value
stl 0

ldc 0
stl 1

loop:
ldl 1
adc 1
stl 1

ldl 1
adc -5
brlz loop

HALT

value: data 10