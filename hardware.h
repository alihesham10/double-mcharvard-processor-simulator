#ifndef HARDWARE_H
#define HARDWARE_H
#include <stdint.h>

// Simple Nicknames for Hardware Types
typedef signed char        byte;    // 8-bit signed (Registers & Data)
typedef unsigned short     word;    // 16-bit unsigned (Instructions)

// Double McHarvard Architecture Specs
#define INST_MEM_SIZE 1024
#define DATA_MEM_SIZE 2048
#define REG_FILE_SIZE 64

// Declarations only — actual definitions live in main.c
extern word instructionMemory[INST_MEM_SIZE];
extern byte dataMemory[DATA_MEM_SIZE];
extern byte R[REG_FILE_SIZE];
extern byte SREG;
extern word PC;

#endif