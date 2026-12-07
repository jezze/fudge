
#ifndef CART_H
#define CART_H

#include "port.h"

typedef struct Cart Cart;

#include "snes.h"

struct Cart {
  Snes* snes;
  uint8_t type;
  bool hasBattery;

  uint8_t* rom;
  uint32_t romSize;
  uint8_t* ram;
  uint32_t ramSize;
};

Cart* cart_init(Snes* snes);
void cart_reset(Cart* cart);
void cart_load(Cart* cart, int type, uint8_t* rom, int romSize, int ramSize, bool hasBattery);
uint8_t cart_read(Cart* cart, uint8_t bank, uint16_t adr);
void cart_write(Cart* cart, uint8_t bank, uint16_t adr, uint8_t val);

#endif
