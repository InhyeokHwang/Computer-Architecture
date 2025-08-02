  lw  0   1   data1   #$1 = mem[data1] = 5
  noop
  beq 1   0   2       #$1 != $0 stall 1 cycle, branch not taken
  add 3   1   0       #$3 = $1 + $0 = 5
  add 1   1   1       #$1 = $1 + $1 = 10
  add 2   1   1       #$2 = $1 + $1 = 20
  halt             
data1 .fill 5
