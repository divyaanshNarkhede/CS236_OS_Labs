#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PGSIZE 4096
#define MAXVA (1L << (9 + 9 + 9 + 12 - 1))
#define TRAMPOLINE (MAXVA - PGSIZE)

int main(int argc, char *argv[])
{
    uint64 tramp_va;
    uint64 tramp_pa;
    tramp_va = TRAMPOLINE;

    // Translate trampoline VA to PA
    // tramp_pa1 = k_va_to_pa(tramp_va);
    tramp_pa = va_to_pa(tramp_va);

    printf("Trampoline virtual address : %p\n", (void *)tramp_va);
    // printf("Trampoline physical address (k_va_to_pa): %p\n", (void *)tramp_pa1);
    printf("Trampoline physical address (va_to_pa): %p\n", (void *)tramp_pa);

    exit(0);
}
