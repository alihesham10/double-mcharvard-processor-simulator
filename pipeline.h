#ifndef PIPELINE_H
#define PIPELINE_H

#include <stdio.h>
#include <stdint.h>
#include "hardware.h"
#include "instructions.h"
#include "execute.h"

// ===============================
// Pipeline Registers
// ===============================
DecodedInstruction IF_ID;
DecodedInstruction ID_EX;


// ===============================
// Helper: Check if opcode is R-format
// ===============================
int isRFormat(int opcode) {
    return opcode == OP_ADD ||
           opcode == OP_SUB ||
           opcode == OP_MUL ||
           opcode == OP_AND ||
           opcode == OP_OR  ||
           opcode == OP_JR;
}


// ===============================
// Sign Extend 6-bit Immediate
// ===============================
int signExtend6(int imm6) {
    if (imm6 & 0x20)
        return imm6 | 0xFFFFFFC0;
    return imm6;
}


// ===============================
// Fetch Stage
// ===============================
DecodedInstruction fetchStage(int instructionCount) {
    DecodedInstruction inst = emptyInstruction();

    if (PC >= instructionCount) {
        printf("IF: Empty\n");
        return inst;
    }

    inst.valid          = 1;
    inst.pc             = PC;
    inst.rawInstruction = instructionMemory[PC];

    printf("IF: Fetched instruction at PC = %d | Raw = 0x%04X\n",
           PC, inst.rawInstruction);

    PC++;
    return inst;
}


// ===============================
// Decode Stage
// ===============================
DecodedInstruction decodeStage(DecodedInstruction inst) {
    if (!inst.valid) {
        printf("ID: Empty\n");
        return inst;
    }

    word raw    = inst.rawInstruction;
    inst.opcode = (raw >> 12) & 0xF;
    inst.r1     = (raw >>  6) & 0x3F;

    if (isRFormat(inst.opcode)) {
        inst.r2  = raw & 0x3F;
        inst.imm = 0;
        printf("ID: Raw=0x%04X | opcode=%d | R1=R%d | R2=R%d\n",
               raw, inst.opcode, inst.r1, inst.r2);
    } else {
        int imm6 = raw & 0x3F;
        inst.r2  = -1;

        // LDI and BEQZ use signed immediate
        if (inst.opcode == OP_LDI || inst.opcode == OP_BEQZ)
            inst.imm = signExtend6(imm6);
        else
            inst.imm = imm6; // SAL, SAR, LB, SB use unsigned

        printf("ID: Raw=0x%04X | opcode=%d | R1=R%d | IMM=%d\n",
               raw, inst.opcode, inst.r1, inst.imm);
    }

    return inst;
}


// ===============================
// Small Register Print (per cycle)
// ===============================
void printSmallRegisterState() {
    printf("Registers: ");
    for (int i = 0; i < 8; i++)
        printf("R%d=%d ", i, (int8_t)R[i]);
    printf("| PC=%d | SREG=%d\n", PC, SREG);
}


// ===============================
// Full Final Register Print
// ===============================
void printAllRegisters() {
    printf("\n--- Final Register State ---\n");
    for (int i = 0; i < REG_FILE_SIZE; i++)
        printf("R%-2d = %4d (0x%02X)\n", i, (int8_t)R[i], (uint8_t)R[i]);
    printf("PC   = %d\n", PC);
    printf("SREG = 0x%02X  (C=%d V=%d N=%d S=%d Z=%d)\n",
           SREG,
           (SREG >> C_FLAG) & 1,
           (SREG >> V_FLAG) & 1,
           (SREG >> N_FLAG) & 1,
           (SREG >> S_FLAG) & 1,
           (SREG >> Z_FLAG) & 1);
}


// ===============================
// Full Final Memory Print
// ===============================
void printAllMemory(int instructionCount) {
    printf("\n--- Instruction Memory (first %d entries) ---\n", instructionCount);
    for (int i = 0; i < instructionCount; i++)
        printf("  IM[%4d] = 0x%04X\n", i, instructionMemory[i]);

    printf("\n--- Data Memory (non-zero entries) ---\n");
    int anyData = 0;
    for (int i = 0; i < DATA_MEM_SIZE; i++) {
        if (dataMemory[i] != 0) {
            printf("  DM[%4d] = %d (0x%02X)\n", i, (int8_t)dataMemory[i], (uint8_t)dataMemory[i]);
            anyData = 1;
        }
    }
    if (!anyData) printf("  (all zeros)\n");
}


// ===============================
// Print Current Pipeline State
// ===============================
void printPipelineState() {
    printf("\nPipeline State:\n");

    if (IF_ID.valid)
        printf("  IF/ID: PC=%d | Raw=0x%04X\n", IF_ID.pc, IF_ID.rawInstruction);
    else
        printf("  IF/ID: Empty\n");

    if (ID_EX.valid)
        printf("  ID/EX: PC=%d | opcode=%d | R1=R%d | R2=R%d | IMM=%d\n",
               ID_EX.pc, ID_EX.opcode, ID_EX.r1, ID_EX.r2, ID_EX.imm);
    else
        printf("  ID/EX: Empty\n");
}


