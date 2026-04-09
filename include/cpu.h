#ifndef CPU_H
#define CPU_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <regex.h>
#include "Pcolors.h"
#include "parser.h"
#include "memHandler.h"
#include "tableGen.h"

typedef struct {
    MemoryHandler *memory_handler;  // Gestionnaire de memoire
    HashMap *context;               // Registres(AX, BX, CX, DX, ...)
    HashMap *constant_pool;
} CPU;

CPU     *cpu_init(int memory_size);
void    cpu_destroy(CPU *cpu);
void    *store(MemoryHandler *handler, const char *segment_name, int pos, void *data);
void    *load(MemoryHandler *handler, const char *segment_name, int pos);
void    allocate_variables(CPU *cpu, Instruction **data_instructions, int data_count);

int     matches(const char *pattern , const char *string );
void    *immediate_addressing(CPU *cpu, const char *operand);
void    *register_addressing(CPU *cpu, const char *operand);
void    *memory_direct_addressing(CPU *cpu, const char *operand);
void    *register_indirect_addressing(CPU *cpu, const char *operand);
void    *resolve_addressing(CPU *cpu, const char *operand);
void    handle_MOV(CPU* cpu, void* src, void* dest);

/* TESTS */
CPU     *setup_test_environment();
void    print_data_segment(CPU *cpu);
void    print_cpu_state(CPU *cpu);

#endif