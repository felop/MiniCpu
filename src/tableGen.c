#include "tableGen.h"


unsigned long simple_hash(const char *str)
{
    unsigned long hash = 5381;
    int c;

    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }

    return hash;
}


HashMap* hashmap_create()
{
    
    HashMap* hashmap = (HashMap*)malloc(sizeof(HashMap));
    HashEntry* hashentry = (HashEntry*)calloc(TABLE_SIZE, sizeof(HashEntry));
    
    hashmap->size = TABLE_SIZE;
    hashmap->table = hashentry;
    
    return hashmap;
}


int hashmap_insert(HashMap *map, const char *key, void *value)
{
    assert(map);
    assert(key != NULL);
    assert(value != NULL);

    unsigned long id = simple_hash(key)%TABLE_SIZE;
    unsigned long id_original = id;

    // recherche d'une case vide ou d'une case avec la même clé (pour éviter collision infinie)
    while (map->table[id].key != NULL && map->table[id].key != key) {
        
        id = (id+1)%TABLE_SIZE;
        if (id == id_original) return -1; // boucle complète -> table pleine
    }

    // insertion de la nouvelle entrée
    map->table[id].key = strdup(key);
    map->table[id].value = value;

    return 0;
}


void* hashmap_get(HashMap *map, const char *key)
{
    assert(map);
    assert(key);

    unsigned long id = simple_hash(key)%TABLE_SIZE;
    unsigned long id_original = id;

    // sondage linéaire jusqu'à trouver la clé ou revenir au point de départ
    while (map->table[id].key != NULL) {
        
        if (map->table[id].key != TOMBSTONE && strcmp(map->table[id].key, key) == 0) {
            return map->table[id].value;
        }
        
        id = (id+1)%TABLE_SIZE;
        if (id == id_original) return NULL;
    }
    return NULL;
}


int hashmap_remove(HashMap *map, const char *key)
{
    assert(map);
    assert(key);

    unsigned long id = simple_hash(key)%TABLE_SIZE;
    unsigned long id_original = id;

    // sondage pour trouver la clé à supprimer
    while (map->table[id].key != NULL) {
        if (strcmp(map->table[id].key, key) == 0) {
            
            free(map->table[id].value);
            free(map->table[id].key);
            
            map->table[id].key = (char*)TOMBSTONE;   // marque la case comme supprimée
            map->table[id].value = TOMBSTONE;
            
            return 0;
        }
        
        id = (id+1)%TABLE_SIZE;
        
        if (id == id_original) return -1;
    }
    return -1;
}


void hashmap_destroy(HashMap *map) {
    if (!map) return;
    
    for (int i=0; i<TABLE_SIZE; i++) {
        if (map->table[i].value != NULL && map->table[i].value != TOMBSTONE) {
            
            free(map->table[i].value);  //libère la valeur si non supprimée
            free(map->table[i].key);    // libère la clé associée
        }
    }
    
    free(map->table);
    free(map);
}


/* TESTS */
void print_hashmap(HashMap *map) {
    for (int i = 0; i < map->size; i++) {
        if (map->table[i].key!=NULL && map->table[i].key != TOMBSTONE) {
            int *val = (int *)map->table[i].value;
            printf("    %s -> %d", map->table[i].key, *val); // affichage clé -> valeur
        }
    }
    printf("\n");
}