#define CMAP_SHADOW                     0
#define CMAP_FRAMENORMAL                1
#define CMAP_FRAMEHOVER                 2
#define CMAP_FRAMEFOCUS                 3
#define CMAP_INSET                      4
#define CMAP_BACKGROUNDDARK             5
#define CMAP_BACKGROUNDNORMAL           6
#define CMAP_BACKGROUNDLIGHT            7
#define CMAP_BACKGROUNDACCENT           8
#define CMAP_TEXTNORMAL                 9
#define CMAP_TEXTSELECTED               10
#define CMAP_TEXTDISABLED               11
#define CMAP_TEXTLINK                   12
#define CMAP_CURSORSHADOW               13
#define CMAP_CURSORBODY                 14
#define CMAP_CURSORLIGHT                15
#define CMAP_COLORS                     16

unsigned int cmap_get(unsigned int color);
void cmap_set(char *name, unsigned int value);
