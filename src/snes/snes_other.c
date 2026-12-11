
#include "port.h"

#include "snes.h"
#include "cart.h"
#include "ppu.h"
#include "dsp.h"

typedef struct CartHeader {
  uint8_t headerVersion;
  char name[22];
  uint8_t speed;
  uint8_t type;
  uint8_t coprocessor;
  uint8_t chips;
  uint32_t romSize;
  uint32_t ramSize;
  uint8_t region;
  uint8_t maker;
  uint8_t version;
  uint16_t checksumComplement;
  uint16_t checksum;
  char makerCode[3];
  char gameCode[5];
  uint32_t flashSize;
  uint32_t exRamSize;
  uint8_t specialVersion;
  uint8_t exCoprocessor;
  int16_t score;
  bool pal;
  uint8_t cartType;
  bool hasBattery;
} CartHeader;

static void readHeader(const uint8_t* data, int length, int location, CartHeader* header);

bool snes_loadRom(Snes* snes, const uint8_t* data, int length) {
  CartHeader headers[6];
  int i;
  int max;
  int used;
  int newLength;
  uint8_t* newData;
  int test;
  if(length < 0x8000) {
    return false;
  }
  memset(headers, 0, sizeof(headers));
  for(i = 0; i < 6; i++) {
    headers[i].score = -50;
  }
  if(length >= 0x8000) readHeader(data, length, 0x7fc0, &headers[0]);
  if(length >= 0x8200) readHeader(data, length, 0x81c0, &headers[1]);
  if(length >= 0x10000) readHeader(data, length, 0xffc0, &headers[2]);
  if(length >= 0x10200) readHeader(data, length, 0x101c0, &headers[3]);
  if(length >= 0x410000) readHeader(data, length, 0x40ffc0, &headers[4]);
  if(length >= 0x410200) readHeader(data, length, 0x4101c0, &headers[5]);
  max = 0;
  used = 0;
  for(i = 5; i >= 0; i--) {
    if(headers[i].score > max) {
      max = headers[i].score;
      used = i;
    }
  }
  if(used & 1) {
    data += 0x200;
    length -= 0x200;
  }
  if(headers[used].cartType > 4) {
    return false;
  }
  newLength = 0x8000;
  while(true) {
    if(length <= newLength) {
      break;
    }
    newLength *= 2;
  }
  newData = malloc(newLength);
  if(newData == NULL) return false;
  memcpy(newData, data, length);
  test = 1;
  while(length != newLength) {
    if(length & test) {
      memcpy(newData + length, newData + length - test, test);
      length += test;
    }
    test *= 2;
  }
  if (headers[used].exCoprocessor == 0x10) {
    headers[used].cartType = 4;
  }
  cart_load(
    snes->cart, headers[used].cartType,
    newData, newLength, headers[used].chips > 0 ? headers[used].ramSize : 0,
    headers[used].hasBattery
  );
  snes->ramFill = 0x00;
  if (!strcmp(headers[used].name, "DEATH BRADE") || !strcmp(headers[used].name, "POWERDRIVE")) {
    snes->ramFill = 0xff;
  }
  if (!strcmp(headers[used].name, "ASHITANO JOE") || !strcmp(headers[used].name, "SUCCESS JOE")) {
    snes->ramFill = 0x3f;
  }
  snes_reset(snes, true);
  snes->palTiming = headers[used].pal;
  return true;
}

void snes_setButtonState(Snes* snes, int player, int button, bool pressed) {
  if(player == 1) {
    if(pressed) {
      snes->input1->currentState |= 1 << button;
    } else {
      snes->input1->currentState &= ~(1 << button);
    }
  } else {
    if(pressed) {
      snes->input2->currentState |= 1 << button;
    } else {
      snes->input2->currentState &= ~(1 << button);
    }
  }
}

void snes_setSamples(Snes* snes, int16_t* sampleData, int samplesPerFrame) {
  dsp_getSamples(snes->apu->dsp, sampleData, samplesPerFrame);
}

