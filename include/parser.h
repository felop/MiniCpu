#ifndef PARSER_H
#define PARSER_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <ctype.h>
#include "Pcolors.h"
#include "tableGen.h"

typedef struct {
    char *mnemonic;     // Instruction mnemonic (ou nom de variable pour .DATA)
    char *operand1;     // Premier operande (ou type pour .DATA)
    char *operand2;     // Second operande (ou initialisation pour .DATA)
} Instruction;

typedef struct {
    Instruction **data_instruction;
    int data_count;
    Instruction **code_instruction;
    int code_count;
    HashMap *labels;
    HashMap *memory_locations;
} ParserResult;

Instruction     *parse_data_instruction(const char *line, HashMap *memory_locations, int *addr_disp);
Instruction     *parse_code_instruction(const char *line, HashMap *labels, int code_count);
ParserResult    *parse(const char *filename);
void    remove_comments(char *line);
void    free_parser_result(ParserResult *result);
void    free_instruction(Instruction *instr);

/* TESTS */
void    print_instruction(Instruction *instr);
void    print_v_instruction(void *instr);
void    print_instr_list(Instruction **instr_list, int count);

#endif