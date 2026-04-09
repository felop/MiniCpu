#include "cpu.h"

// Initialisation du CPU
CPU *cpu_init(int memory_size)
{
    CPU *cpu = (CPU*)malloc(sizeof(CPU)); // Alloue de la mémoire pour la structure CPU
    if (cpu==NULL){
        printf("Erreur allocation memoire CPU\n");
        return NULL;
    }

    // Initialise le gestionnaire de mémoire et les structures
    cpu->memory_handler = memory_init(memory_size);
    cpu->context = hashmap_create();
    cpu->constant_pool = hashmap_create();

    const char *registres[] = {"AX", "BX", "CX", "DX", "IP", "ZF", "SF"};  // Liste des registres à initialiser
    for (int i = 0; i < 7; i++) {
        int *reg_val = (int*)malloc(sizeof(int)); // Alloue de la mémoire pour chaque registre
        if (reg_val == NULL) {
            printf("Erreur allocation pour registre %s\n", registres[i]);
            free(cpu);
            return NULL;
        }
        *reg_val = 0; // Initialise chaque registre à 0
        hashmap_insert(cpu->context, registres[i], reg_val);  // Insère chaque registre dans la hashmap
    }
    return cpu; // Retourne l'objet CPU initialisé

}

// Détruit le CPU et libère toute la mémoire allouée
void cpu_destroy(CPU *cpu)
{
    if(cpu == NULL) return;

    // Détruit les hashmaps du contexte et de la constant pool
    if (cpu->context!=NULL) hashmap_destroy(cpu->context);
    if(cpu->constant_pool!=NULL) hashmap_destroy(cpu->constant_pool);

    // Libère la mémoire du gestionnaire de mémoire
    if (cpu->memory_handler!=NULL){
        free(cpu->memory_handler->memory); // Libère la mémoire allouée
        Segment *current = cpu->memory_handler->free_list;  // Libère chaque segment mémoire
        while (current != NULL) {
            Segment *next = current->next;
            free(current);
            current = next;
        }
        hashmap_destroy(cpu->memory_handler->allocated);  // Détruit la hashmap des segments alloués
        free(cpu->memory_handler);
    }
    free(cpu);
}

// Stocke une donnée à une position spécifiée dans un segment
void *store(MemoryHandler *handler, const char *segment_name, int pos, void *data)
{
    Segment *seg = (Segment *)hashmap_get(handler->allocated, segment_name);  // Récupère le segment de mémoire
    if (seg == NULL) {
        printf("Erreur: segment non trouve\n");
        return NULL;
    }
    if (pos >= seg->size) {
        printf("Erreur: position hors limites\n");
        return NULL;  // Si la position dépasse la taille du segment, retourne NULL
    }
    handler->memory[seg->start+pos] = data;  // Stocke la donnée à la position spécifiée
    return data;  // Retourne la donnée stockée
}

// Charge une donnée depuis un segment à une position spécifiée
void *load(MemoryHandler *handler, const char *segment_name, int pos)
{
    if (handler == NULL) {
        printf("Erreur: handler nul\n");
        return NULL;
    }
    Segment *seg = (Segment *)hashmap_get(handler->allocated, segment_name);  // Récupère le segment
    if (pos>=seg->size) {
        printf("Erreur: position hors limites\n");
        return NULL;  // Si la position dépasse la taille du segment, retourne NULL
    }
    return handler->memory[seg->start+pos];  // Retourne la donnée à la position spécifiée
}

