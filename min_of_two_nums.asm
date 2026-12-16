; Minimum of two numbers
        ldc num1
        ldnl 0          ; A = num1
        ldc num2
        ldnl 0          ; B = num1, A = num2
        sub             ; A = num1 - num2
        brlz first      ; if num1 < num2, go to first

second:
        ldc num2
        ldnl 0          ; A = num2
        ldc result
        stnl 0          ; result = num2
        HALT

first:
        ldc num1
        ldnl 0          ; A = num1
        ldc result
        stnl 0          ; result = num1
        HALT

num1:   data 10
num2:   data 20
result: data 0