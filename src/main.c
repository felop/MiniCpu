#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "Pcolors.h"
#include "memHandler.h"
#include "parser.h"
#include <ctype.h>
#include "tableGen.h" 
#include "cpu.h"
#include "codeSeg.h"

int main(int argc, char* argv[]) {
    printf("\n\n");

    // Initialisation du CPU et parsing du fichier pseudo assembleur
    CPU *cpu = cpu_init(1024);
    assert(cpu);
    ParserResult *parsedFile;
    if (argc == 1) {
        parsedFile = parse("fibo.asm");
    } else {
        parsedFile = parse(argv[1]);
    }

    // Allocation des variables et affichage des instructions
    allocate_variables(cpu, parsedFile->data_instruction, parsedFile->data_count);
    print_instr_list(parsedFile->data_instruction, parsedFile->data_count);
    print_instr_list(parsedFile->code_instruction, parsedFile->code_count);

    // Résolution des constantes dans les instructions de code
    resolve_constants(parsedFile);
    print_hashmap(parsedFile->memory_locations);
    print_hashmap(parsedFile->labels);
    print_instr_list(parsedFile->code_instruction, parsedFile->code_count);

    // Allocation du segment de code et exécution du programme
    allocate_code_segment(cpu, parsedFile->code_instruction, parsedFile->code_count);
    run_program(cpu);

    cpu_destroy(cpu);
    return 0;
}
