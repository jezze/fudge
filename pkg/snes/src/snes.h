
#ifndef SNES_H
#define SNES_H

#include "port.h"

typedef struct Snes Snes;

typedef struct SnesSync {
  uint64_t cycles;
  uint64_t target;
  uint32_t remainder;
} SnesSync;

#include "cpu.h"
#include "apu.h"
#include "dma.h"
#include "ppu.h"
#include "cart.h"
#include "input.h"

struct Snes {
  Cpu* cpu;
  Apu* apu;
  Ppu* ppu;
  Dma* dma;
  Cart* cart;
  bool palTiming;
  Input* input1;
  Input* input2;
  uint8_t ram[0x20000];
  uint32_t ramAdr;
  uint8_t ramFill;
  uint16_t hPos;
  uint16_t vPos;
  uint32_t frames;
  uint64_t cycles;
  uint64_t syncCycle;
  uint32_t nextHoriEvent;
  bool hIrqEnabled;
  bool vIrqEnabled;
  bool nmiEnabled;
  uint16_t hTimer;
  uint16_t vTimer;
  uint32_t hvTimer;
  bool inNmi;
  bool irqCondition;
  bool inIrq;
  bool inVblank;
  uint16_t portAutoRead[4];
  bool autoJoyRead;
  uint16_t autoJoyTimer;
  bool ppuLatch;
  uint8_t multiplyA;
  uint16_t multiplyResult;
  uint16_t divideA;
  uint16_t divideResult;
  bool fastMem;
  uint8_t openBus;
};

Snes* snes_init(void);
void snes_reset(Snes* snes, bool hard);
void snes_runFrame(Snes* snes);
void snes_runCycles(Snes* snes, int cycles);
void snes_syncCycles(Snes* snes, bool start, int syncCycles);
uint8_t snes_readBBus(Snes* snes, uint8_t adr);
void snes_writeBBus(Snes* snes, uint8_t adr, uint8_t val);
uint8_t snes_read(Snes* snes, uint32_t adr);
void snes_write(Snes* snes, uint32_t adr, uint8_t val);
void snes_cpuIdle(void* mem, bool waiting);
uint8_t snes_cpuRead(void* mem, uint32_t adr);
void snes_cpuWrite(void* mem, uint32_t adr, uint8_t val);
uint64_t snes_sync(Snes* snes, SnesSync* sync, uint32_t mul, uint32_t div);

bool snes_loadRom(Snes* snes, const uint8_t* data, int length);
void snes_setButtonState(Snes* snes, int player, int button, bool pressed);
void snes_setSamples(Snes* snes, int16_t* sampleData, int samplesPerFrame);

#endif
