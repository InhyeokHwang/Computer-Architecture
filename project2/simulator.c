/* Project 2: Pipelined Simulator */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Machine Definitions
#define NUMMEMORY 65536 // maximum number of data words in memory
#define NUMREGS 8 // number of machine registers
#define HYU_ITE2031

#define ADD 0
#define NOR 1
#define LW 2
#define SW 3
#define BEQ 4
#define JALR 5 // will not implemented for Project 3
#define HALT 6
#define NOOP 7

const char* opcode_to_str_map[] = {
	"add",
	"nor",
	"lw",
	"sw",
	"beq",
	"jalr",
	"halt",
	"noop"
};

#define NOOPINSTR 0x1c00000

typedef struct IFIDStruct {
	int pc;
	int instr;
} IFIDType;

typedef struct IDEXStruct {
	int pc;
	int instr;
	int opcode;
	int registerRs;
	int registerRt;
	int registerRd;
	int offset;
	int valA;
	int valB;
	int memRead; 
	int memWrite; 
	int regWrite; 
} IDEXType;

typedef struct EXMEMStruct {
	int pc;
	int instr;
	int opcode;
	int valA;
	int valB;
	int registerRd;
	int aluResult;
	int writeData; // 쓸 데이터
	int memRead; 
	int memWrite; 
	int regWrite; // 레지스터 쓰기 신호
} EXMEMType;

typedef struct MEMWBStruct {
	int pc;
	int instr;
	int opcode;
	int registerRd;
	int writeData; // 쓸 데이터
	int regWrite; // 레지스터 쓰기 신호이자 쓰는 레지스터 대상 번호로 사용
} MEMWBType;

typedef struct stateStruct {
	int pc;
	int* instrMem; // instruction memory
	int* dataMem; // data memory
	int reg[NUMREGS]; // registers total of 8
	IFIDType IFID;
	IDEXType IDEX;
	EXMEMType EXMEM;
	MEMWBType MEMWB;
} stateType;

static inline int opcode(int instruction) {
	return instruction >> 22;
}

static inline int rs_field(int instruction) {
	return (instruction >> 19) & 0x7;
}

static inline int rt_field(int instruction) {
	return (instruction >> 16) & 0x7;
}

static inline int rd_field(int instruction) {
	return instruction & 0x7;
}

static inline int offset_field(int instruction) {
	return instruction & 0xFFFF;
}

// convert a 16-bit number into a 32-bit Linux integer
static inline int convertNum(int num) {
	return num - ( (num & (1 << 15)) ? 1 << 16 : 0 );
}

int doALU(int opcode, int src0, int src1) {
	switch (opcode) {
		case ADD: case LW: case SW: case BEQ:
			return src0 + src1;
		case NOR:
			return ~(src0 | src1);
		default:
			return 0;
	}
}

void forwardForALU(stateType* state, int* srcA, int* srcB, int* valB) {
#ifdef HYU_ITE2031
	// TODO: Implement

	int rs = state->IDEX.registerRs;
	int rt = state->IDEX.registerRt;


    // EX/MEM 포워딩 (직전 r-type)
    if (state->EXMEM.regWrite
        && !state->EXMEM.memRead
        && state->EXMEM.registerRd != 0) {
        if (state->EXMEM.registerRd == rs) {
            *srcA = state->EXMEM.aluResult;
        }
        if (state->EXMEM.registerRd == rt) {
            *srcB = state->EXMEM.aluResult;
        }
    }

	// MEM/WB -> EX forwarding (직전 직전 lw 또는 r-type)
	if (state->MEMWB.regWrite
		&& state->MEMWB.registerRd != 0) {
		// 아직 EX/MEM 이 덮어쓰지 않았다면 -> srcA, srcB 가 아직 IDEX.valA/valB 와 같을 때만 (double data hazard 방지)
		if (state->MEMWB.registerRd == rs
			&& *srcA == state->IDEX.valA) {
			*srcA = state->MEMWB.writeData;
		}
		if (state->MEMWB.registerRd == rt
			&& *srcB == state->IDEX.valB) {
			*srcB = state->MEMWB.writeData;
		}
	}

    // 기본: IDEX에 저장된 값 사용
    if (*srcA == 0) {
        *srcA = state->IDEX.valA;
    }
    if (*srcB == 0) {
        *srcB = state->IDEX.valB;
    }

    // LW -> SW 용 store-data 포워딩, srcB 는 EX stage 의 두 번째 ALU 입력으로 쓰이지만, 
	// 그 자리에 rt 레지스터의 값을 최종적으로 넣어 두었기 때문에, *valB = *srcB; 만 해 주면 SW 의 store‐data 가 LW 로 포워딩된 최신 rt 값이 됨
    *valB = *srcB;
#endif //HYU_ITE2031
}

