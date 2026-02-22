/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include "local-include/reg.h"
#include <isa.h>
#include <cpu/cpu.h>
#include <cpu/ifetch.h>
#include <cpu/decode.h>
#include <ftrace.h>

#define R(i) gpr(i)
#define Mr vaddr_read
#define Mw vaddr_write

enum {
  TYPE_I, TYPE_U, TYPE_S,TYPE_J,TYPE_B,TYPE_R,

  TYPE_N, // none
};

#define src1R() do { *src1 = R(rs1); } while (0)
#define src2R() do { *src2 = R(rs2); } while (0)
#define immI() do { *imm = SEXT(BITS(i, 31, 20), 12); } while(0)
#define immU() do { *imm = SEXT(BITS(i, 31, 12), 20) << 12; } while(0)
#define immS() do { *imm = (SEXT(BITS(i, 31, 25), 7) << 5) | BITS(i, 11, 7); } while(0)
#define immJ() do { *imm = SEXT((BITS(i,31,31) << 20) | (BITS(i,19,12) << 12) | (BITS(i,20,20) << 11) | (BITS(i,30,21) << 1), 21); } while(0)
#define immB() do { *imm = SEXT( (BITS(i,31,31) << 12) | (BITS(i,7,7)   << 11) | (BITS(i,30,25)<< 5)  | (BITS(i,11,8) << 1), 13); } while(0)

static void decode_operand(Decode *s, int *rd, word_t *src1, word_t *src2, word_t *imm, int type) {
  uint32_t i = s->isa.inst;
  int rs1 = BITS(i, 19, 15);
  int rs2 = BITS(i, 24, 20);
  *rd     = BITS(i, 11, 7);
  switch (type) {
    case TYPE_I: src1R();          immI(); break;
    case TYPE_U:                   immU(); break;
    case TYPE_S: src1R(); src2R(); immS(); break;
    case TYPE_J:                   immJ(); break;
    case TYPE_B: src1R(); src2R(); immB(); break;
    case TYPE_R: src1R(); src2R(); break;
    case TYPE_N: break;
    default: panic("unsupported type = %d", type);
  }
}

