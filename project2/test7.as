  lw  0   1   data1   #$1 = mem[data1] = 5
  lw  0   2   data2   #$2 = mem[data2] = 7
  add 3   1   2       #$3 = $1 + $2 = 12 <- 1cycle stall
  add 4   3   0       #$4 = $3 + $0 = 12 <- 1cycle stall
  beq 3   4   1       # branch taken
  add 2   1   1       #$2 = $1 + $1 = 10 <- noop
  halt             
data1 .fill 5
data2 .fill 7
