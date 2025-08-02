/* Assembler code fragment for LC-2K */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define MAXLABELS 1000
#define MAXLINELENGTH 1000

int readAndParse(FILE *, char *, char *, char *, char *, char *);
int isNumber(char *);
int parseReg(char *arg, int lineNumber); // check for non-integer register and register boundary
int checkOffset(int offsetField, int lineNumber); // check for offsetFields that does not fit in 16 bits
int checkValidLabel(char *label, int lineNumber); // check for valid label
int checkFillValue(int fillValue, int lineNumber); // check for valid fill value

int main(int argc, char *argv[]) 
{
	char *inFileString, *outFileString;
	FILE *inFilePtr, *outFilePtr;
	char label[MAXLINELENGTH], opcode[MAXLINELENGTH], arg0[MAXLINELENGTH], 
			 arg1[MAXLINELENGTH], arg2[MAXLINELENGTH];

	if (argc != 3) {
		printf("error: usage: %s <assembly-code-file> <machine-code-file>\n",
				argv[0]);
		exit(1);
	}

	inFileString = argv[1];
	outFileString = argv[2];

	inFilePtr = fopen(inFileString, "r");
	if (inFilePtr == NULL) {
		printf("error in opening %s\n", inFileString);
		exit(1);
	}
	outFilePtr = fopen(outFileString, "w");
	if (outFilePtr == NULL) {
		printf("error in opening %s\n", outFileString);
		exit(1);
	}

	/* TODO: Phase-1 label calculation */
    char labelsArr[MAXLABELS][MAXLINELENGTH];   // array which stores label names
    int labelAddresses[MAXLABELS];  // array which stores label addresses(line number)
    int numLabels = 0;  // currently saved number of labels
    int lineNumber = 0; // line number(address)

    while (readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2)) { // read and parse
        checkValidLabel(label, lineNumber); // check for valid label
        if (label[0] != '\0') { // if label is not empty
            // check for duplicated labels
            for (int i = 0; i < numLabels; i++) {
                if (strcmp(label, labelsArr[i]) == 0) {
                    fprintf(stderr, "error duplicated label: %s\n", label);
                    exit(1);
                }
            }
            strcpy(labelsArr[numLabels], label);    // save current label
            labelAddresses[numLabels] = lineNumber; // save address(line number) for current corresponding label
            numLabels++;    // currently saved labels + 1
        }
        lineNumber++;   // line number + 1
    }

	/* this is how to rewind the file ptr so that you start reading from the
		 beginning of the file */
	rewind(inFilePtr);

	/* TODO: Phase-2 generate machine codes to outfile */

	int machineCode;    // temporary variable for encoded machine code 

    lineNumber = 0;    // address(line number) reinitialize
    while (readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2)) {  // read and parse
        if (strcmp(opcode, "add") == 0) {
            // R-type add : add destReg regA regB 
            int regA = parseReg(arg1, lineNumber);
            int regB = parseReg(arg2, lineNumber);
            int destReg = parseReg(arg0, lineNumber);
            machineCode = (0 << 25) | (0 << 22) | (regA << 19) | (regB << 16) | destReg; // logical shift! (unused | opcode | regA | regB | unused | destReg)
        } else if (strcmp(opcode, "nor") == 0) {
            // R-type nor : nor destReg regA regB
            int regA = parseReg(arg1, lineNumber);
            int regB = parseReg(arg2, lineNumber);
            int destReg = parseReg(arg0, lineNumber);
            machineCode = (0 << 25) | (1 << 22) | (regA << 19) | (regB << 16) | destReg; // logical shift! (unused | opcode | regA | regB | unused | destReg)
        } else if (strcmp(opcode, "lw") == 0) {
            // I-type lw : lw regA regB offsetField
            int regA = parseReg(arg0, lineNumber);
            int regB = parseReg(arg1, lineNumber);
            int offsetField;

            // check for symbolic label
            if (isNumber(arg2)) { // if it is not symbolic label
                offsetField = atoi(arg2);
            } else { // if it is symbolic label
                int found = 0;
                // search for symbolic label
                for (int i = 0; i < numLabels; i++) {
                    if (strcmp(arg2, labelsArr[i]) == 0) {
                        offsetField = labelAddresses[i];
                        found = 1;
                        break;
                    }
                }
                // not found
                if (!found) {
                    fprintf(stderr, "error: undefined label %s\n", arg2);
                    exit(1);
                }
            }
            offsetField = checkOffset(offsetField, lineNumber); // check for valid offset field
            machineCode = (0 << 25) | (2 << 22) | (regA << 19) | (regB << 16) | (offsetField & 0xFFFF); // logical shift! (unused | opcode | regA | regB | offsetField)
        } else if (strcmp(opcode, "sw") == 0) {
            // I-type sw : sw regA regB offsetField
            int regA = parseReg(arg0, lineNumber);
            int regB = parseReg(arg1, lineNumber);
            int offsetField;

            // check for symbolic label
            if (isNumber(arg2)) { // if it is not symbolic label
                offsetField = atoi(arg2);
            } else { // if it is symbolic label
                int found = 0;
                // search for symbolic label
                for (int i = 0; i < numLabels; i++) {
                    if (strcmp(arg2, labelsArr[i]) == 0) {
                        offsetField = labelAddresses[i];
                        found = 1;
                        break;
                    }
                }
                // not found
                if (!found) {
                    fprintf(stderr, "error: undefined label %s\n", arg2);
                    exit(1);
                }
            }
            offsetField = checkOffset(offsetField, lineNumber); // check for valid offset field
            machineCode = (0 << 25) | (3 << 22) | (regA << 19) | (regB << 16) | (offsetField & 0xFFFF); // logical shift! (unused | opcode | regA | regB | offsetField)
        } else if (strcmp(opcode, "beq") == 0) { // if regA and regB have the same values, jump to PC+1+offset
            // I-type beq : beq regA regB offsetField
            int regA = parseReg(arg0, lineNumber);
            int regB = parseReg(arg1, lineNumber);
            int offsetField; // FOR BEQ, ADDRESS SHOULD BE CALCULATED WITH RELATIVE OFFSET
            // check for symbolic label
            if (isNumber(arg2)) { // if it is not symbolic label 
                offsetField = atoi(arg2); // THIS IS ALREADY RELATIVE OFFSET
            } else { // if it is symbolic label
                int found = 0;
                // search for symbolic label
                for (int i = 0; i < numLabels; i++) {
                    if (strcmp(arg2, labelsArr[i]) == 0) {
                        // relative offset : target_address - (PC + 1). In example code, start label is in 2nd idx, beq operation in 4th idx, which results 2-(4+1) = -3
                        offsetField = labelAddresses[i] - (lineNumber + 1);
                        found = 1;
                        break;
                    }
                }
                // not found
                if (!found) {
                    fprintf(stderr, "error: undefined label %s\n", arg2);
                    exit(1);
                }
            }
            offsetField = checkOffset(offsetField, lineNumber); // check for valid offset field
            machineCode = (0 << 25) | (4 << 22) | (regA << 19) | (regB << 16) | (offsetField & 0xFFFF); // logical shift! (unused | opcode | regA | regB | offsetField)
        } else if (strcmp(opcode, "jalr") == 0) { // stores PC+1 to regB and jumps to regA
            // J-type jalr : jalr regA regB
            int regA = parseReg(arg0, lineNumber);
            int regB = parseReg(arg1, lineNumber);
            machineCode = (0 << 25) | (5 << 22) | (regA << 19) | (regB << 16); // logical shift! (unused | opcode | regA | regB)
        } else if (strcmp(opcode, "halt") == 0) {
            // O-type halt : halt
            machineCode = (0 << 25) | (6 << 22); // logical shift! (unused | opcode)
        } else if (strcmp(opcode, "noop") == 0) {
            // O-type noop : noop
            machineCode = (0 << 25) | (7 << 22); // logical shift! (unused | opcode)
        } else if (strcmp(opcode, ".fill") == 0) {
            // .fill : .fill value
            // value can be either number or symbolic label
            int fillValue;
            // check for symbolic label
            if (isNumber(arg0)) {
                fillValue = atoi(arg0);
            } else { // if it is symbolic label
                int found = 0;
                // search for symbolic label
                for (int i = 0; i < numLabels; i++) {
                    if (strcmp(arg0, labelsArr[i]) == 0) {
                        fillValue = labelAddresses[i];
                        found = 1;
                        break;
                    }
                }
                // not found
                if (!found) {
                    fprintf(stderr, "error: undefined label %s\n", arg0);
                    exit(1);
                }
            }
            fillValue = checkFillValue(fillValue, lineNumber);
            machineCode = fillValue;
        } else {
            fprintf(stderr, "error: undefined opcode %s at address %d\n", opcode, lineNumber);
            exit(1);
        }
        
        // write machine code to file
        fprintf(outFilePtr, "%d\n", machineCode);
        lineNumber++; // next line
    }

	if (inFilePtr) {
		fclose(inFilePtr);
	}
	if (outFilePtr) {
		fclose(outFilePtr);
	}
	return(0);
}

