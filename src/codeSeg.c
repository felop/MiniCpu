#include "codeSeg.h"


char *trim(char *str)
{
    while (*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r') str++;
    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r'))
    {
        *end = '\0';
        end--;
    }
    return str;
}


int search_and_replace(char **str, HashMap *values)
{
    if (!str || !*str || !values ) return 0;
    int replaced = 0;
    char *input = *str;

    // Iterate through all keys in the hashmap
    for (int i=0; i < values->size; i++) {
        if (values->table[i].key && values->table[i].key != TOMBSTONE) {
            char *key = values->table[i].key;
            int value = *(int*)values->table[i].value;

            // Find potential substring match
            char *substr = strstr(input, key);
            if (substr) {
                // Construct replacement buffer
                char replacement[64];
                snprintf(replacement, sizeof(replacement), "%d", value);

                // Calculate lengths
                int key_len = strlen(key);
                int repl_len = strlen(replacement);
                //int remain_len = strlen(substr + key_len);

                // Create new string
                char *new_str = (char*)malloc(strlen(input) - key_len + repl_len + 1);
                strncpy(new_str, input, substr - input);
                new_str[substr - input] = '\0';
                strcat(new_str, replacement);
                strcat(new_str, substr + key_len);
                // Free and update original string
                free(input);
                *str = new_str;
                input = new_str;
                replaced = 1;
            }
        }
    }

    // Trim the final string
    if (replaced) {
        char *trimmed = trim(input);
        if (trimmed != input) {
            memmove(input, trimmed, strlen(trimmed) + 1);
        }
    }

    return replaced;
}

// Remplace les labels et autres constantes
int resolve_constants(ParserResult *result)
{
    assert(result && result->code_instruction);
    Instruction *instr;
    int replaced = 0;
    // Parcourt toutes les instructions du programme
    for (int i=0; i < result->code_count; i++) {
        instr = result->code_instruction[i];
        if (search_and_replace(&instr->operand1, result->labels) != 0) replaced++;
        if (search_and_replace(&instr->operand1, result->memory_locations) != 0) replaced++;
        if (search_and_replace(&instr->operand2, result->memory_locations) != 0) replaced++;
    }
    Pyellow();printf("constants resolved\n");Preset();
    return replaced;  // Retourne le nombre de remplacements effectués
}

// Alloue un segment de code dans la mémoire du CPU
void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count)
{
    assert(cpu != NULL && code_instructions != NULL && code_count != 0);
    // Crée un segment pour le code à la fin du segment mémoire pour optimiser l'espace utilisé.
    if (create_segment(cpu->memory_handler, "CS", cpu->memory_handler->total_size - code_count, code_count) != 0) {
        printf("Erreur: segment CS non crée\n");
        return;
    }

    // Sauvegarde les instructions dans le segment de code
    for (int i=0; i < code_count; i++) {
        if (store(cpu->memory_handler, "CS", i, (void*)code_instructions[i]) == NULL) return;
    }

    // Récupère la valeur du pointeur d'instruction (IP) et initialise à 0
    void *reg_val = hashmap_get(cpu->context, "IP");
    if (reg_val == NULL) return;
    *(int*)reg_val = 0;
}

