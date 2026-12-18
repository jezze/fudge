
#include "port.h"

#include "spc.h"

static uint8_t spc_read(Spc* spc, uint16_t adr);
static void spc_write(Spc* spc, uint16_t adr, uint8_t val);
static void spc_idle(Spc* spc);
static void spc_idleWait(Spc* spc);
static uint8_t spc_readOpcode(Spc* spc);
static uint16_t spc_readOpcodeWord(Spc* spc);
static uint8_t spc_getFlags(Spc* spc);
static void spc_setFlags(Spc* spc, uint8_t value);
static void spc_setZN(Spc* spc, uint8_t value);
static void spc_doBranch(Spc* spc, uint8_t value, bool check);
static uint8_t spc_pullByte(Spc* spc);
static void spc_pushByte(Spc* spc, uint8_t value);
static uint16_t spc_pullWord(Spc* spc);
static void spc_pushWord(Spc* spc, uint16_t value);
static uint16_t spc_readWord(Spc* spc, uint16_t adrl, uint16_t adrh);
static void spc_doOpcode(Spc* spc, uint8_t opcode);

Spc* spc_init(void* mem, SpcReadHandler read, SpcWriteHandler write, SpcIdleHandler idle) {
  Spc* spc = malloc(sizeof(Spc));
  spc->mem = mem;
  spc->read = read;
  spc->write = write;
  spc->idle = idle;
  return spc;
}

void spc_reset(Spc* spc, bool hard) {
  if(hard) {
    spc->a = 0;
    spc->x = 0;
    spc->y = 0;
    spc->sp = 0;
    spc->pc = 0;
    spc->c = false;
    spc->z = false;
    spc->v = false;
    spc->n = false;
    spc->i = false;
    spc->h = false;
    spc->p = false;
    spc->b = false;
  }
  spc->stopped = false;
  spc->resetWanted = true;
  spc->step = 0;
}

void spc_runOpcode(Spc* spc) {
  if(spc->resetWanted) {
    spc->resetWanted = false;
    spc_read(spc, spc->pc);
    spc_read(spc, spc->pc);
    spc_read(spc, 0x100 | spc->sp--);
    spc_read(spc, 0x100 | spc->sp--);
    spc_read(spc, 0x100 | spc->sp--);
    spc_idle(spc);
    spc->i = false;
    spc->pc = spc_readWord(spc, 0xfffe, 0xffff);
    return;
  }
  if(spc->stopped) {
    spc_idleWait(spc);
    return;
  }
  if (spc->step == 0) {
    spc->bstep = 0;
    spc->opcode = spc_readOpcode(spc);
    spc->step = 1;
    return;
  }
  spc_doOpcode(spc, spc->opcode);
  if (spc->step == 1) spc->step = 0;
}

static uint8_t spc_read(Spc* spc, uint16_t adr) {
  return spc->read(spc->mem, adr);
}

static void spc_write(Spc* spc, uint16_t adr, uint8_t val) {
  spc->write(spc->mem, adr, val);
}

static void spc_idle(Spc* spc) {
  spc->idle(spc->mem, false);
}

static void spc_idleWait(Spc* spc) {
  spc->idle(spc->mem, true);
}

static uint8_t spc_readOpcode(Spc* spc) {
  return spc_read(spc, spc->pc++);
}

static uint16_t spc_readOpcodeWord(Spc* spc) {
  uint8_t low = spc_readOpcode(spc);
  return low | (spc_readOpcode(spc) << 8);
}

static uint8_t spc_getFlags(Spc* spc) {
  uint8_t val = spc->n << 7;
  val |= spc->v << 6;
  val |= spc->p << 5;
  val |= spc->b << 4;
  val |= spc->h << 3;
  val |= spc->i << 2;
  val |= spc->z << 1;
  val |= spc->c;
  return val;
}

static void spc_setFlags(Spc* spc, uint8_t val) {
  spc->n = (val & 0x80) != 0;
  spc->v = (val & 0x40) != 0;
  spc->p = (val & 0x20) != 0;
  spc->b = (val & 0x10) != 0;
  spc->h = (val & 8) != 0;
  spc->i = (val & 4) != 0;
  spc->z = (val & 2) != 0;
  spc->c = val & 1;
}

static void spc_setZN(Spc* spc, uint8_t value) {
  spc->z = value == 0;
  spc->n = (value & 0x80) != 0;
}

static void spc_doBranch(Spc* spc, uint8_t value, bool check) {
  if(check) {
    spc_idle(spc);
    spc_idle(spc);
    spc->pc += (int8_t) value;
  }
}

static uint8_t spc_pullByte(Spc* spc) {
  spc->sp++;
  return spc_read(spc, 0x100 | spc->sp);
}

static void spc_pushByte(Spc* spc, uint8_t value) {
  spc_write(spc, 0x100 | spc->sp, value);
  spc->sp--;
}

static uint16_t spc_pullWord(Spc* spc) {
  uint8_t value = spc_pullByte(spc);
  return value | (spc_pullByte(spc) << 8);
}

static void spc_pushWord(Spc* spc, uint16_t value) {
  spc_pushByte(spc, value >> 8);
  spc_pushByte(spc, value & 0xff);
}

static uint16_t spc_readWord(Spc* spc, uint16_t adrl, uint16_t adrh) {
  uint8_t value = spc_read(spc, adrl);
  return value | (spc_read(spc, adrh) << 8);
}

static uint16_t spc_adrDp(Spc* spc) {
  return spc_readOpcode(spc) | (spc->p << 8);
}

static uint16_t spc_adrAbs(Spc* spc) {
  return spc_readOpcodeWord(spc);
}

static void spc_adrAbs_stepped(Spc* spc) {
  switch (spc->bstep++) {
    case 0: spc->adr =   spc_readOpcode(spc); break;
    case 1: spc->adr |= (spc_readOpcode(spc) << 8); spc->bstep = 0; break;
  }
}

static uint16_t spc_adrInd(Spc* spc) {
  spc_read(spc, spc->pc);
  return spc->x | (spc->p << 8);
}

static uint16_t spc_adrIdx(Spc* spc) {
  uint8_t pointer = spc_readOpcode(spc);
  spc_idle(spc);
  return spc_readWord(spc, ((pointer + spc->x) & 0xff) | (spc->p << 8), ((pointer + spc->x + 1) & 0xff) | (spc->p << 8));
}

static void spc_adrIdx_stepped(Spc* spc) {
  switch (spc->bstep++) {
    case 0: spc->param = spc_readOpcode(spc); break;
    case 1: spc_idle(spc); break;
    case 2: break;
    case 3: spc->adr = spc_readWord(spc, ((spc->param + spc->x) & 0xff) | (spc->p << 8), ((spc->param + spc->x + 1) & 0xff) | (spc->p << 8)); spc->bstep = 0; break;
  }
}

static uint16_t spc_adrImm(Spc* spc) {
  return spc->pc++;
}

static uint16_t spc_adrDpx(Spc* spc) {
  uint16_t res = ((spc_readOpcode(spc) + spc->x) & 0xff) | (spc->p << 8);
  spc_idle(spc);
  return res;
}

