
#include "port.h"

#include "input.h"
#include "snes.h"

Input* input_init(Snes* snes) {
  Input* input = malloc(sizeof(Input));
  input->snes = snes;
  input->type = 1;
  input->currentState = 0;
  return input;
}

void input_reset(Input* input) {
  input->latchLine = false;
  input->latchedState = 0;
}

void input_latch(Input* input, bool value) {
  input->latchLine = value;
  if(input->latchLine) input->latchedState = input->currentState;
}

uint8_t input_read(Input* input) {
  uint8_t ret;
  if(input->latchLine) input->latchedState = input->currentState;
  ret = input->latchedState & 1;
  input->latchedState >>= 1;
  input->latchedState |= 0x8000;
  return ret;
}