/*
 * Read and parse a line of the assembly-language file.  Fields are returned
 * in label, opcode, arg0, arg1, arg2 (these strings must have memory already
 * allocated to them).
 *
 * Return values:
 *     0 if reached end of file
 *     1 if all went well
 *
 * exit(1) if line is too long.
 */
int readAndParse(FILE *inFilePtr, char *label, char *opcode, char *arg0,
		char *arg1, char *arg2)
{
	char line[MAXLINELENGTH];
	char *ptr = line;

	/* delete prior values */
	label[0] = opcode[0] = arg0[0] = arg1[0] = arg2[0] = '\0';

	/* read the line from the assembly-language file */
	if (fgets(line, MAXLINELENGTH, inFilePtr) == NULL) {
		/* reached end of file */
		return(0);
	}

	/* check for line too long (by looking for a \n) */
	if (strchr(line, '\n') == NULL) {
		/* line too long */
		printf("error: line too long\n");
		exit(1);
	}

	/* is there a label? */
	ptr = line;
	if (sscanf(ptr, "%[^\t\n\r ]", label)) {
		/* successfully read label; advance pointer over the label */
		ptr += strlen(label);
	}

	/*
	 * Parse the rest of the line.  Would be nice to have real regular
	 * expressions, but scanf will suffice.
	 */
	sscanf(ptr, "%*[\t\n\r ]%[^\t\n\r ]%*[\t\n\r ]%[^\t\n\r ]%*[\t\n\r ]%"
			"[^\t\n\r ]%*[\t\n\r ]%[^\t\n\r ]", opcode, arg0, arg1, arg2);
	return(1);
}

