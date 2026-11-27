#ifndef INSTRUCTIONS_H
#define INSTRUCTIONS_H

// Package 4: Double McHarvard — Opcodes 0-11 (4 bits), assigned in spec table order
#define OP_ADD   0   // R-format | R1 = R1 + R2
#define OP_SUB   1   // R-format | R1 = R1 - R2
#define OP_MUL   2   // R-format | R1 = R1 * R2
#define OP_LDI   3   // I-format | R1 = IMM  (signed 6-bit immediate)
#define OP_BEQZ  4   // I-format | IF(R1==0){ PC = PC+1+IMM }  (signed 6-bit immediate)
#define OP_AND   5   // R-format | R1 = R1 & R2
#define OP_OR    6   // R-format | R1 = R1 | R2
#define OP_JR    7   // R-format | PC = R1 || R2  (R1=high byte, R2=low byte)
#define OP_SAL   8   // I-format | R1 = R1 << IMM  (Shift Arithmetic Left,  unsigned imm)
#define OP_SAR   9   // I-format | R1 = R1 >> IMM  (Shift Arithmetic Right, unsigned imm)
#define OP_LB    10  // I-format | R1 = MEM[ADDRESS]  (unsigned address)
#define OP_SB    11  // I-format | MEM[ADDRESS] = R1  (unsigned address)

#endif