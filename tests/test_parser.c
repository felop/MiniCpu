#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "memHandler.h"
#include "parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "tableGen.h" 

int main(void) {
    const char *filename = "test.asm";
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "Erreur lors de la création du fichier %s\n", filename);
        return 1;
    }
    
    fprintf(fp, ".DATA\n");
    fprintf(fp, "x DW 42\n");
    fprintf(fp, "arr DB 20 ,21 ,22 ,23\n");
    fprintf(fp, "y DB 10\n");
    fprintf(fp, ".CODE\n");
    fprintf(fp, "start : MOV AX , x\n");
    fprintf(fp, "loop : ADD AX , y\n");
    fprintf(fp, "JMP loop\n");
    fclose(fp);
    
    
    ParserResult *result = parse(filename);
    if (!result) {
        printf("erreur ouverture fichier\n");
        return 1;
    }


    //affichage instructions
    printf("Instructions DATA (data_count = %d) :\n", result->data_count);
    for (int i = 0; i < result->data_count; i++) {
        Instruction *instr = result->data_instruction[i];
        printf(" ligne %d  mnemonic: %s, operand1: %s, operand2: %s\n",
               i, instr->mnemonic, instr->operand1, instr->operand2);
    }
    
    printf("\nInstructions CODE (code_count = %d) :\n", result->code_count);
    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instruction[i];
        printf("  ligne %d  mnemonic: %s, operand1: %s, operand2: %s\n",
               i, instr->mnemonic, instr->operand1, instr->operand2);
    }

    
    printf("\nLabels :\n");
    print_hashmap(result->labels);

    printf("\nMemory locations :\n");
    print_hashmap(result->memory_locations);
    free_parser_result(result);

    return 0;
}


