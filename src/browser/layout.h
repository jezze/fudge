#define LAYOUT_FRAGMENTS                16384
#define LAYOUT_ITEMS                    512
#define LAYOUT_TEXTSIZE                 0x10000
#define LAYOUT_FLEXITEMS                4096
#define LAYOUT_FLOATS                   64
#define LAYOUT_PINS                     64
#define LAYOUT_ABSOLUTES                256
#define LAYOUT_LAYERS                   1024
#define LAYOUT_GRIDCOLUMNS              32
#define LAYOUT_GRIDROWS                 128
#define LAYOUT_GRIDDEPTH                16
#define LAYOUT_FRAGMENT_TEXT            0
#define LAYOUT_FRAGMENT_GENERATED       1
#define LAYOUT_FRAGMENT_MARKER          2
#define LAYOUT_FRAGMENT_PLACEHOLDER     3
#define LAYOUT_BROKEN_NONE              0
#define LAYOUT_BROKEN_TEXT              1
#define LAYOUT_BROKEN_EMPTY             2
#define LAYOUT_AUTOEDGE                 -0x40000000

struct layout_picture
{

    unsigned int width;
    unsigned int height;
    unsigned int ratiowidth;
    unsigned int ratioheight;
    unsigned int offset;
    unsigned int columns;
    unsigned int rows;

};

struct layout_box
{

    int x;
    int y;
    int w;
    int h;
    int definite;
    unsigned int placed;

};

struct layout_fragment
{

    unsigned int node;
    int x;
    int y;
    unsigned short w;
    unsigned short h;
    unsigned int text;
    unsigned short length;
    unsigned char type;
    unsigned char collapse;
    unsigned char face;
    unsigned char size;
    unsigned char casing;
    unsigned char ascent;
    unsigned char depth;
    unsigned char justify;

};

struct layout_item
{

    unsigned int node;
    unsigned int fragmentstart;
    unsigned int fragmentend;
    unsigned int atomic;
    int ascent;
    int descent;
    int shift;

};

struct layout_flexitem
{

    unsigned int node;
    unsigned int fragmentstart;
    unsigned int fragmentend;
    unsigned int automargins;
    unsigned int frozen;
    int size;
    int main;
    int minimum;
    int maximum;
    int ml;
    int mr;
    int mt;
    int mb;
    int height;
    unsigned int row;
    unsigned int column;
    unsigned int rows;
    unsigned int columns;

};

struct layout_measure
{

    int availw;
    int width;

};

struct layout_absolute
{

    unsigned int node;
    unsigned int parent;
    unsigned int gridded;
    int arealeft;
    int arearight;
    int areatop;
    int areabottom;
    int x;
    int y;

};

struct layout_float
{

    int left;
    int right;
    int top;
    int bottom;
    unsigned int side;

};

struct layout_pin
{

    unsigned int node;
    int applied;

};

struct layout_grid
{

    int sizes[LAYOUT_GRIDCOLUMNS];
    int offsets[LAYOUT_GRIDCOLUMNS + 1];
    int base[LAYOUT_GRIDCOLUMNS];
    int limit[LAYOUT_GRIDCOLUMNS];
    int fraction[LAYOUT_GRIDCOLUMNS];
    int heights[LAYOUT_GRIDROWS];
    int tops[LAYOUT_GRIDROWS + 1];

};

struct layout
{

    struct html_document *document;
    struct css_style *styles;
    struct css_gradient *gradients;
    struct css_grid *grids;
    struct font_set *fonts;
    struct layout_picture *pictures;
    unsigned short picture[HTML_NODES];
    unsigned short background[HTML_NODES];
    unsigned short mask[HTML_NODES];
    struct layout_box boxes[HTML_NODES];
    struct layout_measure measures[HTML_NODES];
    struct layout_fragment fragments[LAYOUT_FRAGMENTS];
    struct layout_item items[LAYOUT_ITEMS];
    char text[LAYOUT_TEXTSIZE];
    unsigned int fragmentcount;
    unsigned int itemcount;
    unsigned int textcount;
    unsigned int marker;
    unsigned int markerdepth;
    unsigned int atomicdepth;
    unsigned int measuring;
    unsigned int attempted;
    unsigned int truncated;
    unsigned int minimum;
    unsigned int forcenode;
    unsigned int heightnode;
    unsigned int marginnode;
    unsigned int wrapped;
    unsigned int measured;
    int wrapedge;
    unsigned int edgewraps;
    int natural;
    int forceheight;
    unsigned int baselinedepth;
    int baseline;
    int forcewidth;
    unsigned int autonode;
    int forceleft;
    int forceright;
    unsigned int flexcount;
    struct layout_flexitem flexitems[LAYOUT_FLEXITEMS];
    struct layout_float floats[LAYOUT_FLOATS];
    unsigned int floatcount;
    unsigned int floatbase;
    struct layout_absolute absolutes[LAYOUT_ABSOLUTES];
    unsigned int griddepth;
    struct layout_pin pins[LAYOUT_PINS];
    unsigned int pincount;
    unsigned int absolutecount;
    unsigned short layer[HTML_NODES];
    unsigned short layerroot[HTML_NODES];
    unsigned short layers[LAYOUT_LAYERS];
    short layerkeys[LAYOUT_LAYERS];
    unsigned int layerstart[LAYOUT_LAYERS + 1];
    unsigned short layerfragments[LAYOUT_FRAGMENTS];
    unsigned int layercount;
    int extent;
    int height;
    int viewheight;
    int trailing;
    unsigned int full;

};

unsigned int layout_brokenmode(struct layout *layout, unsigned int node);
void layout_document(struct layout *layout, unsigned int width, unsigned int height);
void layout_scroll(struct layout *layout, int scroll);
unsigned int layout_findnode(struct layout *layout, int x, int y);
unsigned int layout_findlink(struct layout *layout, int x, int y);
int layout_tabletop(struct layout *layout, unsigned int node);
unsigned int layout_findlegend(struct layout *layout, unsigned int node);
