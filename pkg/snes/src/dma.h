
#ifndef DMA_H
#define DMA_H

#include "port.h"

typedef struct Dma Dma;

#include "snes.h"

typedef struct DmaChannel {
  uint8_t bAdr;
  uint16_t aAdr;
  uint8_t aBank;
  uint16_t size;
  uint8_t indBank;
  uint16_t tableAdr;
  uint8_t repCount;
  uint8_t unusedByte;
  bool dmaActive;
  bool hdmaActive;
  uint8_t mode;
  bool fixed;
  bool decrement;
  bool indirect;
  bool fromB;
  bool unusedBit;
  bool doTransfer;
  bool terminated;
} DmaChannel;

struct Dma {
  Snes* snes;
  DmaChannel channel[8];
  uint8_t dmaState;
  bool hdmaInitRequested;
  bool hdmaRunRequested;
};

Dma* dma_init(Snes* snes);
void dma_reset(Dma* dma);
uint8_t dma_read(Dma* dma, uint16_t adr);
void dma_write(Dma* dma, uint16_t adr, uint8_t val);
void dma_handleDma(Dma* dma, int cpuCycles);
void dma_startDma(Dma* dma, uint8_t val, bool hdma);


#endif
