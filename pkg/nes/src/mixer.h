#pragma once

#include "apu.h"

#define AUDIO_BUFF_SIZE 1024

struct Emulator;

typedef struct {
    int16_t buff[AUDIO_BUFF_SIZE];
    size_t index;
    uint32_t sum;
    uint32_t count;
    uint32_t phase;
    uint32_t step;
    uint32_t period;
    int32_t last_in;
    int32_t last_out;
    APU* apu;
} Mixer;

void init_mixer(struct Emulator* emulator, uint32_t frequency);
void sample(Mixer* mixer);
