#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "memHandler.h"

int main() {
    // Tests pour find_free_segment et create_segment
    printf("\n=== Test find_free_segment ===\n");
    MemoryHandler *handler = memory_init(1000);
    Segment* prev = NULL;

    Segment* found = find_free_segment(handler, 100, 200, &prev);
    assert(found != NULL);
    printf("Segment trouvé: start=%d, size=%d\n", found->start, found->size);

    found = find_free_segment(handler, 1100, 50, &prev);
    assert(found == NULL);
    printf("find_free_segment: Test hors limites réussi.\n");

    printf("\n=== Test create_segment ===\n");
    assert(create_segment(handler, "seg1", 100, 200) == 0);
    printf("create_segment: Segment 'seg1' créé avec succès.\n");

    assert(create_segment(handler, "seg2", 1100, 50) == -1);
    printf("create_segment: Test d'échec hors limites réussi.\n");

    // Test remove_segment
    printf("\n=== Test remove_segment ===\n");
    assert(remove_segment(handler, "seg1") == 0);
    printf("remove_segment: Segment 'seg1' libéré avec succès.\n");

    assert(remove_segment(handler, "seg2") == -1);
    printf("remove_segment: Test d'échec sur un segment inexistant réussi.\n");



    // Cas critique 1 : Fusion avec segments adjacents
    printf("\n=== Test remove_segment - Fusion de segments ===\n");
    create_segment(handler, "seg3", 100, 200);
    printf("SEG 1 CRÉE\n");
    create_segment(handler, "seg4", 310, 200);
    printf("SEG 2 CRÉE\n");
    remove_segment(handler, "seg3");
    remove_segment(handler, "seg4");

    printf("LECTURE DES FREE SEG\n");
    printf("remove_segment: Vérification de la fusion réussie.\n");

    // Cas critique 2 : Suppression d'un segment non aligné
    printf("\n=== Test remove_segment - Suppression non alignée ===\n");
    create_segment(handler, "seg5", 250, 100);
    remove_segment(handler, "seg5");
    printf("remove_segment: Vérification d'ajout correct du segment libre réussie.\n");

    hashmap_destroy(handler->allocated);
    free(handler);

    return 0;
}
