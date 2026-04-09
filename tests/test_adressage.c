#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"           
#include "tableGen.h"       
#include "memHandler.h"  


int main(void) {
    CPU *cpu = setup_test_environment();
    if (cpu == NULL) {
        printf("Erreur setup.\n");
        return 1;
    }
    print_cpu_state(cpu);

    //test 1 adressage immédiat
    void *src_immediate = immediate_addressing(cpu, "42");
    void *dest_imm = register_addressing(cpu, "AX");
    printf("AX = %d\n", *(int*)dest_imm);
    handle_MOV(cpu, src_immediate, dest_imm);
    printf("Test Adressage Immédiat : AX = %d\n\n", *(int*)dest_imm);
    
    // test 2 adressage par registre
    void *src_reg = register_addressing(cpu, "BX");
    void *dest_reg = register_addressing(cpu, "CX");
    printf("BX = %d, CX = %d\n", *(int*)src_reg, *(int*)dest_reg);
    handle_MOV(cpu, src_reg, dest_reg);
    printf("Test Adressage par Registre : CX = %d\n\n", *(int*)dest_reg);

    // test 3 adressage direct
    void *src_dir = register_addressing(cpu, "AX");
    void *dest_ptr_dir = memory_direct_addressing(cpu, "[5]");
    printf("AX = %d, *[5] = %d\n", *(int*)src_dir, *(int*)dest_ptr_dir);
    handle_MOV(cpu, src_dir, dest_ptr_dir);
    printf("Test Adressage Direct : *[5] = %d\n\n", *(int*)dest_ptr_dir);

    // test 3 adressage indirect
    void *src_ind = immediate_addressing(cpu, "123");
    void *dest_ptr_ind = register_indirect_addressing(cpu, "[BX]");
    void *ptr_ind = register_addressing(cpu, "BX");
    printf("BX = %d, *[BX] = %d\n", *(int*)ptr_ind, *(int*)dest_ptr_ind);
    handle_MOV(cpu, src_ind, dest_ptr_ind);
    printf("Test Adressage Indirect : [BX] = %d (attendu 123)\n", *(int*)dest_ptr_ind);
    printf("\n");

    print_cpu_state(cpu);
    cpu_destroy(cpu);
    
    return 0;
}