// Alloue des variables dans le segment de données "DS"
void allocate_variables(CPU *cpu, Instruction **data_instructions, int data_count)
{
    int seg_size = 0, j = 0;
    char *op2;
    for (int i = 0; i < data_count; i++) {
        seg_size++;
        j = 0;
        op2 = data_instructions[i]->operand2;
        while (op2[j] != '\0' && j < 256) {
            if (op2[j] == ',') seg_size++;  // Compte le nombre de variables dans l'operand
            j++;
        }
    }

    create_segment(cpu->memory_handler, "DS", 0, seg_size);  // Crée le segment de données "DS"

    seg_size = 0;
    for (int i = 0; i < data_count; i++) {
        j = 0;
        op2 = data_instructions[i]->operand2;
        char curr_int[256];
        int curr_int_start = 0;
        while (j < 255) {
            if (op2[j] == ',' || op2[j] == '\0') {
                curr_int[j - curr_int_start] = '\0';  // Extrait un nombre de l'operand
                int *var = (int*)malloc(sizeof(int));
                *var = atoi(curr_int);  // Convertit la chaîne en entier
                store(cpu->memory_handler, "DS", seg_size , var);  // Stocke la variable dans le segment
                if (op2[j] == '\0') break;
                seg_size++;
                curr_int_start = j+1;
            } else {
                curr_int[j - curr_int_start]   = op2[j];  // Copie le caractère dans le tableau
                curr_int[j+1 - curr_int_start] = '\0';
            }
            j++;
        }
        seg_size++;
    }
}

// Vérifie si une chaîne correspond à un modèle donné via une expression régulière
int matches(const char *base, const char *string)
{
    regex_t regex;
    int result = regcomp(&regex, base, REG_EXTENDED);
    if (result != 0) {
        printf("Regex compilation failed for base: %s\n", base);
        return 0;
    }
    result = regexec(&regex, string, 0, NULL, 0);
    regfree(&regex);
    return (result == 0);
}

// Résout l'adressage immédiat (convertit un operand en entier)
void *immediate_addressing(CPU *cpu, const char *operand)
{
    const char *base = "^[0-9]+$";
    if (!matches(base, operand)) return NULL;
    void *existing = hashmap_get(cpu->constant_pool, operand);
    if (existing != NULL)  return existing;
    int value = atoi(operand); //convertir operand en entier
    int *pval = (int*)malloc(sizeof(int));  // Alloue de la mémoire pour la valeur
    assert(pval);
    *pval = value;
    hashmap_insert(cpu->constant_pool, strdup(operand), pval);  // Insère la valeur dans la constant pool
    return (void*)pval;
}

// Résout l'adressage par registre (par exemple "AX")
void *register_addressing(CPU *cpu, const char *operand)
{
    const char *base = "^[A-D]X$";
    if (!matches(base, operand)) return NULL;
    void *ptr = hashmap_get(cpu->context, operand);
    if (ptr == NULL) printf("registre non trouve\n");
    return ptr;
}

// Résout l'adressage direct en mémoire (par exemple "[10]")
void *memory_direct_addressing(CPU *cpu, const char *operand)
{
    const char *base = "^\\[[0-9]+\\]$";
    if (!matches(base, operand)) return NULL;
    int pos = 0;
    if (sscanf(operand, "[%d]", &pos) != 1) {
        printf("Erreur sscanf\n");
        return NULL;
    }

    Segment *ds_segment = (Segment*)hashmap_get(cpu->memory_handler->allocated, "DS");
    if (ds_segment == NULL) {
        printf("Le segment DS n'est pas alloué.\n");
        return NULL;
    }
    if (pos < 0 || pos >= ds_segment->size) {
        printf("position hors limites\n");
        return NULL;
    } 
    if (ds_segment->start + pos < 0 || ds_segment->start + pos >= cpu->memory_handler->total_size) {
        printf("position hors limites dans la memoire totale\n");
        return NULL;
    }
    return cpu->memory_handler->memory[ds_segment->start + pos];  // Retourne l'adresse mémoire à la position spécifiée
}

// Résout l'adressage indirect par registre (par exemple "[AX]")
void *register_indirect_addressing(CPU *cpu, const char *operand)
{
    const char *base = "^\\[[A-D]X\\]$";
    if (!matches(base, operand)) return NULL;
    char *reg = strdup(operand);
    reg++;
    reg[strlen(reg)-1] = '\0';
    void *ptr = hashmap_get(cpu->context, reg);
    if (ptr == NULL) printf("registre non trouve\n");
    int pos = *(int*)ptr;

    Segment *ds_segment = (Segment*)hashmap_get(cpu->memory_handler->allocated, "DS");
    if (ds_segment == NULL) {
        printf("Le segment DS n'est pas alloué\n");
        return NULL;
    }
    if (pos < 0 || pos >= ds_segment->size) {
        printf("position hors limites\n");
        return NULL;
    }
    if (ds_segment->start + pos < 0 || ds_segment->start + pos >= cpu->memory_handler->total_size) {
        printf("position hors limites dans la memoire totale\n");
        return NULL;
    }
    return cpu->memory_handler->memory[ds_segment->start + pos];
}

