#include "mixer.h"
#include "emulator.h"

#define HPF_POLE 32682

void init_mixer(Emulator* emulator, uint32_t frequency) {
    Mixer* mixer = &emulator->mixer;
    memset(mixer, 0, sizeof(Mixer));
    mixer->apu = &emulator->apu;
    mixer->period = emulator->type == PAL ? 66495 * PAL_FRAME_RATE : 59561 * NTSC_FRAME_RATE;
    mixer->step = frequency * 2;
}

void sample(Mixer* mixer) {
    int32_t in;
    int32_t out;
    mixer->sum += get_sample(mixer->apu);
    mixer->count++;
    mixer->phase += mixer->step;
    if(mixer->phase < mixer->period)
        return;
    mixer->phase -= mixer->period;

    in = mixer->sum / mixer->count;
    out = in - mixer->last_in + (int32_t)(((int64_t)mixer->last_out * HPF_POLE) >> 15);
    mixer->last_in = in;
    mixer->last_out = out;
    mixer->sum = 0;
    mixer->count = 0;

    if(mixer->index < AUDIO_BUFF_SIZE)
        mixer->buff[mixer->index++] = out > 32767 ? 32767 : out < -32768 ? -32768 : out;
}

