; test05.asm - Sum of Array
; Sums 5 integers: 10 + 20 + 30 + 40 + 50 = 150
;
; Strategy:
;   Use a pointer (ldc address, ldnl offset) to walk through array
;   SP used purely as stack - separate from array
;
; Expected: result = 150 = 0x96

ldc 0x400       ; load stack base address
a2sp            ; SP = 0x400
adj -3          ; allocate 3 local slots:
                ;   local[0] = running sum
                ;   local[1] = loop index (0 to 4)
                ;   local[2] = scratch

; initialise locals
ldc 0
stl 0           ; sum = 0
ldc 0
stl 1           ; index = 0
; loop: sum += array[index], index++
loop:
    ldl 1           ; A = index
    ldc 5           ; B = index, A = 5
    sub             ; A = 5 - index
    brz done        ; if index == 5, done

    ; load array[index]: address of array + index offset
    ldc array       ; A = base address of array
    ldl 1           ; B = A = array_base, A = index
    add             ; A = array_base + index

    ldnl 0          ; A = memory[array_base + index] = array[index]

    ldl 0           ; B = array[index], A = sum
    add             ; A = sum + array[index]
    stl 0           ; sum = A

    ldl 1           ; A = index
    adc 1           ; A = index + 1
    stl 1           ; index = index + 1

    br loop

done:
    ; store result
    ldl 0           ; A = final sum (should be 150)
    ldc result
    stnl 0          ; memory[result] = sum

    adj 3
    HALT

; data section
array:  data 10     ; array[0] = 10
        data 20     ; array[1] = 20
        data 30     ; array[2] = 30
        data 40     ; array[3] = 40
        data 50     ; array[4] = 50
result: data 0      ; answer stored here (expect 150 = 0x96)