void forwardForBeq(stateType* state, int registerRs, int registerRt, int* srcA, int* srcB) {
#ifdef HYU_ITE2031
	// TODO: Implement
	*srcA = state->reg[registerRs];
	*srcB = state->reg[registerRt];

	int tmpA = *srcA;
	int tmpB = *srcB;

	// EX/MEM 포워딩 (직전 직전 r-type)
	if (state->EXMEM.regWrite
		&& !state->EXMEM.memRead
		&& state->EXMEM.registerRd != 0) {
		if (state->EXMEM.registerRd == registerRs) {
			*srcA = state->EXMEM.aluResult;
		}
		if (state->EXMEM.registerRd == registerRt) {
			*srcB = state->EXMEM.aluResult;
		}
	}

	// MEM/WB -> EX forwarding (직전 직전 직전 이 lw 또는 R-type)
	if (state->MEMWB.regWrite && state->MEMWB.registerRd != 0) {
		if (state->MEMWB.registerRd == registerRs
			&& *srcA == tmpA) { // 쓰기 대상이 rs이면서 double data hazard 고려
			*srcA = state->MEMWB.writeData;
		}
		if (state->MEMWB.registerRd == registerRt
			&& *srcB == tmpB) { // 쓰기 대상이 rt이면서 double data hazard 고려
			*srcB = state->MEMWB.writeData;
		}
	}
	#endif //HYU_ITE2031
}

int detectDataHazard(stateType* state) {
#ifdef HYU_ITE2031
	// TODO: Implement
    int instrIF = state->IFID.instr;
    int ifOp    = opcode(instrIF);
    int ifRs    = rs_field(instrIF);
    int ifRt    = rt_field(instrIF);

    // EX/MEM 단계에서 LW -> BEQ 용 2nd stall
    if (state->EXMEM.memRead // EX/MEM에 아직 LW가 MEM 중
     && ifOp == BEQ
     && (state->EXMEM.registerRd == ifRs
      || state->EXMEM.registerRd == ifRt)) {
        return 1;
    }

    // ID/EX 단계에서 load-use hazard
    if (state->IDEX.opcode == LW) {
        int destReg = state->IDEX.registerRt;// LW 목적지(rt)
        if (ifOp == SW) {
            // SW: store-data(rt)는 forwarding, 주소(rs)만 stall
            if (destReg == ifRs) {
                return 1;
            }
        } else {
            // R-type, LW, BEQ 등: rs/rt 모두 검사
            if (destReg == ifRs || destReg == ifRt) {
                return 1;
            }
        }
    }

	// ID/EX 단계에서 R-type -> BEQ hazard (1사이클 스톨)
	if ((state->IDEX.opcode == ADD || state->IDEX.opcode == NOR)
	&& ifOp == BEQ) {
		int destReg = state->IDEX.registerRd; // R-type 목적지(rd)
		if (destReg == ifRs || destReg == ifRt) {
			return 1;
		}
	}

    return 0;
#endif //HYU_ITE2031
}

