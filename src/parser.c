#include "parser.h"

// Analyse et stocke une ligne de la section .DATA d’un programme en pseudo-assembleur
Instruction *parse_data_instruction(const char *line, HashMap *memory_locations, int *addr_disp)
{
    Instruction *instru = malloc(sizeof(Instruction));
    if (!instru) return NULL;

    char mnemonic[256], operand1[256], operand2[256];
    // %[^\n] utlisé pour capturer le reste de la ligne dans operand2
    int res = sscanf(line, "%s %s %[^\n]", mnemonic, operand1, operand2);
    if (res == EOF || res < 2) {
        free(instru);
        return NULL;
    }
    
    int arr_size = 1, i = 0;
    if (res == 3) {
        while (operand2[i] != '\0' && i < 256) {
            if (operand2[i] == ',') {
                arr_size++; // on compte combien de valeurs il y a (ex: DB 5,6,7)
            }
            i++;
        }
    }
    
    int *address = malloc(sizeof(int)); // adresse de départ pour cette donnée
    if (!address) {
        free(instru);
        return NULL;
    }
    *address = *addr_disp; // on attribue l'adresse actuelle
    assert(hashmap_insert(memory_locations, mnemonic, address) == 0); // associe le label à l'adresse
    (*addr_disp) += arr_size; // avance de la taille des données
    
    instru->mnemonic = strdup(mnemonic);
    instru->operand1 = strdup(operand1);
    instru->operand2 = strdup((res == 3) ? operand2 : "");
    
    return instru;
}

// Analyse et stocke une ligne de la section .CODE
Instruction *parse_code_instruction(const char *line, HashMap *labels, int code_count)
{
    Instruction *instr = malloc(sizeof(Instruction));
    if (!instr) return NULL;

    char *line_copy = strdup(line);
    if (!line_copy) { free(instr); return NULL; }

    char *first = strtok(line_copy, " \t");
    
    if (!first) {
        free(line_copy);
        free(instr);
        return NULL;
    }

    char *mnemonic = NULL, *operand1 = NULL, *operand2 = NULL;

    // gestion des étiquettes
    if (first[strlen(first) - 1] == ':') {
        // cas "start:" -> label
        first[strlen(first) - 1] = '\0';
        
        int *addr = malloc(sizeof(int));
        *addr = code_count;
        
        hashmap_insert(labels, first, addr); // associe le label à l'adresse actuelle
        mnemonic = strtok(NULL, " \t");
    } 
    else {
        // cas "start :" ou instruction directe
        char *second = strtok(NULL, " \t");
        if (second && strcmp(second, ":") == 0) {
            int *addr = malloc(sizeof(int));
            *addr = code_count;
            
            hashmap_insert(labels, first, addr);
            mnemonic = strtok(NULL, " \t");
        } else {
            mnemonic = first;
            operand1 = second;
        }
    }

    if (!operand1) {
        operand1 = strtok(NULL, " \t,");
    }

    operand2 = strtok(NULL, "\n");
    if (operand2) {
        while (*operand2 && (isspace((unsigned char)*operand2) || *operand2 == ',')) {
            operand2++; // saute les espaces ou virgules
        }
    } else {
        operand2 = "";
    }

    instr->mnemonic = strdup(mnemonic ? mnemonic : "");
    instr->operand1 = strdup(operand1 ? operand1 : "");
    instr->operand2 = strdup(operand2 ? operand2 : "");

    free(line_copy);
    return instr;
}

// Analyse un fichier assembleur complet en identifiant les sections .DATA et .CODE
ParserResult *parse(const char *filename)
{
    FILE *fp = fopen(filename, "r");
    
    if (!fp) {
        fprintf(stderr, "Erreur fichier %s\n", filename);
        return NULL;
    }
    
    ParserResult *result = (ParserResult*)malloc(sizeof(ParserResult));
    
    if (!result) {
        fclose(fp);
        return NULL;
    }

    int capacity_data = 10;
    int capacity_code = 10;
    
    result->data_instruction = (Instruction**)malloc(capacity_data * sizeof(Instruction*));
    result->code_instruction = (Instruction**)malloc(capacity_code * sizeof(Instruction*));
    
    result->data_count = 0;
    result->code_count = 0;
    
    result->labels = hashmap_create();
    result->memory_locations = hashmap_create();

    int addr_disp = 0;
    int current_section = 0; // 0: aucune section, 1: .DATA, 2: .CODE

    char line[1024];
    while (fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        remove_comments(line);
        char *ptr = line;
        
        while (*ptr && isspace(*ptr)) {
            ptr++;
        }
        
        if (*ptr == '\0')
            continue;

        if (strncmp(ptr, ".DATA", 5) == 0) {
            current_section = 1;
            continue;
        }
        if (strncmp(ptr, ".CODE", 5) == 0) {
            current_section = 2;
            continue;
        }

        if (current_section == 1) {
            Instruction *instr = parse_data_instruction(ptr, result->memory_locations, &addr_disp);
            
            if (instr!=NULL) {
                
                if (result->data_count >= capacity_data) {
                    capacity_data *= 2;
                    result->data_instruction = (Instruction**)realloc(result->data_instruction, capacity_data * sizeof(Instruction*));
                }
                result->data_instruction[result->data_count++] = instr;
            }
        } 
        else if (current_section == 2) {
            Instruction *instr = parse_code_instruction(ptr, result->labels, result->code_count);
            
            if (instr!= NULL) {
                if (result->code_count >= capacity_code) {
                    capacity_code *= 2;
                    result->code_instruction = (Instruction**)realloc(result->code_instruction, capacity_code * sizeof(Instruction*));
                }
                result->code_instruction[result->code_count++] = instr;
            }
        }
    }
    fclose(fp);
    Pyellow();printf("%s parsed : ", filename);Preset();printf("%d instructions\n", result->code_count);
    return result;
}

// Supprime les commentaires (après ';')
void remove_comments(char *line)
{
    char *comment = strchr(line, ';');
    if (comment) {
        *comment = '\0';
        // Enlève les espaces qui précédaient le ';'
        char *end = comment - 1;
        while (end >= line && (*end == ' ' || *end == '\t')) {
            *end = '\0';
            end--;
        }
    }
}

// Supprime un élément de type ParserResult
void free_parser_result(ParserResult *result)
{
    if (!result)
        return;
    
        for (int i = 0; i < result->data_count; i++) {
        Instruction *instr = result->data_instruction[i];
        if (instr!= NULL) {
            free_instruction(instr);
        }
    }
    
    free(result->data_instruction);

    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instruction[i];
        if (instr!=NULL) {
            free_instruction(instr);
        }
    }
    free(result->code_instruction);
    
    if (result->labels!= NULL)
        hashmap_destroy(result->labels);
    
        if (result->memory_locations!= NULL)
        hashmap_destroy(result->memory_locations);
    
    free(result);
    printf("parser free fait\n");
}

// Libère la memoire d'une instruction
void free_instruction(Instruction *instr)
{
    if (instr) {
        free(instr->mnemonic);
        free(instr->operand1);
        free(instr->operand2);
        free(instr);
    }
    printf("free instruction fait\n");
}


/* TESTS */
void print_instruction(Instruction *instr)
{
    printf("\'%s\' \'%s\' \'%s\'", instr->mnemonic, instr->operand1, instr->operand2);
}


void print_v_instruction(void *instr)
{
    print_instruction((Instruction*)instr);
}


void print_instr_list(Instruction **instr_list, int count)
{
    for (int i=0; i<count; i++) {
        print_instruction(instr_list[i]);
        printf("\n");
    }
}