static void spc_adrDpx_stepped(Spc* spc) {
  switch (spc->bstep++) {
    case 0: spc->adr = spc_readOpcode(spc); break;
    case 1: spc_idle(spc); spc->adr = ((spc->adr + spc->x) & 0xff) | (spc->p << 8); spc->bstep = 0; break;
  }
}

#if 0
static uint16_t spc_adrDpy(Spc* spc) {
  uint16_t res = ((spc_readOpcode(spc) + spc->y) & 0xff) | (spc->p << 8);
  spc_idle(spc);
  return res;
}
#endif

static void spc_adrDpy_stepped(Spc* spc) {
  switch (spc->bstep++) {
    case 0: spc->adr = spc_readOpcode(spc); break;
    case 1: spc_idle(spc); spc->adr = ((spc->adr + spc->y) & 0xff) | (spc->p << 8); spc->bstep = 0; break;
  }
}

static uint16_t spc_adrAbx(Spc* spc) {
  uint16_t res = (spc_readOpcodeWord(spc) + spc->x) & 0xffff;
  spc_idle(spc);
  return res;
}

static void spc_adrAbx_stepped(Spc* spc) {
  switch (spc->bstep++) {
    case 0: spc->adr = spc_readOpcode(spc); break;
    case 1: spc->adr |= (spc_readOpcode(spc) << 8); break;
    case 2: spc_idle(spc); spc->adr = (spc->adr + spc->x) & 0xffff; spc->bstep = 0; break;
  }
}

static uint16_t spc_adrAby(Spc* spc) {
  uint16_t res = (spc_readOpcodeWord(spc) + spc->y) & 0xffff;
  spc_idle(spc);
  return res;
}

static void spc_adrAby_stepped(Spc* spc) {
  switch (spc->bstep++) {
    case 0: spc->adr = spc_readOpcode(spc); break;
    case 1: spc->adr |= (spc_readOpcode(spc) << 8); break;
    case 2: spc_idle(spc); spc->adr = (spc->adr + spc->y) & 0xffff; spc->bstep = 0; break;
  }
}

static uint16_t spc_adrIdy(Spc* spc) {
  uint8_t pointer = spc_readOpcode(spc);
  uint16_t adr = spc_readWord(spc, pointer | (spc->p << 8), ((pointer + 1) & 0xff) | (spc->p << 8));
  spc_idle(spc);
  return (adr + spc->y) & 0xffff;
}

static void spc_adrIdy_stepped(Spc* spc) {
  switch (spc->bstep++) {
    case 0: spc->dat = spc_readOpcode(spc); break;
    case 1: spc->adr = spc_read(spc, spc->dat | (spc->p << 8)); break;
    case 2: spc->adr |= (spc_read(spc, ((spc->dat + 1) & 0xff) | (spc->p << 8)) << 8); break;
    case 3: spc_idle(spc); spc->adr = (spc->adr + spc->y) & 0xffff; spc->bstep = 0; break;
  }
}

static uint16_t spc_adrDpDp(Spc* spc, uint8_t* srcVal) {
  *srcVal = spc_read(spc, spc_readOpcode(spc) | (spc->p << 8));
  return spc_readOpcode(spc) | (spc->p << 8);
}

static void spc_adrDpDp_stepped(Spc* spc) {
  switch (spc->bstep++) {
    case 0: spc->dat = spc_readOpcode(spc); break;
    case 1: spc->dat = spc_read(spc, spc->dat | (spc->p << 8)); break;
    case 2: spc->adr = spc_readOpcode(spc) | (spc->p << 8); spc->bstep = 0; break;
  }
}

static uint16_t spc_adrDpImm(Spc* spc, uint8_t* srcVal) {
  *srcVal = spc_readOpcode(spc);
  return spc_readOpcode(spc) | (spc->p << 8);
}

static uint16_t spc_adrIndInd(Spc* spc, uint8_t* srcVal) {
  spc_read(spc, spc->pc);
  *srcVal = spc_read(spc, spc->y | (spc->p << 8));
  return spc->x | (spc->p << 8);
}

static uint8_t spc_adrAbsBit(Spc* spc, uint16_t* adr) {
  uint16_t adrBit = spc_readOpcodeWord(spc);
  *adr = adrBit & 0x1fff;
  return adrBit >> 13;
}

static void spc_adrAbsBit_stepped(Spc* spc) {
  switch (spc->bstep++) {
    case 0: spc->adr = spc_readOpcode(spc); break;
    case 1: spc->adr |= (spc_readOpcode(spc) << 8); spc->dat = spc->adr >> 13; spc->adr &= 0x1fff; spc->bstep = 0; break;
  }
}

static uint16_t spc_adrDpWord(Spc* spc, uint16_t* low) {
  uint8_t adr = spc_readOpcode(spc);
  *low = adr | (spc->p << 8);
  return ((adr + 1) & 0xff) | (spc->p << 8);
}

static uint16_t spc_adrIndP(Spc* spc) {
  spc_read(spc, spc->pc);
  return spc->x++ | (spc->p << 8);
}

static void spc_and(Spc* spc, uint16_t adr) {
  spc->a &= spc_read(spc, adr);
  spc_setZN(spc, spc->a);
}

static void spc_andm(Spc* spc, uint16_t dst, uint8_t value) {
  uint8_t result = spc_read(spc, dst) & value;
  spc_write(spc, dst, result);
  spc_setZN(spc, result);
}

static void spc_or(Spc* spc, uint16_t adr) {
  spc->a |= spc_read(spc, adr);
  spc_setZN(spc, spc->a);
}

static void spc_orm(Spc* spc, uint16_t dst, uint8_t value) {
  uint8_t result = spc_read(spc, dst) | value;
  spc_write(spc, dst, result);
  spc_setZN(spc, result);
}

static void spc_eor(Spc* spc, uint16_t adr) {
  spc->a ^= spc_read(spc, adr);
  spc_setZN(spc, spc->a);
}

static void spc_eorm(Spc* spc, uint16_t dst, uint8_t value) {
  uint8_t result = spc_read(spc, dst) ^ value;
  spc_write(spc, dst, result);
  spc_setZN(spc, result);
}

static void spc_adc(Spc* spc, uint16_t adr) {
  uint8_t value = spc_read(spc, adr);
  int result = spc->a + value + spc->c;
  spc->v = (spc->a & 0x80) == (value & 0x80) && (value & 0x80) != (result & 0x80);
  spc->h = ((spc->a & 0xf) + (value & 0xf) + spc->c) > 0xf;
  spc->c = result > 0xff;
  spc->a = result;
  spc_setZN(spc, spc->a);
}

static void spc_adcm(Spc* spc, uint16_t dst, uint8_t value) {
  uint8_t applyOn = spc_read(spc, dst);
  int result = applyOn + value + spc->c;
  spc->v = (applyOn & 0x80) == (value & 0x80) && (value & 0x80) != (result & 0x80);
  spc->h = ((applyOn & 0xf) + (value & 0xf) + spc->c) > 0xf;
  spc->c = result > 0xff;
  spc_write(spc, dst, result);
  spc_setZN(spc, result);
}

