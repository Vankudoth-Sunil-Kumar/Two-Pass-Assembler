; test_min.asm
; Find minimum of two numbers

        ldc a
        ldnl 0
        stl 0

        ldc b
        ldnl 0
        stl 1

        ldl 0
        ldl 1
        sub
        brlz first

        ldc result
        ldl 1
        stnl 0
        HALT

first:
        ldc result
        ldl 0
        stnl 0
        HALT

a:      data 15
b:      data 9
result: data 0