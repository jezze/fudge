#define CSS_PARTS                       65536
#define CSS_SELECTORS                   32768
#define CSS_DECLARATIONS                65536
#define CSS_RULES                       32768
#define CSS_POOLSIZE                    0x200000
#define CSS_CUSTOMS                     16384
#define CSS_LAYERS                      128
#define CSS_GRADIENTS                   64
#define CSS_GRIDS                       128
#define CSS_KEYFRAMES                   512
#define CSS_URLTEXT                     0x10000
#define CSS_BASES                       64
#define CSS_SIZE_AUTO                   0
#define CSS_SIZE_COVER                  1
#define CSS_SIZE_CONTAIN                2
#define CSS_SIZE_LENGTH                 3
#define CSS_REPEAT_X                    1
#define CSS_REPEAT_Y                    2
#define CSS_TRACKS                      12
#define CSS_TRACK_AUTO                  0
#define CSS_TRACK_PX                    1
#define CSS_TRACK_PERCENT               2
#define CSS_TRACK_FR                    3
#define CSS_TRACK_MINCONTENT            4
#define CSS_TRACK_MAXCONTENT            5
#define CSS_MONOSPACE_FACE              1
#define CSS_MONOSPACE_GENERIC           2
#define CSS_REPEAT_NONE                 0
#define CSS_REPEAT_FILL                 1
#define CSS_REPEAT_FIT                  2
#define CSS_GRIDFLOW_COLUMN             1
#define CSS_GRIDFLOW_DENSE              2
#define CSS_GRIDROWSTART                0
#define CSS_GRIDCOLUMNSTART             1
#define CSS_GRIDROWEND                  2
#define CSS_GRIDCOLUMNEND               3
#define CSS_GRIDLINES                   4
#define CSS_STOPS                       6
#define CSS_SPACE_SRGB                  0
#define CSS_SPACE_OKLAB                 1
#define CSS_SPACE_OKLCH                 2
#define CSS_SPACE_OKLCHLONGER           3
#define CSS_SPACE_OKLCHINCREASING       4
#define CSS_SPACE_OKLCHDECREASING       5
#define CSS_ORIGIN_AGENT                0
#define CSS_ORIGIN_AUTHOR               1
#define CSS_UNIT_PX                     0
#define CSS_UNIT_PERCENT                1
#define CSS_UNIT_AUTO                   2
#define CSS_UNIT_NONE                   3
#define CSS_UNIT_FIT                    4
#define CSS_UNIT_MINCONTENT             5
#define CSS_UNIT_STRETCH                6
#define CSS_LIMIT_LOW                   1
#define CSS_LIMIT_HIGH                  2
#define CSS_CORNERS                     4
#define CSS_TOPLEFT                     0
#define CSS_TOPRIGHT                    1
#define CSS_BOTTOMRIGHT                 2
#define CSS_BOTTOMLEFT                  3
#define CSS_DISPLAY_INLINE              0
#define CSS_DISPLAY_BLOCK               1
#define CSS_DISPLAY_LISTITEM            2
#define CSS_DISPLAY_INLINEBLOCK         3
#define CSS_DISPLAY_NONE                4
#define CSS_DISPLAY_TABLE               5
#define CSS_DISPLAY_ROWGROUP            6
#define CSS_DISPLAY_ROW                 7
#define CSS_DISPLAY_CELL                8
#define CSS_DISPLAY_FLEX                9
#define CSS_DISPLAY_GRID                10
#define CSS_ALIGN_LEFT                  0
#define CSS_ALIGN_CENTER                1
#define CSS_ALIGN_RIGHT                 2
#define CSS_ALIGN_WEBKITCENTER          3
#define CSS_ALIGN_JUSTIFY               4
#define CSS_WHITESPACE_NORMAL           0
#define CSS_WHITESPACE_PRE              1
#define CSS_WHITESPACE_NOWRAP           2
#define CSS_WHITESPACE_PREWRAP          3
#define CSS_WHITESPACE_PRELINE          4
#define CSS_LIST_NONE                   0
#define CSS_LIST_DISC                   1
#define CSS_LIST_CIRCLE                 2
#define CSS_LIST_SQUARE                 3
#define CSS_FIT_FILL                    0
#define CSS_FIT_CONTAIN                 1
#define CSS_FIT_COVER                   2
#define CSS_FIT_NONE                    3
#define CSS_FIT_SCALEDOWN               4
#define CSS_LIST_DECIMAL                4
#define CSS_LIST_LOWERALPHA             5
#define CSS_LIST_UPPERALPHA             6
#define CSS_LIST_LOWERROMAN             7
#define CSS_LIST_UPPERROMAN             8
#define CSS_LIST_DECIMALZERO            9
#define CSS_LIST_DISCLOSURECLOSED       10
#define CSS_LIST_DISCLOSUREOPEN         11
#define CSS_DECORATION_UNDERLINE        1
#define CSS_DECORATION_LINETHROUGH      2
#define CSS_DECORATIONSTYLE_SOLID       0
#define CSS_DECORATIONSTYLE_DOTTED      1
#define CSS_DECORATIONSTYLE_DASHED      2
#define CSS_DECORATIONSTYLE_DOUBLE      3
#define CSS_DECORATIONSTYLE_WAVY        4
#define CSS_TRANSFORM_NONE              0
#define CSS_TRANSFORM_UPPERCASE         1
#define CSS_TRANSFORM_LOWERCASE         2
#define CSS_TRANSFORM_CAPITALIZE        3
#define CSS_POSITION_STATIC             0
#define CSS_POSITION_RELATIVE           1
#define CSS_POSITION_ABSOLUTE           2
#define CSS_POSITION_FIXED              3
#define CSS_CLIP_BORDER                 0
#define CSS_CLIP_PADDING                1
#define CSS_CLIP_CONTENT                2
#define CSS_TOP                         0
#define CSS_RIGHT                       1
#define CSS_BOTTOM                      2
#define CSS_LEFT                        3
#define CSS_SIDES                       4
#define CSS_SCHEME_ANY                  0
#define CSS_SCHEME_LIGHT                1
#define CSS_SCHEME_DARK                 2
#define CSS_CURRENTCOLOR                0x00000001
#define CSS_FLEX_START                  0
#define CSS_FLEX_END                    1
#define CSS_FLEX_CENTER                 2
#define CSS_FLEX_STRETCH                3
#define CSS_FLEX_BETWEEN                4
#define CSS_FLEX_AROUND                 5
#define CSS_FLEX_EVENLY                 6
#define CSS_FLEX_AUTO                   7
#define CSS_FLEX_BASELINE               8
#define CSS_FLOAT_NONE                  0
#define CSS_FLOAT_LEFT                  1
#define CSS_FLOAT_RIGHT                 2
#define CSS_CLEAR_LEFT                  1
#define CSS_CLEAR_RIGHT                 2
#define CSS_BREAK_WORDBREAK             1
#define CSS_BREAK_OVERFLOWWRAP          2
#define CSS_BREAK_BREAKWORD             4
#define CSS_VALIGN_BASELINE             0
#define CSS_VALIGN_TOP                  1
#define CSS_VALIGN_MIDDLE               2
#define CSS_VALIGN_BOTTOM               3
#define CSS_PSEUDO_NONE                 0
#define CSS_PSEUDO_BEFORE               1
#define CSS_PSEUDO_AFTER                2
#define CSS_PSEUDO_PLACEHOLDER          3
#define CSS_AXES                        2