static void spc_sbc(Spc* spc, uint16_t adr) {
  uint8_t value = spc_read(spc, adr) ^ 0xff;
  int result = spc->a + value + spc->c;
  spc->v = (spc->a & 0x80) == (value & 0x80) && (value & 0x80) != (result & 0x80);
  spc->h = ((spc->a & 0xf) + (value & 0xf) + spc->c) > 0xf;
  spc->c = result > 0xff;
  spc->a = result;
  spc_setZN(spc, spc->a);
}

static void spc_sbcm(Spc* spc, uint16_t dst, uint8_t value) {
  uint8_t applyOn;
  int result;
  value ^= 0xff;
  applyOn = spc_read(spc, dst);
  result = applyOn + value + spc->c;
  spc->v = (applyOn & 0x80) == (value & 0x80) && (value & 0x80) != (result & 0x80);
  spc->h = ((applyOn & 0xf) + (value & 0xf) + spc->c) > 0xf;
  spc->c = result > 0xff;
  spc_write(spc, dst, result);
  spc_setZN(spc, result);
}

static void spc_cmp(Spc* spc, uint16_t adr) {
  uint8_t value = spc_read(spc, adr) ^ 0xff;
  int result = spc->a + value + 1;
  spc->c = result > 0xff;
  spc_setZN(spc, result);
}

static void spc_cmpx(Spc* spc, uint16_t adr) {
  uint8_t value = spc_read(spc, adr) ^ 0xff;
  int result = spc->x + value + 1;
  spc->c = result > 0xff;
  spc_setZN(spc, result);
}

static void spc_cmpy(Spc* spc, uint16_t adr) {
  uint8_t value = spc_read(spc, adr) ^ 0xff;
  int result = spc->y + value + 1;
  spc->c = result > 0xff;
  spc_setZN(spc, result);
}

static void spc_cmpm(Spc* spc, uint16_t dst, uint8_t value) {
  int result;
  value ^= 0xff;
  result = spc_read(spc, dst) + value + 1;
  spc->c = result > 0xff;
  spc_idle(spc);
  spc_setZN(spc, result);
}

static void spc_mov(Spc* spc, uint16_t adr) {
  spc->a = spc_read(spc, adr);
  spc_setZN(spc, spc->a);
}

static void spc_movx(Spc* spc, uint16_t adr) {
  spc->x = spc_read(spc, adr);
  spc_setZN(spc, spc->x);
}

static void spc_movy(Spc* spc, uint16_t adr) {
  spc->y = spc_read(spc, adr);
  spc_setZN(spc, spc->y);
}

static void spc_movs(Spc* spc, uint16_t adr) {
  switch (spc->bstep++) {
    case 0: spc_read(spc, adr); break;
    case 1: spc_write(spc, adr, spc->a); spc->bstep = 0; break;
  }
}

static void spc_movsx(Spc* spc, uint16_t adr) {
  switch (spc->bstep++) {
    case 0: spc_read(spc, adr); break;
    case 1: spc_write(spc, adr, spc->x); spc->bstep = 0; break;
  }
}

static void spc_movsy(Spc* spc, uint16_t adr) {
  switch (spc->bstep++) {
    case 0: spc_read(spc, adr); break;
    case 1: spc_write(spc, adr, spc->y); spc->bstep = 0; break;
  }
}

static void spc_asl(Spc* spc, uint16_t adr) {
  uint8_t val = spc_read(spc, adr);
  spc->c = (val & 0x80) != 0;
  val <<= 1;
  spc_write(spc, adr, val);
  spc_setZN(spc, val);
}

static void spc_lsr(Spc* spc, uint16_t adr) {
  uint8_t val = spc_read(spc, adr);
  spc->c = val & 1;
  val >>= 1;
  spc_write(spc, adr, val);
  spc_setZN(spc, val);
}

static void spc_rol(Spc* spc, uint16_t adr) {
  uint8_t val = spc_read(spc, adr);
  bool newC = (val & 0x80) != 0;
  val = (val << 1) | spc->c;
  spc->c = newC;
  spc_write(spc, adr, val);
  spc_setZN(spc, val);
}

static void spc_ror(Spc* spc, uint16_t adr) {
  uint8_t val = spc_read(spc, adr);
  bool newC = val & 1;
  val = (val >> 1) | (spc->c << 7);
  spc->c = newC;
  spc_write(spc, adr, val);
  spc_setZN(spc, val);
}

static void spc_inc(Spc* spc, uint16_t adr) {
  uint8_t val = spc_read(spc, adr) + 1;
  spc_write(spc, adr, val);
  spc_setZN(spc, val);
}

static void spc_dec(Spc* spc, uint16_t adr) {
  uint8_t val = spc_read(spc, adr) - 1;
  spc_write(spc, adr, val);
  spc_setZN(spc, val);
}