// Résout l'adressage d'un opérande en fonction de son type
void *resolve_addressing(CPU *cpu, const char *operand)
{
    void *addr;
    void *(*adressing[4])(CPU*, const char*) = {&immediate_addressing, &register_addressing, &memory_direct_addressing, &register_indirect_addressing}; // Tableau de pointeurs vers les fonctions de résolution d'adressage pour chaque type d'adressage
    // Boucle sur les différentes fonctions d'adressage
    for (int i = 0; i < 4; ++i) {
        addr = adressing[i](cpu, operand);  // Tente de résoudre l'opérande avec la fonction courante
        if (addr != NULL) break;
    }
    // Si aucune résolution d'adressage n'a abouti, afficher un message d'erreur
    if (addr == NULL) printf("Erreur: operand non conforme : %s\n", operand);
    return addr;
}


void handle_MOV(CPU* cpu, void* src, void* dest)
{
    assert(src != NULL && dest != NULL);
    int *srce = (int*)src;
    int *deste = (int*)dest;
    *deste = *srce;
}


/* TESTS */
CPU* setup_test_environment()
{
    // Initialiser le CPU avec une taille mémoire de 1024 unités
    CPU *cpu = cpu_init(1024);
    if (cpu == NULL) {
        printf("Error: CPU initialization failed\n");
        return NULL;
    }

    // Initialiser les registres avec des valeurs spécifiques
    int *ax = (int*)hashmap_get(cpu->context, "AX");
    int *bx = (int*)hashmap_get(cpu->context, "BX");
    int *cx = (int*)hashmap_get(cpu->context, "CX");
    int *dx = (int*)hashmap_get(cpu->context, "DX");
    
    if (ax) *ax = 3;
    if (bx) *bx = 6;
    if (cx) *cx = 100;
    if (dx) *dx = 0;

    // Créer et initialiser le segment de données "DS" s'il n'existe pas déjà
    if (hashmap_get(cpu->memory_handler->allocated, "DS") == NULL) {
        create_segment(cpu->memory_handler, "DS", 0, 20);
    
        // Initialiser le segment de données avec des valeurs de test
        for ( int i = 0; i < 10; i ++) {
            int *value = (int*)malloc(sizeof(int));
            *value = i * 10 + 5; // Valeurs 5, 15, 25, 35...
            store(cpu->memory_handler, "DS", i , value) ;
        }
    }

    printf("Test environment initialized.\n") ;
    return cpu;
}

// Affiche les valeurs du segment de données "DS"
void print_data_segment(CPU *cpu)
{
    Segment *seg = (Segment *)hashmap_get(cpu->memory_handler->allocated, "DS");
    if(seg == NULL) {
        printf("Erreur: segment DS non trouve\n");
        return;
    }
    for (int i = seg->start; i <= seg->start+seg->size; i++) {
        if (cpu->memory_handler->memory[i] != NULL) {
            int *val = (int*)cpu->memory_handler->memory[i];
            printf("adresse %d: %d\n", i, *val);  // Affiche l'adresse et la valeur
        } 
    }
}

// Affiche l'état complet du CPU (segments de données, code, contexte et constant pool)
void print_cpu_state(CPU *cpu)
{
    assert(cpu);
    Pblue();printf("| ");Preset();
    printf("Data Segment :\n");
    Pblue();printf("|   ");Preset();
    print_segment(cpu->memory_handler, "DS", &printInt);
    Pblue();printf("| ");Preset();
    printf("Code Segment :\n");
    Pblue();printf("|   ");Preset();
    print_segment(cpu->memory_handler, "CS", &print_v_instruction);
    Pblue();printf("| ");Preset();
    printf("Context :\n");
    Pblue();printf("|   ");Preset();
    print_hashmap(cpu->context);
    Pblue();printf("| ");Preset();
    printf("Constant Pool :\n");
    Pblue();printf("|   ");Preset();
    print_hashmap(cpu->constant_pool);
    printf("\n");
}