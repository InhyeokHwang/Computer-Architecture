        lw      0       1       five    reg1 = 5
        jalr    1       2               PC = reg1 = 5, reg2 = PC+1 = 2;                            
retAd   add     5       3       4       reg5 = 9 + 4 = reg3 + reg4
        sw      0       5       100     mem[100] = 13 = reg5
        beq     0       0       4       go to done (PC = 9 = 4 + 1 + 4)
func    lw      0       6       neg5    reg6 = -5
        lw      0       7       two     reg7 = 2
        nor     4       6       7       reg4 = 4 = ~(-5 | 2) = ~(reg6 | reg7)
        jalr    2       3               PC = reg2 = 2, reg3 = PC+1 = 9
done    halt                            done
neg5    .fill   -5
two     .fill   2
five    .fill   5
