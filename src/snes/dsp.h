
#ifndef DSP_H
#define DSP_H

#include "port.h"

typedef struct Dsp Dsp;

#include "apu.h"

typedef struct DspChannel {
  uint16_t pitch;
  uint16_t pitchCounter;
  bool pitchModulation;
  int16_t decodeBuffer[12];
  uint8_t bufferOffset;
  uint8_t srcn;
  uint16_t decodeOffset;
  uint8_t blockOffset;
  uint8_t brrHeader;
  bool useNoise;
  uint8_t startDelay;
  uint8_t adsrRates[4];
  uint8_t adsrState;
  uint8_t sustainLevel;
  uint8_t gainSustainLevel;
  bool useGain;
  uint8_t gainMode;
  bool directGain;
  uint16_t gainValue;
  uint16_t preclampGain;
  uint16_t gain;
  bool keyOn;
  bool keyOff;
  int16_t sampleOut;
  int8_t volumeL;
  int8_t volumeR;
  bool echoEnable;
} DspChannel;

struct Dsp {
  Apu* apu;
  uint8_t ram[0x80];
  DspChannel channel[8];
  uint16_t counter;
  uint16_t dirPage;
  bool evenCycle;
  bool mute;
  bool reset;
  int8_t masterVolumeL;
  int8_t masterVolumeR;
  int16_t sampleOutL;
  int16_t sampleOutR;
  int16_t echoOutL;
  int16_t echoOutR;
  int16_t noiseSample;
  uint8_t noiseRate;
  bool echoWrites;
  int8_t echoVolumeL;
  int8_t echoVolumeR;
  int8_t feedbackVolume;
  uint16_t echoBufferAdr;
  uint16_t echoDelay;
  uint16_t echoLength;
  uint16_t echoBufferIndex;
  uint8_t firBufferIndex;
  int8_t firValues[8];
  int16_t firBufferL[8];
  int16_t firBufferR[8];
  int16_t sampleBuffer[0x800 * 2];
  uint16_t sampleOffset;
  uint32_t sampleCount;
  uint32_t lastFrameBoundary;
};

Dsp* dsp_init(Apu* apu);
void dsp_reset(Dsp* dsp);
void dsp_cycle(Dsp* dsp);
uint8_t dsp_read(Dsp* dsp, uint8_t adr);
void dsp_write(Dsp* dsp, uint8_t adr, uint8_t val);
void dsp_getSamples(Dsp* dsp, int16_t* sampleData, int samplesPerFrame);
void dsp_newFrame(Dsp* dsp);

#endif