struct css_length
{

    int value;
    short offset;
    short low;
    short high;
    unsigned char unit;
    unsigned char limits;

};

struct css_gridline
{

    short value;
    unsigned short span;

};

struct css_layer
{

    unsigned int url;
    unsigned short base;
    unsigned char sizemode;
    unsigned char repeat;
    struct css_length size[CSS_AXES];
    struct css_length position[CSS_AXES];

};

struct css_style
{

    unsigned char display;
    unsigned char align;
    unsigned char whitespace;
    unsigned char liststyle;
    unsigned char listinside;
    unsigned char decoration;
    unsigned char bold;
    unsigned char italic;
    unsigned char hidden;
    unsigned char nopointer;
    unsigned char aspectauto;
    unsigned char appearance;
    unsigned char widgetfallback;
    unsigned char borderbox;
    unsigned char position;
    unsigned char sticky;
    unsigned char column;
    unsigned char transform;
    unsigned char flexbox;
    unsigned char gridbox;
    unsigned char contents;
    unsigned char wrap;
    unsigned char justify;
    unsigned char justifyphysical;
    unsigned char alignitems;
    unsigned char alignself;
    unsigned char justifyitems;
    unsigned char justifyself;
    unsigned char aligncontent;
    unsigned char floating;
    unsigned char clear;
    unsigned char overflow;
    unsigned char monospace;
    unsigned char keyword;
    unsigned char spacing;
    unsigned char collapse;
    unsigned char tablefixed;
    unsigned char clipping;
    unsigned char clipauto;
    unsigned char clippath;
    short clip[CSS_SIDES];
    unsigned char reverse;
    unsigned char stacked;
    unsigned char opacity;
    unsigned char textclip;
    unsigned char backgroundclip;
    unsigned char animationfill;
    unsigned char faded;
    unsigned char ellipsis;
    unsigned char lineclamp;
    unsigned char turned;
    unsigned char outlinewidth;
    unsigned char outlinestyle;
    short outlineoffset;
    short underlineoffset;
    unsigned char underlineoffsetset;
    unsigned int outlinecolor;
    unsigned int textshadow;
    short textshadowx;
    short textshadowy;
    short textshadowblur;
    unsigned char textshadowcurrent;
    unsigned char filtered;
    unsigned char container;
    unsigned short grayscale;
    unsigned short sepia;
    unsigned short invert;
    unsigned short brightness;
    unsigned short contrast;
    unsigned short saturate;
    unsigned short filteropacity;
    unsigned char bgsizemode;
    unsigned char bgrepeat;
    unsigned short bgbase;
    unsigned int bgurl;
    struct css_length bgsize[2];
    struct css_length bgposition[2];
    short matrix[4];
    struct css_length origin[2];
    unsigned char animationinfinite;
    unsigned short animation;
    unsigned char valign;
    unsigned char breaking;
    unsigned char borderstyle[CSS_SIDES];
    unsigned char borderwidth[CSS_SIDES];
    unsigned short fontsize;
    unsigned short lineheight;
    unsigned short lineheightfactor;
    unsigned char lineheightset;
    unsigned short gradient;
    unsigned char gradientlayers;
    unsigned char objectfit;
    unsigned char gradienttop;
    unsigned short grid;
    struct css_gridline gridlines[CSS_GRIDLINES];
    unsigned int gridarea;
    unsigned int aspect;
    struct css_length shift[2];
    unsigned short rowgap;
    unsigned short columngap;
    struct css_length rowgapsize;
    struct css_length columngapsize;
    unsigned short grow;
    unsigned short shrink;
    short order;
    short zindex;
    short valignoffset;
    short letterspacing;
    short wordspacing;
    short shadowx;
    short shadowy;
    short shadowblur;
    short shadowspread;
    unsigned int shadow;
    short insetx;
    short insety;
    short insetspread;
    unsigned int insetshadow;
    unsigned int color;
    unsigned int placeholder;
    unsigned int decorationcolor;
    unsigned int decorationstyle;
    unsigned int fill;
    unsigned int background;
    unsigned int bordercolor[CSS_SIDES];
    struct css_length margin[CSS_SIDES];
    struct css_length padding[CSS_SIDES];
    struct css_length width;
    struct css_length height;
    struct css_length minwidth;
    struct css_length maxwidth;
    struct css_length minheight;
    struct css_length maxheight;
    struct css_length radius[CSS_CORNERS];
    struct css_length basis;
    struct css_length inset[CSS_SIDES];
    struct css_length indent;
    struct css_layer mask;
    struct css_length objectposition[CSS_AXES];
    struct css_length clippathinset[CSS_SIDES];

};

