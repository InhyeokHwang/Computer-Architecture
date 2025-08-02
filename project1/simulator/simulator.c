/* LC-2K Instruction-level simulator */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define NUMMEMORY 65536 /* maximum number of words in memory */
#define NUMREGS 8 /* number of machine registers */
#define MAXLINELENGTH 1000 
typedef struct stateStruct {
    int pc;
    int mem[NUMMEMORY];
    int reg[NUMREGS];
    int numMemory;
} stateType;

void printState(stateType *);
int convertNum(int num);

int main(int argc, char *argv[])
{
    char line[MAXLINELENGTH];
    stateType state;
    FILE *filePtr;
    int instructionCount = 0;

    if (argc != 2) {
        printf("error: usage: %s <machine-code file>\n", argv[0]);
        exit(1);
    }

    filePtr = fopen(argv[1], "r");
    if (filePtr == NULL) {
        printf("error: can't open file %s", argv[1]);
        perror("fopen");
        exit(1);
    }

    /* read in the entire machine-code file into memory */
    for (state.numMemory = 0; fgets(line, MAXLINELENGTH, filePtr) != NULL;
            state.numMemory++) {

        if (sscanf(line, "%d", state.mem+state.numMemory) != 1) {
            printf("error in reading address %d\n", state.numMemory);
            exit(1);
        }
        printf("memory[%d]=%d\n", state.numMemory, state.mem[state.numMemory]);
    }

    /* TODO: */
    state.pc = 0; // initialize program counter
    for (int i = 0; i < NUMREGS; i++) { // initialize registers
        state.reg[i] = 0;
    }
    
    // simulation loop
    while (1) {
        // current state
        printState(&state);
        
        // get instruction from current pc
        int instruction = state.mem[state.pc];
        // get opcode from 24-22
        int opcode = (instruction >> 22) & 0x7;

        // perform operation based on corresponding opcode
        if (opcode == 0) { // add
            int regA = (instruction >> 19) & 0x7;
            int regB = (instruction >> 16) & 0x7;
            int destReg = instruction & 0x7;
            state.reg[destReg] = state.reg[regA] + state.reg[regB];
            state.pc++;
        }
        else if (opcode == 1) { // nor
            int regA = (instruction >> 19) & 0x7;
            int regB = (instruction >> 16) & 0x7;
            int destReg = instruction & 0x7;
            state.reg[destReg] = ~(state.reg[regA] | state.reg[regB]);
            state.pc++;
        }
        else if (opcode == 2) { // lw
            int regA = (instruction >> 19) & 0x7;
            int regB = (instruction >> 16) & 0x7;
            int offset = convertNum(instruction & 0xFFFF);  // 16-bit 2's complement -> 32-bit
            int addr = state.reg[regA] + offset;
            if (addr < 0 || addr >= NUMMEMORY) {
                printf("error: lw address out of range: %d\n", addr);
                exit(1);
            }
            state.reg[regB] = state.mem[addr];
            state.pc++;
        }
        else if (opcode == 3) { // sw
            int regA = (instruction >> 19) & 0x7;
            int regB = (instruction >> 16) & 0x7;
            int offset = convertNum(instruction & 0xFFFF);
            int addr = state.reg[regA] + offset;
            if (addr < 0 || addr >= NUMMEMORY) {
                printf("error: sw address out of range: %d\n", addr);
                exit(1);
            }
            state.mem[addr] = state.reg[regB];
            if (addr >= state.numMemory)
                state.numMemory = addr + 1;
            state.pc++;
        }
        else if (opcode == 4) { // beq
            int regA = (instruction >> 19) & 0x7;
            int regB = (instruction >> 16) & 0x7;
            int offset = convertNum(instruction & 0xFFFF);
            if (state.reg[regA] == state.reg[regB]) { // pc = current pc + 1 + offset
                state.pc = state.pc + 1 + offset;
            } else { // pc++
                state.pc++;
            }
        }
        else if (opcode == 5) { // jalr
            int regA = (instruction >> 19) & 0x7;
            int regB = (instruction >> 16) & 0x7;
            int temp = state.pc + 1; // PC+1 
            state.pc = state.reg[regA]; // jump to regA
            state.reg[regB] = temp; // save PC+1 to regB
        }
        else if (opcode == 6) { // halt
            instructionCount++;
            state.pc++;
            printf("machine halted\n");
            printf("total of %d instructions executed\n", instructionCount);
            printf("final state of machine:\n");
            printState(&state);
            fclose(filePtr);
            return 0;
        }
        else if (opcode == 7) { // noop
            state.pc++; // pc++
        }
        else {
            printf("error: Invalid opcode %d at pc %d\n", opcode, state.pc);
            exit(1);
        }
        instructionCount++;
    }

    fclose(filePtr);
    return(0);
}

void printState(stateType *statePtr)
{
    int i;
    printf("\n@@@\nstate:\n");
    printf("\tpc %d\n", statePtr->pc);
    printf("\tmemory:\n");
    for (i = 0; i < statePtr->numMemory; i++) {
        printf("\t\tmem[ %d ] %d\n", i, statePtr->mem[i]);
    }
    printf("\tregisters:\n");
    for (i = 0; i < NUMREGS; i++) {
        printf("\t\treg[ %d ] %d\n", i, statePtr->reg[i]);
    }
    printf("end state\n");
}

int convertNum(int num)
{
	/* convert a 16-bit number into a 32-bit Linux integer */
	if (num & (1 << 15)) {
		num -= (1 << 16);
	}
	return (num);
}
