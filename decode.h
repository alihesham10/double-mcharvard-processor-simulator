#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include <stdint.h>
#include "hardware.h"
#include "instructions.h"
#include "execute.h"

int totalInstructions = 0;

int isRFormat(int opcode) {
    return opcode == OP_ADD ||
           opcode == OP_SUB ||
           opcode == OP_MUL ||
           opcode == OP_AND ||
           opcode == OP_OR  ||
           opcode == OP_JR;
}


int signExtend6(int imm6) {
    if (imm6 & 0x20) {
        return imm6 | 0xFFFFFFC0;
    }
    return imm6;
}


const char* opcodeToString(int opcode) {
    switch (opcode) {
        case OP_ADD:  return "ADD";
        case OP_SUB:  return "SUB";
        case OP_MUL:  return "MUL";
        case OP_LDI:  return "LDI";
        case OP_BEQZ: return "BEQZ";
        case OP_AND:  return "AND";
        case OP_OR:   return "OR";
        case OP_JR:   return "JR";
        case OP_SAL:  return "SAL";
        case OP_SAR:  return "SAR";
        case OP_LB:   return "LB";
        case OP_SB:   return "SB";
        default:      return "???";
    }
}


void printDecodeReadValues(DecodedInstruction inst) {
    if (!inst.valid) return;

    if (isRFormat(inst.opcode)) {
        // R-format: both R1 and R2 are sources
        printf("  [ID] Read: R%d = %d, R%d = %d\n",
               inst.r1, (int8_t)R[inst.r1],
               inst.r2, (int8_t)R[inst.r2]);
    } else {
        // BEQZ and SB read R1 as a source operand
        if (inst.opcode == OP_BEQZ || inst.opcode == OP_SB) {
            printf("  [ID] Read: R%d = %d, IMM = %d\n",
                   inst.r1, (int8_t)R[inst.r1], inst.imm);
        }
        // SAL and SAR: R1 is both source and destination
        else if (inst.opcode == OP_SAL || inst.opcode == OP_SAR) {
            printf("  [ID] Read: R%d = %d, Shift = %d\n",
                   inst.r1, (int8_t)R[inst.r1], inst.imm);
        }
        // LDI, LB: R1 is destination only — just show the immediate
        else {
            printf("  [ID] Dest: R%d (current = %d), IMM = %d\n",
                   inst.r1, (int8_t)R[inst.r1], inst.imm);
        }
    }
}

DecodedInstruction decodeInstruction(DecodedInstruction inst) {
    if (!inst.valid) {
        printf("ID: Empty\n");
        return inst;
    }

    word raw = inst.rawInstruction;
    inst.opcode = (raw >> 12) & 0xF;
    inst.r1 = (raw >> 6) & 0x3F;

    if (isRFormat(inst.opcode)) {
        inst.r2  = raw & 0x3F;
        inst.imm = 0;

        printf("ID: [R-format] Raw=0x%04X | opcode=%-2d (%s) | R1=R%d | R2=R%d\n",
               raw, inst.opcode, opcodeToString(inst.opcode),
               inst.r1, inst.r2);

    } 
    else {
        int imm6 = raw & 0x3F;
        inst.r2  = -1;
        if (inst.opcode == OP_LDI || inst.opcode == OP_BEQZ) {
            inst.imm = signExtend6(imm6);
            printf("ID: [I-format] Raw=0x%04X | opcode=%-2d (%s) | R1=R%d | IMM=%d (signed)\n",
                   raw, inst.opcode, opcodeToString(inst.opcode),
                   inst.r1, inst.imm);
        }

        else {
            inst.imm = imm6;
            printf("ID: [I-format] Raw=0x%04X | opcode=%-2d (%s) | R1=R%d | IMM=%d (unsigned)\n",
                   raw, inst.opcode, opcodeToString(inst.opcode),
                   inst.r1, inst.imm);
        }
    }

    printDecodeReadValues(inst);

    return inst;
}

#endif