// Traîte une instruction donnée au CPU
int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest) // src = operand2  dest = operand1
{
    assert(cpu != NULL && instr != NULL);
    char *mnemo = instr->mnemonic;
    int *IP_val, *ZF_val, *SF_val;
    int *destInt = (int*)dest, *srcInt = (int*)src;
    IP_val = (int*)hashmap_get(cpu->context, "IP");
    assert(IP_val);

    // Traite les différentes instructions en fonction de leur mnémonique
    if (strcmp(mnemo, "MOV") == 0) {
        handle_MOV(cpu, src, dest);
        *IP_val += 1;
    }
    else if (strcmp(mnemo, "ADD") == 0) {
        *destInt += *srcInt;
        *IP_val += 1;
    }
    else if (strcmp(mnemo, "CMP") == 0) {
        ZF_val = (int*)hashmap_get(cpu->context, "ZF");
        SF_val = (int*)hashmap_get(cpu->context, "SF");
        assert(ZF_val && SF_val);
        *ZF_val = (*destInt == *srcInt) ? 1 : 0;
        *SF_val = (*destInt <  *srcInt) ? 1 : 0;
        *IP_val += 1;
    }
    else if (strcmp(mnemo, "JMP") == 0) {
        *IP_val = *destInt;
    }
    else if (strcmp(mnemo,  "JZ") == 0) {
        ZF_val = (int*)hashmap_get(cpu->context, "ZF");
        assert(ZF_val);
        if (*ZF_val == 1) *IP_val = *destInt;
        *IP_val += 1;
    }
    else if (strcmp(mnemo, "JNZ") == 0) {
        ZF_val = (int*)hashmap_get(cpu->context, "ZF");
        assert(ZF_val);
        if (*ZF_val == 0) *IP_val = *destInt;
        *IP_val += 1;
    }
    else if (strcmp(mnemo, "HALT") == 0) {
        Segment *seg = (Segment*)hashmap_get(cpu->memory_handler->allocated, "CS");
        assert(seg);
        *IP_val = seg->size;  // Arrête le programme en mettant IP à la taille du segment de code
    }
    else return 0;
    return -1;
}


int execute_instruction(CPU *cpu, Instruction *instr)
{
    void *src = NULL, *dest = NULL;

    // Résout les adresses des opérandes pour les instructions MOV, ADD, CMP
    if (strcmp(instr->mnemonic, "MOV") == 0 ||
        strcmp(instr->mnemonic, "ADD") == 0 ||
        strcmp(instr->mnemonic, "CMP") == 0) {
        dest = resolve_addressing(cpu, instr->operand1);
        src  = resolve_addressing(cpu, instr->operand2);
        if (src == NULL || dest == NULL) return -1;
        return handle_instruction(cpu, instr, src, dest);

        // Résout l'adresse de destination pour les instructions de saut
    } else if (strcmp(instr->mnemonic, "JMP") == 0 ||
               strcmp(instr->mnemonic, "JZ")  == 0 ||
               strcmp(instr->mnemonic, "JNZ") == 0) {
        dest = resolve_addressing(cpu, instr->operand1);
        if (dest == NULL) return -1;
    }
    return handle_instruction(cpu, instr, src, dest);   // Traite l'instruction
}

// Récupère la prochaine instruction à exécuter
Instruction* fetch_next_instruction(CPU *cpu)
{
    int *IP_val = (int*)hashmap_get(cpu->context, "IP");
    assert(IP_val != NULL && *IP_val >= 0);
    Instruction* instr = (Instruction*)load(cpu->memory_handler, "CS", *IP_val);   // Charge l'instruction à l'adresse de l'IP
    return instr;
}

// Fonction principale d'exécution du programme
int run_program(CPU *cpu)
{
    assert(cpu && cpu->memory_handler && cpu->context && cpu->constant_pool);
    MemoryHandler *handler = cpu->memory_handler;
    Segment *seg_ds = hashmap_get(handler->allocated, "DS");
    Segment *seg_cs = hashmap_get(handler->allocated, "CS");
    assert(seg_ds && seg_cs);
    Instruction *next_instr = fetch_next_instruction(cpu);
    assert(next_instr);
    Pyellow();printf("\nExecution du programme\n\n");Preset();
    char buffer[100];
    print_cpu_state(cpu);
    while (next_instr != NULL) {
        printf("\n\nExecuter ");
        Pred();print_instruction(next_instr);Preset();
        printf(" ?  (entrer / q)");
        assert(fgets(buffer, sizeof(buffer), stdin) != NULL);  // Attend la réponse de l'utilisateur
        if (buffer[0] == 'q' && buffer[1] == '\n') break;  // Si l'utilisateur entre 'q', quitte
        else if (buffer[0] != '\n' && buffer[0] != '\r') continue;  // Ignore d'autres entrées

        execute_instruction(cpu, next_instr);
        print_cpu_state(cpu);
        next_instr = fetch_next_instruction(cpu);
    }
    return 0;
}