int isNumber(char *string)
{
	/* return 1 if string is a number */
	int i;
	return( (sscanf(string, "%d", &i)) == 1);
}

// check for non-integer register and register boundary
int parseReg(char *arg, int lineNumber) {
    if (!isNumber(arg)) {
        fprintf(stderr, "error: non-integer register %s at address %d\n",
                arg, lineNumber);
        exit(1);
    }
    int reg = atoi(arg);
    if (reg < 0 || reg > 7) {
        fprintf(stderr, "error: register %d out of range at address %d\n",
                reg, lineNumber);
        exit(1);
    }
    return reg;
}

// check for offsetFields that does not fit in 16 bits
int checkOffset(int offsetField, int lineNumber) {
    // 16-bit signed  –2^15 ~ 2^15–1
    if (offsetField < -32768 || offsetField >  32767) {
        fprintf(stderr,
                "error: offsetField %d out of 16-bit range at address %d\n",
                offsetField, lineNumber);
        exit(1);
    }
    return offsetField;
}

// check for valid label
int checkValidLabel(char *label, int lineNumber) {
    int len = strlen(label);
    // empty label
    if (len == 0) return 1;

    // label must be up to 6 characters
    if (len > 6) {
        fprintf(stderr, "error: label '%s' too long at address %d\n",
                label, lineNumber);
        exit(1);
    }
    // label must start with alphabet
    char c = label[0];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) {
        fprintf(stderr, "error: label '%s' must start with alphabet at address %d\n",
                label, lineNumber);
        exit(1);
    }
    // rest part can also be numbers too
    for (int i = 1; i < len; i++) {
        c = label[i];
        if (!((c >= 'A' && c <= 'Z')
           || (c >= 'a' && c <= 'z')
           || (c >= '0' && c <= '9'))) {
            fprintf(stderr, "error: label '%s' contains invalid character at address %d\n",
                    label, lineNumber);
            exit(1);
        }
    }
    return 1;
}

// check for valid fill value
int checkFillValue(int fillValue, int lineNumber) {
    // 32-bit signed  –2^31 ~ 2^31–1
    if (fillValue < -2147483648 || fillValue > 2147483647) {
        fprintf(stderr,
                "error: .fill value %d out of 32-bit range at address %d\n",
                fillValue, lineNumber);
        exit(1);
    }
    return fillValue;
}