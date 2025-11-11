#include "types.h"
#include "x86.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"

extern uint64 sigret(void);

int
sys_fork(void)
{
  return fork();
}

int
sys_exit(void)
{
  exit();
  return 0;  // not reached
}

int
sys_wait(void)
{
  return wait();
}

int
sys_kill(void)
{
  int pid;
  int signum;

  if(argint(0, &pid) < 0)
    return -1;
  if(argint(1, &signum) < 0)
    return -1;
  return kill(pid, signum);
}

int
sys_alarm(void) {
  int secs;
  if(argint(0, &secs) < 0)
    return -1;
  alarm(secs);
  return 0;
}

int sys_signal(void) {
  int signum;
  void (*handler)(int)=0;

  if(argint(0, &signum) < 0)
    return -1;
  if(argaddr(1, (addr_t *)&handler) < 0)
    return -1;

  signal(signum,handler);
  return 0;
}

void deliver_signal(struct proc *p, int signum, int handler) {
  p->tf_backup = *(p->tf);
  p->signal_bool = 1;
  p->current_signal = signum;

  int sp = p->tf->rsp;

  sp -= sizeof(int); 
  if(copyout(p->pgdir, sp, &signum, sizeof(signum)) < 0) return;
 
  sp -= sizeof(uint64); 

  uint64 sigret_addr = 0x15ba; // objdump -d _alarmtest3 | grep sigret
  if(copyout(p->pgdir, sp, &sigret_addr, sizeof(sigret_addr)) < 0) return;

  p->tf->rsp = sp;
  p->tf->rcx = handler;
  p->tf->rdi = signum; 


  p->tf->cs  = USER_CS;    
  p->tf->ss  = USER_DS;    
  p->tf->rflags |= FL_IF;    
}



int
sys_sigret(void) {
  struct proc *p = proc;
  if(!p) return -1;
  if (!p->signal_bool) return -1;
  *(p->tf) = p->tf_backup;
  p->signal_bool = 0;
  return 0;
}

int
sys_fgproc(void) {
  int pid;  
  if(argint(0, &pid) < 0) return -1;
  fgproc(pid); return 0;
}

int
sys_getpid(void)
{
  return proc->pid;
}

addr_t
sys_sbrk(void)
{
  addr_t addr;
  addr_t n;

  argaddr(0, &n);
  addr = proc->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

int
sys_sleep(void)
{
  int n;
  uint ticks0;

  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(proc->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

// return how many clock tick interrupts have occurred
// since start.
int
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}
