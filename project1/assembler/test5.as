        lw      0       1       five        reg1 = 5
        sw      0       1       memloc      mem[memloc] = 5
        lw      0       2       memloc      reg2 = mem[memloc] = 5
        add     3       1       2           reg3 = reg1 + reg2 = 10
        sw      0       3       memloc      mem[memloc] = 10
        lw      0       4       memloc      reg4 = mem[memloc] = 10
        lw      0       5       ptrSub      reg5 = 10
        jalr    5       6                   reg6 = PC+1 = 8, PC = reg5 = 10
        add     7       4       6           reg7 = reg4 + reg6 = 10 + 8 = 18
        halt
sub     lw      0       1       memloc      reg1 = mem[memloc] = 10
        add     2       1       1           reg2 = reg1 + reg1 = 20
        sw      0       2       memloc      mem[memloc] = 20
        jalr    6       0                   PC = reg6 = 8
five    .fill   5                           mem[14] = 5
memloc  .fill   0                           mem[15] = 0
ptrSub  .fill   10                          mem[16] = 10
