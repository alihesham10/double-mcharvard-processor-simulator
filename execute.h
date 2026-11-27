#ifndef EXECUTE_H
#define EXECUTE_H

#include <stdio.h>
#include <stdint.h>
#include "hardware.h"
#include "instructions.h"

// ===============================
// SREG Flag Bit Positions
// ===============================
// Bits 7:5 must always stay 0
// We use only bits 4:0
#define C_FLAG 4   // Carry
#define V_FLAG 3   // Overflow
#define N_FLAG 2   // Negative
#define S_FLAG 1   // Sign
#define Z_FLAG 0   // Zero

// ===============================
// Instruction Struct
// This will also be used later by pipeline.h
// ===============================
typedef struct {
    int valid;              // 1 = instruction exists, 0 = empty pipeline slot
    word rawInstruction;    // original 16-bit instruction
    word pc;                // PC/address of this instruction

    int opcode;
    int r1;
    int r2;
    int imm;
} DecodedInstruction;


// ===============================
// Helper: Create empty instruction
// ===============================
DecodedInstruction emptyInstruction() {
    DecodedInstruction inst;

    inst.valid = 0;
    inst.rawInstruction = 0;
    inst.pc = 0;

    inst.opcode = -1;
    inst.r1 = -1;
    inst.r2 = -1;
    inst.imm = 0;

    return inst;
}


// ===============================
// SREG Helper Functions
// ===============================
void setFlag(int bit, int value) {
    if (value)
        SREG |= (1 << bit);
    else
        SREG &= ~(1 << bit);

    // Keep bits 7:5 cleared
    SREG &= 0x1F;
}

int getFlag(int bit) {
    return (SREG >> bit) & 1;
}

void updateNZ(byte result) {
    setFlag(N_FLAG, result < 0);
    setFlag(Z_FLAG, result == 0);
}

void updateS() {
    int N = getFlag(N_FLAG);
    int V = getFlag(V_FLAG);

    setFlag(S_FLAG, N ^ V);
}


// ===============================
// ADD Flags
// ADD updates: C, V, N, S, Z
// ===============================
void updateADDFlags(byte a, byte b, byte result) {
    int unsignedResult = ((uint8_t)a) + ((uint8_t)b);

    // Carry checks bit 8, the 9th bit
    setFlag(C_FLAG, (unsignedResult & 0x100) != 0);

    // Overflow: same sign operands, different sign result
    int overflow = ((a >= 0 && b >= 0 && result < 0) ||
                    (a < 0 && b < 0 && result >= 0));

    setFlag(V_FLAG, overflow);

    updateNZ(result);
    updateS();
}


// ===============================
// SUB Flags
// SUB updates: V, N, S, Z
// Carry is NOT updated by SUB in Package 4
// ===============================
void updateSUBFlags(byte a, byte b, byte result) {
    // Overflow for subtraction:
    // a - b overflows when signs of a and b are different
    // and result sign is different from a
    int overflow = ((a >= 0 && b < 0 && result < 0) ||
                    (a < 0 && b >= 0 && result >= 0));

    setFlag(V_FLAG, overflow);

    updateNZ(result);
    updateS();
}


// ===============================
// Print SREG
// Helpful for debugging
// ===============================
void printSREG() {
    printf("SREG = %d | C=%d V=%d N=%d S=%d Z=%d\n",
           SREG,
           getFlag(C_FLAG),
           getFlag(V_FLAG),
           getFlag(N_FLAG),
           getFlag(S_FLAG),
           getFlag(Z_FLAG));
}