int detectControlHazard(stateType* state) {
#ifdef HYU_ITE2031
	// TODO: Implement
	int instrID = state->IFID.instr;
	int opID    = opcode(instrID);
	int rs = rs_field(instrID);
	int rt = rt_field(instrID);
	int srcA = 0;
	int srcB = 0;
	forwardForBeq(state, rs, rt, &srcA, &srcB);
    if (opID == BEQ) {  
        // 브랜치 테이큰
        if (srcA == srcB) {
            return 1;
        }
    }
    return 0;
#endif //HYU_ITE2031
}

void printState(stateType*);
void printInstruction(int);
void readMachineCode(stateType*, char*);

unsigned int cycles = 0;
unsigned int numMemory = 0;
int mem[NUMMEMORY] = {0, };
stateType states[2] = {0, };

int main(int argc, char *argv[]) {
	int stalled, branched, halted;
	int pc, instr, srcA, srcB, valB;
	stateType *currState, *nextState; // pipeline state in current cycle, pipeline state in next cycle

	if (argc != 2) {
		printf("error: usage: %s <machine-code file>\n", argv[0]);
		exit(1);
	}

	// TODO: Initialize state here
#ifdef HYU_ITE2031
    currState = &states[0];
    nextState = &states[1];

    currState->instrMem = (int*) malloc(sizeof(int) * NUMMEMORY);
    currState->dataMem = (int*) malloc(sizeof(int) * NUMMEMORY);
    if (!currState->instrMem || !currState->dataMem) {
        printf("memory allocation error\n");
        exit(1);
    }

    // 초기화 코드
    memset(currState->dataMem, 0, sizeof(int) * NUMMEMORY);
    memset(currState->reg, 0, sizeof(int) * NUMREGS);

	// 읽기
    readMachineCode(currState, argv[1]);

	stalled = 0;
	branched = 0;
	halted = 0;

	pc = 0; 
	instr = 0; 
	srcA = 0; 
	srcB = 0; 
	valB = 0;

    currState->pc = 0;
    currState->IFID.pc = 0;
    currState->IFID.instr = NOOPINSTR;

    currState->IDEX.pc = 0;
    currState->IDEX.instr = NOOPINSTR;
    currState->IDEX.opcode = NOOP;
    currState->IDEX.registerRs = 0;
    currState->IDEX.registerRt = 0;
    currState->IDEX.registerRd = 0;
    currState->IDEX.offset = 0;
    currState->IDEX.valA = 0;
    currState->IDEX.valB = 0;
    currState->IDEX.memRead = 0;
    currState->IDEX.memWrite = 0;
    currState->IDEX.regWrite = 0;

    currState->EXMEM.pc = 0;
    currState->EXMEM.instr = NOOPINSTR;
    currState->EXMEM.opcode = NOOP;
    currState->EXMEM.valA = 0;
    currState->EXMEM.valB = 0;
    currState->EXMEM.registerRd = 0;
    currState->EXMEM.aluResult = 0;
    currState->EXMEM.writeData = 0;
    currState->EXMEM.memRead = 0;
    currState->EXMEM.memWrite = 0;
    currState->EXMEM.regWrite = 0;

    currState->MEMWB.pc = 0;
    currState->MEMWB.instr = NOOPINSTR;
    currState->MEMWB.opcode = NOOP;
    currState->MEMWB.registerRd = 0;
    currState->MEMWB.writeData = 0;
    currState->MEMWB.regWrite = 0;

    memcpy(nextState, currState, sizeof(stateType));
#endif //HYU_ITE2031
	// continue unless instruction in previous cycle at MEM/WB was HALT
	while (opcode(currState->MEMWB.instr) != HALT) { 
		printState(currState);
		cycles++;

#ifdef HYU_ITE2031
		/* ------------------ Hazard Detection ----------------- */
		stalled = detectDataHazard(currState);
		branched = detectControlHazard(currState); // EX/MEM opcode == BEQ 
		
		// pc 는 currState pc
		pc = currState->pc;
		instr = currState->instrMem[pc];
		/* ---------------------- IF stage --------------------- */
		if (currState->instrMem[pc] == 0){ // 읽어 들이는 부분이 끝인 경우
			nextState->IFID.instr = NOOPINSTR;
			nextState->IFID.pc    = pc + 1;
			nextState->pc         = pc + 1;
		}else if (!halted) {
			if (stalled) {
				// 1 사이클 버블
				nextState->pc         = pc;
				nextState->IFID       = currState->IFID;
			}
			else if (branched) {
				// 브랜치 flush
				nextState->IFID.instr = NOOPINSTR;
				nextState->IFID.pc    = 0;
			}
			else {
				if (opcode(instr) == HALT) {
					halted = 1;
					nextState->IFID.instr = instr;  
					nextState->IFID.pc    = pc + 1;
					nextState->pc         = pc + 1;     
				} else {
					// 일반 fetch
					nextState->pc         = pc + 1;
					nextState->IFID.instr = instr;
					nextState->IFID.pc    = pc + 1;
				}
			}
		} else {
			nextState->pc         = pc + 1;
			nextState->IFID.instr = instr;
			nextState->IFID.pc    = pc + 1;
		}

		/* ---------------------- ID stage --------------------- */
		int instrID = currState->IFID.instr;
		int opID    = opcode(instrID);


		if (stalled) { 
			//IDEX만 NOP 주입 (버블)
			nextState->IDEX.pc        = 0;
			nextState->IDEX.instr     = NOOPINSTR;
			nextState->IDEX.opcode    = NOOP;
			nextState->IDEX.registerRs= 0;
			nextState->IDEX.registerRt= 0;
			nextState->IDEX.registerRd= 0;
			nextState->IDEX.offset    = 0;
			nextState->IDEX.valA      = 0;
			nextState->IDEX.valB      = 0;
			nextState->IDEX.memRead   = 0;
			nextState->IDEX.memWrite  = 0;
			nextState->IDEX.regWrite  = 0;
		}
		else {
			int rs = rs_field(instrID);
			int rt = rt_field(instrID);
			int rd = rd_field(instrID);

			int regA = currState->reg[rs];
			int regB = currState->reg[rt];
			// 바로 직전에 WB에서 쓴 레지스터라면, 그 데이터를 덮어쓰기
			if (currState->MEMWB.regWrite && currState->MEMWB.registerRd == rs) {
				regA = currState->MEMWB.writeData;
			}
			if (currState->MEMWB.regWrite && currState->MEMWB.registerRd == rt) {
				regB = currState->MEMWB.writeData;
			}
			nextState->IDEX.valA = regA;
			nextState->IDEX.valB = regB;

			// LW는 valB가 필요 없으니 0으로 설정
			if (opID == LW) {
				nextState->IDEX.valB = 0;
			}

			// 정상 또는 BEQ용 두 번째 사이클 디코드
			nextState->IDEX.pc     = currState->IFID.pc;
			nextState->IDEX.instr  = instrID;
			nextState->IDEX.opcode = opID;
			nextState->IDEX.registerRs = rs;
			nextState->IDEX.registerRt = rt;
			if (opID == ADD || opID == NOR)
				nextState->IDEX.registerRd = rd;
			else if(opID == LW || opID == SW)
				nextState->IDEX.registerRd = rt; //lw나 sw는 registerRd 필드를 rt필드처럼 사용할 것이다.
			else
				nextState->IDEX.registerRd = 0;
			
			if (opID == LW || opID == SW || opID == BEQ)
				nextState->IDEX.offset = convertNum(offset_field(instrID));
			else
				nextState->IDEX.offset = 0;
			nextState->IDEX.memRead  = (opID == LW);
			nextState->IDEX.memWrite = (opID == SW);
			nextState->IDEX.regWrite = (opID == ADD || opID == NOR || opID == LW);

			if (opID == BEQ) {
				// BEQ 용으로 값 포워딩
				srcA = srcB = 0;
				forwardForBeq(currState, rs, rt, &srcA, &srcB);
				nextState->IDEX.valA = srcA;
				nextState->IDEX.valB = srcB;
		
				// 분기 판정 & 플러시
				int targetPC = nextState->IDEX.pc + nextState->IDEX.offset;
				if (srcA == srcB) {
					nextState->pc = targetPC;
					branched = 1;
					// IF/ID 플러시
					nextState->IFID.instr = NOOPINSTR;
					nextState->IFID.pc    = 0;
				}
			}
		}
		/* ---------------------- EX stage --------------------- */
		int ex_op = currState->IDEX.opcode;

		if (ex_op == HALT) {
			// HALT 그대로 전파
			nextState->EXMEM.pc       = currState->IDEX.pc;
			nextState->EXMEM.instr    = currState->IDEX.instr;
			nextState->EXMEM.opcode   = HALT;
			nextState->EXMEM.valA     = 0;
			nextState->EXMEM.valB     = 0;
			nextState->EXMEM.registerRd = 0;
			nextState->EXMEM.aluResult = 0;
			nextState->EXMEM.memRead   = 0;
			nextState->EXMEM.memWrite  = 0;
			nextState->EXMEM.regWrite  = 0;
			nextState->EXMEM.writeData = 0;
		}
		else if (ex_op == NOOP) {
			// NOOP 그대로 전파
			nextState->EXMEM.pc       = currState->IDEX.pc;
			nextState->EXMEM.instr    = NOOPINSTR;
			nextState->EXMEM.opcode   = NOOP;
			nextState->EXMEM.valA     = 0;
			nextState->EXMEM.valB     = 0;
			nextState->EXMEM.registerRd = 0;
			nextState->EXMEM.aluResult = 0;
			nextState->EXMEM.memRead   = 0;
			nextState->EXMEM.memWrite  = 0;
			nextState->EXMEM.regWrite  = 0;
			nextState->EXMEM.writeData = 0;
		}
		else {
			// forwarding 으로 ALU 입력과 store-data 준비
			srcA = srcB = valB = 0;
			forwardForALU(currState, &srcA, &srcB, &valB);
			// ALU 두 번째 피연산자 결정
			int aluIn2;
			if (ex_op == LW || ex_op == SW) {
				aluIn2 = currState->IDEX.offset;
			} else {
				// ADD/NOR/BEQ/NOOP 등은 srcB를 그대로
				aluIn2 = srcB;
			}
	
			// ALU 연산
			int aluOut = doALU(ex_op, srcA, aluIn2);
	
			// EXMEM에 결과 전파
			nextState->EXMEM.pc         = currState->IDEX.pc;
			nextState->EXMEM.instr      = currState->IDEX.instr;
			nextState->EXMEM.opcode     = ex_op;
			nextState->EXMEM.valA       = srcA;
			nextState->EXMEM.valB       = valB;
			nextState->EXMEM.aluResult  = aluOut;
			nextState->EXMEM.registerRd = currState->IDEX.registerRd;
			nextState->EXMEM.memRead    = currState->IDEX.memRead;
			nextState->EXMEM.memWrite   = currState->IDEX.memWrite;
			nextState->EXMEM.regWrite   = currState->IDEX.regWrite;
			nextState->EXMEM.writeData  = valB;
		}
	
		/* --------------------- MEM stage --------------------- */
		int mem_op    = currState->EXMEM.opcode;

		if (mem_op == HALT) {
			// HALT를 MEMWB로 그대로 전파
			nextState->MEMWB.pc         = currState->EXMEM.pc;
			nextState->MEMWB.instr      = currState->EXMEM.instr; // HALT
			nextState->MEMWB.opcode     = HALT;
			nextState->MEMWB.registerRd = 0;
			nextState->MEMWB.writeData  = 0;
			nextState->MEMWB.regWrite   = 0;
		}
		else {
			nextState->MEMWB.pc         = currState->EXMEM.pc;
			nextState->MEMWB.instr      = currState->EXMEM.instr;
			nextState->MEMWB.opcode     = mem_op;
			nextState->MEMWB.registerRd = currState->EXMEM.registerRd;
			nextState->MEMWB.regWrite   = currState->EXMEM.regWrite;

			if (currState->EXMEM.memRead) {
				// LW
				nextState->MEMWB.writeData = currState->dataMem[currState->EXMEM.aluResult];
			}
			else if (currState->EXMEM.memWrite) {
				// SW: LW 용 sw 포워딩
				int addr     = currState->EXMEM.aluResult;
				int storeVal = currState->EXMEM.writeData;
			
				int swRt = rt_field(currState->EXMEM.instr);
			
				if (currState->MEMWB.regWrite
				 && opcode(currState->MEMWB.instr) == LW
				 && currState->MEMWB.registerRd == swRt) {
					storeVal = currState->MEMWB.writeData;
				}
			
				currState->dataMem[addr]      = storeVal;
				nextState->MEMWB.writeData    = 0;
			}
			else {
				nextState->MEMWB.writeData = currState->EXMEM.aluResult;
			}
		}

		/* ---------------------- WB stage --------------------- */
		int wb_op = currState->MEMWB.opcode;
		int wb_rd = currState->MEMWB.registerRd;
		if (wb_op == HALT) {
			// 이 순간 루프 종료 조건이 만족되어 다음 반복에서 빠져나감
		}
		else if (currState->MEMWB.regWrite) {
			// 레지스터 파일에 쓰기
			nextState->reg[wb_rd] = currState->MEMWB.writeData;
		}

		/* ------------------------ END ------------------------ */
#endif //HYU_ITE2031

		// update state
		memcpy(currState->reg, nextState->reg, 
				sizeof(currState->reg[0]) * NUMREGS);
		currState = states + (cycles % 2);
		nextState = states + ((cycles + 1) % 2);
	}
	printf("Machine halted\n");
	printf("Total of %d cycles executed\n", cycles);
	printf("Final state of machine:\n");
	printState(currState);
}

