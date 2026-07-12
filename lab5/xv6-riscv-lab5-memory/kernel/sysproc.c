#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

extern struct proc proc[NPROC];
extern pagetable_t kernel_pagetable;

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
}

uint64
sys_getvasize(void)
{
  int sz = myproc()->sz;
  return sz;
}

uint64
sys_getpasize(void)
{
  int rss_count = 0;
  uint64* pageTableAddress = myproc()->pagetable;
  for(uint64 addr = 0 ; addr < KERNBASE ; addr += PGSIZE){
    pte_t * pte = walk(pageTableAddress , addr , 0);
    if(pte == 0 || (*pte & PTE_V) == 0){
      continue;
    }
    else{
      rss_count++;
    }
  }
  return rss_count * PGSIZE;
}

uint64
sys_getpf(void){
  return myproc()->lazy_faults;
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    if(addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64
sys_pte_valid(void)
{
  uint64 va;
  struct proc *p = myproc();

  argaddr(0, &va);

  return ismapped(p->pagetable, va);
}

uint64
sys_va_to_pa(void)
{
  uint64 va;
  struct proc *p = myproc();
  pte_t *pte;
  uint64 pa;

  argaddr(0, &va);

  pte = walk(p->pagetable, va, 0);
  
  if(pte == 0)
    return 0;

  if((*pte & PTE_V) == 0)
    return 0;

  // Extract physical address from PTE
  pa = PTE2PA(*pte);

  // Add page offset
  return pa + (va % PGSIZE);
}

uint64
sys_k_va_to_pa(void)
{
  uint64 va;
  pte_t *pte;
  uint64 pa;

  argaddr(0, &va);

  pte = walk(kernel_pagetable, va, 0);
  
  if(pte == 0)
    return 0;

  if((*pte & PTE_V) == 0)
    return 0;

  // Extract physical address from PTE
  pa = PTE2PA(*pte);

  // Add page offset
  return pa + (va % PGSIZE);
}

uint64
sys_get_pteflags(void)
{
  uint64 va;
  struct proc *p = myproc();
  pte_t *pte;

  argaddr(0, &va);

  // Walk the user page table
  pte = walk(p->pagetable, va, 0);
  
  if((*pte & PTE_V) == 0)
    return 0;

  printf("VA: %p -> ", (void*)va);
  printf("R:%d ", (*pte & PTE_R) ? 1 : 0);
  printf("W:%d ", (*pte & PTE_W) ? 1 : 0);
  printf("X:%d ", (*pte & PTE_X) ? 1 : 0);
  printf("U:%d\n", (*pte & PTE_U) ? 1 : 0);

  return 0;
}

uint64
sys_print_pgdirs(void)
{
  struct proc *p = myproc();
  uint64 usrpg_pa;
  pte_t *pte;
  pte = walk(p->pagetable, 0, 0);
  if((*pte & PTE_V) == 0){
    usrpg_pa = 0;
  }else{
    usrpg_pa = PTE2PA(*pte);
    usrpg_pa += (0 % PGSIZE);

  }

  printf("Physical Address of Kernel root pagetable : %p\n", (void*)kernel_pagetable);
  printf("Physical Address of User root pagetable   : %p\n", (void*)usrpg_pa);
  printf("Physical Address of Current satp register : %p\n", (void*)SATP_TO_PA(r_satp()));
  return 0;
}

uint64
sys_va_to_pte(void)
{
  uint64 va;
  struct proc *p = myproc();
  pte_t *pte;

  argaddr(0, &va);

  pte = walk(p->pagetable, va, 0);
  
  if(pte == 0)
    return 0;

  if((*pte & PTE_V) == 0)
    return 0;

  return PTE2PA(*pte);
}