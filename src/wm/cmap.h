#define CMAP_SHADOW                     0
#define CMAP_FRAME                      1
#define CMAP_ACCENT                     2
#define CMAP_BACKGROUND                 3
#define CMAP_TINT                       4
#define CMAP_SHADE                      5
#define CMAP_TEXTCOLOR                  6
#define CMAP_CURSORBODY                 7
#define CMAP_CURSORLIGHT                8
#define CMAP_COLORS                     9

unsigned int cmap_get(unsigned int color);
unsigned int cmap_find(char *name, unsigned int length);
unsigned int cmap_tint(unsigned int color, unsigned int count);
unsigned int cmap_shade(unsigned int color, unsigned int count);
void cmap_set(char *name, unsigned int value);