// ===============================
// Data Hazard Detection
//
// An instruction writes a register if it's not SB, BEQZ, or JR.
// An instruction reads R1 if: it's R-format (reads r1 and r2),
//   BEQZ (reads r1), SB (reads r1), SAL (reads r1), SAR (reads r1).
// ===============================
int writesRegister(DecodedInstruction inst) {
    if (!inst.valid)             return 0;
    if (inst.opcode == OP_SB)   return 0;
    if (inst.opcode == OP_BEQZ) return 0;
    if (inst.opcode == OP_JR)   return 0;
    return 1;
}

int hasRAWHazard(DecodedInstruction inEX, DecodedInstruction inID) {
    if (!inEX.valid || !inID.valid) return 0;
    if (!writesRegister(inEX))      return 0;

    int dest = inEX.r1; // all writing instructions use r1 as destination

    if (isRFormat(inID.opcode)) {
        // R-format reads both r1 and r2
        return (inID.r1 == dest || inID.r2 == dest);
    } else {
        // I-format instructions that READ r1 as a source:
        // BEQZ, SB, SAL, SAR all read r1
        if (inID.opcode == OP_BEQZ ||
            inID.opcode == OP_SB   ||
            inID.opcode == OP_SAL  ||   // FIX: was missing
            inID.opcode == OP_SAR) {    // FIX: was missing
            return (inID.r1 == dest);
        }
        // LDI, LB: r1 is destination only — no read hazard
        return 0;
    }
}


// ===============================
// Pipeline Simulation  IF -> ID -> EX
// ===============================
void simulatePipeline(int instructionCount) {
    int cycle = 1;

    IF_ID = emptyInstruction();
    ID_EX = emptyInstruction();

    printf("\n=============================\n");
    printf("  Starting Pipeline Simulation\n");
    printf("=============================\n");

    while (PC < instructionCount || IF_ID.valid || ID_EX.valid) {

        printf("\n=============================\n");
        printf("  Clock Cycle %d\n", cycle);
        printf("=============================\n");

        int branchTaken = 0;
        int stall       = 0;

        // --------------------------------------------------
        // STEP 1: Detect RAW hazard before this cycle runs.
        // Peek at IF_ID's register fields without fully decoding.
        // --------------------------------------------------
        if (ID_EX.valid && IF_ID.valid) {
            word raw        = IF_ID.rawInstruction;
            int peek_opcode = (raw >> 12) & 0xF;
            int peek_r1     = (raw >>  6) & 0x3F;
            int peek_r2     =  raw        & 0x3F;

            DecodedInstruction peeked = emptyInstruction();
            peeked.valid  = 1;
            peeked.opcode = peek_opcode;
            peeked.r1     = peek_r1;
            peeked.r2     = peek_r2;

            if (hasRAWHazard(ID_EX, peeked)) {
                stall = 1;
                printf("  ** DATA HAZARD: R%d written by EX, read by next ID -- stalling 1 cycle **\n",
                       ID_EX.r1);
            }
        }

        // --------------------------------------------------
        // STEP 2: Execute stage
        // --------------------------------------------------
        if (ID_EX.valid)
            branchTaken = executeInstruction(ID_EX);
        else
            printf("EX: Empty\n");

        DecodedInstruction nextIF_ID = emptyInstruction();
        DecodedInstruction nextID_EX = emptyInstruction();

        // --------------------------------------------------
        // STEP 3a: Control hazard — flush and fetch target next cycle
        // --------------------------------------------------
        if (branchTaken) {
            printf("  ** CONTROL HAZARD: Branch/Jump taken. Flushing pipeline. **\n");
            printf("  ** New PC = %d. Target fetched next cycle. **\n", PC);
            nextIF_ID = emptyInstruction();
            nextID_EX = emptyInstruction();
        }

        // --------------------------------------------------
        // STEP 3b: Stall — hold IF_ID, bubble into EX
        // --------------------------------------------------
        else if (stall) {
            nextIF_ID = IF_ID;           // freeze
            nextID_EX = emptyInstruction(); // bubble
            printf("ID: Stalled (bubble inserted into EX)\n");
            printf("IF: Stalled (PC held at %d)\n", PC);
        }

        // --------------------------------------------------
        // STEP 3c: Normal advance
        // --------------------------------------------------
        else {
            if (IF_ID.valid)
                nextID_EX = decodeStage(IF_ID);
            else
                printf("ID: Empty\n");

            if (PC < instructionCount)
                nextIF_ID = fetchStage(instructionCount);
            else
                printf("IF: Empty\n");
        }

        // --------------------------------------------------
        // STEP 4: Commit
        // --------------------------------------------------
        ID_EX = nextID_EX;
        IF_ID = nextIF_ID;

        printPipelineState();
        printSmallRegisterState();

        cycle++;
    }

    printf("\n=============================\n");
    printf("  Pipeline Simulation Finished\n");
    printf("  Total cycles: %d\n", cycle - 1);
    printf("=============================\n");

    printAllRegisters();
    printAllMemory(instructionCount);
}

#endif