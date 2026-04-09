#ifndef MEMHANDLER_H
#define MEMHANDLER_H

#include "tableGen.h"
#include "Pcolors.h"

typedef struct segment {
    int start ;                 // Position de debut (adresse) du segment dans la memoire
    int size ;                  // Taille du segment en unites de memoire
    struct segment *next ;      // Pointeur vers le segment suivant dans la liste chainee
} Segment ;

typedef struct memoryHandler {
    void **memory;              // Tableau de pointeurs vers la memoire allouee
    int total_size;             // Taille totale de la memoire geree
    Segment *free_list;         // Liste chainee des segments de memoire libres
    HashMap *allocated;         // Table de hachage (nom, segment)
} MemoryHandler;

Segment*    init_seg(int start, int size, Segment* next);
MemoryHandler   *memory_init(int size);
Segment*    find_free_segment(MemoryHandler* handler, int start, int size, Segment** prev);
int     create_segment(MemoryHandler *handler, const char *name, int start, int size);
void    merge_seg(Segment* segA, Segment* segB);
int     remove_segment(MemoryHandler *handler, const char *name);
void    memory_destroy(MemoryHandler *handler);

/* TESTS */
void    print_segment(MemoryHandler *handler, const char *name, void (*printFunc)(void*));
void    printInt(void* addr);

#endif