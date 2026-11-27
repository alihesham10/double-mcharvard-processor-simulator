#include <stdio.h>
#include "hardware.h"
#include "instructions.h"
#include "parser.h"
#include "execute.h"
#include "pipeline.h"

// Actual definitions of all hardware (declared extern in hardware.h)
word instructionMemory[INST_MEM_SIZE];
byte dataMemory[DATA_MEM_SIZE];
byte R[REG_FILE_SIZE];
byte SREG = 0;
word PC   = 0;

void powerOn() {
    for (int i = 0; i < REG_FILE_SIZE; i++) R[i] = 0;
    for (int i = 0; i < DATA_MEM_SIZE; i++) dataMemory[i] = 0;
    PC   = 0;
    SREG = 0;
    printf(">> Hardware components zeroed and ready.\n");
}

int main() {
    printf("--- CA Project: Double McHarvard Simulation ---\n");

    powerOn();

    // loadAssembly now returns the number of instructions loaded
    int instructionCount = loadAssembly("assembly.txt");
    printf(">> %d instruction(s) loaded into instruction memory.\n", instructionCount);

    simulatePipeline(instructionCount);

    return 0;
}