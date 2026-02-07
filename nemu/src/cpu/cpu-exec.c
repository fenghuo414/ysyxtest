

#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/difftest.h>
#include <locale.h>
#include "../../monitor/sdb/sdb.h"
  

#define MAX_INST_TO_PRINT 10

#define LOOP_DETECT_BUF 64
#define LOOP_DETECT_MAX_PERIOD 16
#define LOOP_DETECT_REPEATS 6
#define LOOP_DETECT_MIN_INST 100000

#ifdef CONFIG_ITRACE
#define IRINGBUF_SIZE 32

typedef struct {
  vaddr_t pc;
  char logbuf[128];
  bool valid;
} ITraceRingEntry;

static ITraceRingEntry iringbuf[IRINGBUF_SIZE];
static int iringbuf_pos = 0;
static int iringbuf_count = 0;

static void iringbuf_push(vaddr_t pc, const char *logbuf) {
  ITraceRingEntry *entry = &iringbuf[iringbuf_pos];
  entry->pc = pc;
  snprintf(entry->logbuf, sizeof(entry->logbuf), "%s", logbuf);
  entry->valid = true;

  iringbuf_pos = (iringbuf_pos + 1) % IRINGBUF_SIZE;
  if (iringbuf_count < IRINGBUF_SIZE) {
    iringbuf_count++;
  }
}

static void iringbuf_dump(vaddr_t halt_pc) {
  if (iringbuf_count == 0) {
    return;
  }

  printf("iringbuf:\n");
  int start = (iringbuf_pos - iringbuf_count + IRINGBUF_SIZE) % IRINGBUF_SIZE;
  for (int i = 0; i < iringbuf_count; i++) {
    int idx = (start + i) % IRINGBUF_SIZE;
    ITraceRingEntry *entry = &iringbuf[idx];
    if (!entry->valid) {
      continue;
    }
    const char *mark = (entry->pc == halt_pc) ? "--> " : "    ";
    printf("%s%s\n", mark, entry->logbuf);
  }
}
#endif

static vaddr_t loop_buf[LOOP_DETECT_BUF];
static int loop_pos = 0;
static int loop_count = 0;

static bool loop_detect_update(vaddr_t pc) {
  loop_buf[loop_pos] = pc;
  loop_pos = (loop_pos + 1) % LOOP_DETECT_BUF;
  if (loop_count < LOOP_DETECT_BUF) {
    loop_count++;
  }

  for (int period = 1; period <= LOOP_DETECT_MAX_PERIOD; period++) {
    int needed = period * LOOP_DETECT_REPEATS;
    if (loop_count < needed) {
      continue;
    }

    bool match = true;
    for (int r = 1; r < LOOP_DETECT_REPEATS && match; r++) {
      for (int i = 0; i < period; i++) {
        int idx_a = (loop_pos - 1 - i - (r - 1) * period + LOOP_DETECT_BUF) % LOOP_DETECT_BUF;
        int idx_b = (loop_pos - 1 - i - r * period + LOOP_DETECT_BUF) % LOOP_DETECT_BUF;
        if (loop_buf[idx_a] != loop_buf[idx_b]) {
          match = false;
          break;
        }
      }
    }

    if (match) {
      return true;
    }
  }

  return false;
}

CPU_state cpu = {};
uint64_t g_nr_guest_inst = 0;
static uint64_t g_timer = 0; // unit: us
static bool g_print_step = false;

void device_update();

static void trace_and_difftest(Decode *_this, vaddr_t dnpc) {
#ifdef CONFIG_ITRACE_COND
  if (ITRACE_COND) { log_write("%s\n", _this->logbuf); }
#endif

  if (g_print_step) {
    IFDEF(CONFIG_ITRACE, puts(_this->logbuf));
  }

  IFDEF(CONFIG_DIFFTEST, difftest_step(_this->pc, dnpc));
}