static void readHeader(const uint8_t* data, int length, int location, CartHeader* header) {
  int i;
  int slen;
  int score;
  uint16_t resetVector;
  int opcodeLoc;
  uint8_t opcode;
  for(i = 0; i < 21; i++) {
    uint8_t ch = data[location + i];
    if(ch >= 0x20 && ch < 0x7f) {
      header->name[i] = ch;
    } else {
      header->name[i] = '.';
    }
  }
  header->name[21] = 0;
  slen = strlen(header->name);
  while (slen > 0 && header->name[slen-1] == ' ') {
	  header->name[slen-1] = '\0';
	  slen--;
  }
  header->speed = data[location + 0x15] >> 4;
  header->type = data[location + 0x15] & 0xf;
  header->coprocessor = data[location + 0x16] >> 4;
  header->chips = data[location + 0x16] & 0xf;
  header->hasBattery = (header->chips == 0x02 || header->chips == 0x05 || header->chips == 0x06);
  header->romSize = 0x400 << data[location + 0x17];
  header->ramSize = 0x400 << data[location + 0x18];
  header->region = data[location + 0x19];
  header->maker = data[location + 0x1a];
  header->version = data[location + 0x1b];
  header->checksumComplement = (data[location + 0x1d] << 8) + data[location + 0x1c];
  header->checksum = (data[location + 0x1f] << 8) + data[location + 0x1e];
  header->headerVersion = 1;
  if(header->maker == 0x33) {
    int i;
    header->headerVersion = 3;
    for(i = 0; i < 2; i++) {
      uint8_t ch = data[location - 0x10 + i];
      if(ch >= 0x20 && ch < 0x7f) {
        header->makerCode[i] = ch;
      } else {
        header->makerCode[i] = '.';
      }
    }
    header->makerCode[2] = 0;
    for(i = 0; i < 4; i++) {
      uint8_t ch = data[location - 0xe + i];
      if(ch >= 0x20 && ch < 0x7f) {
        header->gameCode[i] = ch;
      } else {
        header->gameCode[i] = '.';
      }
    }
    header->gameCode[4] = 0;
    header->flashSize = 0x400 << data[location - 4];
    header->exRamSize = 0x400 << data[location - 3];
    header->specialVersion = data[location - 2];
    header->exCoprocessor = data[location - 1];
  } else if(data[location + 0x14] == 0) {
    header->headerVersion = 2;
    header->exCoprocessor = data[location - 1];
  }
  header->pal = (header->region >= 0x2 && header->region <= 0xc) || header->region == 0x11;
  header->cartType = location < 0x9000 ? 1 : 2;
  if(location > 0x400000) header->cartType = 3;
  score = 0;
  score += (header->speed == 2 || header->speed == 3) ? 5 : -4;
  score += (header->type <= 3 || header->type == 5) ? 5 : -2;
  score += (header->coprocessor <= 5 || header->coprocessor >= 0xe) ? 5 : -2;
  score += (header->chips <= 6 || header->chips == 9 || header->chips == 0xa) ? 5 : -2;
  score += (header->region <= 0x14) ? 5 : -2;
  score += (header->checksum + header->checksumComplement == 0xffff) ? 8 : -6;
  resetVector = data[location + 0x3c] | (data[location + 0x3d] << 8);
  score += (resetVector >= 0x8000) ? 8 : -20;
  opcodeLoc = location + 0x40 - 0x8000 + (resetVector & 0x7fff);
  opcode = 0xff;
  if(opcodeLoc < length) {
    opcode = data[opcodeLoc];
  } else {
    score -= 14;
  }
  if(opcode == 0x78 || opcode == 0x18) {
    score += 6;
  }
  if(opcode == 0x4c || opcode == 0x5c || opcode == 0x9c) {
    score += 3;
  }
  if(opcode == 0x00 || opcode == 0xff || opcode == 0xdb) {
    score -= 6;
  }
  header->score = score;
}