static int decode_exec(Decode *s) {
  s->dnpc = s->snpc;

#define INSTPAT_INST(s) ((s)->isa.inst)
#define INSTPAT_MATCH(s, name, type, ... /* execute body */ ) { \
  int rd = 0; \
  word_t src1 = 0, src2 = 0, imm = 0; \
  decode_operand(s, &rd, &src1, &src2, &imm, concat(TYPE_, type)); \
  __VA_ARGS__ ; \
}

  INSTPAT_START();
  INSTPAT("??????? ????? ????? ??? ????? 00101 11", auipc  , U, R(rd) = s->pc + imm);
  INSTPAT("??????? ????? ????? 000 ????? 00000 11", lb     , I, R(rd) = SEXT(Mr(src1 + imm, 1), 8));
  INSTPAT("??????? ????? ????? 100 ????? 00000 11", lbu    , I, R(rd) = Mr(src1 + imm, 1));
  INSTPAT("??????? ????? ????? 000 ????? 01000 11", sb     , S, Mw(src1 + imm, 1, src2));
  INSTPAT("??????? ????? ????? 000 ????? 00100 11", addi     , I, R(rd) = src1 + imm);
  INSTPAT("??????? ????? ????? ??? ????? 01101 11", lui     , U, R(rd) =imm);
  INSTPAT("??????? ????? ????? ??? ????? 11011 11", jal, J,
    R(rd) = s->pc + 4; s->dnpc = s->pc + imm;
    IFDEF(CONFIG_FTRACE, if (rd == 1 && FTRACE_COND) { ftrace_call(s->pc, s->dnpc); })
  );
  INSTPAT("??????? ????? ????? 000 ????? 11001 11", jalr, I,
    R(rd) = s->pc + 4; s->dnpc = (src1 + imm) & ~1;
    IFDEF(CONFIG_FTRACE, {
      int rs1 = BITS(s->isa.inst, 19, 15);
      if (rd == 0 && rs1 == 1 && imm == 0) {
        ftrace_ret(s->pc);
      } else if (rd == 1 && FTRACE_COND) {
        ftrace_call(s->pc, s->dnpc);
      }
    })
  );

  INSTPAT("??????? ????? ????? 010 ????? 01000 11", sw, S, Mw(src1 + imm, 4, src2););
  INSTPAT("??????? ????? ????? 000 ????? 11000 11", beq   , B, if (src1 == src2) s->dnpc = s->pc + imm;);
  INSTPAT("??????? ????? ????? 010 ????? 00000 11", lw   , I, R(rd) = Mr(src1 + imm, 4););
  INSTPAT("0000000 ????? ????? 011 ????? 01100 11", sltu, R, R(rd) = (uint32_t)src1 < (uint32_t)src2;);
  INSTPAT("0000000 ????? ????? 000 ????? 01100 11", add, R, R(rd) = src1 + src2;);
  INSTPAT("0000000 ????? ????? 100 ????? 01100 11", xor, R, R(rd) = src1 ^ src2;);
  INSTPAT("0000000 ????? ????? 110 ????? 01100 11", or, R, R(rd) = src1 | src2;);
  INSTPAT("??????? ????? ????? 010 ????? 00100 11", slti, I, R(rd) = (int32_t)src1 < (int32_t)imm;);
  INSTPAT("??????? ????? ????? 011 ????? 00100 11", sltiu, I, R(rd) = (uint32_t)src1 < (uint32_t)imm;);
  INSTPAT("??????? ????? ????? 001 ????? 11000 11", bne   , B, if (src1 != src2) s->dnpc = s->pc + imm;);
  INSTPAT("0100000 ????? ????? 000 ????? 01100 11", sub   , R, R(rd) = src1 - src2;);
  INSTPAT("0100000 ????? ????? 101 ????? 00100 11", srai   , I, R(rd) = (int32_t)src1 >> (imm & 0x1f););
  INSTPAT("??????? ????? ????? 111 ????? 00100 11", andi   , I, R(rd) = src1 & imm;);
  INSTPAT("0000000 ????? ????? 001 ????? 01100 11", sll   , R, R(rd) = src1 << (src2 & 0x1f););
  INSTPAT("??????? ????? ????? 100 ????? 00100 11", xori, I,R(rd) = src1 ^ imm;);
  INSTPAT("??????? ????? ????? 110 ????? 00100 11", ori, I, R(rd) = src1 | imm;);
  INSTPAT("??????? ????? ????? 001 ????? 01000 11", sh, S, Mw(src1 + imm, 2, src2););
  INSTPAT("0000000 ????? ????? 111 ????? 01100 11", and, R,  R(rd) = src1 & src2);
  INSTPAT("??????? ????? ????? 100 ????? 11000 11", blt, B,if ((int32_t)src1 < (int32_t)src2) s->dnpc = s->pc + imm;);
  INSTPAT("??????? ????? ????? 101 ????? 11000 11", bge, B,if ((int32_t)src1 >= (int32_t)src2) s->dnpc = s->pc + imm;);
  INSTPAT("0000000 ????? ????? 101 ????? 00100 11", srli, I, R(rd) = (uint32_t)src1 >> (imm & 0x1f););
  INSTPAT("??????? ????? ????? 111 ????? 11000 11", bgeu, B, if ((uint32_t)src1 >= (uint32_t)src2) s->dnpc = s->pc + imm);
  INSTPAT("0000000 ????? ????? 001 ????? 00100 11", slli, I, R(rd) = src1 << (imm & 0x1f););
  INSTPAT("0000001 ????? ????? 000 ????? 01100 11", mul, R, R(rd) = src1 * src2;);
  INSTPAT("0000001 ????? ????? 100 ????? 01100 11", div, R, {
    int32_t dividend = (int32_t)src1;
    int32_t divisor = (int32_t)src2;
    if (divisor == 0) {
      R(rd) = (word_t)-1;
    } else if (dividend == (int32_t)0x80000000 && divisor == -1) {
      R(rd) = (word_t)dividend;
    } else {
      R(rd) = (word_t)(dividend / divisor);
    }
  });
  INSTPAT("0000001 ????? ????? 110 ????? 01100 11", rem, R, {
    int32_t dividend = (int32_t)src1;
    int32_t divisor = (int32_t)src2;
    if (divisor == 0) {
      R(rd) = (word_t)dividend;
    } else if (dividend == (int32_t)0x80000000 && divisor == -1) {
      R(rd) = 0;
    } else {
      R(rd) = (word_t)(dividend % divisor);
    }
  });
  INSTPAT("0000000 ????? ????? 010 ????? 01100 11", stl, R, R(rd) = (int32_t)src1 < (int32_t)src2;);
  INSTPAT("??????? ????? ????? 001 ????? 00000 11", lh, I, R(rd) = SEXT(Mr(src1 + imm, 2), 16););
  INSTPAT("??????? ????? ????? 101 ????? 00000 11", lhu, I, R(rd) = (uint32_t)Mr(src1 + imm, 2););
  INSTPAT("0000001 ????? ????? 001 ????? 01100 11", mulh, R, R(rd) = ((int64_t)(int32_t)src1 * (int64_t)(int32_t)src2) >> 32;);
  INSTPAT("0000001 ????? ????? 111 ????? 01100 11", remu, R, R(rd) = (uint32_t)src1 % (uint32_t)src2;);
  INSTPAT("0000001 ????? ????? 101 ????? 01100 11", divu, R, R(rd) = src2 ? ((uint32_t)src1 / (uint32_t)src2) : 0xFFFFFFFF;);
  INSTPAT("0100000 ????? ????? 101 ????? 01100 11", sra, R,R(rd) = (int32_t)src1 >> (src2 & 0x1f););
  INSTPAT("0000000 ????? ????? 101 ????? 01100 11", srl, R,R(rd) = (uint32_t)src1 >> (src2 & 0x1f););
  INSTPAT("??????? ????? ????? 110 ????? 11000 11", bltu, B, if ((uint32_t)src1 < (uint32_t)src2) s->dnpc = s->pc + imm;);
  /* ECALL should trigger trap handling (enter AM/syscall), not immediate simulator exit */
  INSTPAT("0000000 00000 00000 000 00000 11100 11", ecall, N, s->dnpc = isa_raise_intr(11, s->pc));
  INSTPAT("0000000 00001 00000 000 00000 11100 11", ebreak , N, NEMUTRAP(s->pc, R(10))); // R(10) is $a0
  /* generic SYSTEM/CSR handler (opcode 0x73) */
  {
    uint32_t inst = s->isa.inst;
    uint32_t opcode = BITS(inst, 6, 0);
    if (opcode == 0x73) {
      int funct3 = BITS(inst, 14, 12);
      int csr = BITS(inst, 31, 20);
      int rd = BITS(inst, 11, 7);
      int rs1 = BITS(inst, 19, 15);
      uint32_t zimm = rs1;

      word_t old = 0, val = 0;
      /* read CSR */
      switch (csr) {
        case 0x300: old = cpu.csr_mstatus; break; /* mstatus */
        case 0x341: old = cpu.csr_mepc;     break; /* mepc */
        case 0x342: old = cpu.csr_mcause;   break; /* mcause */
        case 0x305: old = cpu.csr_mtvec;    break; /* mtvec */
        default: old = 0; break;
      }

      switch (funct3) {
        case 0x1: /* CSRRW */
          val = R(rs1);
          switch (csr) {
            case 0x300: cpu.csr_mstatus = val; break;
            case 0x341: cpu.csr_mepc = val; break;
            case 0x342: cpu.csr_mcause = val; break;
            case 0x305: cpu.csr_mtvec = val; break;
            default: break;
          }
          R(rd) = old;
          return 0;
        case 0x2: /* CSRRS */
          if (rs1 != 0) {
            switch (csr) {
              case 0x300: cpu.csr_mstatus = old | R(rs1); break;
              case 0x341: cpu.csr_mepc = old | R(rs1); break;
              case 0x342: cpu.csr_mcause = old | R(rs1); break;
              case 0x305: cpu.csr_mtvec = old | R(rs1); break;
              default: break;
            }
          }
          R(rd) = old;
          return 0;
        case 0x3: /* CSRRC */
          if (rs1 != 0) {
            switch (csr) {
              case 0x300: cpu.csr_mstatus = old & ~R(rs1); break;
              case 0x341: cpu.csr_mepc = old & ~R(rs1); break;
              case 0x342: cpu.csr_mcause = old & ~R(rs1); break;
              case 0x305: cpu.csr_mtvec = old & ~R(rs1); break;
              default: break;
            }
          }
          R(rd) = old;
          return 0;
        case 0x5: /* CSRRWI */
          switch (csr) {
            case 0x300: cpu.csr_mstatus = zimm; break;
            case 0x341: cpu.csr_mepc = zimm; break;
            case 0x342: cpu.csr_mcause = zimm; break;
            case 0x305: cpu.csr_mtvec = zimm; break;
            default: break;
          }
          R(rd) = old;
          return 0;
        case 0x6: /* CSRRSI */
          if (zimm != 0) {
            switch (csr) {
              case 0x300: cpu.csr_mstatus = old | zimm; break;
              case 0x341: cpu.csr_mepc = old | zimm; break;
              case 0x342: cpu.csr_mcause = old | zimm; break;
              case 0x305: cpu.csr_mtvec = old | zimm; break;
              default: break;
            }
          }
          R(rd) = old;
          return 0;
        case 0x7: /* CSRRCI */
          if (zimm != 0) {
            switch (csr) {
              case 0x300: cpu.csr_mstatus = old & ~zimm; break;
              case 0x341: cpu.csr_mepc = old & ~zimm; break;
              case 0x342: cpu.csr_mcause = old & ~zimm; break;
              case 0x305: cpu.csr_mtvec = old & ~zimm; break;
              default: break;
            }
          }
          R(rd) = old;
          return 0;
        case 0x0: {
          /* SYSTEM instructions: check for mret (imm==0x302) */
          uint32_t imm = BITS(inst, 31, 20);
          if (imm == 0x302) { /* MRET */
            s->dnpc = cpu.csr_mepc;
            return 0;
          }
          /* other SYSTEM instructions fall through to INV */
        }
        default:
          break;
      }
    }
  }
  INSTPAT("??????? ????? ????? ??? ????? ???????", inv    , N, INV(s->pc));
  INSTPAT_END();

  R(0) = 0; // reset $zero to 0

  return 0;
}

int isa_exec_once(Decode *s) {
  s->isa.inst = inst_fetch(&s->snpc, 4);
  return decode_exec(s);
}
