        lw      0       1       8      reg1 = mem[8] = 5
        sw      0       1       9      mem[9] = reg1 = 5
        lw      0       2       9      reg2 = mem[9] = 5
        add     3       1       2      reg3 = reg1 + reg2 = 5 + 5 = 10
        sw      0       3       9      mem[9] = reg3 = 10 
        lw      0       4       9      reg4 = mem[9] = 10
        add     5       4       2      reg5 = reg4 + reg2 = 10 + 5 = 15
        halt                
        .fill   5                      mem[8] = 5
        .fill   0                      mem[9] = 0
