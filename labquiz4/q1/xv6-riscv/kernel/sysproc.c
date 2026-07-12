#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

extern int sched_trace;

struct spinlock futex_lock;

uint64 sys_exit(void)
{
    int n;
    argint(0, &n);
    kexit(n);
    return 0; // not reached
}

uint64 sys_getpid(void)
{
    return myproc()->pid;
}

uint64 sys_fork(void)
{
    return kfork();
}

uint64 sys_wait(void)
{
    uint64 p;
    argaddr(0, &p);
    return kwait(p);
}

uint64 sys_sbrk(void)
{
    uint64 addr;
    int t;
    int n;

    argint(0, &n);
    argint(1, &t);
    addr = myproc()->sz;

    if (t == SBRK_EAGER || n < 0) {
        if (growproc(n) < 0) {
            return -1;
        }
    } else {
        // Lazily allocate memory for this process: increase its memory
        // size but don't allocate memory. If the processes uses the
        // memory, vmfault() will allocate it.
        if (addr + n < addr)
            return -1;
        if (addr + n > TRAPFRAME(NPROC))
            return -1;
        myproc()->sz += n;
        update_sz(myproc()->tgid, myproc()->sz);
    }
    return addr;
}

uint64 sys_pause(void)
{
    int n;
    uint ticks0;

    argint(0, &n);
    if (n < 0)
        n = 0;
    acquire(&tickslock);
    ticks0 = ticks;
    while (ticks - ticks0 < n) {
        if (killed(myproc())) {
            release(&tickslock);
            return -1;
        }
        sleep(&ticks, &tickslock);
    }
    release(&tickslock);
    return 0;
}

uint64 sys_kill(void)
{
    int pid;

    argint(0, &pid);
    return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64 sys_uptime(void)
{
    uint xticks;

    acquire(&tickslock);
    xticks = ticks;
    release(&tickslock);
    return xticks;
}

uint64 sys_clone(void)
{
    uint64 fn;
    uint64 arg;
    uint64 stack;

    argaddr(0, &fn);
    argaddr(1, &arg);
    argaddr(2, &stack);

    return clone(fn, arg, stack);
}

uint64 sys_join(void)
{
    return join();
}


uint64
sys_futex_wait(void)
{
    /* TODO */
    uint64 uaddr;
    argaddr(0, &uaddr);
    int val=0;
    acquire(&futex_lock);
    if(copyin(myproc()->pagetable,(char*)&val,uaddr,sizeof(int))<0) {
        release(&futex_lock);
        return -1;
    }
    if(val==1) {
        sleep((void*)uaddr,&futex_lock);
    }
    release(&futex_lock);
    return 0;
}

uint64
sys_futex_wake(void)
{
    /* TODO */
    uint64 uaddr;
    int arg;
    argaddr(0, &uaddr);
    argint(1, &arg);

    if(arg==0) {
        wakeup((void*)uaddr);
        return 0;
    }
    else if(arg==1) {
        wakeup_one((void*)uaddr);
        return 0;
    }
    else if(arg==2) {
        wakeup_one_priority((void*)uaddr);
        return 0;
    }
    return -1;
}


/* DO NOT MODIFY THIS SECTION */
uint64
sys_set_priority(void)
{
    int pid;
    int priority;
    argint(0, &pid);
    argint(1, &priority);

    return set_priority(pid, priority);
}

uint64
sys_set_sched_trace(void)
{
    int enable;
    argint(0, &enable);
    sched_trace = enable;
    return 0;
}
/* DO NOT MODIFY - END */