struct css_stop
{

    unsigned int color;
    int position;
    unsigned int pixels;

};

struct css_track
{

    unsigned int minkind;
    unsigned int maxkind;
    int minvalue;
    int maxvalue;

};

struct css_grid
{

    struct css_track columns[CSS_TRACKS];
    struct css_track rows[CSS_TRACKS];
    struct css_track autorow;
    struct css_track autocolumn;
    unsigned int flow;
    unsigned int columncount;
    unsigned int rowcount;
    unsigned int repeat;
    unsigned int areas[CSS_TRACKS][CSS_TRACKS];
    unsigned int areacolumns;
    unsigned int arearows;

};

struct css_gradient
{

    unsigned int radial;
    unsigned int conic;
    unsigned int repeating;
    unsigned int space;
    unsigned int count;
    int angle;
    int x;
    int y;
    int width;
    int height;
    struct css_stop stops[CSS_STOPS];

};

struct css_part
{

    unsigned char type;
    unsigned char combinator;
    unsigned char op;
    unsigned char negate;
    unsigned int name;
    unsigned int value;

};

struct css_selector
{

    unsigned int part;
    unsigned int count;
    unsigned int specificity;
    unsigned int rule;
    unsigned int keytype;
    unsigned int key;
    unsigned int pseudo;

};