static void exec_once(Decode *s, vaddr_t pc) {
  s->pc = pc;
  s->snpc = pc;
  isa_exec_once(s);
  cpu.pc = s->dnpc;

#ifdef CONFIG_ITRACE
  char *p = s->logbuf;
  p += snprintf(p, sizeof(s->logbuf), FMT_WORD ":", s->pc);
  int ilen = s->snpc - s->pc;
  int i;
  uint8_t *inst = (uint8_t *)&s->isa.inst;
#ifdef CONFIG_ISA_x86
  for (i = 0; i < ilen; i ++) {
#else
  for (i = ilen - 1; i >= 0; i --) {
#endif
    p += snprintf(p, 4, " %02x", inst[i]);
  }
  int ilen_max = MUXDEF(CONFIG_ISA_x86, 8, 4);
  int space_len = ilen_max - ilen;
  if (space_len < 0) space_len = 0;
  space_len = space_len * 3 + 1;
  memset(p, ' ', space_len);
  p += space_len;

  void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte);
  disassemble(p, s->logbuf + sizeof(s->logbuf) - p,
      MUXDEF(CONFIG_ISA_x86, s->snpc, s->pc),
      (uint8_t *)&s->isa.inst, ilen);

  iringbuf_push(s->pc, s->logbuf);
#endif
}
static void execute(uint64_t n) {
  Decode s;
  for (; n > 0; n--) {
    exec_once(&s, cpu.pc);
    g_nr_guest_inst++;

    trace_and_difftest(&s, cpu.pc);

    if (false && g_nr_guest_inst > LOOP_DETECT_MIN_INST && loop_detect_update(s.pc)) {
      nemu_state.state = NEMU_STOP;
      nemu_state.halt_pc = s.pc;
      Log("Suspected infinite loop at pc = " FMT_WORD, s.pc);
      break;
    }

#ifdef CONFIG_WATCHPOINT
    check_watchpoints();
    if (nemu_state.state != NEMU_RUNNING) break;
#endif

    IFDEF(CONFIG_DEVICE, device_update());
  }
}


static void statistic() {
  IFNDEF(CONFIG_TARGET_AM, setlocale(LC_NUMERIC, ""));
#define NUMBERIC_FMT MUXDEF(CONFIG_TARGET_AM, "%", "%'") PRIu64
  Log("host time spent = " NUMBERIC_FMT " us", g_timer);
  Log("total guest instructions = " NUMBERIC_FMT, g_nr_guest_inst);
  if (g_timer > 0)
    Log("simulation frequency = " NUMBERIC_FMT " inst/s",
        g_nr_guest_inst * 1000000 / g_timer);
  else
    Log("Finish running in less than 1 us");
}

void assert_fail_msg() {
  isa_reg_display();
  statistic();
}

void cpu_exec(uint64_t n) {
  g_print_step = (n < MAX_INST_TO_PRINT);

  switch (nemu_state.state) {
    case NEMU_END:
    case NEMU_ABORT:
    case NEMU_QUIT:
      printf("Program execution has ended.\n");
      return;
    default:
      nemu_state.state = NEMU_RUNNING;
  }

  uint64_t timer_start = get_time();
  execute(n);
  uint64_t timer_end = get_time();
  g_timer += timer_end - timer_start;

  switch (nemu_state.state) {
    case NEMU_RUNNING:
      nemu_state.state = NEMU_STOP;
      break;

    case NEMU_END:
    case NEMU_ABORT:
      Log("nemu: %s at pc = " FMT_WORD,
          (nemu_state.state == NEMU_ABORT ?
           ANSI_FMT("ABORT", ANSI_FG_RED) :
           (nemu_state.halt_ret == 0 ?
            ANSI_FMT("HIT GOOD TRAP", ANSI_FG_GREEN) :
            ANSI_FMT("HIT BAD TRAP", ANSI_FG_RED))),
          nemu_state.halt_pc);
      if (nemu_state.state == NEMU_ABORT) {
        IFDEF(CONFIG_ITRACE, iringbuf_dump(nemu_state.halt_pc));
      }
      // fall through
    case NEMU_QUIT:
      statistic();
  }
}
