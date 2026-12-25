; test04.asm

ldc 0x1000     ; load stack base address (hex literal)
a2sp           ; transfer A to SP - set up stack pointer
adj -1         ; allocate one stack slot
ldc result     ; load address of result variable
stl 0          ; store result address at SP+0
ldc count      ; load address of count variable
ldnl 0         ; dereference: A = memory[count] = 10
call main      ; call main procedure (PC-relative)
adj 1          ; deallocate stack slot
HALT           ; stop emulator

main: adj -3   ; allocate 3 local slots
stl 1          ; save return address at SP+1
stl 2          ; save B at SP+2
ldc 0          ; zero accumulator - loop counter
stl 0          ; store loop counter at SP+0
loop: adj -1   ; allocate one more stack slot
ldl 3          ; load loop counter (now at SP+3)
stl 0          ; push it for triangle call
ldl 1          ; load loop counter value
call triangle  ; call triangle(n)
adj 1          ; pop argument
ldl 3          ; reload loop counter
stnl 0         ; store triangle result at memory[counter]
ldl 3          ; reload loop counter
adc 1          ; increment by 1
stl 3          ; save incremented counter
ldl 0          ; load loop index
adc 1          ; increment
stl 0          ; save
ldl 0          ; reload it
ldl 2          ; load limit (count)
sub            ; subtract: A = index - limit
brlz loop      ; if A < 0 (index < limit) branch back to loop
ldl 1          ; get return address
adj 3          ; deallocate locals
return         ; return to caller

triangle:adj -3  ; allocate 3 local slots
stl 1            ; save return address
stl 2            ; save B
ldc 1            ; load 1
shl              ; shift left by A: computes 1 << n (used as threshold)
ldl 3            ; load n
sub              ; A = (1<<n) - n
brlz skip        ; if (1<<n) < n, skip adjustment
ldl 3            ; reload n
ldl 2            ; load B
sub              ; subtract
stl 2            ; save adjusted value
skip: ldl 2      ; load value
brz one          ; if zero, base case
ldl 3            ; load n
adc -1           ; n - 1
stl 0            ; store n-1 for recursive call
adj -1           ; push argument slot
ldl 1            ; load return address
stl 0            ; save it
ldl 3            ; load n
adc -1           ; n - 1
call triangle    ; triangle(n-1)
ldl 1            ; load saved return address
stl 0            ; restore
stl 1            ; save result
ldl 3            ; load n
call triangle    ; triangle(n) again
adj 1            ; pop argument
ldl 0            ; load partial result
add              ; add both triangle results
ldl 1            ; restore return address
adj 3            ; deallocate locals
return           ; return sum

one: ldc 1       ; base case: triangle(1) = 1
ldl 1            ; load return address
adj 3            ; deallocate locals
return           ; return 1

count:  data 10  ; number of values to compute
result: data 0   ; storage for result