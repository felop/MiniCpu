#include "memHandler.h"

// Initialise un nouveau segment memoire
Segment* init_seg(int start, int size, Segment* next)
{
    Segment* seg = (Segment*)malloc(sizeof(Segment));

    seg->start = start;
    seg->size = size;
    seg->next = next;
    
    return seg;
}

// Initialise le gestionnaire de memoire
MemoryHandler* memory_init(int size)
{
    MemoryHandler* memH = (MemoryHandler*)malloc(sizeof(MemoryHandler));
    Segment* seg = init_seg(0, size, NULL);
    
    memH->memory = calloc(size, sizeof(void*)); // tableau de pointeurs initialisé à NULL
    memH->total_size = size;
    memH->free_list = seg; // toute la mémoire est libre au départ
    memH->allocated = hashmap_create(); // segments alloués (ex : Cs Ds etc) seront stockés ici

    return memH;
}

// Renvoie segment libre s’il en existe un
Segment* find_free_segment(MemoryHandler* handler, int start, int size, Segment** prev)
{
    assert(handler);

    if (start >= handler->total_size || start+size > handler->total_size) return NULL; // on vérifie si l'espace demandé dépasse la taille totale de la mémoire 

    Segment* seg = handler->free_list;
    *prev = NULL;

    // Recherche d'un segment libre assez grand et contenant [start, start+size]
    while (seg != NULL) {
        if (seg->start <= start && start + size <= seg->start + seg->size) {
            return seg;
        }
        *prev = seg;
        seg = seg->next;
    }
    return NULL;
}

// Allouer dynamiquement un segment
int create_segment(MemoryHandler *handler, const char *name, int start, int size)
{
    assert(handler && name && size);
    Segment* prev;
    Segment* freeseg = find_free_segment(handler, start, size, &prev);

    if (freeseg == NULL) return -1;

    // création du segment alloué
    Segment* newseg = (Segment*)malloc(sizeof(Segment));

    newseg->start=start;
    newseg->size=size;
    newseg->next=NULL;

    // insertion dans la table des segments alloués
    if (hashmap_insert(handler->allocated, name, newseg) != 0) return -1;

    // mise à jour de la free_list après découpage du segment libre
    Segment* freeseg_h1 = NULL;
    Segment* freeseg_h2 = NULL;

    if (start > freeseg->start) {
        freeseg_h1 = (Segment*)malloc(sizeof(Segment));
        freeseg_h1->start = freeseg->start;
        freeseg_h1->size  = start - freeseg->start;
        freeseg_h1->next = NULL;
    }

    if (start + size < freeseg->start + freeseg->size) {
        freeseg_h2 = (Segment*)malloc(sizeof(Segment));
        freeseg_h2->start = start + size;
        freeseg_h2->size  = freeseg->start + freeseg->size - start - size;
        freeseg_h2->next = NULL;
    }

    if (freeseg_h1 && freeseg_h2) {
        freeseg_h1->next = freeseg_h2;
        freeseg_h2->next = freeseg->next;
    } else if (freeseg_h1) {
        freeseg_h1->next = freeseg->next;
    } else if (freeseg_h2) {
        freeseg_h2->next = freeseg->next;
    }

    if (prev != NULL) {
        if (freeseg_h1) prev->next = freeseg_h1;
        else if (freeseg_h2) prev->next = freeseg_h2;
        else prev->next = freeseg->next;
    } else {
        if (freeseg_h1) handler->free_list = freeseg_h1;
        else if (freeseg_h2) handler->free_list = freeseg_h2;
        else handler->free_list = freeseg->next;
    }

    free(freeseg);
    return 0;
}


void merge_seg(Segment* segA, Segment* segB)
{
    assert(segA && segB);
    assert(segA->start + segA->size == segB->start); // segA et segB doivent être consécutifs

    segA->size += segB->size;
    segA->next = segB->next;
    
    free(segB);
}

// Libère un segment mémoire alloué
int remove_segment(MemoryHandler *handler, const char *name)
{
    assert(handler && name);

    Segment *tofree = (Segment *) hashmap_get(handler->allocated, name);
    if (tofree == NULL) return -1;

    // on recrée un segment à remettre dans la free list
    Segment *freeSeg = (Segment *) malloc(sizeof(Segment));
    
    freeSeg->start = tofree->start;
    freeSeg->size = tofree->size;
    freeSeg->next = NULL;

    hashmap_remove(handler->allocated, name); // supprime l'entrée de la table des segments alloués

    // recherche des voisins dans la free_list à fusionner
    Segment *mergePrev = NULL, *mergeNext = NULL;
    Segment *seg = handler->free_list;
    
    while (seg != NULL) {
        if (seg->start + seg->size <= freeSeg->start) mergePrev = seg;
        if (seg->start >= freeSeg->start + freeSeg->size) {mergeNext = seg; break;}
        seg = seg->next;
    }

    // fusion avec le suivant si contigu
    if (mergeNext != NULL) {
        if (mergeNext->start == freeSeg->start + freeSeg->size) merge_seg(freeSeg, mergeNext);
        else freeSeg->next = mergeNext;
    } 
    else {
        freeSeg->next = NULL;
    }

    // fusion avec le précédent si contigu
    if (mergePrev != NULL) {
        if (mergePrev->start + mergePrev->size == freeSeg->start) merge_seg(mergePrev, freeSeg);
        else mergePrev->next = freeSeg;
    } 
    else {
        handler->free_list = freeSeg;
    }

    return 0;
}

// Supprime tous les segments mémoire alloués
void memory_destroy(MemoryHandler *handler) {
    if (!handler) return;
    
    free(handler->memory);
    Segment *seg = handler->free_list;
    
    while (seg) {
        Segment *next = seg->next;
        free(seg);
        seg = next;
    }
    
    hashmap_destroy(handler->allocated);
    free(handler);
}


void print_segment(MemoryHandler *handler, const char *name, void (*printFunc)(void*))
{
    Segment *seg = (Segment*)hashmap_get(handler->allocated, name);
    if(seg == NULL) {
        printf("Erreur: segment %s non trouve\n", name);
        return;
    }

    printf("segment \"%s\" (%d - %d) ", name, seg->start, seg->start + seg->size);
    for (int i = seg->start; i < seg->start+seg->size; i++) {
        printf("  ");
        void *val = handler->memory[i];
        if (val == NULL) printf("NULL");
        else printFunc(val);
    }
    printf("\n");
}


void printInt(void* addr)
{
    printf("%d", *(int*)addr); // imprime un entier stocké à l'adresse
}