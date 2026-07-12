#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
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
sys_kmap(void)
{
  struct proc* p = myproc();
  if (p->shm != 0) return -1;  // already initialized

  char* mem = kalloc();
  if (mem == 0) return -1;

  memset(mem, 0, PGSIZE);

  uint64 uaddr = PGROUNDUP(p->sz);
  // calling heap after this might lead to holes in

  if (mappages(p->pagetable, uaddr, PGSIZE, (uint64)mem,
               PTE_R | PTE_W | PTE_U) < 0) {
      kfree(mem);
      return -1;
  }

  p->sz = uaddr + PGSIZE;
  p->shm = (struct shm_channel*)mem;

  return uaddr;
}

uint64
sys_tfork(void)
{
  int n;
  uint64 pids;
  struct proc* p = myproc();

  argint(0, &n);
  if (n < 0) return -1;

  argaddr(1, &pids);

  for (int i = 0; i < n; i++) {
    int pid = kfork();
    if (pid < 0) return -1;
    if (pid == 0) return 0;

    // read copyout
    if (copyout(p->pagetable, pids + i * sizeof(int), (char*)&pid,
                sizeof(int)) < 0)
      return -1;
  }

  return n;
}

uint64
sys_tfork2(void)
{
  int n;
  uint64 pids;
  struct proc* p = myproc();

  argint(0, &n);
  if (n < 0) return -1;

  argaddr(1, &pids);

  int curr_parent = p->pid;
  for (int i = 0; i < n; i++) {
    int pid = pfork(curr_parent);
    if (pid < 0) return -1;
    if (pid == 0) return 0;

    // read copyout
    if (copyout(p->pagetable, pids + i * sizeof(int), (char*)&pid,
                sizeof(int)) < 0)
      return -1;

    // setting new child's pid for next parent
    curr_parent = pid;
  }

  return n;
}

uint64
sys_getppid(void)
{
  struct proc* p = myproc();
  if (p->parent) return p->parent->pid;

  return -1;
}
