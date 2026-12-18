#define TEXT_GLYPHS                     256
#define TEXT_EXTRAS                     32
#define TEXT_ATLASSIZE                  256

struct text_atlas
{

    unsigned int height;
    unsigned int width;
    unsigned char bdata[TEXT_ATLASSIZE];

};

struct text_font
{

    unsigned int lineheight;
    struct text_atlas atlas[TEXT_GLYPHS];

};

struct text_rowinfo
{

    unsigned int length;
    unsigned int width;
    unsigned int height;
    unsigned int lineheight;
    unsigned int linebreak;
    unsigned int istart;
    unsigned int iend;

};

struct text_info
{

    unsigned int rows;
    unsigned int width;
    unsigned int height;
    struct util_position lastrow;

};

struct text_atlas *text_getatlas(struct text_font *font, unsigned int codepoint);
unsigned int text_getrowinfo(struct text_rowinfo *rowinfo, struct text_font *font, char *text, unsigned int length, unsigned int wrap, unsigned int maxw, unsigned int offset);
struct text_info text_info(struct text_font *font, char *text, unsigned int length, unsigned int wrap, unsigned int maxw, int firstrowx);
unsigned int text_getrowstart(struct text_font *font, char *text, unsigned int length, unsigned int row, unsigned int offset, unsigned int rownum, unsigned int wrap, unsigned int maxw, int firstrowx);
unsigned int text_getoffsetat(struct text_font *font, char *text, unsigned int length, unsigned int wrap, unsigned int halign, unsigned int maxw, int firstrowx, int x, int y);
int text_getrowx(struct text_rowinfo *rowinfo, unsigned int halign, unsigned int w);
int text_getrowy(struct text_rowinfo *rowinfo, unsigned int valign, unsigned int h);
