#define CMAP_SHADOW                     0
#define CMAP_FRAMENORMAL                1
#define CMAP_FRAMEHOVER                 2
#define CMAP_FRAMEFOCUS                 3
#define CMAP_INSET                      4
#define CMAP_INSETRAISED                5
#define CMAP_BACKGROUNDDARK             6
#define CMAP_BACKGROUNDNORMAL           7
#define CMAP_BACKGROUNDLIGHT            8
#define CMAP_BACKGROUNDLIGHTHOVER       9
#define CMAP_BACKGROUNDLIGHTFOCUS       10
#define CMAP_BACKGROUNDACCENT           11
#define CMAP_TEXTNORMAL                 12
#define CMAP_TEXTSELECTED               13
#define CMAP_TEXTDISABLED               14
#define CMAP_TEXTLINK                   15
#define CMAP_CURSORSHADOW               16
#define CMAP_CURSORBODY                 17
#define CMAP_CURSORLIGHT                18
#define CMAP_COLORS                     19

unsigned int cmap_get(unsigned int color);
void cmap_set(char *name, unsigned int value);
