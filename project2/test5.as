  lw  0   1   data1   #$1 = mem[data1] = 5
  beq 1   1   2       #$1 == $1 branch taken, stall 2 cycle
  add 3   1   0       #flush
  add 1   1   1       #flush
  add 2   1   1       #$2 = $1 + $1 = 10
  halt             
data1 .fill 5