/*
 * DO NOT MODIFY ANY OF THE CODE BELOW.
 */

void printInstruction(int instr) {
	const char* instr_opcode_str;
	int instr_opcode = opcode(instr);
	if (ADD <= instr_opcode && instr_opcode <= NOOP) {
		instr_opcode_str = opcode_to_str_map[instr_opcode];
	}

	switch (instr_opcode) {
		case ADD:
		case NOR:
			printf("%s %d %d %d", instr_opcode_str, rd_field(instr), 
					rs_field(instr), rt_field(instr));
			break;
		case LW:
		case SW:
		case BEQ:
			printf("%s %d %d %d", instr_opcode_str, rs_field(instr), rt_field(instr), 
					convertNum(offset_field(instr)));
			break;
		case JALR:
			printf("%s %d %d", instr_opcode_str, rs_field(instr), rt_field(instr));
			break;
		case HALT:
		case NOOP:
			printf("%s", instr_opcode_str);
			break;
		default:
			printf(".fill %d", instr);
			return;
	}
}

void printState(stateType *statePtr) {
	printf("\n@@@\n");
	printf("state before cycle %d starts:\n", cycles);
	printf("\tpc = %d\n", statePtr->pc);

	printf("\tdata memory:\n");
	for (int i=0; i < numMemory; i++) {
		printf("\t\tdataMem[ %d ] = %d\n", i, statePtr->dataMem[i]);
	}
	printf("\tregisters:\n");
	for (int i=0; i < NUMREGS; i++) {
		printf("\t\treg[ %d ] = %d\n", i, statePtr->reg[i]);
	}

	// IF/ID
	printf("\tIF/ID pipeline register:\n");
	printf("\t\tpc = %d", statePtr->IFID.pc);
	if (opcode(statePtr->IFID.instr) == NOOP && !statePtr->IFID.pc) {
		printf(" (Don't Care)");
	}
	printf(", instruction = %d (", statePtr->IFID.instr);
	printInstruction(statePtr->IFID.instr);
	printf(")\n");

	// ID/EX
	int idexOp = opcode(statePtr->IDEX.instr);
	printf("\tID/EX pipeline register:\n");
	printf("\t\tpc = %d", statePtr->IDEX.pc);
	if (idexOp == NOOP && !statePtr->IDEX.pc) {
		printf(" (Don't Care)");
	}
	printf(", instruction = %d (", statePtr->IDEX.instr);
	printInstruction(statePtr->IDEX.instr);
	printf(")\n");
	printf("\t\treadRegRs = %d", statePtr->IDEX.registerRs);
	if (idexOp >= HALT || idexOp < 0) {
		printf(" (Don't Care)");
	}
	printf("\n");
	printf("\t\treadRegRt = %d", statePtr->IDEX.registerRt);
	if (idexOp > BEQ || idexOp < 0) {
		printf(" (Don't Care)");
	}
	printf("\n");
	if (idexOp <= NOR) {
		printf("\t\treadRegRd = %d\n", statePtr->IDEX.registerRd);
	} else if (idexOp <= BEQ) {
		printf("\t\toffset = %d\n", statePtr->IDEX.offset);
	}

	// EX/MEM
	int exmemOp = opcode(statePtr->EXMEM.instr);
	printf("\tEX/MEM pipeline register:\n");
	printf("\t\tpc = %d", statePtr->EXMEM.pc);
	if (exmemOp == NOOP && !statePtr->EXMEM.pc) {
		printf(" (Don't Care)");
	}
	printf(", instruction = %d (", statePtr->EXMEM.instr);
	printInstruction(statePtr->EXMEM.instr);
	printf(")\n");
	printf("\t\tbranchTarget %d", statePtr->EXMEM.pc
			+ convertNum(offset_field(statePtr->EXMEM.instr)));
	if (exmemOp != BEQ) {
		printf(" (Don't Care)");
	}
	printf("\n");
	printf("\t\taluResult = %d", statePtr->EXMEM.aluResult);
	if (exmemOp > SW || exmemOp < 0) {
		printf(" (Don't Care)");
	}
	printf("\n");

	// MEM/WB
	int memwbOp = opcode(statePtr->MEMWB.instr);
	printf("\tMEM/WB pipeline register:\n");
	printf("\t\tpc = %d", statePtr->MEMWB.pc);
	if (memwbOp == NOOP && !statePtr->MEMWB.pc) {
		printf(" (Don't Care)");
	}
	printf(", instruction = %d (", statePtr->MEMWB.instr);
	printInstruction(statePtr->MEMWB.instr);
	printf(")\n");
	printf("\t\twriteRegRd = %d", statePtr->MEMWB.registerRd);
	if (!statePtr->MEMWB.regWrite) {
		printf(" (Don't Care)");
	}
	printf("\n");
	printf("\t\twriteData = %d", statePtr->MEMWB.writeData);
	if (!statePtr->MEMWB.regWrite) {
		printf(" (Don't Care)");
	}
	printf("\n");

	printf("end state\n");
	fflush(stdout);
}

// File: MAXLINELENGTH is the max number of characters we read
#define MAXLINELENGTH 1000 

void readMachineCode(stateType *state, char* filename) {
	char line[MAXLINELENGTH];
	FILE *filePtr = fopen(filename, "r");
	if (filePtr == NULL) {
		printf("error: can't open file %s", filename);
		exit(1);
	}

	printf("instruction memory:\n");
	for (; fgets(line, MAXLINELENGTH, filePtr) != NULL; numMemory++) {
		if (sscanf(line, "%d", &state->instrMem[numMemory]) != 1) {
			printf("error in reading address %d\n", numMemory);
			exit(1);
		}
		printf("\tinstrMem[ %d ]\t= 0x%08x\t= %d\t= ", numMemory, 
				state->instrMem[numMemory], state->instrMem[numMemory]);
		printInstruction(state->dataMem[numMemory] = state->instrMem[numMemory]);
		printf("\n");
	}
}
