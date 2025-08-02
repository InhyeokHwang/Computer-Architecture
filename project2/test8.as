  lw  0   1   data1   #$1 = mem[data1] = 1
  lw  0   2   data2   #$2 = mem[data2] = 2
  add 3   3   1       #$3 = $3 + $1 = 1
  add 3   3   1       #$3 = $3 + $1 = 2
  beq 2   3   -2      #first branch taken, second branch not taken
  halt             
data1 .fill 1
data2 .fill 2