static void spc_doOpcode(Spc* spc, uint8_t opcode) {
  switch(opcode) {
    case 0x00: {
      spc_read(spc, spc->pc);
      break;
    }
    case 0x01:
    case 0x11:
    case 0x21:
    case 0x31:
    case 0x41:
    case 0x51:
    case 0x61:
    case 0x71:
    case 0x81:
    case 0x91:
    case 0xa1:
    case 0xb1:
    case 0xc1:
    case 0xd1:
    case 0xe1:
    case 0xf1: {
      uint16_t adr;
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc_pushWord(spc, spc->pc);
      spc_idle(spc);
      adr = 0xffde - (2 * (opcode >> 4));
      spc->pc = spc_readWord(spc, adr, adr + 1);
      break;
    }
    case 0x02:
    case 0x22:
    case 0x42:
    case 0x62:
    case 0x82:
    case 0xa2:
    case 0xc2:
    case 0xe2: {
      uint16_t adr = spc_adrDp(spc);
      spc_write(spc, adr, spc_read(spc, adr) | (1 << (opcode >> 5)));
      break;
    }
    case 0x12:
    case 0x32:
    case 0x52:
    case 0x72:
    case 0x92:
    case 0xb2:
    case 0xd2:
    case 0xf2: {
      uint16_t adr = spc_adrDp(spc);
      spc_write(spc, adr, spc_read(spc, adr) & ~(1 << (opcode >> 5)));
      break;
    }
    case 0x03:
    case 0x23:
    case 0x43:
    case 0x63:
    case 0x83:
    case 0xa3:
    case 0xc3:
    case 0xe3: {
      uint8_t val = spc_read(spc, spc_adrDp(spc));
      spc_idle(spc);
      spc_doBranch(spc, spc_readOpcode(spc), (val & (1 << (opcode >> 5))) != 0);
      break;
    }
    case 0x13:
    case 0x33:
    case 0x53:
    case 0x73:
    case 0x93:
    case 0xb3:
    case 0xd3:
    case 0xf3: {
      uint8_t val = spc_read(spc, spc_adrDp(spc));
      spc_idle(spc);
      spc_doBranch(spc, spc_readOpcode(spc), (val & (1 << (opcode >> 5))) == 0);
      break;
    }
    case 0x04: {
      spc_or(spc, spc_adrDp(spc));
      break;
    }
    case 0x05: {
      spc_or(spc, spc_adrAbs(spc));
      break;
    }
    case 0x06: {
      spc_or(spc, spc_adrInd(spc));
      break;
    }
    case 0x07: {
      spc_or(spc, spc_adrIdx(spc));
      break;
    }
    case 0x08: {
      spc_or(spc, spc_adrImm(spc));
      break;
    }
    case 0x09: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpDp(spc, &src);
      spc_orm(spc, dst, src);
      break;
    }
    case 0x0a: {
      uint16_t adr = 0;
      uint8_t bit = spc_adrAbsBit(spc, &adr);
      spc->c = spc->c | ((spc_read(spc, adr) >> bit) & 1);
      spc_idle(spc);
      break;
    }
    case 0x0b: {
      spc_asl(spc, spc_adrDp(spc));
      break;
    }
    case 0x0c: {
      spc_asl(spc, spc_adrAbs(spc));
      break;
    }
    case 0x0d: {
      spc_read(spc, spc->pc);
      spc_pushByte(spc, spc_getFlags(spc));
      spc_idle(spc);
      break;
    }
    case 0x0e: {
      uint8_t result;
      uint16_t adr = spc_adrAbs(spc);
      uint8_t val = spc_read(spc, adr);
      spc_read(spc, adr);
      result = spc->a + (val ^ 0xff) + 1;
      spc_setZN(spc, result);
      spc_write(spc, adr, val | spc->a);
      break;
    }
    case 0x0f: {
      spc_read(spc, spc->pc);
      spc_pushWord(spc, spc->pc);
      spc_pushByte(spc, spc_getFlags(spc));
      spc_idle(spc);
      spc->i = false;
      spc->b = true;
      spc->pc = spc_readWord(spc, 0xffde, 0xffdf);
      break;
    }
    case 0x10: {
      switch (spc->step++) {
        case 1: spc->dat = spc_readOpcode(spc); if (spc->n) spc->step = 0; break;
        case 2: spc_idle(spc); break;
        case 3: spc_idle(spc); spc->pc += (int8_t) spc->dat; spc->step = 0; break;
      }
      break;
    }
    case 0x14: {
      spc_or(spc, spc_adrDpx(spc));
      break;
    }
    case 0x15: {
      spc_or(spc, spc_adrAbx(spc));
      break;
    }
    case 0x16: {
      spc_or(spc, spc_adrAby(spc));
      break;
    }
    case 0x17: {
      spc_or(spc, spc_adrIdy(spc));
      break;
    }
    case 0x18: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpImm(spc, &src);
      spc_orm(spc, dst, src);
      break;
    }
    case 0x19: {
      uint8_t src = 0;
      uint16_t dst = spc_adrIndInd(spc, &src);
      spc_orm(spc, dst, src);
      break;
    }
    case 0x1a: {
      uint16_t low = 0;
      uint16_t high = spc_adrDpWord(spc, &low);
      uint16_t value = spc_read(spc, low) - 1;
      spc_write(spc, low, value & 0xff);
      value += spc_read(spc, high) << 8;
      spc_write(spc, high, value >> 8);
      spc->z = value == 0;
      spc->n = (value & 0x8000) != 0;
      break;
    }
    case 0x1b: {
      spc_asl(spc, spc_adrDpx(spc));
      break;
    }
    case 0x1c: {
      spc_read(spc, spc->pc);
      spc->c = (spc->a & 0x80) != 0;
      spc->a <<= 1;
      spc_setZN(spc, spc->a);
      break;
    }
    case 0x1d: {
      spc_read(spc, spc->pc);
      spc->x--;
      spc_setZN(spc, spc->x);
      break;
    }
    case 0x1e: {
      spc_cmpx(spc, spc_adrAbs(spc));
      break;
    }
    case 0x1f: {
      uint16_t pointer = spc_readOpcodeWord(spc);
      spc_idle(spc);
      spc->pc = spc_readWord(spc, (pointer + spc->x) & 0xffff, (pointer + spc->x + 1) & 0xffff);
      break;
    }
    case 0x20: {
      spc_read(spc, spc->pc);
      spc->p = false;
      break;
    }
    case 0x24: {
      spc_and(spc, spc_adrDp(spc));
      break;
    }
    case 0x25: {
      spc_and(spc, spc_adrAbs(spc));
      break;
    }
    case 0x26: {
      spc_and(spc, spc_adrInd(spc));
      break;
    }
    case 0x27: {
      spc_and(spc, spc_adrIdx(spc));
      break;
    }
    case 0x28: {
      spc_and(spc, spc_adrImm(spc));
      break;
    }
    case 0x29: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpDp(spc, &src);
      spc_andm(spc, dst, src);
      break;
    }
    case 0x2a: {
      uint16_t adr = 0;
      uint8_t bit = spc_adrAbsBit(spc, &adr);
      spc->c = spc->c | (~(spc_read(spc, adr) >> bit) & 1);
      spc_idle(spc);
      break;
    }
    case 0x2b: {
      spc_rol(spc, spc_adrDp(spc));
      break;
    }
    case 0x2c: {
      spc_rol(spc, spc_adrAbs(spc));
      break;
    }
    case 0x2d: {
      spc_read(spc, spc->pc);
      spc_pushByte(spc, spc->a);
      spc_idle(spc);
      break;
    }
    case 0x2e: {
      uint8_t result;
      uint8_t val = spc_read(spc, spc_adrDp(spc)) ^ 0xff;
      spc_idle(spc);
      result = spc->a + val + 1;
      spc_doBranch(spc, spc_readOpcode(spc), result != 0);
      break;
    }
    case 0x2f: {
      spc_doBranch(spc, spc_readOpcode(spc), true);
      break;
    }
    case 0x30: {
      spc_doBranch(spc, spc_readOpcode(spc), spc->n);
      break;
    }
    case 0x34: {
      spc_and(spc, spc_adrDpx(spc));
      break;
    }
    case 0x35: {
      spc_and(spc, spc_adrAbx(spc));
      break;
    }
    case 0x36: {
      spc_and(spc, spc_adrAby(spc));
      break;
    }
    case 0x37: {
      spc_and(spc, spc_adrIdy(spc));
      break;
    }
    case 0x38: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpImm(spc, &src);
      spc_andm(spc, dst, src);
      break;
    }
    case 0x39: {
      uint8_t src = 0;
      uint16_t dst = spc_adrIndInd(spc, &src);
      spc_andm(spc, dst, src);
      break;
    }
    case 0x3a: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDpWord(spc, &spc->adr1); break;
        case 2: spc->dat16 = spc_read(spc, spc->adr1) + 1; break;
        case 3: spc_write(spc, spc->adr1, spc->dat16 & 0xff); break;
        case 4: spc->dat16 += spc_read(spc, spc->adr) << 8; break;
        case 5:
          spc_write(spc, spc->adr, spc->dat16 >> 8);
          spc->z = spc->dat16 == 0;
          spc->n = (spc->dat16 & 0x8000) != 0;
          spc->step = 0;
          break;
      }
      break;
    }
    case 0x3b: {
      spc_rol(spc, spc_adrDpx(spc));
      break;
    }
    case 0x3c: {
      bool newC;
      spc_read(spc, spc->pc);
      newC = (spc->a & 0x80) != 0;
      spc->a = (spc->a << 1) | spc->c;
      spc->c = newC;
      spc_setZN(spc, spc->a);
      break;
    }
    case 0x3d: {
      spc_read(spc, spc->pc);
      spc->x++;
      spc_setZN(spc, spc->x);
      break;
    }
    case 0x3e: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDp(spc); break;
        case 2: spc_cmpx(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0x3f: {
      uint16_t dst = spc_readOpcodeWord(spc);
      spc_idle(spc);
      spc_pushWord(spc, spc->pc);
      spc_idle(spc);
      spc_idle(spc);
      spc->pc = dst;
      break;
    }
    case 0x40: {
      spc_read(spc, spc->pc);
      spc->p = true;
      break;
    }
    case 0x44: {
      spc_eor(spc, spc_adrDp(spc));
      break;
    }
    case 0x45: {
      spc_eor(spc, spc_adrAbs(spc));
      break;
    }
    case 0x46: {
      spc_eor(spc, spc_adrInd(spc));
      break;
    }
    case 0x47: {
      spc_eor(spc, spc_adrIdx(spc));
      break;
    }
    case 0x48: {
      spc_eor(spc, spc_adrImm(spc));
      break;
    }
    case 0x49: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpDp(spc, &src);
      spc_eorm(spc, dst, src);
      break;
    }
    case 0x4a: {
      uint16_t adr = 0;
      uint8_t bit = spc_adrAbsBit(spc, &adr);
      spc->c = spc->c & ((spc_read(spc, adr) >> bit) & 1);
      break;
    }
    case 0x4b: {
      spc_lsr(spc, spc_adrDp(spc));
      break;
    }
    case 0x4c: {
      spc_lsr(spc, spc_adrAbs(spc));
      break;
    }
    case 0x4d: {
      spc_read(spc, spc->pc);
      spc_pushByte(spc, spc->x);
      spc_idle(spc);
      break;
    }
    case 0x4e: {
      uint8_t result;
      uint16_t adr = spc_adrAbs(spc);
      uint8_t val = spc_read(spc, adr);
      spc_read(spc, adr);
      result = spc->a + (val ^ 0xff) + 1;
      spc_setZN(spc, result);
      spc_write(spc, adr, val & ~spc->a);
      break;
    }
    case 0x4f: {
      uint8_t dst = spc_readOpcode(spc);
      spc_idle(spc);
      spc_pushWord(spc, spc->pc);
      spc_idle(spc);
      spc->pc = 0xff00 | dst;
      break;
    }
    case 0x50: {
      spc_doBranch(spc, spc_readOpcode(spc), !spc->v);
      break;
    }
    case 0x54: {
      spc_eor(spc, spc_adrDpx(spc));
      break;
    }
    case 0x55: {
      spc_eor(spc, spc_adrAbx(spc));
      break;
    }
    case 0x56: {
      spc_eor(spc, spc_adrAby(spc));
      break;
    }
    case 0x57: {
      spc_eor(spc, spc_adrIdy(spc));
      break;
    }
    case 0x58: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpImm(spc, &src);
      spc_eorm(spc, dst, src);
      break;
    }
    case 0x59: {
      uint8_t src = 0;
      uint16_t dst = spc_adrIndInd(spc, &src);
      spc_eorm(spc, dst, src);
      break;
    }
    case 0x5a: {
      uint16_t low = 0;
      uint16_t high = spc_adrDpWord(spc, &low);
      uint16_t value = spc_readWord(spc, low, high) ^ 0xffff;
      uint16_t ya = spc->a | (spc->y << 8);
      int result = ya + value + 1;
      spc->c = result > 0xffff;
      spc->z = (result & 0xffff) == 0;
      spc->n = (result & 0x8000) != 0;
      break;
    }
    case 0x5b: {
      spc_lsr(spc, spc_adrDpx(spc));
      break;
    }
    case 0x5c: {
      spc_read(spc, spc->pc);
      spc->c = spc->a & 1;
      spc->a >>= 1;
      spc_setZN(spc, spc->a);
      break;
    }
    case 0x5d: {
      spc_read(spc, spc->pc);
      spc->x = spc->a;
      spc_setZN(spc, spc->x);
      break;
    }
    case 0x5e: {
      spc_cmpy(spc, spc_adrAbs(spc));
      break;
    }
    case 0x5f: {
      spc->pc = spc_readOpcodeWord(spc);
      break;
    }
    case 0x60: {
      spc_read(spc, spc->pc);
      spc->c = false;
      break;
    }
    case 0x64: {
      spc_cmp(spc, spc_adrDp(spc));
      break;
    }
    case 0x65: {
      spc_cmp(spc, spc_adrAbs(spc));
      break;
    }
    case 0x66: {
      spc_cmp(spc, spc_adrInd(spc));
      break;
    }
    case 0x67: {
      spc_cmp(spc, spc_adrIdx(spc));
      break;
    }
    case 0x68: {
      spc_cmp(spc, spc_adrImm(spc));
      break;
    }
    case 0x69: {
      switch (spc->step++) {
        case 1: spc_adrDpDp_stepped(spc); break;
        case 2: spc_adrDpDp_stepped(spc); break;
        case 3: spc_adrDpDp_stepped(spc); break;
        case 4: spc->dat ^= 0xff; spc->dat16 = spc_read(spc, spc->adr) + spc->dat + 1; break;
        case 5: spc->c = spc->dat16 > 0xff; spc_idle(spc); spc_setZN(spc, spc->dat16); spc->step = 0; break;
      }
      break;
    }
    case 0x6a: {
      uint16_t adr = 0;
      uint8_t bit = spc_adrAbsBit(spc, &adr);
      spc->c = spc->c & (~(spc_read(spc, adr) >> bit) & 1);
      break;
    }
    case 0x6b: {
      spc_ror(spc, spc_adrDp(spc));
      break;
    }
    case 0x6c: {
      spc_ror(spc, spc_adrAbs(spc));
      break;
    }
    case 0x6d: {
      spc_read(spc, spc->pc);
      spc_pushByte(spc, spc->y);
      spc_idle(spc);
      break;
    }
    case 0x6e: {
      uint16_t adr = spc_adrDp(spc);
      uint8_t result = spc_read(spc, adr) - 1;
      spc_write(spc, adr, result);
      spc_doBranch(spc, spc_readOpcode(spc), result != 0);
      break;
    }
    case 0x6f: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc->pc = spc_pullWord(spc);
      break;
    }
    case 0x70: {
      spc_doBranch(spc, spc_readOpcode(spc), spc->v);
      break;
    }
    case 0x74: {
      spc_cmp(spc, spc_adrDpx(spc));
      break;
    }
    case 0x75: {
      spc_cmp(spc, spc_adrAbx(spc));
      break;
    }
    case 0x76: {
      spc_cmp(spc, spc_adrAby(spc));
      break;
    }
    case 0x77: {
      spc_cmp(spc, spc_adrIdy(spc));
      break;
    }
    case 0x78: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpImm(spc, &src);
      spc_cmpm(spc, dst, src);
      break;
    }
    case 0x79: {
      uint8_t src = 0;
      uint16_t dst = spc_adrIndInd(spc, &src);
      spc_cmpm(spc, dst, src);
      break;
    }
    case 0x7a: {
      uint16_t value;
      uint16_t ya;
      int result;
      uint16_t low = 0;
      uint16_t high = spc_adrDpWord(spc, &low);
      uint8_t vall = spc_read(spc, low);
      spc_idle(spc);
      value = vall | (spc_read(spc, high) << 8);
      ya = spc->a | (spc->y << 8);
      result = ya + value;
      spc->v = (ya & 0x8000) == (value & 0x8000) && (value & 0x8000) != (result & 0x8000);
      spc->h = ((ya & 0xfff) + (value & 0xfff)) > 0xfff;
      spc->c = result > 0xffff;
      spc->z = (result & 0xffff) == 0;
      spc->n = (result & 0x8000) != 0;
      spc->a = result & 0xff;
      spc->y = result >> 8;
      break;
    }
    case 0x7b: {
      spc_ror(spc, spc_adrDpx(spc));
      break;
    }
    case 0x7c: {
      bool newC;
      spc_read(spc, spc->pc);
      newC = spc->a & 1;
      spc->a = (spc->a >> 1) | (spc->c << 7);
      spc->c = newC;
      spc_setZN(spc, spc->a);
      break;
    }
    case 0x7d: {
      spc_read(spc, spc->pc);
      spc->a = spc->x;
      spc_setZN(spc, spc->a);
      break;
    }
    case 0x7e: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDp(spc); break;
        case 2: spc_cmpy(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0x7f: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc_setFlags(spc, spc_pullByte(spc));
      spc->pc = spc_pullWord(spc);
      break;
    }
    case 0x80: {
      spc_read(spc, spc->pc);
      spc->c = true;
      break;
    }
    case 0x84: {
      spc_adc(spc, spc_adrDp(spc));
      break;
    }
    case 0x85: {
      spc_adc(spc, spc_adrAbs(spc));
      break;
    }
    case 0x86: {
      spc_adc(spc, spc_adrInd(spc));
      break;
    }
    case 0x87: {
      spc_adc(spc, spc_adrIdx(spc));
      break;
    }
    case 0x88: {
      spc_adc(spc, spc_adrImm(spc));
      break;
    }
    case 0x89: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpDp(spc, &src);
      spc_adcm(spc, dst, src);
      break;
    }
    case 0x8a: {
      uint16_t adr = 0;
      uint8_t bit = spc_adrAbsBit(spc, &adr);
      spc->c = spc->c ^ ((spc_read(spc, adr) >> bit) & 1);
      spc_idle(spc);
      break;
    }
    case 0x8b: {
      spc_dec(spc, spc_adrDp(spc));
      break;
    }
    case 0x8c: {
      spc_dec(spc, spc_adrAbs(spc));
      break;
    }
    case 0x8d: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrImm(spc); break;
        case 2: spc_movy(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0x8e: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc_setFlags(spc, spc_pullByte(spc));
      break;
    }
    case 0x8f: {
      switch (spc->step++) {
        case 1: spc->dat = spc_readOpcode(spc); break;
        case 2: spc->adr = spc_readOpcode(spc) | (spc->p << 8); break;
        case 3: spc_read(spc, spc->adr); break;
        case 4: spc_write(spc, spc->adr, spc->dat); spc->step = 0; break;
      }
      break;
    }
    case 0x90: {
      spc_doBranch(spc, spc_readOpcode(spc), !spc->c);
      break;
    }
    case 0x94: {
      spc_adc(spc, spc_adrDpx(spc));
      break;
    }
    case 0x95: {
      spc_adc(spc, spc_adrAbx(spc));
      break;
    }
    case 0x96: {
      spc_adc(spc, spc_adrAby(spc));
      break;
    }
    case 0x97: {
      spc_adc(spc, spc_adrIdy(spc));
      break;
    }
    case 0x98: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpImm(spc, &src);
      spc_adcm(spc, dst, src);
      break;
    }
    case 0x99: {
      uint8_t src = 0;
      uint16_t dst = spc_adrIndInd(spc, &src);
      spc_adcm(spc, dst, src);
      break;
    }
    case 0x9a: {
      uint16_t value;
      uint16_t ya;
      int result;
      uint16_t low = 0;
      uint16_t high = spc_adrDpWord(spc, &low);
      uint8_t vall = spc_read(spc, low);
      spc_idle(spc);
      value = (vall | (spc_read(spc, high) << 8)) ^ 0xffff;
      ya = spc->a | (spc->y << 8);
      result = ya + value + 1;
      spc->v = (ya & 0x8000) == (value & 0x8000) && (value & 0x8000) != (result & 0x8000);
      spc->h = ((ya & 0xfff) + (value & 0xfff) + 1) > 0xfff;
      spc->c = result > 0xffff;
      spc->z = (result & 0xffff) == 0;
      spc->n = (result & 0x8000) != 0;
      spc->a = result & 0xff;
      spc->y = result >> 8;
      break;
    }
    case 0x9b: {
      spc_dec(spc, spc_adrDpx(spc));
      break;
    }
    case 0x9c: {
      spc_read(spc, spc->pc);
      spc->a--;
      spc_setZN(spc, spc->a);
      break;
    }
    case 0x9d: {
      spc_read(spc, spc->pc);
      spc->x = spc->sp;
      spc_setZN(spc, spc->x);
      break;
    }
    case 0x9e: {
      int i;
      int yva;
      int x;
      spc_read(spc, spc->pc);
      for(i = 0; i < 10; i++) spc_idle(spc);
      spc->h = (spc->x & 0xf) <= (spc->y & 0xf);
      yva = (spc->y << 8) | spc->a;
      x = spc->x << 9;
      for(i = 0; i < 9; i++) {
        yva <<= 1;
        yva |= (yva & 0x20000) ? 1 : 0;
        yva &= 0x1ffff;
        if(yva >= x) yva ^= 1;
        if(yva & 1) yva -= x;
        yva &= 0x1ffff;
      }
      spc->y = yva >> 9;
      spc->v = (yva & 0x100) != 0;
      spc->a = yva & 0xff;
      spc_setZN(spc, spc->a);
      break;
    }
    case 0x9f: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc_idle(spc);
      spc_idle(spc);
      spc->a = (spc->a >> 4) | (spc->a << 4);
      spc_setZN(spc, spc->a);
      break;
    }
    case 0xa0: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc->i = true;
      break;
    }
    case 0xa4: {
      spc_sbc(spc, spc_adrDp(spc));
      break;
    }
    case 0xa5: {
      spc_sbc(spc, spc_adrAbs(spc));
      break;
    }
    case 0xa6: {
      spc_sbc(spc, spc_adrInd(spc));
      break;
    }
    case 0xa7: {
      spc_sbc(spc, spc_adrIdx(spc));
      break;
    }
    case 0xa8: {
      spc_sbc(spc, spc_adrImm(spc));
      break;
    }
    case 0xa9: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpDp(spc, &src);
      spc_sbcm(spc, dst, src);
      break;
    }
    case 0xaa: {
      switch (spc->step++) {
        case 1: spc_adrAbsBit_stepped(spc); break;
        case 2: spc_adrAbsBit_stepped(spc); break;
        case 3: spc->c = (spc_read(spc, spc->adr) >> spc->dat) & 1; spc->step = 0; break;
      }
      break;
    }
    case 0xab: {
      spc_inc(spc, spc_adrDp(spc));
      break;
    }
    case 0xac: {
      spc_inc(spc, spc_adrAbs(spc));
      break;
    }
    case 0xad: {
      spc_cmpy(spc, spc_adrImm(spc));
      break;
    }
    case 0xae: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc->a = spc_pullByte(spc);
      break;
    }
    case 0xaf: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrIndP(spc); break;
        case 2: spc_idle(spc); break;
        case 3: spc_write(spc, spc->adr, spc->a); spc->step = 0; break;
      }
      break;
    }
    case 0xb0: {
      switch (spc->step++) {
        case 1: spc->dat = spc_readOpcode(spc); if (!spc->c) spc->step = 0; break;
        case 2: spc_idle(spc); break;
        case 3: spc_idle(spc); spc->pc += (int8_t) spc->dat; spc->step = 0; break;
      }
      break;
    }
    case 0xb4: {
      spc_sbc(spc, spc_adrDpx(spc));
      break;
    }
    case 0xb5: {
      spc_sbc(spc, spc_adrAbx(spc));
      break;
    }
    case 0xb6: {
      spc_sbc(spc, spc_adrAby(spc));
      break;
    }
    case 0xb7: {
      spc_sbc(spc, spc_adrIdy(spc));
      break;
    }
    case 0xb8: {
      uint8_t src = 0;
      uint16_t dst = spc_adrDpImm(spc, &src);
      spc_sbcm(spc, dst, src);
      break;
    }
    case 0xb9: {
      uint8_t src = 0;
      uint16_t dst = spc_adrIndInd(spc, &src);
      spc_sbcm(spc, dst, src);
      break;
    }
    case 0xba: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDpWord(spc, &spc->adr1); break;
        case 2: spc->dat = spc_read(spc, spc->adr1); break;
        case 3: spc_idle(spc); break;
        case 4:
          spc->dat16 = spc->dat | (spc_read(spc, spc->adr) << 8);
          spc->a = spc->dat16 & 0xff;
          spc->y = spc->dat16 >> 8;
          spc->z = spc->dat16 == 0;
          spc->n = (spc->dat16 & 0x8000) != 0;
          spc->step = 0;
          break;
      }
      break;
    }
    case 0xbb: {
      spc_inc(spc, spc_adrDpx(spc));
      break;
    }
    case 0xbc: {
      spc_read(spc, spc->pc);
      spc->a++;
      spc_setZN(spc, spc->a);
      break;
    }
    case 0xbd: {
      spc_read(spc, spc->pc);
      spc->sp = spc->x;
      break;
    }
    case 0xbe: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      if(spc->a > 0x99 || !spc->c) {
        spc->a -= 0x60;
        spc->c = false;
      }
      if((spc->a & 0xf) > 9 || !spc->h) {
        spc->a -= 6;
      }
      spc_setZN(spc, spc->a);
      break;
    }
    case 0xbf: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrIndP(spc); break;
        case 2: spc->a = spc_read(spc, spc->adr); break;
        case 3: spc_idle(spc); spc_setZN(spc, spc->a); spc->step = 0; break;
      }
      break;
    }
    case 0xc0: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc->i = false;
      break;
    }
    case 0xc4: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDp(spc); break;
        case 2: spc_movs(spc, spc->adr); break;
        case 3: spc_movs(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xc5: {
      switch (spc->step++) {
        case 1: spc_adrAbs_stepped(spc); break;
        case 2: spc_adrAbs_stepped(spc); break;
        case 3: spc_movs(spc, spc->adr); break;
        case 4: spc_movs(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xc6: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrInd(spc); break;
        case 2: spc_movs(spc, spc->adr); break;
        case 3: spc_movs(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xc7: {
      switch (spc->step++) {
        case 1: spc_adrIdx_stepped(spc); break;
        case 2: spc_adrIdx_stepped(spc); break;
        case 3: spc_adrIdx_stepped(spc); break;
        case 4: spc_adrIdx_stepped(spc); break;
        case 5: spc_movs(spc, spc->adr); break;
        case 6: spc_movs(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xc8: {
      spc_cmpx(spc, spc_adrImm(spc));
      break;
    }
    case 0xc9: {
      switch (spc->step++) {
        case 1: spc_adrAbs_stepped(spc); break;
        case 2: spc_adrAbs_stepped(spc); break;
        case 3: spc_movsx(spc, spc->adr); break;
        case 4: spc_movsx(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xca: {
      switch (spc->step++) {
        case 1: spc_adrAbsBit_stepped(spc); break;
        case 2: spc_adrAbsBit_stepped(spc); break;
        case 3: spc->dat = (spc_read(spc, spc->adr) & (~(1 << spc->dat))) | (spc->c << spc->dat); break;
        case 4: spc_idle(spc); break;
        case 5: spc_write(spc, spc->adr, spc->dat); spc->step = 0; break;
      }
      break;
    }
    case 0xcb: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDp(spc); break;
        case 2: spc_movsy(spc, spc->adr); break;
        case 3: spc_movsy(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xcc: {
      switch (spc->step++) {
        case 1: spc_adrAbs_stepped(spc); break;
        case 2: spc_adrAbs_stepped(spc); break;
        case 3: spc_movsy(spc, spc->adr); break;
        case 4: spc_movsy(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xcd: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrImm(spc); break;
        case 2: spc_movx(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xce: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc->x = spc_pullByte(spc);
      break;
    }
    case 0xcf: {
      int i;
      uint16_t result;
      spc_read(spc, spc->pc);
      for(i = 0; i < 7; i++) spc_idle(spc);
      result = spc->a * spc->y;
      spc->a = result & 0xff;
      spc->y = result >> 8;
      spc_setZN(spc, spc->y);
      break;
    }
    case 0xd0: {
      switch (spc->step++) {
        case 1: spc->dat = spc_readOpcode(spc); if (spc->z) spc->step = 0; break;
        case 2: spc_idle(spc); break;
        case 3: spc_idle(spc); spc->pc += (int8_t) spc->dat; spc->step = 0; break;
      }
      break;
    }
    case 0xd4: {
      switch (spc->step++) {
        case 1: spc_adrDpx_stepped(spc); break;
        case 2: spc_adrDpx_stepped(spc); break;
        case 3: spc_movs(spc, spc->adr); break;
        case 4: spc_movs(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xd5: {
      switch (spc->step++) {
        case 1: spc_adrAbx_stepped(spc); break;
        case 2: spc_adrAbx_stepped(spc); break;
        case 3: spc_adrAbx_stepped(spc); break;
        case 4: spc_movs(spc, spc->adr); break;
        case 5: spc_movs(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xd6: {
      switch (spc->step++) {
        case 1: spc_adrAby_stepped(spc); break;
        case 2: spc_adrAby_stepped(spc); break;
        case 3: spc_adrAby_stepped(spc); break;
        case 4: spc_movs(spc, spc->adr); break;
        case 5: spc_movs(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xd7: {
      switch (spc->step++) {
        case 1: spc_adrIdy_stepped(spc); break;
        case 2: spc_adrIdy_stepped(spc); break;
        case 3: spc_adrIdy_stepped(spc); break;
        case 4: spc_adrIdy_stepped(spc); break;
        case 5: spc_movs(spc, spc->adr); break;
        case 6: spc_movs(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xd8: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDp(spc); break;
        case 2: spc_movsx(spc, spc->adr); break;
        case 3: spc_movsx(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xd9: {
      switch (spc->step++) {
        case 1: spc_adrDpy_stepped(spc); break;
        case 2: spc_adrDpy_stepped(spc); break;
        case 3: spc_movsx(spc, spc->adr); break;
        case 4: spc_movsx(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xda: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDpWord(spc, &spc->adr1); break;
        case 2: spc_read(spc, spc->adr1); break;
        case 3: spc_write(spc, spc->adr1, spc->a); break;
        case 4: spc_write(spc, spc->adr, spc->y); spc->step = 0; break;
      }
      break;
    }
    case 0xdb: {
      switch (spc->step++) {
        case 1: spc_adrDpx_stepped(spc); break;
        case 2: spc_adrDpx_stepped(spc); break;
        case 3: spc_movsy(spc, spc->adr); break;
        case 4: spc_movsy(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xdc: {
      spc_read(spc, spc->pc);
      spc->y--;
      spc_setZN(spc, spc->y);
      break;
    }
    case 0xdd: {
      spc_read(spc, spc->pc);
      spc->a = spc->y;
      spc_setZN(spc, spc->a);
      break;
    }
    case 0xde: {
      uint8_t result;
      uint8_t val = spc_read(spc, spc_adrDpx(spc)) ^ 0xff;
      spc_idle(spc);
      result = spc->a + val + 1;
      spc_doBranch(spc, spc_readOpcode(spc), result != 0);
      break;
    }
    case 0xdf: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      if(spc->a > 0x99 || spc->c) {
        spc->a += 0x60;
        spc->c = true;
      }
      if((spc->a & 0xf) > 9 || spc->h) {
        spc->a += 6;
      }
      spc_setZN(spc, spc->a);
      break;
    }
    case 0xe0: {
      spc_read(spc, spc->pc);
      spc->v = false;
      spc->h = false;
      break;
    }
    case 0xe4: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDp(spc); break;
        case 2: spc_mov(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xe5: {
      switch (spc->step++) {
        case 1: spc_adrAbs_stepped(spc); break;
        case 2: spc_adrAbs_stepped(spc); break;
        case 3: spc_mov(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xe6: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrInd(spc); break;
        case 2: spc_mov(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xe7: {
      switch (spc->step++) {
        case 1: spc_adrIdx_stepped(spc); break;
        case 2: spc_adrIdx_stepped(spc); break;
        case 3: spc_adrIdx_stepped(spc); break;
        case 4: spc_adrIdx_stepped(spc); break;
        case 5: spc_mov(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xe8: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrImm(spc); break;
        case 2: spc_mov(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xe9: {
      switch (spc->step++) {
        case 1: spc_adrAbs_stepped(spc); break;
        case 2: spc_adrAbs_stepped(spc); break;
        case 3: spc_movx(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xea: {
      uint16_t adr = 0;
      uint8_t bit = spc_adrAbsBit(spc, &adr);
      uint8_t result = spc_read(spc, adr) ^ (1 << bit);
      spc_write(spc, adr, result);
      break;
    }
    case 0xeb: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDp(spc); break;
        case 2: spc_movy(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xec: {
      switch (spc->step++) {
        case 1: spc_adrAbs_stepped(spc); break;
        case 2: spc_adrAbs_stepped(spc); break;
        case 3: spc_movy(spc, spc->adr); spc->step = 0; break;
      }
      break;
   }
    case 0xed: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc->c = !spc->c;
      break;
    }
    case 0xee: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc->y = spc_pullByte(spc);
      break;
    }
    case 0xef: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc->stopped = true;
      break;
    }
    case 0xf0: {
      switch (spc->step++) {
        case 1: spc->dat = spc_readOpcode(spc); if (!spc->z) spc->step = 0; break;
        case 2: spc_idle(spc); break;
        case 3: spc_idle(spc); spc->pc += (int8_t) spc->dat; spc->step = 0; break;
      }
      break;
    }
    case 0xf4: {
      switch (spc->step++) {
        case 1: spc_adrDpx_stepped(spc); break;
        case 2: spc_adrDpx_stepped(spc); break;
        case 3: spc_mov(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xf5: {
      switch (spc->step++) {
        case 1: spc_adrAbx_stepped(spc); break;
        case 2: spc_adrAbx_stepped(spc); break;
        case 3: spc_adrAbx_stepped(spc); break;
        case 4: spc_mov(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xf6: {
      switch (spc->step++) {
        case 1: spc_adrAby_stepped(spc); break;
        case 2: spc_adrAby_stepped(spc); break;
        case 3: spc_adrAby_stepped(spc); break;
        case 4: spc_mov(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xf7: {
      switch (spc->step++) {
        case 1: spc_adrIdy_stepped(spc); break;
        case 2: spc_adrIdy_stepped(spc); break;
        case 3: spc_adrIdy_stepped(spc); break;
        case 4: spc_adrIdy_stepped(spc); break;
        case 5: spc_mov(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xf8: {
      switch (spc->step++) {
        case 1: spc->adr = spc_adrDp(spc); break;
        case 2: spc_movx(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xf9: {
      switch (spc->step++) {
        case 1: spc_adrDpy_stepped(spc); break;
        case 2: spc_adrDpy_stepped(spc); break;
        case 3: spc_movx(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xfa: {
      switch (spc->step++) {
        case 1: spc_adrDpDp_stepped(spc); break;
        case 2: spc_adrDpDp_stepped(spc); break;
        case 3: spc_adrDpDp_stepped(spc); break;
        case 4: spc_write(spc, spc->adr, spc->dat); spc->step = 0; break;
      }
      break;
    }
    case 0xfb: {
      switch (spc->step++) {
        case 1: spc_adrDpx_stepped(spc); break;
        case 2: spc_adrDpx_stepped(spc); break;
        case 3: spc_movy(spc, spc->adr); spc->step = 0; break;
      }
      break;
    }
    case 0xfc: {
      spc_read(spc, spc->pc);
      spc->y++;
      spc_setZN(spc, spc->y);
      break;
    }
    case 0xfd: {
      spc_read(spc, spc->pc);
      spc->y = spc->a;
      spc_setZN(spc, spc->y);
      break;
    }
    case 0xfe: {
      switch (spc->step++) {
        case 1: spc_read(spc, spc->pc); break;
        case 2: spc_idle(spc); spc->y--; break;
        case 3: spc->dat = spc_readOpcode(spc); if (!(spc->y != 0)) spc->step = 0; break;
        case 4: spc_idle(spc); break;
        case 5: spc_idle(spc); spc->pc += (int8_t) spc->dat; spc->step = 0; break;
      }
      break;
    }
    case 0xff: {
      spc_read(spc, spc->pc);
      spc_idle(spc);
      spc->stopped = true;
      break;
    }
  }
}