// ===============================
// Execute Stage
// Returns 1 if branch/jump was taken
// Returns 0 otherwise
// ===============================
int executeInstruction(DecodedInstruction inst) {
    if (!inst.valid) {
        printf("EX: Empty\n");
        return 0;
    }

    byte a, b, result;
    int branchTaken = 0;

    printf("EX: ");

    switch (inst.opcode) {

        // -------------------------------
        // ADD R1 R2
        // R1 = R1 + R2
        // -------------------------------
        case OP_ADD:
            a = R[inst.r1];
            b = R[inst.r2];
            result = a + b;

            R[inst.r1] = result;
            updateADDFlags(a, b, result);

            printf("ADD R%d R%d | %d + %d = %d\n", inst.r1, inst.r2, a, b, result);
            printf("  [EX] Register R%d changed: %d -> %d\n", inst.r1, a, R[inst.r1]);
            printSREG();
            break;


        // -------------------------------
        // SUB R1 R2
        // R1 = R1 - R2
        // -------------------------------
        case OP_SUB:
            a = R[inst.r1];
            b = R[inst.r2];
            result = a - b;

            R[inst.r1] = result;
            updateSUBFlags(a, b, result);

            printf("SUB R%d R%d | %d - %d = %d\n", inst.r1, inst.r2, a, b, result);
            printf("  [EX] Register R%d changed: %d -> %d\n", inst.r1, a, R[inst.r1]);
            printSREG();
            break;


        // -------------------------------
        // MUL R1 R2
        // R1 = R1 * R2
        // Updates N, Z
        // -------------------------------
        case OP_MUL:
            a = R[inst.r1];
            b = R[inst.r2];
            result = a * b;

            R[inst.r1] = result;
            updateNZ(result);

            printf("MUL R%d R%d | %d * %d = %d\n", inst.r1, inst.r2, a, b, result);
            printf("  [EX] Register R%d changed: %d -> %d\n", inst.r1, a, R[inst.r1]);
            printSREG();
            break;


        // -------------------------------
        // LDI R1 IMM
        // R1 = IMM
        // Does not update flags
        // -------------------------------
        case OP_LDI: {
            byte oldVal = R[inst.r1];
            R[inst.r1] = (byte)inst.imm;

            printf("LDI R%d %d | R%d loaded with %d\n", inst.r1, inst.imm, inst.r1, R[inst.r1]);
            printf("  [EX] Register R%d changed: %d -> %d\n", inst.r1, oldVal, R[inst.r1]);
            break;
        }


        // -------------------------------
        // BEQZ R1 IMM
        // if R1 == 0:
        // PC = instruction PC + 1 + IMM
        // -------------------------------
        case OP_BEQZ:
            if (R[inst.r1] == 0) {
                PC = inst.pc + 1 + inst.imm;
                branchTaken = 1;

                printf("BEQZ R%d %d | R%d = 0 | Branch TAKEN | New PC = %d\n",
                       inst.r1, inst.imm, inst.r1, PC);
            } else {
                printf("BEQZ R%d %d | R%d = %d | Branch NOT taken\n",
                       inst.r1, inst.imm, inst.r1, R[inst.r1]);
            }
            break;


        // -------------------------------
        // AND R1 R2
        // R1 = R1 & R2
        // Updates N, Z
        // -------------------------------
        case OP_AND:
            a = R[inst.r1];
            b = R[inst.r2];
            result = a & b;

            R[inst.r1] = result;
            updateNZ(result);

            printf("AND R%d R%d | %d & %d = %d\n", inst.r1, inst.r2, a, b, result);
            printf("  [EX] Register R%d changed: %d -> %d\n", inst.r1, a, R[inst.r1]);
            printSREG();
            break;


        // -------------------------------
        // OR R1 R2
        // R1 = R1 | R2
        // Updates N, Z
        // -------------------------------
        case OP_OR:
            a = R[inst.r1];
            b = R[inst.r2];
            result = a | b;

            R[inst.r1] = result;
            updateNZ(result);

            printf("OR R%d R%d | %d | %d = %d\n", inst.r1, inst.r2, a, b, result);
            printf("  [EX] Register R%d changed: %d -> %d\n", inst.r1, a, R[inst.r1]);
            printSREG();
            break;


        // -------------------------------
        // JR R1 R2
        // PC = R1 || R2
        // R1 is high byte, R2 is low byte
        // -------------------------------
        case OP_JR:
            PC = (((uint8_t)R[inst.r1]) << 8) | ((uint8_t)R[inst.r2]);
            branchTaken = 1;

            printf("JR R%d R%d | PC = R%d || R%d = %d\n",
                   inst.r1, inst.r2, inst.r1, inst.r2, PC);
            break;


        // -------------------------------
        // SAL R1 IMM  (Shift Arithmetic Left)
        // R1 = R1 << IMM
        // Immediate is always positive (unsigned), so no sign-extend needed.
        // Cast to int8_t before shifting to avoid undefined behaviour on
        // signed-char promotion; result is masked back to 8 bits via byte store.
        // Updates N, Z
        // -------------------------------
        case OP_SAL:
            a = R[inst.r1];
            result = (byte)((int8_t)a << inst.imm);

            R[inst.r1] = result;
            updateNZ(result);

            printf("SAL R%d %d | %d << %d = %d | R%d updated to %d\n",
                   inst.r1, inst.imm, a, inst.imm, result, inst.r1, R[inst.r1]);
            printSREG();
            break;


        // -------------------------------
        // SAR R1 IMM  (Shift Arithmetic Right)
        // R1 = R1 >> IMM
        // In C, right-shift of a signed type is implementation-defined for
        // negative values. Casting explicitly to int8_t guarantees the compiler
        // uses arithmetic (sign-preserving) shift on all platforms we target.
        // Updates N, Z
        // -------------------------------
        case OP_SAR:
            a = R[inst.r1];
            result = (byte)((int8_t)a >> inst.imm);

            R[inst.r1] = result;
            updateNZ(result);

            printf("SAR R%d %d | %d >> %d = %d | R%d updated to %d\n",
                   inst.r1, inst.imm, a, inst.imm, result, inst.r1, R[inst.r1]);
            printSREG();
            break;


        // -------------------------------
        // LB R1 ADDRESS
        // R1 = dataMemory[ADDRESS]
        // Does not update flags
        // -------------------------------
        case OP_LB: {
            if (inst.imm >= 0 && inst.imm < DATA_MEM_SIZE) {
                byte oldVal = R[inst.r1];
                R[inst.r1] = dataMemory[inst.imm];

                printf("LB R%d %d | R%d = MEM[%d] = %d\n",
                       inst.r1, inst.imm, inst.r1, inst.imm, R[inst.r1]);
                printf("  [EX] Register R%d changed: %d -> %d\n", inst.r1, oldVal, R[inst.r1]);
            } else {
                printf("LB Error: Invalid memory address %d\n", inst.imm);
            }
            break;
        }


        // -------------------------------
        // SB R1 ADDRESS
        // MEM[ADDRESS] = R1
        // Does not update flags
        // -------------------------------
        case OP_SB:
            if (inst.imm >= 0 && inst.imm < DATA_MEM_SIZE) {
                byte oldMem = dataMemory[inst.imm];
                dataMemory[inst.imm] = R[inst.r1];

                printf("SB R%d %d | MEM[%d] = R%d = %d\n",
                       inst.r1, inst.imm, inst.imm, inst.r1, dataMemory[inst.imm]);
                printf("  [EX] Memory[%d] changed: %d -> %d\n", inst.imm, oldMem, dataMemory[inst.imm]);
            } else {
                printf("SB Error: Invalid memory address %d\n", inst.imm);
            }
            break;


        // -------------------------------
        // Unknown opcode
        // -------------------------------
        default:
            printf("Unknown opcode: %d\n", inst.opcode);
            break;
    }

    // Safety: keep SREG bits 7:5 cleared
    SREG &= 0x1F;

    return branchTaken;
}

#endif