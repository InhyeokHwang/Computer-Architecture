  lw  0   1   data1   #$1 = mem[data1] = 5
  lw  0   2   data2   #$2 = mem[data2] = 10
  add 3   1   2       #$3 = $1 + $2  <-- 1 stall cycle
done   halt                
data1 .fill 5           
data2 .fill 10  
