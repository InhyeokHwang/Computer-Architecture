        lw      0       1       five     reg1 = 5
        lw      0       2       ten      reg2 = 10
        sw      0       1       data     mem[0] = mem[data] = reg1 = 5
        lw      0       3       data     reg3 = mem[data] = 5
        add     4       3       2        reg4 = reg3 + reg2 = 5 + 10 = 15
done    halt                             
five    .fill   5              
ten     .fill   10              
data    .fill   0               
