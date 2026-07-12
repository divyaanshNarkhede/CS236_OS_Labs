#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "shm.h"

uint64
sys_shm_init(void)
{
    if(shm.valid) return -1;
    if(shm.refcnt>=0) return -1;
    shm.kva=(uint64)kalloc();
    if(shm.kva==0) return -1;
    memset((void*)shm.kva,0,PGSIZE);
    struct proc* p=myproc();
    if(p->isAttached==1) return -1;
    p->isAttached=-1;
    shm.refcnt=0;
    shm.valid=1;
    return 0;
}

uint64
sys_shm_attach(void)
{
    if(!shm.valid) return 0;
    if(shm.refcnt==-1) return 0;
    struct proc* p=myproc();
    if(p->isAttached==1) return 0;
    uint64 addr=TRAPFRAME-PGSIZE;
    if(mappages(p->pagetable,addr,PGSIZE,shm.kva,PTE_R | PTE_U | PTE_W)<0) {
        return 0;
    }
    p->isAttached=1;
    shm.refcnt++;
    return addr;
}

uint64
sys_shm_detach(void)
{
    if(!shm.valid) return -1;
    if(shm.refcnt==-1) return -1;
    struct proc* p=myproc();
    if(p->isAttached!=1) return -1;
    uint64 addr=TRAPFRAME-PGSIZE;
    uvmunmap(p->pagetable, addr, 1, 0);
    p->isAttached=-1;
    shm.refcnt--;
    return 0;
}

uint64
sys_shm_destroy(void)
{
    if(!shm.valid) return -1;
    if(shm.refcnt!=0) return -1;
    struct proc* p=myproc();

    shm.refcnt=-1;
    kfree((void *)shm.kva);
    shm.kva=0;
    shm.valid=0;
    p->isAttached=-1;
    return 0;
}

uint64
sys_shm_refcount(void)
{
    return (uint64)shm.refcnt;
}
