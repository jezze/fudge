#define AUDIO_RATE                      48000
#define AUDIO_TICKRATE                  60
#define AUDIO_SAMPLES                   (AUDIO_RATE / AUDIO_TICKRATE)

unsigned char audio_read(const unsigned short addr);
void audio_write(const unsigned short addr, const unsigned char val);
void audio_init(void);
void audio_render(short *out);
