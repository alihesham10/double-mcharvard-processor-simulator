#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "hardware.h"
#include "instructions.h"

// --- R-Format: print parsed fields ---
void packRFormat(word instruction) {
    int opcode = (instruction >> 12) & 0xF;
    int r1     = (instruction >>  6) & 0x3F;
    int r2     =  instruction        & 0x3F;
    printf(">> R-Format: Opcode=%d | R1=R%d | R2=R%d\n", opcode, r1, r2);
}

// --- I-Format: print parsed fields ---
void packIFormat(word instruction) {
    int opcode = (instruction >> 12) & 0xF;
    int r1     = (instruction >>  6) & 0x3F;
    int imm    =  instruction        & 0x3F;
    printf(">> I-Format: Opcode=%d | R1=R%d | IMM=%d\n", opcode, r1, imm);
}

// --- The Assembler/Parser ---
// Returns the number of instructions successfully loaded.
int loadAssembly(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("Error: Could not open %s\n", filename);
        return 0;
    }

    char line[100];
    int lineCount = 0;

    while (fgets(line, sizeof(line), file) && lineCount < INST_MEM_SIZE) {
        // Skip comments and blank lines
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;

        char* opStr  = strtok(line, " \n\r");
        char* r1Str  = strtok(NULL, " \n\r");
        char* r2Str  = strtok(NULL, " \n\r");

        if (!opStr || !r1Str || !r2Str) continue;

        int op = 0, r1 = 0, r2_imm = 0;
        int isIFormat = 0;

        // I-Format instructions
        if      (strcmp(opStr, "LDI")  == 0) { op = OP_LDI;  isIFormat = 1; }
        else if (strcmp(opStr, "BEQZ") == 0) { op = OP_BEQZ; isIFormat = 1; }
        else if (strcmp(opStr, "SAL")  == 0) { op = OP_SAL;  isIFormat = 1; }
        else if (strcmp(opStr, "SAR")  == 0) { op = OP_SAR;  isIFormat = 1; }
        else if (strcmp(opStr, "LB")   == 0) { op = OP_LB;   isIFormat = 1; }
        else if (strcmp(opStr, "SB")   == 0) { op = OP_SB;   isIFormat = 1; }
        // R-Format instructions
        else if (strcmp(opStr, "ADD")  == 0) { op = OP_ADD;  isIFormat = 0; }
        else if (strcmp(opStr, "SUB")  == 0) { op = OP_SUB;  isIFormat = 0; }
        else if (strcmp(opStr, "MUL")  == 0) { op = OP_MUL;  isIFormat = 0; }
        else if (strcmp(opStr, "AND")  == 0) { op = OP_AND;  isIFormat = 0; }
        else if (strcmp(opStr, "OR")   == 0) { op = OP_OR;   isIFormat = 0; }
        else if (strcmp(opStr, "JR")   == 0) { op = OP_JR;   isIFormat = 0; }
        else {
            printf("Warning: Unknown instruction '%s' — skipped.\n", opStr);
            continue;
        }

        r1 = atoi(r1Str + 1); // skip the 'R'

        if (isIFormat) {
            r2_imm = atoi(r2Str); // immediate (can be negative)
        } else {
            r2_imm = atoi(r2Str + 1); // skip the 'R'
        }

        // Pack into 16-bit word: [opcode(4)] [r1(6)] [r2/imm(6)]
        word final = 0;
        final |= ((word)(op     & 0xF)  << 12);
        final |= ((word)(r1     & 0x3F) <<  6);
        final |= ((word)(r2_imm & 0x3F)      );

        instructionMemory[lineCount++] = final;

        if (isIFormat) packIFormat(final);
        else           packRFormat(final);
    }

    fclose(file);
    return lineCount; // <-- caller uses this; no hardcoding needed
}

#endif