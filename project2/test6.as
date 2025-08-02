  lw  0   1   data1   #$1 = mem[data1] = 5
  add 3   1   0       #$3 = $1 + $0 = 5 <- 1 stall cycle
  add 1   1   1       #$1 = $1 + $1 = 10
  add 2   1   1       #$2 = $1 + $1 = 10 
  halt             
data1 .fill 5