struct css_declaration
{

    unsigned short property;
    unsigned char important;
    unsigned char base;
    unsigned int name;
    unsigned int value;

};

struct css_custom
{

    unsigned int name;
    unsigned int value;

};

struct css_rule
{

    unsigned int declaration;
    unsigned int declarations;
    unsigned int origin;
    unsigned int layer;
    unsigned int scheme;
    int minwidth;
    int maxwidth;
    int containermin;
    int containermax;
    unsigned int scope;

};

struct css_keyframes
{

    unsigned int name;
    unsigned int declaration;
    unsigned int declarations;

};

struct css_sheet
{

    struct css_part parts[CSS_PARTS];
    struct css_selector selectors[CSS_SELECTORS];
    struct css_declaration declarations[CSS_DECLARATIONS];
    struct css_rule rules[CSS_RULES];
    struct css_custom customs[CSS_CUSTOMS];
    struct css_gradient gradients[CSS_GRADIENTS];
    unsigned int gradientcount;
    struct css_keyframes keyframes[CSS_KEYFRAMES];
    unsigned int keyframecount;
    unsigned int layers[CSS_LAYERS];
    unsigned int layerparent[CSS_LAYERS];
    unsigned int layerorder[CSS_LAYERS];
    unsigned int layercount;
    char urltext[CSS_URLTEXT];
    unsigned int urltextcount;
    unsigned int bases[CSS_BASES];
    unsigned int basecount;
    unsigned int currentbase;
    struct css_grid grids[CSS_GRIDS];
    unsigned int gridcount;
    unsigned short customstart[HTML_NODES];
    unsigned short customcount[HTML_NODES];
    int containerwidth[HTML_NODES];
    unsigned int containerrules;
    unsigned int currentscope;
    char pool[CSS_POOLSIZE];
    unsigned int customtotal;
    unsigned int partcount;
    unsigned int selectorcount;
    unsigned int declarationcount;
    unsigned int rulecount;
    unsigned int poolcount;
    unsigned int full;

};

struct css_color
{

    unsigned int value;
    unsigned int valid;

};

void css_reset(struct css_sheet *sheet);
struct css_color css_parsecolor(char *text, unsigned int length);
unsigned int css_supports(char *text, unsigned int length);
unsigned int css_serialize(struct css_style *style, char *property, char *out, unsigned int size);
unsigned int css_mixcolors(unsigned int first, unsigned int second, unsigned int weight, unsigned int space);
void css_setbase(struct css_sheet *sheet, char *url);
void css_setscope(struct css_sheet *sheet, unsigned int host);
char *css_backgroundurl(struct css_sheet *sheet, struct css_style *style);
char *css_backgroundbase(struct css_sheet *sheet, struct css_style *style);
char *css_maskurl(struct css_sheet *sheet, struct css_style *style);
char *css_maskbase(struct css_sheet *sheet, struct css_style *style);
char *css_findcustom(struct css_sheet *sheet, struct html_document *document, unsigned int node, char *name, unsigned int length);
unsigned int css_matchmedia(char *media);
unsigned int css_matchviewport(char *media, int width, unsigned int dark);
void css_parse(struct css_sheet *sheet, char *media, char *text, unsigned int count, unsigned int origin);
void css_compute(struct css_sheet *sheet, struct html_document *document, struct css_style *styles, unsigned int width, unsigned int height, unsigned int scheme);
