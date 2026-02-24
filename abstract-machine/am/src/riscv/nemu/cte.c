#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>
#include <stdio.h>
#include <inttypes.h>

static Context* (*user_handler)(Event, Context*) = NULL;

Context* __am_irq_handle(Context *c) {
  if (user_handler) {
 //   printf("== context dump ==\n");
 //   printf("context ptr=%p\n", (void *)c);
   // for (int i = 0; i < NR_REGS; i++) {
    //  printf(" x%02d = 0x%" PRIxPTR "\n", i, (uintptr_t)c->gpr[i]);
   // }
   // printf(" mcause=0x%" PRIxPTR " mstatus=0x%" PRIxPTR " mepc=0x%" PRIxPTR "\n",
   //        (uintptr_t)c->mcause, (uintptr_t)c->mstatus, (uintptr_t)c->mepc);
  //  printf(" pdir=%p\n", c->pdir);

    Event ev = {0};
    switch (c->mcause) {
      case 0x8:  
      case 0xb:  
        c->mepc += 4;
        if ((intptr_t)c->GPR1 == -1) ev.event = EVENT_YIELD;
        else ev.event = EVENT_SYSCALL;
        break;
      default: ev.event = EVENT_ERROR; break;
    }

    c = user_handler(ev, c);
    assert(c != NULL);
  }

  return c;
}

extern void __am_asm_trap(void);

bool cte_init(Context*(*handler)(Event, Context*)) {
  
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));

  
  user_handler = handler;

  return true;
}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  Context *ctx = (Context *)((char *)kstack.end - sizeof(Context));
  memset(ctx, 0, sizeof(Context));

  /* set stack pointer (x2) to the top of the kernel stack */
  ctx->gpr[2] = (uintptr_t)kstack.end;

  /* pass argument in a0 (x10) */
  ctx->gpr[10] = (uintptr_t)arg;

  /* start execution at entry (mepc) */
  ctx->mepc = (uintptr_t)entry;

  return ctx;
}

void yield() {
#ifdef __riscv_e
  asm volatile("li a5, -1; ecall");
#else
  asm volatile("li a7, -1; ecall");
#endif
}

bool ienabled() {
  return false;
}

void iset(bool enable) {
}
