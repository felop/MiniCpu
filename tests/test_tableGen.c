#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "tableGen.h"

int main(void) {
    // Création
    HashMap *map = hashmap_create();
    assert(map != NULL);
    printf("hashmap cree avec succes\n");

    //Insertion et get (valeurs allouées dynamiquement)
    int *v1 = malloc(sizeof(int));  
    int *v2 = malloc(sizeof(int));  
    int *v3 = malloc(sizeof(int));  
    *v1 = 10; *v2 = 20; *v3 = 30;
    assert(hashmap_insert(map, "clé1", v1) == 0);
    assert(hashmap_insert(map, "clé2", v2) == 0);
    assert(hashmap_insert(map, "clé3", v3) == 0);
    printf("insertion ok\n");

    //Vérification de la récupération
    int *r1 = (int*)hashmap_get(map, "clé1");   
    int *r2 = (int*)hashmap_get(map, "clé2");   
    int *r3 = (int*)hashmap_get(map, "clé3"); 
    assert(r1 && *r1 == 10);
    assert(r2 && *r2 == 20);
    assert(r3 && *r3 == 30);
    printf("recuperation ok\n");


    //Suppression clé existante
    assert(hashmap_remove(map, "clé2") == 0);
    assert(hashmap_get(map, "clé2") == NULL);
    printf("suppression bonne\n");

   
    // Nettoyage 
    hashmap_destroy(map);
    printf("nettoyage ok\n");

    printf("EVERYTHING OK\n");
    return 0;
}