  lw  0   1   data1       #$1 = mem[data1] = 3
  sw  0   1   data2       #$1 → mem[data2] <-- no stall
done   halt                
data1 .fill 11          
data2 .fill 10           
