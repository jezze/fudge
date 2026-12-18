#include <fudge.h>
#include "html.h"
#include "number.h"
#include "css.h"

#define PROPERTIES                      176
#define PROP_DISPLAY                    1
#define PROP_COLOR                      2
#define PROP_BACKGROUND                 3
#define PROP_BACKGROUNDCOLOR            4
#define PROP_FONTSIZE                   5
#define PROP_FONTWEIGHT                 6
#define PROP_FONTSTYLE                  7
#define PROP_FONT                       8
#define PROP_LINEHEIGHT                 9
#define PROP_TEXTALIGN                  10
#define PROP_TEXTDECORATION             11
#define PROP_TEXTDECORATIONLINE         12
#define PROP_WHITESPACE                 13
#define PROP_LISTSTYLE                  14
#define PROP_LISTSTYLETYPE              15
#define PROP_VISIBILITY                 16
#define PROP_MARGIN                     17
#define PROP_MARGINTOP                  18
#define PROP_PADDING                    22
#define PROP_PADDINGTOP                 23
#define PROP_BORDER                     27
#define PROP_BORDERTOP                  28
#define PROP_BORDERWIDTH                32
#define PROP_BORDERSTYLE                33
#define PROP_BORDERCOLOR                34
#define PROP_BORDERTOPWIDTH             35
#define PROP_BORDERTOPSTYLE             39
#define PROP_BORDERTOPCOLOR             43
#define PROP_WIDTH                      47
#define PROP_HEIGHT                     48
#define PROP_MINWIDTH                   49
#define PROP_MAXWIDTH                   50
#define PROP_MINHEIGHT                  51
#define PROP_BOXSIZING                  52
#define PROP_POSITION                   53
#define PROP_FLEXDIRECTION              54
#define PROP_BACKGROUNDIMAGE            55
#define PROP_BORDERRADIUS               56
#define PROP_TEXTTRANSFORM              57
#define PROP_GRIDTEMPLATECOLUMNS        58
#define PROP_GAP                        59
#define PROP_ROWGAP                     60
#define PROP_COLUMNGAP                  61
#define PROP_GRIDGAP                    62
#define PROP_FILL                       63
#define PROP_JUSTIFYCONTENT             64
#define PROP_ALIGNITEMS                 65
#define PROP_ALIGNSELF                  66
#define PROP_FLEXGROW                   67
#define PROP_FLEXSHRINK                 68
#define PROP_FLEXBASIS                  69
#define PROP_FLEX                       70
#define PROP_FLEXWRAP                   71
#define PROP_FLEXFLOW                   72
#define PROP_FLOAT                      73
#define PROP_CLEAR                      74
#define PROP_OVERFLOW                   75
#define PROP_OVERFLOWX                  76
#define PROP_OVERFLOWY                  77
#define PROP_TOP                        78
#define PROP_OPACITY                    82
#define PROP_MAXHEIGHT                  83
#define PROP_FONTFAMILY                 84
#define PROP_BORDERSPACING              85
#define PROP_BORDERCOLLAPSE             86
#define PROP_ORDER                      87
#define PROP_ZINDEX                     88
#define PROP_CONTENT                    89
#define PROP_BOXSHADOW                  90
#define PROP_BACKGROUNDCLIP             91
#define PROP_WEBKITBACKGROUNDCLIP       92
#define PROP_VERTICALALIGN              93
#define PROP_LETTERSPACING              94
#define PROP_TOPLEFTRADIUS              95
#define PROP_TOPRIGHTRADIUS             96
#define PROP_BOTTOMRIGHTRADIUS          97
#define PROP_BOTTOMLEFTRADIUS           98
#define PROP_INSET                      99
#define PROP_MARGININLINE               100
#define PROP_MARGINBLOCK                101
#define PROP_PADDINGINLINE              102
#define PROP_PADDINGBLOCK               103
#define PROP_INSETINLINE                104
#define PROP_INSETBLOCK                 105
#define PROP_BORDERINLINE               106
#define PROP_BORDERBLOCK                107
#define PROP_GRIDTEMPLATEROWS           108
#define PROP_GRIDTEMPLATEAREAS          109
#define PROP_GRIDAUTOROWS               110
#define PROP_GRIDCOLUMN                 111
#define PROP_GRIDROW                    112
#define PROP_GRIDCOLUMNSTART            113
#define PROP_GRIDCOLUMNEND              114
#define PROP_GRIDROWSTART               115
#define PROP_GRIDROWEND                 116
#define PROP_GRIDAREA                   117
#define PROP_WORDBREAK                  118
#define PROP_OVERFLOWWRAP               119
#define PROP_WORDWRAP                   120
#define PROP_ASPECTRATIO                121
#define PROP_TRANSFORM                  122
#define PROP_JUSTIFYITEMS               123
#define PROP_JUSTIFYSELF                124
#define PROP_ALIGNCONTENT               125
#define PROP_PLACEITEMS                 126
#define PROP_PLACECONTENT               127
#define PROP_PLACESELF                  128
#define PROP_GRIDAUTOFLOW               129
#define PROP_GRIDAUTOCOLUMNS            130
#define PROP_GRIDTEMPLATE               131
#define PROP_TEXTINDENT                 132
#define PROP_ANIMATION                  133
#define PROP_ANIMATIONNAME              134
#define PROP_ANIMATIONFILLMODE          135
#define PROP_ANIMATIONITERATIONCOUNT    136
#define PROP_TEXTOVERFLOW               137
#define PROP_WEBKITLINECLAMP            138
#define PROP_LINECLAMP                  139
#define PROP_BACKGROUNDSIZE             140
#define PROP_BACKGROUNDPOSITION         141
#define PROP_BACKGROUNDREPEAT           142
#define PROP_TRANSFORMORIGIN            143
#define PROP_OUTLINE                    144
#define PROP_OUTLINEWIDTH               145
#define PROP_OUTLINESTYLE               146
#define PROP_OUTLINECOLOR               147
#define PROP_OUTLINEOFFSET              148
#define PROP_TEXTSHADOW                 149
#define PROP_FILTER                     150
#define PROP_CONTAINER                  151
#define PROP_CONTAINERTYPE              152
#define PROP_TABLELAYOUT                153
#define PROP_CLIP                       154
#define PROP_WORDSPACING                155
#define PROP_COUNTERRESET               156
#define PROP_COUNTERINCREMENT           157
#define PROP_COUNTERSET                 158
#define PROP_OBJECTFIT                  159
#define PROP_POINTEREVENTS              160
#define PROP_TEXTDECORATIONCOLOR        161
#define PROP_TEXTUNDERLINEOFFSET        162
#define PROP_LISTSTYLEPOSITION          163
#define PROP_BACKGROUNDPOSITIONX        164
#define PROP_BACKGROUNDPOSITIONY        165
#define PROP_MASK                       166
#define PROP_MASKIMAGE                  167
#define PROP_MASKSIZE                   168
#define PROP_MASKPOSITION               169
#define PROP_MASKREPEAT                 170
#define PROP_APPEARANCE                 171
#define PROP_GRID                       172
#define PROP_OBJECTPOSITION             173
#define PROP_TEXTDECORATIONSTYLE        174
#define PROP_CLIPPATH                   175
#define COLORARGS                       4
#define INTERPOLATIONSPANS              8
#define ALIASES                         53
#define PROP_CUSTOM                     255
#define LAYERNAME                       128
#define POOL_EXACT                      0
#define POOL_LOWER                      1
#define POOL_RAW                        2
#define POOL_URL                        3
#define PART_TAG                        1
#define PART_UNIVERSAL                  2
#define PART_ID                         3
#define PART_CLASS                      4
#define PART_ATTRIBUTE                  5
#define PART_FIRSTCHILD                 6
#define PART_LASTCHILD                  7
#define PART_LINK                       8
#define PART_ROOT                       9
#define PART_NEVER                      10
#define PART_NTHCHILD                   11
#define PART_CHECKED                    12
#define PART_DISABLED                   13
#define PART_EMPTY                      14
#define PART_FIRSTOFTYPE                15
#define PART_LASTOFTYPE                 16
#define PART_IS                         17
#define PART_ALTERNATIVE                18
#define PART_HAS                        19
#define PART_NTHOFTYPE                  20
#define PART_HOST                       21
#define PART_NTHLASTCHILD               22
#define PART_NTHLASTOFTYPE              23
#define PART_ONLYCHILD                  24
#define PART_ONLYOFTYPE                 25
#define PART_PLACEHOLDERSHOWN           26
#define PART_VALID                      27
#define PART_INVALID                    28
#define PART_REQUIRED                   29
#define PART_OPTIONAL                   30
#define HAS_DESCENDANT                  0
#define HAS_CHILD                       1
#define HAS_NEXT                        2
#define HAS_LATER                       3
#define COMBINATOR_NONE                 0
#define COMBINATOR_FIRST                1
#define COMBINATOR_DESCENDANT           2
#define COMBINATOR_CHILD                3
#define COMBINATOR_ADJACENT             4
#define COMBINATOR_SIBLING              5
#define OP_EXISTS                       0
#define OP_EQUAL                        1
#define OP_INCLUDES                     2
#define OP_DASH                         3
#define OP_PREFIX                       4
#define OP_SUFFIX                       5
#define OP_SUBSTRING                    6
#define KEY_NONE                        0
#define KEY_TAG                         1
#define KEY_ID                          2
#define KEY_CLASS                       3
#define MATCHES                         128
#define COLORS                          148
#define NOLIMIT                         0x7FFFFFFF
#define VALUESIZE                       64
#define TEMPLATESIZE                    512
#define NESTSIZE                        512
#define NESTDEPTH                       4
#define FONTTOKENS                      8
#define FONTSIZES                       8
#define NAMESIZE                        64
#define EXPANDSIZE                      512
#define EXPANDDEPTH                     4
#define PHASE_CUSTOM                    0
#define PHASE_FONT                      1
#define PHASE_OTHER                     2
#define PHASES                          3
#define GRADIENTARGS                    8
#define CONTENTSIZE                     128
#define QUOTEMARKS                      8
#define QUOTEOPEN                       1
#define QUOTECLOSE                      2
#define QUOTESKIPOPEN                   3
#define QUOTESKIPCLOSE                  4
#define COUNTERS                        64
#define COUNTERNAME                     32
#define COUNTERTEXT                     128
#define ROMANSYMBOLS                    13
#define ALPHADIGITS                     16

struct parser
{

    struct css_sheet *sheet;
    char *text;
    unsigned int offset;
    unsigned int origin;
    unsigned int scheme;
    int minwidth;
    int maxwidth;
    int containermin;
    int containermax;
    unsigned int layer;
    unsigned int layername;

};

struct selectorparser
{

    struct css_sheet *sheet;
    char *text;
    unsigned int specificity;
    unsigned int pseudo;

};

struct span
{

    unsigned int start;
    unsigned int length;

};

struct number
{

    int milli;
    unsigned int length;

};

struct lengthvalue
{

    struct css_length length;
    unsigned int valid;

};

struct quantity
{

    int milli;
    int percent;
    unsigned int length;
    int low;
    int high;
    unsigned int limits;

};

struct channel
{

    int milli;
    unsigned int length;
    unsigned int percent;

};

struct evaluator
{

    struct context *context;
    char *text;
    unsigned int offset;
    unsigned int count;
    unsigned int fontsize;
    unsigned int valid;
    unsigned int depth;

};

struct colorvalue
{

    unsigned int value;
    unsigned int valid;

};

struct colorargs
{

    double values[COLORARGS];
    unsigned int percent[COLORARGS];
    unsigned int count;
    unsigned int color;

};

struct oklab
{

    double l;
    double a;
    double b;
    double alpha;

};

struct matcher
{

    struct css_sheet *sheet;
    struct html_document *document;
    unsigned int scope;

};

struct content
{

    char text[CONTENTSIZE];
    unsigned int length;
    unsigned int valid;
    char raw[CONTENTSIZE];
    unsigned int counted;
    unsigned int quoteoffsets[QUOTEMARKS];
    unsigned char quotetypes[QUOTEMARKS];
    unsigned int quotecount;

};

struct counter
{

    char name[COUNTERNAME];
    int value;
    unsigned int owner;

};

struct context
{

    struct css_sheet *sheet;
    struct html_document *document;
    unsigned int node;
    struct css_style *style;
    struct css_style *parent;
    struct css_style *container;
    struct content *content;
    unsigned int rootsize;
    unsigned int width;
    unsigned int height;
    int containerwidth;
    unsigned int scheme;
    unsigned int base;
    char counterreset[COUNTERTEXT];
    char counterincrement[COUNTERTEXT];
    char counterset[COUNTERTEXT];

};

struct expansion
{

    char text[EXPANDSIZE];
    unsigned int length;
    unsigned int valid;

};

struct match
{

    unsigned int origin;
    unsigned int inner;
    unsigned int layer;
    unsigned int specificity;
    unsigned int rule;

};

struct namedcolor
{

    char *name;
    unsigned int value;

};

static char *properties[PROPERTIES] = {
    "", "display", "color", "background", "background-color", "font-size", "font-weight", "font-style", "font", "line-height",
    "text-align", "text-decoration", "text-decoration-line", "white-space", "list-style", "list-style-type", "visibility", "margin", "margin-top", "margin-right",
    "margin-bottom", "margin-left", "padding", "padding-top", "padding-right", "padding-bottom", "padding-left", "border", "border-top", "border-right",
    "border-bottom", "border-left", "border-width", "border-style", "border-color", "border-top-width", "border-right-width", "border-bottom-width", "border-left-width", "border-top-style",
    "border-right-style", "border-bottom-style", "border-left-style", "border-top-color", "border-right-color", "border-bottom-color", "border-left-color", "width", "height", "min-width",
    "max-width", "min-height", "box-sizing", "position", "flex-direction",
    "background-image", "border-radius", "text-transform", "grid-template-columns", "gap",
    "row-gap", "column-gap", "grid-gap", "fill",
    "justify-content", "align-items", "align-self", "flex-grow", "flex-shrink", "flex-basis", "flex", "flex-wrap", "flex-flow",
    "float", "clear", "overflow", "overflow-x", "overflow-y",
    "top", "right", "bottom", "left", "opacity", "max-height", "font-family", "border-spacing", "border-collapse", "order", "z-index", "content", "box-shadow", "background-clip", "-webkit-background-clip", "vertical-align", "letter-spacing", "border-top-left-radius", "border-top-right-radius", "border-bottom-right-radius", "border-bottom-left-radius",
    "inset", "margin-inline", "margin-block", "padding-inline", "padding-block", "inset-inline", "inset-block", "border-inline", "border-block",
    "grid-template-rows", "grid-template-areas", "grid-auto-rows", "grid-column", "grid-row", "grid-column-start", "grid-column-end", "grid-row-start", "grid-row-end", "grid-area", "word-break", "overflow-wrap", "word-wrap", "aspect-ratio", "transform",
    "justify-items", "justify-self", "align-content", "place-items", "place-content", "place-self", "grid-auto-flow", "grid-auto-columns", "grid-template", "text-indent",
    "animation", "animation-name", "animation-fill-mode", "animation-iteration-count", "text-overflow", "-webkit-line-clamp", "line-clamp",
    "background-size", "background-position", "background-repeat", "transform-origin",
    "outline", "outline-width", "outline-style", "outline-color", "outline-offset", "text-shadow", "filter",
    "container", "container-type", "table-layout", "clip", "word-spacing", "counter-reset", "counter-increment", "counter-set", "object-fit", "pointer-events", "text-decoration-color", "text-underline-offset", "list-style-position", "background-position-x", "background-position-y", "mask", "mask-image", "mask-size", "mask-position", "mask-repeat", "appearance", "grid", "object-position", "text-decoration-style", "clip-path"
};
static char *aliases[ALIASES][2] = {
    {"margin-inline-start", "margin-left"}, {"margin-inline-end", "margin-right"}, {"margin-block-start", "margin-top"}, {"margin-block-end", "margin-bottom"},
    {"padding-inline-start", "padding-left"}, {"padding-inline-end", "padding-right"}, {"padding-block-start", "padding-top"}, {"padding-block-end", "padding-bottom"},
    {"inset-inline-start", "left"}, {"inset-inline-end", "right"}, {"inset-block-start", "top"}, {"inset-block-end", "bottom"},
    {"border-inline-start", "border-left"}, {"border-inline-end", "border-right"}, {"border-block-start", "border-top"}, {"border-block-end", "border-bottom"},
    {"border-block-start-color", "border-top-color"}, {"border-block-start-style", "border-top-style"}, {"border-block-start-width", "border-top-width"},
    {"border-block-end-color", "border-bottom-color"}, {"border-block-end-style", "border-bottom-style"}, {"border-block-end-width", "border-bottom-width"},
    {"border-inline-start-color", "border-left-color"}, {"border-inline-start-style", "border-left-style"}, {"border-inline-end-color", "border-right-color"}, {"border-inline-end-style", "border-right-style"},
    {"border-inline-start-width", "border-left-width"}, {"border-inline-end-width", "border-right-width"},
    {"border-start-start-radius", "border-top-left-radius"}, {"border-start-end-radius", "border-top-right-radius"}, {"border-end-start-radius", "border-bottom-left-radius"}, {"border-end-end-radius", "border-bottom-right-radius"},
    {"inline-size", "width"}, {"block-size", "height"}, {"min-inline-size", "min-width"}, {"max-inline-size", "max-width"}, {"min-block-size", "min-height"}, {"max-block-size", "max-height"},
    {"grid-row-gap", "row-gap"}, {"grid-column-gap", "column-gap"},
    {"-webkit-box-sizing", "box-sizing"}, {"-moz-box-sizing", "box-sizing"}, {"-webkit-box-shadow", "box-shadow"}, {"-webkit-border-radius", "border-radius"}, {"-webkit-transform", "transform"}, {"-o-object-fit", "object-fit"},
    {"-webkit-mask", "mask"}, {"-webkit-mask-image", "mask-image"}, {"-webkit-mask-size", "mask-size"}, {"-webkit-mask-position", "mask-position"}, {"-webkit-mask-repeat", "mask-repeat"},
    {"-webkit-appearance", "appearance"}, {"-moz-appearance", "appearance"}
};
static struct counter counters[COUNTERS];
static char *sidenames[CSS_SIDES] = {"top", "right", "bottom", "left"};
static char *logicalsides[CSS_SIDES] = {"block-start", "inline-end", "block-end", "inline-start"};
static char *cornernames[CSS_CORNERS] = {"top-left", "top-right", "bottom-right", "bottom-left"};
static char *logicalcorners[CSS_CORNERS] = {"start-start", "start-end", "end-end", "end-start"};
static unsigned int countercount;
static unsigned int quotedepth;
static struct namedcolor colors[COLORS] = {
    {"aliceblue", 0xF0F8FF}, {"antiquewhite", 0xFAEBD7}, {"aqua", 0x00FFFF}, {"aquamarine", 0x7FFFD4}, {"azure", 0xF0FFFF}, {"beige", 0xF5F5DC},
    {"bisque", 0xFFE4C4}, {"black", 0x000000}, {"blanchedalmond", 0xFFEBCD}, {"blue", 0x0000FF}, {"blueviolet", 0x8A2BE2}, {"brown", 0xA52A2A},
    {"burlywood", 0xDEB887}, {"cadetblue", 0x5F9EA0}, {"chartreuse", 0x7FFF00}, {"chocolate", 0xD2691E}, {"coral", 0xFF7F50}, {"cornflowerblue", 0x6495ED},
    {"cornsilk", 0xFFF8DC}, {"crimson", 0xDC143C}, {"cyan", 0x00FFFF}, {"darkblue", 0x00008B}, {"darkcyan", 0x008B8B}, {"darkgoldenrod", 0xB8860B},
    {"darkgray", 0xA9A9A9}, {"darkgreen", 0x006400}, {"darkgrey", 0xA9A9A9}, {"darkkhaki", 0xBDB76B}, {"darkmagenta", 0x8B008B}, {"darkolivegreen", 0x556B2F},
    {"darkorange", 0xFF8C00}, {"darkorchid", 0x9932CC}, {"darkred", 0x8B0000}, {"darksalmon", 0xE9967A}, {"darkseagreen", 0x8FBC8F}, {"darkslateblue", 0x483D8B},
    {"darkslategray", 0x2F4F4F}, {"darkslategrey", 0x2F4F4F}, {"darkturquoise", 0x00CED1}, {"darkviolet", 0x9400D3}, {"deeppink", 0xFF1493}, {"deepskyblue", 0x00BFFF},
    {"dimgray", 0x696969}, {"dimgrey", 0x696969}, {"dodgerblue", 0x1E90FF}, {"firebrick", 0xB22222}, {"floralwhite", 0xFFFAF0}, {"forestgreen", 0x228B22},
    {"fuchsia", 0xFF00FF}, {"gainsboro", 0xDCDCDC}, {"ghostwhite", 0xF8F8FF}, {"gold", 0xFFD700}, {"goldenrod", 0xDAA520}, {"gray", 0x808080},
    {"green", 0x008000}, {"greenyellow", 0xADFF2F}, {"grey", 0x808080}, {"honeydew", 0xF0FFF0}, {"hotpink", 0xFF69B4}, {"indianred", 0xCD5C5C},
    {"indigo", 0x4B0082}, {"ivory", 0xFFFFF0}, {"khaki", 0xF0E68C}, {"lavender", 0xE6E6FA}, {"lavenderblush", 0xFFF0F5}, {"lawngreen", 0x7CFC00},
    {"lemonchiffon", 0xFFFACD}, {"lightblue", 0xADD8E6}, {"lightcoral", 0xF08080}, {"lightcyan", 0xE0FFFF}, {"lightgoldenrodyellow", 0xFAFAD2}, {"lightgray", 0xD3D3D3},
    {"lightgreen", 0x90EE90}, {"lightgrey", 0xD3D3D3}, {"lightpink", 0xFFB6C1}, {"lightsalmon", 0xFFA07A}, {"lightseagreen", 0x20B2AA}, {"lightskyblue", 0x87CEFA},
    {"lightslategray", 0x778899}, {"lightslategrey", 0x778899}, {"lightsteelblue", 0xB0C4DE}, {"lightyellow", 0xFFFFE0}, {"lime", 0x00FF00}, {"limegreen", 0x32CD32},
    {"linen", 0xFAF0E6}, {"magenta", 0xFF00FF}, {"maroon", 0x800000}, {"mediumaquamarine", 0x66CDAA}, {"mediumblue", 0x0000CD}, {"mediumorchid", 0xBA55D3},
    {"mediumpurple", 0x9370DB}, {"mediumseagreen", 0x3CB371}, {"mediumslateblue", 0x7B68EE}, {"mediumspringgreen", 0x00FA9A}, {"mediumturquoise", 0x48D1CC}, {"mediumvioletred", 0xC71585},
    {"midnightblue", 0x191970}, {"mintcream", 0xF5FFFA}, {"mistyrose", 0xFFE4E1}, {"moccasin", 0xFFE4B5}, {"navajowhite", 0xFFDEAD}, {"navy", 0x000080},
    {"oldlace", 0xFDF5E6}, {"olive", 0x808000}, {"olivedrab", 0x6B8E23}, {"orange", 0xFFA500}, {"orangered", 0xFF4500}, {"orchid", 0xDA70D6},
    {"palegoldenrod", 0xEEE8AA}, {"palegreen", 0x98FB98}, {"paleturquoise", 0xAFEEEE}, {"palevioletred", 0xDB7093}, {"papayawhip", 0xFFEFD5}, {"peachpuff", 0xFFDAB9},
    {"peru", 0xCD853F}, {"pink", 0xFFC0CB}, {"plum", 0xDDA0DD}, {"powderblue", 0xB0E0E6}, {"purple", 0x800080}, {"rebeccapurple", 0x663399},
    {"red", 0xFF0000}, {"rosybrown", 0xBC8F8F}, {"royalblue", 0x4169E1}, {"saddlebrown", 0x8B4513}, {"salmon", 0xFA8072}, {"sandybrown", 0xF4A460},
    {"seagreen", 0x2E8B57}, {"seashell", 0xFFF5EE}, {"sienna", 0xA0522D}, {"silver", 0xC0C0C0}, {"skyblue", 0x87CEEB}, {"slateblue", 0x6A5ACD},
    {"slategray", 0x708090}, {"slategrey", 0x708090}, {"snow", 0xFFFAFA}, {"springgreen", 0x00FF7F}, {"steelblue", 0x4682B4}, {"tan", 0xD2B48C},
    {"teal", 0x008080}, {"thistle", 0xD8BFD8}, {"tomato", 0xFF6347}, {"turquoise", 0x40E0D0}, {"violet", 0xEE82EE}, {"wheat", 0xF5DEB3},
    {"white", 0xFFFFFF}, {"whitesmoke", 0xF5F5F5}, {"yellow", 0xFFFF00}, {"yellowgreen", 0x9ACD32}
};
static char *agent =
    "html,address,blockquote,body,center,dd,details,dialog,div,dl,dt,fieldset,figcaption,figure,footer,form,h1,h2,h3,h4,h5,h6,header,hgroup,hr,legend,main,menu,nav,ol,p,pre,search,section,summary,ul,article,aside,caption,listing,plaintext,xmp,optgroup{display:block}"
    "head,script,style,title,meta,link,base,template,option,datalist,param,area,map,noscript,[hidden],input[type=hidden]{display:none}"
    "slot{display:contents}"
    "details:not([open])>:not(summary){display:none}"
    "summary{display:list-item;list-style:disclosure-closed inside}"
    "details[open]>summary{list-style-type:disclosure-open}"
    "dialog:not([open]){display:none}"
    "q::before{content:open-quote}q::after{content:close-quote}"
    "abbr[title],acronym[title]{text-decoration:underline dotted}"
    "dialog{position:absolute;left:0;right:0;width:fit-content;height:fit-content;margin:auto;border:solid;padding:1em;background-color:#fff;color:#000}"
    "li{display:list-item}"
    "table{display:table;border-spacing:2px}"
    "tr{display:table-row}"
    "thead,tbody,tfoot{display:table-row-group}"
    "thead,tbody,tfoot,tr{vertical-align:middle}"
    "td,th{display:table-cell;padding:1px;vertical-align:inherit}"
    "th{font-weight:bold;text-align:center}"
    "caption{text-align:center}"
    "body{margin:8px}"
    "h1{font-size:2em;margin:.67em 0;font-weight:bold}"
    "h2{font-size:1.5em;margin:.83em 0;font-weight:bold}"
    "h3{font-size:1.17em;margin:1em 0;font-weight:bold}"
    "h4{margin:1.33em 0;font-weight:bold}"
    "h5{font-size:.83em;margin:1.67em 0;font-weight:bold}"
    "h6{font-size:.67em;margin:2.33em 0;font-weight:bold}"
    "p,dl,figure,pre,listing,xmp,plaintext,menu,fieldset{margin:1em 0}"
    "blockquote,figure{margin:1em 40px}"
    "ul,ol,menu{margin:1em 0;padding-left:40px}"
    "ul{list-style-type:disc}"
    "ol{list-style-type:decimal}"
    "ul ul,ol ul{list-style-type:circle;margin:0}"
    "ol ol,ul ol{margin:0}"
    "dd{margin-left:40px}"
    "pre,listing,xmp,plaintext,textarea{white-space:pre}"
    "iframe{border:2px inset}"
    "pre,code,kbd,samp,tt,listing,xmp,plaintext,textarea{font-family:monospace}"
    "b,strong{font-weight:bold}"
    "i,em,cite,var,dfn,address{font-style:italic}"
    "u,ins{text-decoration:underline}"
    "s,strike,del{text-decoration:line-through}"
    "a:link{color:#0000ee;text-decoration:underline}"
    "center{text-align:-webkit-center}"
    "small,sub,sup{font-size:smaller}"
    "sub{vertical-align:sub}"
    "sup{vertical-align:super}"
    "big{font-size:larger}"
    "mark{background-color:yellow}"
    "hr{border:1px inset gray;margin:.5em 0}"
    "fieldset{border:2px groove #c0c0c0;padding:.35em .75em .625em;margin:0 2px}"
    "fieldset>legend{width:fit-content;padding:0 2px}"
    "button,input,select,textarea{font-size:13.333px}"
    "button,select,input[type=submit],input[type=button],input[type=reset]{box-sizing:border-box}"
    "button{display:inline-block;padding:1px 6px;border:2px outset #c0c0c0;background-color:#e0e0e0;color:#000}"
    "input,select,textarea{display:inline-block;border:2px inset #c0c0c0;padding:1px 2px;background-color:#fff;color:#000}"
    "select{border:1px solid #767676;padding:0}"
    "input[type=submit],input[type=button],input[type=reset]{padding:1px 6px;border:2px outset #c0c0c0;background-color:#e0e0e0}"
    "input[type=checkbox],input[type=radio]{padding:0;border:0;margin:3px 3px 3px 4px}"
    "input[type=radio]{margin:3px 3px 0 5px}"
    "textarea{border:1px solid #767676;padding:2px}"
    "progress{display:inline-block;width:10em;height:1em;vertical-align:-.2em}"
    "meter{display:inline-block;width:5em;height:1em;vertical-align:-.2em}"
    "input[type=range]{width:129px;padding:0;border:0;margin:2px;background-color:transparent}"
    "input[type=color]{width:50px;height:27px;padding:1px 2px;border:1px solid #767676;background-color:#efefef;box-sizing:border-box}"
    "::placeholder{color:#757575}"
    "ol[type=\"a\"]{list-style-type:lower-alpha}ol[type=\"A\"]{list-style-type:upper-alpha}ol[type=\"i\"]{list-style-type:lower-roman}ol[type=\"I\"]{list-style-type:upper-roman}ol[type=\"1\"]{list-style-type:decimal}"
    "img{display:inline-block}"
    "nobr{white-space:nowrap}";

static unsigned int isspace(char c)
{

    return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f';

}

static char lower(char c)
{

    return (c >= 'A' && c <= 'Z') ? c + 32 : c;

}

static unsigned int isidentchar(char c)
{

    return cstring_isalpha(c) || cstring_isdigit(c) || c == '-' || c == '_' || (unsigned char)c >= 0x80 || c == '\\';

}

static unsigned int matchword(char *text, unsigned int length, char *word)
{

    return cstring_length(word) == length && buffer_match(text, word, length);

}

static unsigned int getmonospace(char *value, unsigned int length)
{

    unsigned int start = length;
    unsigned int end = length;

    while (start && value[start - 1] != ',')
        start--;

    while (start < end && isspace(value[start]))
        start++;

    while (end > start && isspace(value[end - 1]))
        end--;

    if (!matchword(value + start, end - start, "monospace"))
        return 0;

    return (start) ? CSS_MONOSPACE_FACE : CSS_MONOSPACE_GENERIC;

}

static unsigned int skipcomment(char *text, unsigned int offset, unsigned int end)
{

    if (offset + 1 < end && text[offset] == '/' && text[offset + 1] == '*')
    {

        offset += 2;

        while (offset + 1 < end && !(text[offset] == '*' && text[offset + 1] == '/'))
            offset++;

        return (offset + 2 <= end) ? offset + 2 : end;

    }

    return offset;

}

static unsigned int skipspace(char *text, unsigned int offset, unsigned int end)
{

    while (offset < end)
    {

        unsigned int next = skipcomment(text, offset, end);

        if (next != offset)
            offset = next;
        else if (isspace(text[offset]))
            offset++;
        else
            break;

    }

    return offset;

}

static unsigned int skipstring(char *text, unsigned int offset, unsigned int end)
{

    char quote = text[offset++];

    while (offset < end && text[offset] != quote)
    {

        if (text[offset] == '\\')
            offset++;

        offset++;

    }

    return (offset < end) ? offset + 1 : end;

}

static unsigned int findclose(char *text, unsigned int offset, unsigned int end)
{

    unsigned int depth = 0;

    while (offset < end)
    {

        unsigned int next = skipcomment(text, offset, end);
        char c = text[offset];

        if (next != offset)
        {

            offset = next;

            continue;

        }

        if (c == '"' || c == '\'')
        {

            offset = skipstring(text, offset, end);

            continue;

        }

        if (c == '{' || c == '(' || c == '[')
            depth++;

        if (c == '}' || c == ')' || c == ']')
        {

            if (depth <= 1)
                return offset;

            depth--;

        }

        offset++;

    }

    return end;

}

static unsigned int findstop(char *text, unsigned int offset, unsigned int end, char *stops)
{

    while (offset < end)
    {

        unsigned int next = skipcomment(text, offset, end);
        char c = text[offset];

        if (next != offset)
            offset = next;
        else if (buffer_findbyte(stops, cstring_length(stops), c) < cstring_length(stops))
            return offset;
        else if (c == '"' || c == '\'')
            offset = skipstring(text, offset, end);
        else if (c == '(' || c == '[' || c == '{')
            offset = findclose(text, offset, end) + 1;
        else
            offset++;

    }

    return end;

}

static unsigned int pooladd(struct css_sheet *sheet, char *text, unsigned int length, unsigned int mode)
{

    unsigned int offset = sheet->poolcount;
    unsigned int space = 0;
    unsigned int rawfrom = 0;
    unsigned int i = 0;

    while (i < length)
    {

        unsigned int next = (rawfrom) ? i : skipcomment(text, i, length);
        char c;

        if (next != i)
        {

            i = next;

            continue;

        }

        if (mode == POOL_URL && !rawfrom && i + 4 <= length && lower(text[i]) == 'u' && lower(text[i + 1]) == 'r' && lower(text[i + 2]) == 'l' && text[i + 3] == '(')
            rawfrom = i + 4;

        if (rawfrom && i >= rawfrom && text[i] == ')')
            rawfrom = 0;

        c = (rawfrom && i >= rawfrom) ? text[i] : (mode == POOL_LOWER || mode == POOL_URL) ? lower(text[i]) : text[i];

        if (c == '\\' && i + 1 < length && mode != POOL_RAW)
            c = text[++i];

        i++;

        if (mode != POOL_EXACT && isspace(c))
        {

            space = 1;

            continue;

        }

        if (sheet->poolcount + 3 > CSS_POOLSIZE)
        {

            sheet->full = 1;

            return 0;

        }

        if (space && sheet->poolcount > offset)
            sheet->pool[sheet->poolcount++] = ' ';

        space = 0;
        sheet->pool[sheet->poolcount++] = c;

    }

    if (sheet->poolcount + 1 > CSS_POOLSIZE)
    {

        sheet->full = 1;

        return 0;

    }

    sheet->pool[sheet->poolcount++] = '\0';

    return offset;

}

static char *poolstring(struct css_sheet *sheet, unsigned int offset)
{

    return sheet->pool + offset;

}

static unsigned int findproperty(char *text, unsigned int length)
{

    unsigned int i;

    for (i = 1; i < PROPERTIES; i++)
    {

        if (matchword(text, length, properties[i]))
            return i;

    }

    for (i = 0; i < ALIASES; i++)
    {

        if (matchword(text, length, aliases[i][0]))
            return findproperty(aliases[i][1], cstring_length(aliases[i][1]));

    }

    return 0;

}

static unsigned int contains(char *text, unsigned int length, char *word)
{

    unsigned int wlength = cstring_length(word);
    unsigned int i;

    for (i = 0; i + wlength <= length; i++)
    {

        if (buffer_match(text + i, word, wlength))
            return 1;

    }

    return 0;

}

static void parsedeclaration(struct css_sheet *sheet, char *text, unsigned int start, unsigned int end)
{

    unsigned int colon = findstop(text, start, end, ":{");
    char name[NAMESIZE];
    unsigned int namelength = 0;
    unsigned int property;
    unsigned int important = 0;
    unsigned int i;

    if (colon >= end || text[colon] != ':')
        return;

    start = skipspace(text, start, colon);

    for (i = start; i < colon && !isspace(text[i]) && namelength < NAMESIZE - 1; i++)
        name[namelength++] = lower(text[i]);

    property = (namelength > 2 && name[0] == '-' && name[1] == '-') ? PROP_CUSTOM : findproperty(name, namelength);

    if (!property)
        return;

    start = skipspace(text, colon + 1, end);

    while (end > start && isspace(text[end - 1]))
        end--;

    for (i = end; i > start; i--)
    {

        if (text[i - 1] == '!')
        {

            if (contains(text + i, end - i, "important") || contains(text + i, end - i, "IMPORTANT"))
            {

                important = 1;
                end = i - 1;

                while (end > start && isspace(text[end - 1]))
                    end--;

            }

            break;

        }

    }

    if ((end <= start && property != PROP_CUSTOM) || findstop(text, start, end, "{") < end)
        return;

    if (sheet->declarationcount >= CSS_DECLARATIONS)
    {

        sheet->full = 1;

        return;

    }

    sheet->declarations[sheet->declarationcount].property = property;
    sheet->declarations[sheet->declarationcount].important = important;
    sheet->declarations[sheet->declarationcount].name = (property == PROP_CUSTOM) ? pooladd(sheet, name, namelength, POOL_LOWER) : 0;
    sheet->declarations[sheet->declarationcount].value = pooladd(sheet, text + start, (end > start) ? end - start : 0, (property == PROP_CONTENT || property == PROP_CUSTOM) ? POOL_RAW : (property == PROP_BACKGROUND || property == PROP_BACKGROUNDIMAGE || property == PROP_MASK || property == PROP_MASKIMAGE) ? POOL_URL : POOL_LOWER);
    sheet->declarations[sheet->declarationcount].base = sheet->currentbase;

    if (sheet->declarations[sheet->declarationcount].value && (property != PROP_CUSTOM || sheet->declarations[sheet->declarationcount].name))
        sheet->declarationcount++;

}

static void parsedeclarations(struct css_sheet *sheet, char *text, unsigned int start, unsigned int end)
{

    while (start < end)
    {

        unsigned int stop = findstop(text, start, end, ";");

        parsedeclaration(sheet, text, start, stop);

        start = stop + 1;

    }

}

static unsigned int readident(char *text, unsigned int offset, unsigned int end)
{

    while (offset < end && isidentchar(text[offset]))
    {

        if (text[offset] == '\\' && offset + 1 < end)
            offset++;

        offset++;

    }

    return offset;

}

static struct css_part *addpart(struct css_sheet *sheet, unsigned int type, unsigned int combinator)
{

    struct css_part *part;

    if (sheet->partcount >= CSS_PARTS)
    {

        sheet->full = 1;

        return 0;

    }

    part = &sheet->parts[sheet->partcount++];

    buffer_clear(part, sizeof (struct css_part));

    part->type = type;
    part->combinator = combinator;

    return part;

}

static unsigned int parsenth(char *text, unsigned int start, unsigned int end, struct css_part *part)
{

    int a = 0;
    int b = 0;
    int sign = 1;
    unsigned int digits = 0;
    int value = 0;

    start = skipspace(text, start, end);

    while (end > start && isspace(text[end - 1]))
        end--;

    if (matchword(text + start, end - start, "odd"))
    {

        part->name = 2;
        part->value = 1;

        return 1;

    }

    if (matchword(text + start, end - start, "even"))
    {

        part->name = 2;
        part->value = 0;

        return 1;

    }

    if (start < end && (text[start] == '-' || text[start] == '+'))
        sign = (text[start++] == '-') ? -1 : 1;

    while (start < end && cstring_isdigit(text[start]))
    {

        value = value * 10 + (text[start++] - '0');
        digits++;

    }

    if (start < end && lower(text[start]) == 'n')
    {

        a = (digits) ? sign * value : sign;
        start = skipspace(text, start + 1, end);
        sign = 1;
        value = 0;
        digits = 0;

        if (start < end && (text[start] == '-' || text[start] == '+'))
        {

            sign = (text[start] == '-') ? -1 : 1;
            start = skipspace(text, start + 1, end);

        }

        while (start < end && cstring_isdigit(text[start]))
        {

            value = value * 10 + (text[start++] - '0');
            digits++;

        }

        b = sign * value;

    }

    else if (digits)
    {

        b = sign * value;

    }

    else
    {

        return 0;

    }

    if (start != end)
        return 0;

    part->name = (unsigned int)a;
    part->value = (unsigned int)b;

    return 1;

}

static unsigned int findcompound(struct css_part *parts, unsigned int first, unsigned int end)
{

    unsigned int start = first;
    unsigned int i;

    for (i = first; i < end; i += (parts[i].type == PART_IS || parts[i].type == PART_HAS) ? parts[i].name + 1 : 1)
    {

        if (parts[i].combinator != COMBINATOR_NONE)
            start = i;

    }

    return start;

}

static unsigned int parsesimple(struct selectorparser *selectorparser, unsigned int offset, unsigned int end, unsigned int combinator);

static unsigned int parsealternative(struct selectorparser *selectorparser, unsigned int start, unsigned int end)
{

    struct css_sheet *sheet = selectorparser->sheet;
    unsigned int alternative = sheet->partcount;
    unsigned int offset = skipspace(selectorparser->text, start, end);
    unsigned int combinator = COMBINATOR_NONE;

    while (end > offset && isspace(selectorparser->text[end - 1]))
        end--;

    if (offset >= end || !addpart(sheet, PART_ALTERNATIVE, COMBINATOR_NONE))
        return 0;

    while (offset < end)
    {

        char c = selectorparser->text[offset];

        if (isspace(c) || c == '>' || c == '+' || c == '~')
        {

            offset = skipspace(selectorparser->text, offset, end);

            if (offset < end && (selectorparser->text[offset] == '>' || selectorparser->text[offset] == '+' || selectorparser->text[offset] == '~'))
            {

                c = selectorparser->text[offset];
                combinator = (c == '>') ? COMBINATOR_CHILD : (c == '+') ? COMBINATOR_ADJACENT : COMBINATOR_SIBLING;
                offset = skipspace(selectorparser->text, offset + 1, end);

            }

            else
            {

                combinator = COMBINATOR_DESCENDANT;

            }

            if (sheet->partcount == alternative + 1)
                return 0;

            continue;

        }

        offset = parsesimple(selectorparser, offset, end, combinator);

        if (!offset)
            return 0;

        combinator = COMBINATOR_NONE;

    }

    if (combinator != COMBINATOR_NONE)
        return 0;

    sheet->parts[alternative].name = sheet->partcount - alternative - 1;

    return 1;

}

static unsigned int parselist(struct selectorparser *selectorparser, unsigned int start, unsigned int end, unsigned int combinator, unsigned int negate, unsigned int weighted)
{

    struct css_sheet *sheet = selectorparser->sheet;
    unsigned int list = sheet->partcount;
    unsigned int specificity = selectorparser->specificity;
    unsigned int highest = 0;
    struct css_part *part = addpart(sheet, PART_IS, combinator);

    if (!part)
        return 0;

    part->negate = negate;

    while (start <= end)
    {

        unsigned int stop = findstop(selectorparser->text, start, end, ",");
        unsigned int partmark = sheet->partcount;
        unsigned int poolmark = sheet->poolcount;

        selectorparser->specificity = 0;

        if (parsealternative(selectorparser, start, stop))
        {

            if (selectorparser->specificity > highest)
                highest = selectorparser->specificity;

        }

        else
        {

            if (negate || sheet->full)
                return 0;

            sheet->partcount = partmark;
            sheet->poolcount = poolmark;

        }

        start = stop + 1;

    }

    sheet->parts[list].name = sheet->partcount - list - 1;
    selectorparser->specificity = specificity + ((weighted) ? highest : 0);

    return 1;

}

static unsigned int parsepseudo(struct selectorparser *selectorparser, unsigned int offset, unsigned int end, unsigned int combinator)
{

    struct css_sheet *sheet = selectorparser->sheet;
    char *text = selectorparser->text;
    unsigned int start = offset;
    unsigned int stop = readident(text, start, end);
    unsigned int length = stop - start;
    char name[24];
    struct css_part *part;
    unsigned int i;

    if (!length || length > 23)
        return 0;

    for (i = 0; i < length; i++)
        name[i] = lower(text[start + i]);

    name[length] = '\0';

    if (stop < end && text[stop] == '(')
    {

        unsigned int close = findclose(text, stop, end);

        if (close >= end)
            return 0;

        if (cstring_match(name, "not"))
            return (parselist(selectorparser, stop + 1, close, combinator, 1, 1)) ? close + 1 : 0;

        if (cstring_match(name, "is") || cstring_match(name, "matches") || cstring_match(name, "where"))
            return (parselist(selectorparser, stop + 1, close, combinator, 0, !cstring_match(name, "where"))) ? close + 1 : 0;

        if (cstring_match(name, "host"))
        {

            if (!addpart(sheet, PART_HOST, combinator))
                return 0;

            selectorparser->specificity += 0x100;

            return (parselist(selectorparser, stop + 1, close, COMBINATOR_NONE, 0, 1)) ? close + 1 : 0;

        }

        if (cstring_match(name, "has"))
        {

            unsigned int list = sheet->partcount;
            unsigned int inner = skipspace(text, stop + 1, close);
            unsigned int relation = (inner >= close) ? HAS_DESCENDANT : (text[inner] == '>') ? HAS_CHILD : (text[inner] == '+') ? HAS_NEXT : (text[inner] == '~') ? HAS_LATER : HAS_DESCENDANT;

            if (!parselist(selectorparser, (relation == HAS_DESCENDANT) ? stop + 1 : inner + 1, close, combinator, 0, 1))
                return 0;

            sheet->parts[list].type = PART_HAS;
            sheet->parts[list].value = relation;

            return close + 1;

        }

        if (cstring_match(name, "nth-child") || cstring_match(name, "nth-of-type") || cstring_match(name, "nth-last-child") || cstring_match(name, "nth-last-of-type"))
        {

            part = addpart(sheet, (cstring_match(name, "nth-child")) ? PART_NTHCHILD : (cstring_match(name, "nth-of-type")) ? PART_NTHOFTYPE : (cstring_match(name, "nth-last-child")) ? PART_NTHLASTCHILD : PART_NTHLASTOFTYPE, combinator);

            if (!part || !parsenth(text, stop + 1, close, part))
                return 0;

            selectorparser->specificity += 0x100;

            return close + 1;

        }

        return 0;

    }

    if (cstring_match(name, "first-child"))
        part = addpart(sheet, PART_FIRSTCHILD, combinator);
    else if (cstring_match(name, "last-child"))
        part = addpart(sheet, PART_LASTCHILD, combinator);
    else if (cstring_match(name, "first-of-type"))
        part = addpart(sheet, PART_FIRSTOFTYPE, combinator);
    else if (cstring_match(name, "last-of-type"))
        part = addpart(sheet, PART_LASTOFTYPE, combinator);
    else if (cstring_match(name, "link") || cstring_match(name, "any-link"))
        part = addpart(sheet, PART_LINK, combinator);
    else if (cstring_match(name, "root"))
        part = addpart(sheet, PART_ROOT, combinator);
    else if (cstring_match(name, "host"))
        part = addpart(sheet, PART_HOST, combinator);
    else if (cstring_match(name, "checked"))
        part = addpart(sheet, PART_CHECKED, combinator);
    else if (cstring_match(name, "disabled"))
        part = addpart(sheet, PART_DISABLED, combinator);
    else if (cstring_match(name, "empty"))
        part = addpart(sheet, PART_EMPTY, combinator);
    else if (cstring_match(name, "only-child"))
        part = addpart(sheet, PART_ONLYCHILD, combinator);
    else if (cstring_match(name, "only-of-type"))
        part = addpart(sheet, PART_ONLYOFTYPE, combinator);
    else if (cstring_match(name, "placeholder-shown"))
        part = addpart(sheet, PART_PLACEHOLDERSHOWN, combinator);
    else if (cstring_match(name, "valid"))
        part = addpart(sheet, PART_VALID, combinator);
    else if (cstring_match(name, "invalid"))
        part = addpart(sheet, PART_INVALID, combinator);
    else if (cstring_match(name, "required"))
        part = addpart(sheet, PART_REQUIRED, combinator);
    else if (cstring_match(name, "optional"))
        part = addpart(sheet, PART_OPTIONAL, combinator);
    else if (cstring_match(name, "indeterminate"))
        part = addpart(sheet, PART_NEVER, combinator);
    else if (cstring_match(name, "hover") || cstring_match(name, "focus") || cstring_match(name, "active") || cstring_match(name, "visited") || cstring_match(name, "focus-within") || cstring_match(name, "focus-visible") || cstring_match(name, "target"))
        part = addpart(sheet, PART_NEVER, combinator);
    else
        return 0;

    if (!part)
        return 0;

    selectorparser->specificity += 0x100;

    return stop;

}

static unsigned int parseattribute(struct selectorparser *selectorparser, unsigned int offset, unsigned int end, unsigned int combinator)
{

    struct css_sheet *sheet = selectorparser->sheet;
    char *text = selectorparser->text;
    unsigned int close = findclose(text, offset, end);
    unsigned int start = skipspace(text, offset + 1, close);
    unsigned int stop = readident(text, start, close);
    struct css_part *part;

    if (close >= end || stop == start)
        return 0;

    part = addpart(sheet, PART_ATTRIBUTE, combinator);

    if (!part)
        return 0;

    part->name = pooladd(sheet, text + start, stop - start, POOL_LOWER);
    start = skipspace(text, stop, close);

    if (start < close)
    {

        char c = text[start];

        if (c == '=')
            part->op = OP_EQUAL;
        else if (c == '~')
            part->op = OP_INCLUDES;
        else if (c == '|')
            part->op = OP_DASH;
        else if (c == '^')
            part->op = OP_PREFIX;
        else if (c == '$')
            part->op = OP_SUFFIX;
        else if (c == '*')
            part->op = OP_SUBSTRING;
        else
            return 0;

        start += (c == '=') ? 1 : 2;
        start = skipspace(text, start, close);

        if (start < close && (text[start] == '"' || text[start] == '\''))
        {

            stop = skipstring(text, start, close);
            part->value = pooladd(sheet, text + start + 1, (stop > start + 1) ? stop - start - 2 : 0, POOL_EXACT);

        }

        else
        {

            stop = readident(text, start, close);
            part->value = pooladd(sheet, text + start, stop - start, POOL_EXACT);

        }

        if (!part->value && sheet->full)
            return 0;

    }

    return close + 1;

}

static unsigned int parsesimple(struct selectorparser *selectorparser, unsigned int offset, unsigned int end, unsigned int combinator)
{

    struct css_sheet *sheet = selectorparser->sheet;
    char *text = selectorparser->text;
    char c = text[offset];
    struct css_part *part;
    unsigned int stop;

    if (c == '*')
        return (addpart(sheet, PART_UNIVERSAL, combinator)) ? offset + 1 : 0;

    if (c == '[')
    {

        stop = parseattribute(selectorparser, offset, end, combinator);
        selectorparser->specificity += 0x100;

        return stop;

    }

    if (c == ':')
    {

        if (offset + 1 < end && text[offset + 1] == ':')
            return 0;

        return parsepseudo(selectorparser, offset + 1, end, combinator);

    }

    if (c == '#' || c == '.')
    {

        stop = readident(text, offset + 1, end);

        if (stop == offset + 1)
            return 0;

        part = addpart(sheet, (c == '#') ? PART_ID : PART_CLASS, combinator);

        if (!part)
            return 0;

        part->name = pooladd(sheet, text + offset + 1, stop - offset - 1, POOL_EXACT);
        selectorparser->specificity += (c == '#') ? 0x10000 : 0x100;

        return (part->name) ? stop : 0;

    }

    if (isidentchar(c))
    {

        stop = readident(text, offset, end);
        part = addpart(sheet, PART_TAG, combinator);

        if (!part)
            return 0;

        part->name = pooladd(sheet, text + offset, stop - offset, POOL_LOWER);
        selectorparser->specificity += 1;

        return (part->name) ? stop : 0;

    }

    return 0;

}

static void setkey(struct css_sheet *sheet, struct css_selector *selector)
{

    unsigned int start = findcompound(sheet->parts, selector->part, selector->part + selector->count);
    unsigned int i;

    selector->keytype = KEY_NONE;

    for (i = start; i < selector->part + selector->count; i++)
    {

        struct css_part *part = &sheet->parts[i];

        if (part->type == PART_IS || part->type == PART_HAS)
            i += part->name;

        if (part->negate || part->type == PART_IS || part->type == PART_HAS)
            continue;

        if (part->type == PART_ID)
        {

            selector->keytype = KEY_ID;
            selector->key = part->name;

        }

        else if (part->type == PART_CLASS && selector->keytype != KEY_ID)
        {

            selector->keytype = KEY_CLASS;
            selector->key = part->name;

        }

        else if (part->type == PART_TAG && selector->keytype == KEY_NONE)
        {

            selector->keytype = KEY_TAG;
            selector->key = part->name;

        }

    }

}

static unsigned int isplaceholder(char *text, unsigned int length)
{

    return matchword(text, length, "placeholder") || matchword(text, length, "-webkit-input-placeholder");

}

static unsigned int parsepseudoelement(struct selectorparser *selectorparser, unsigned int offset, unsigned int end)
{

    char *text = selectorparser->text;
    unsigned int start = (offset + 1 < end && text[offset + 1] == ':') ? offset + 2 : offset + 1;
    unsigned int stop = readident(text, start, end);

    if (matchword(text + start, stop - start, "before"))
        selectorparser->pseudo = CSS_PSEUDO_BEFORE;
    else if (matchword(text + start, stop - start, "after"))
        selectorparser->pseudo = CSS_PSEUDO_AFTER;
    else if (isplaceholder(text + start, stop - start))
        selectorparser->pseudo = CSS_PSEUDO_PLACEHOLDER;
    else
        return 0;

    selectorparser->specificity += 1;

    return stop;

}

static unsigned int ispseudoelement(char *text, unsigned int offset, unsigned int end)
{

    unsigned int start = (offset + 1 < end && text[offset + 1] == ':') ? offset + 2 : offset + 1;
    unsigned int stop = readident(text, start, end);

    if (text[offset] != ':')
        return 0;

    return matchword(text + start, stop - start, "before") || matchword(text + start, stop - start, "after") || isplaceholder(text + start, stop - start);

}

static unsigned int isnever(struct css_sheet *sheet, unsigned int start, unsigned int end)
{

    unsigned int i = start;

    while (i < end)
    {

        struct css_part *part = &sheet->parts[i];

        if (part->type == PART_NEVER)
            return 1;

        i += (part->type == PART_IS || part->type == PART_HAS) ? part->name + 1 : 1;

    }

    return 0;

}

static void parseselector(struct css_sheet *sheet, char *text, unsigned int start, unsigned int end, unsigned int rule)
{

    unsigned int partstart = sheet->partcount;
    unsigned int poolstart = sheet->poolcount;
    unsigned int combinator = COMBINATOR_FIRST;
    unsigned int offset = skipspace(text, start, end);
    struct selectorparser selectorparser;
    struct css_selector *selector;

    selectorparser.sheet = sheet;
    selectorparser.text = text;
    selectorparser.specificity = 0;
    selectorparser.pseudo = CSS_PSEUDO_NONE;

    while (end > offset && isspace(text[end - 1]))
        end--;

    if (offset >= end)
        return;

    while (offset < end)
    {

        char c = text[offset];

        if (isspace(c) || c == '>' || c == '+' || c == '~')
        {

            offset = skipspace(text, offset, end);

            if (offset < end && (text[offset] == '>' || text[offset] == '+' || text[offset] == '~'))
            {

                c = text[offset];
                combinator = (c == '>') ? COMBINATOR_CHILD : (c == '+') ? COMBINATOR_ADJACENT : COMBINATOR_SIBLING;
                offset = skipspace(text, offset + 1, end);

            }

            else
            {

                combinator = COMBINATOR_DESCENDANT;

            }

            if (sheet->partcount == partstart)
                break;

            continue;

        }

        if (ispseudoelement(text, offset, end))
        {

            if (combinator != COMBINATOR_NONE && !addpart(sheet, PART_UNIVERSAL, combinator))
                break;

            offset = parsepseudoelement(&selectorparser, offset, end);
            combinator = COMBINATOR_NONE;

            break;

        }

        offset = parsesimple(&selectorparser, offset, end, combinator);

        if (!offset)
            break;

        combinator = COMBINATOR_NONE;

    }

    if (sheet->selectorcount >= CSS_SELECTORS)
        sheet->full = 1;

    if (!offset || offset < end || combinator != COMBINATOR_NONE || sheet->selectorcount >= CSS_SELECTORS || isnever(sheet, partstart, sheet->partcount))
    {

        sheet->partcount = partstart;
        sheet->poolcount = poolstart;

        return;

    }

    selector = &sheet->selectors[sheet->selectorcount++];
    selector->part = partstart;
    selector->count = sheet->partcount - partstart;
    selector->specificity = selectorparser.specificity;
    selector->rule = rule;
    selector->pseudo = selectorparser.pseudo;

    setkey(sheet, selector);

}

static unsigned int nestselector(char *out, char *parent, unsigned int parentend, char *child, unsigned int childstart, unsigned int childend)
{

    unsigned int length = 0;
    unsigned int pstart = 0;

    while (pstart < parentend)
    {

        unsigned int pstop = findstop(parent, pstart, parentend, ",");
        unsigned int cstart = childstart;
        unsigned int p0 = skipspace(parent, pstart, pstop);
        unsigned int p1 = pstop;

        while (p1 > p0 && isspace(parent[p1 - 1]))
            p1--;

        while (cstart < childend)
        {

            unsigned int cstop = findstop(child, cstart, childend, ",");
            unsigned int c0 = skipspace(child, cstart, cstop);
            unsigned int nested = findstop(child, c0, cstop, "&") < cstop;
            unsigned int i;

            if (length + (p1 - p0) + (cstop - c0) + 3 >= NESTSIZE)
                return 0;

            if (length)
                out[length++] = ',';

            if (!nested)
            {

                buffer_copy(out + length, parent + p0, p1 - p0);

                length += p1 - p0;
                out[length++] = ' ';

            }

            for (i = c0; i < cstop; i++)
            {

                if (child[i] == '&')
                {

                    if (length + (p1 - p0) + (cstop - i) + 2 >= NESTSIZE)
                        return 0;

                    buffer_copy(out + length, parent + p0, p1 - p0);

                    length += p1 - p0;

                }

                else
                {

                    out[length++] = child[i];

                }

            }

            cstart = cstop + 1;

        }

        pstart = pstop + 1;

    }

    return length;

}

static unsigned int layerof(struct parser *parser, char *text, unsigned int start, unsigned int end);

static void parsebody(struct parser *parser, char *selector, unsigned int start, unsigned int end, unsigned int blockstart, unsigned int blockend, unsigned int depth);
static unsigned int evaluatemedia(struct parser *parser, char *text, unsigned int start, unsigned int end);
static unsigned int evaluatecontainer(struct parser *parser, char *text, unsigned int start, unsigned int end);

static void parsenested(struct parser *parser, char *selector, unsigned int start, unsigned int end, unsigned int blockstart, unsigned int blockend, unsigned int depth)
{

    char *text = parser->text;
    unsigned int offset = blockstart;

    while (offset < blockend)
    {

        unsigned int item = skipspace(text, offset, blockend);
        unsigned int stop = findstop(text, item, blockend, ";{");
        unsigned int close;

        if (stop >= blockend || text[stop] == ';')
        {

            offset = stop + 1;

            continue;

        }

        close = findclose(text, stop, blockend);
        offset = close + 1;

        if (depth >= NESTDEPTH)
            continue;

        if (text[item] == '@')
        {

            unsigned int nameend = readident(text, item + 1, stop);
            unsigned int scheme = parser->scheme;
            int minwidth = parser->minwidth;
            int maxwidth = parser->maxwidth;
            int containermin = parser->containermin;
            int containermax = parser->containermax;

            if (matchword(text + item + 1, nameend - item - 1, "media") && evaluatemedia(parser, text, nameend, stop))
                parsebody(parser, selector, start, end, stop + 1, close, depth + 1);
            else if (matchword(text + item + 1, nameend - item - 1, "container") && evaluatecontainer(parser, text, nameend, stop))
                parsebody(parser, selector, start, end, stop + 1, close, depth + 1);
            else if (matchword(text + item + 1, nameend - item - 1, "supports") && !(stop - skipspace(text, nameend, stop) >= 3 && matchword(text + skipspace(text, nameend, stop), 3, "not")))
                parsebody(parser, selector, start, end, stop + 1, close, depth + 1);
            else if (matchword(text + item + 1, nameend - item - 1, "layer"))
            {

                unsigned int layer = parser->layer;

                parser->layer = layerof(parser, text, nameend, stop);

                parsebody(parser, selector, start, end, stop + 1, close, depth + 1);

                parser->layer = layer;

            }

            parser->scheme = scheme;
            parser->minwidth = minwidth;
            parser->maxwidth = maxwidth;
            parser->containermin = containermin;
            parser->containermax = containermax;

        }

        else
        {

            char combined[NESTSIZE];
            unsigned int length = nestselector(combined, selector + start, end - start, text, item, stop);

            if (length)
                parsebody(parser, combined, 0, length, stop + 1, close, depth + 1);

        }

    }

}

static void parsebody(struct parser *parser, char *selector, unsigned int start, unsigned int end, unsigned int blockstart, unsigned int blockend, unsigned int depth)
{

    struct css_sheet *sheet = parser->sheet;
    char *text = parser->text;
    unsigned int selectors = sheet->selectorcount;
    unsigned int offset = start;
    unsigned int nested = 0;
    struct css_rule *rule;

    if (sheet->rulecount >= CSS_RULES)
    {

        sheet->full = 1;

        return;

    }

    while (offset < end)
    {

        unsigned int stop = findstop(selector, offset, end, ",");

        parseselector(sheet, selector, offset, stop, sheet->rulecount);

        offset = stop + 1;

    }

    if (sheet->selectorcount == selectors)
        return;

    rule = &sheet->rules[sheet->rulecount++];
    rule->declaration = sheet->declarationcount;
    rule->origin = parser->origin;
    rule->scheme = parser->scheme;
    rule->minwidth = parser->minwidth;
    rule->maxwidth = parser->maxwidth;
    rule->containermin = parser->containermin;
    rule->containermax = parser->containermax;
    rule->scope = sheet->currentscope;
    rule->layer = parser->layer;

    if (rule->containermin > 0 || rule->containermax < NOLIMIT)
        sheet->containerrules++;

    for (offset = blockstart; offset < blockend;)
    {

        unsigned int item = skipspace(text, offset, blockend);
        unsigned int stop = findstop(text, item, blockend, ";{");

        if (stop < blockend && text[stop] == '{')
        {

            nested = 1;
            offset = findclose(text, stop, blockend) + 1;

            continue;

        }

        parsedeclaration(sheet, text, item, stop);

        offset = stop + 1;

    }

    rule->declarations = sheet->declarationcount - rule->declaration;

    if (nested)
        parsenested(parser, selector, start, end, blockstart, blockend, depth);

}

static struct number parsenumber(char *text, unsigned int length)
{

    struct number number;
    unsigned int i = 0;
    int sign = 1;
    int milli = 0;
    unsigned int digits = 0;
    unsigned int scale = 1000;

    number.milli = 0;
    number.length = 0;

    if (i < length && (text[i] == '-' || text[i] == '+'))
        sign = (text[i++] == '-') ? -1 : 1;

    while (i < length && cstring_isdigit(text[i]))
    {

        if (milli < 1000000000 / 10 - 1000)
            milli = milli * 10 + (text[i] - '0') * 1000;

        i++;
        digits++;

    }

    if (i + 1 < length && text[i] == '.' && cstring_isdigit(text[i + 1]))
    {

        i++;

        while (i < length && cstring_isdigit(text[i]))
        {

            scale /= 10;
            milli += (text[i] - '0') * scale;
            i++;
            digits++;

        }

    }

    if (!digits)
        return number;

    number.milli = sign * milli;
    number.length = i;

    return number;

}

static int roundmilli(int milli)
{

    return (milli >= 0) ? (milli + 500) / 1000 : -((-milli + 500) / 1000);

}

static struct lengthvalue lengthvalue(int value, unsigned int unit, unsigned int valid)
{

    struct lengthvalue result;

    result.length.value = value;
    result.length.unit = unit;
    result.length.offset = 0;
    result.length.low = 0;
    result.length.high = 0;
    result.length.limits = 0;
    result.valid = valid;

    return result;

}

static struct quantity quantity(int milli, int percent, unsigned int length)
{

    struct quantity result;

    result.milli = milli;
    result.percent = percent;
    result.length = length;
    result.low = 0;
    result.high = 0;
    result.limits = 0;

    return result;

}

static int multiply(int a, int b)
{

    return a / 1000 * b + a % 1000 * b / 1000;

}

static int divide(int a, int b)
{

    if (!b)
        return 0;

    return a / b * 1000 + a % b * 1000 / b;

}

static void skipblank(struct evaluator *evaluator)
{

    while (evaluator->offset < evaluator->count && evaluator->text[evaluator->offset] == ' ')
        evaluator->offset++;

}

static unsigned int nextis(struct evaluator *evaluator, char c)
{

    skipblank(evaluator);

    if (evaluator->offset < evaluator->count && evaluator->text[evaluator->offset] == c)
    {

        evaluator->offset++;

        return 1;

    }

    return 0;

}

static struct quantity evaluatesum(struct evaluator *evaluator);

static int viewportbase(struct context *context, char *unit, unsigned int length)
{

    int width = context->width;
    int height = context->height;

    if (length == 3 && (unit[0] == 's' || unit[0] == 'l' || unit[0] == 'd'))
    {

        unit++;
        length--;

    }

    if (matchword(unit, length, "vw") || matchword(unit, length, "vi"))
        return width;

    if (matchword(unit, length, "vh") || matchword(unit, length, "vb"))
        return height;

    if (matchword(unit, length, "vmin"))
        return (width < height) ? width : height;

    if (matchword(unit, length, "vmax"))
        return (width > height) ? width : height;

    return 0;

}

static struct quantity evaluatefunction(struct evaluator *evaluator, unsigned int kind)
{

    struct quantity terms[3];
    struct quantity result;
    unsigned int count = 0;
    unsigned int flexible = 0;
    unsigned int fixed = 0;
    int percent = 0;
    int offset = 0;
    int bound = 0;
    unsigned int i;

    do
    {

        struct quantity next = evaluatesum(evaluator);

        if (count && next.length != terms[0].length)
            evaluator->valid = 0;

        if (count == 3 || next.limits)
            evaluator->valid = 0;
        else
            terms[count++] = next;

    } while (evaluator->valid && nextis(evaluator, ','));

    if (!nextis(evaluator, ')') || (kind == 3 && count != 3))
        evaluator->valid = 0;

    if (!evaluator->valid)
        return quantity(0, 0, 0);

    if (kind == 3)
    {

        if (terms[0].percent || terms[2].percent)
            evaluator->valid = 0;

        result = terms[1];

        if (!result.percent)
        {

            if (result.milli > terms[2].milli)
                result.milli = terms[2].milli;

            if (result.milli < terms[0].milli)
                result.milli = terms[0].milli;

            return result;

        }

        result.low = terms[0].milli;
        result.high = terms[2].milli;
        result.limits = CSS_LIMIT_LOW | CSS_LIMIT_HIGH;

        return result;

    }

    for (i = 0; i < count; i++)
    {

        if (terms[i].percent)
        {

            if (flexible++)
                evaluator->valid = 0;

            percent = terms[i].percent;
            offset = terms[i].milli;

        }

        else if (!fixed++ || (kind == 1 && terms[i].milli < bound) || (kind == 2 && terms[i].milli > bound))
        {

            bound = terms[i].milli;

        }

    }

    if (!flexible)
        return quantity(bound, 0, terms[0].length);

    result = quantity(offset, percent, terms[0].length);

    if (fixed && kind == 1)
    {

        result.high = bound;
        result.limits = CSS_LIMIT_HIGH;

    }

    if (fixed && kind == 2)
    {

        result.low = bound;
        result.limits = CSS_LIMIT_LOW;

    }

    return result;

}

static int metricmilli(int milli, int hundredthsmm)
{

    return milli / 2540 * 96 * hundredthsmm + milli % 2540 * 96 * hundredthsmm / 2540;

}

static int absolutemilli(char *unit, unsigned int length, int milli)
{

    if (matchword(unit, length, "in"))
        return milli * 96;

    if (matchword(unit, length, "pc"))
        return milli * 16;

    if (matchword(unit, length, "cm"))
        return metricmilli(milli, 1000);

    if (matchword(unit, length, "mm"))
        return metricmilli(milli, 100);

    if (matchword(unit, length, "q") || matchword(unit, length, "Q"))
        return metricmilli(milli, 25);

    return 0;

}

static unsigned int isabsoluteunit(char *unit, unsigned int length)
{

    return matchword(unit, length, "in") || matchword(unit, length, "pc") || matchword(unit, length, "cm") || matchword(unit, length, "mm") || matchword(unit, length, "q") || matchword(unit, length, "Q");

}

static struct quantity evaluatevalue(struct evaluator *evaluator)
{

    char *text;
    unsigned int remaining;
    struct number number;
    unsigned int unit;

    skipblank(evaluator);

    text = evaluator->text + evaluator->offset;
    remaining = evaluator->count - evaluator->offset;

    if (evaluator->depth > 8 || !remaining)
    {

        evaluator->valid = 0;

        return quantity(0, 0, 0);

    }

    if (text[0] == '(' || (remaining > 5 && buffer_match(text, "calc(", 5)))
    {

        struct quantity result;

        evaluator->offset += (text[0] == '(') ? 1 : 5;
        evaluator->depth++;
        result = evaluatesum(evaluator);
        evaluator->depth--;

        if (!nextis(evaluator, ')'))
            evaluator->valid = 0;

        return result;

    }

    if ((remaining > 4 && (buffer_match(text, "min(", 4) || buffer_match(text, "max(", 4))) || (remaining > 6 && buffer_match(text, "clamp(", 6)))
    {

        unsigned int kind = (text[1] == 'i') ? 1 : (text[1] == 'a') ? 2 : 3;
        struct quantity result;

        evaluator->offset += (kind == 3) ? 6 : 4;
        evaluator->depth++;
        result = evaluatefunction(evaluator, kind);
        evaluator->depth--;

        return result;

    }

    number = parsenumber(text, remaining);

    if (!number.length)
    {

        evaluator->valid = 0;

        return quantity(0, 0, 0);

    }

    evaluator->offset += number.length;
    text += number.length;
    remaining -= number.length;

    for (unit = 0; unit < remaining && cstring_isalpha(text[unit]); unit++);

    evaluator->offset += unit;

    if (!unit && remaining && text[0] == '%')
    {

        evaluator->offset++;

        return quantity(0, number.milli, 1);

    }

    if (!unit)
        return quantity(number.milli, 0, 0);

    if (matchword(text, unit, "px"))
        return quantity(number.milli, 0, 1);

    if (matchword(text, unit, "em"))
        return quantity(number.milli * (int)evaluator->fontsize, 0, 1);

    if (matchword(text, unit, "rem") && evaluator->context)
        return quantity(number.milli * (int)evaluator->context->rootsize, 0, 1);

    if (evaluator->context && viewportbase(evaluator->context, text, unit))
        return quantity(number.milli / 100 * viewportbase(evaluator->context, text, unit), 0, 1);

    if (matchword(text, unit, "pt"))
        return quantity(number.milli * 4 / 3, 0, 1);

    if (isabsoluteunit(text, unit))
        return quantity(absolutemilli(text, unit, number.milli), 0, 1);

    if (matchword(text, unit, "deg"))
        return quantity(number.milli, 0, 0);

    evaluator->valid = 0;

    return quantity(0, 0, 0);

}

static struct quantity evaluateproduct(struct evaluator *evaluator)
{

    struct quantity result = evaluatevalue(evaluator);

    while (evaluator->valid)
    {

        struct quantity next;

        if (nextis(evaluator, '*'))
        {

            next = evaluatevalue(evaluator);

            if (next.limits || result.limits)
                evaluator->valid = 0;

            if (result.length && next.length)
                evaluator->valid = 0;

            if (next.length)
            {

                result.percent = multiply(next.percent, result.milli);
                result.milli = multiply(next.milli, result.milli);

            }

            else
            {

                result.percent = multiply(result.percent, next.milli);
                result.milli = multiply(result.milli, next.milli);

            }

            result.length = result.length || next.length;

        }

        else if (nextis(evaluator, '/'))
        {

            next = evaluatevalue(evaluator);

            if (next.length || result.limits)
                evaluator->valid = 0;

            result.percent = divide(result.percent, next.milli);
            result.milli = divide(result.milli, next.milli);

        }

        else
        {

            break;

        }

    }

    return result;

}

static struct quantity evaluatesum(struct evaluator *evaluator)
{

    struct quantity result = evaluateproduct(evaluator);

    while (evaluator->valid)
    {

        struct quantity next;
        int sign;

        if (nextis(evaluator, '+'))
            sign = 1;
        else if (nextis(evaluator, '-'))
            sign = -1;
        else
            break;

        next = evaluateproduct(evaluator);

        if (next.length != result.length && (next.milli || next.percent || result.milli || result.percent))
            evaluator->valid = 0;

        if (next.limits || result.limits)
            evaluator->valid = 0;

        result.milli += sign * next.milli;
        result.percent += sign * next.percent;
        result.length = result.length || next.length;

    }

    return result;

}

static struct lengthvalue evaluatelength(struct context *context, char *text, unsigned int length, unsigned int fontsize)
{

    struct evaluator evaluator;
    struct quantity result;

    evaluator.context = context;
    evaluator.text = text;
    evaluator.offset = 0;
    evaluator.count = length;
    evaluator.fontsize = fontsize;
    evaluator.valid = 1;
    evaluator.depth = 0;

    result = evaluatevalue(&evaluator);

    skipblank(&evaluator);

    if (!evaluator.valid || evaluator.offset != length || (!result.length && result.milli))
        return lengthvalue(0, CSS_UNIT_PX, 0);

    if (result.percent)
    {

        struct lengthvalue value = lengthvalue(result.percent, CSS_UNIT_PERCENT, 1);

        value.length.offset = roundmilli(result.milli);
        value.length.low = roundmilli(result.low);
        value.length.high = roundmilli(result.high);
        value.length.limits = result.limits;

        return value;

    }

    return lengthvalue(roundmilli(result.milli), CSS_UNIT_PX, 1);

}

static struct lengthvalue parselength(struct context *context, char *text, unsigned int length, unsigned int fontsize)
{

    struct number number;
    char *unit;
    unsigned int unitlength;

    if (matchword(text, length, "auto"))
        return lengthvalue(0, CSS_UNIT_AUTO, 1);

    if (matchword(text, length, "none"))
        return lengthvalue(0, CSS_UNIT_NONE, 1);

    if (matchword(text, length, "fit-content") || matchword(text, length, "max-content"))
        return lengthvalue(0, CSS_UNIT_FIT, 1);

    if (matchword(text, length, "min-content"))
        return lengthvalue(0, CSS_UNIT_MINCONTENT, 1);

    if (length > 4 && (buffer_match(text, "calc(", 5) || buffer_match(text, "min(", 4) || buffer_match(text, "max(", 4) || buffer_match(text, "clamp(", 6)))
        return evaluatelength(context, text, length, fontsize);

    number = parsenumber(text, length);

    if (!number.length)
        return lengthvalue(0, CSS_UNIT_PX, 0);

    unit = text + number.length;
    unitlength = length - number.length;

    if (!unitlength || matchword(unit, unitlength, "px"))
        return lengthvalue(roundmilli(number.milli), CSS_UNIT_PX, 1);

    if (matchword(unit, unitlength, "%"))
        return lengthvalue(number.milli, CSS_UNIT_PERCENT, 1);

    if (matchword(unit, unitlength, "em"))
        return lengthvalue(roundmilli(number.milli * (int)fontsize), CSS_UNIT_PX, 1);

    if (matchword(unit, unitlength, "rem"))
        return lengthvalue(roundmilli(number.milli * (int)context->rootsize), CSS_UNIT_PX, 1);

    if (matchword(unit, unitlength, "ex"))
        return lengthvalue(roundmilli(number.milli * (((int)fontsize * 1082 + 1024) / 2048)), CSS_UNIT_PX, 1);

    if (matchword(unit, unitlength, "ch"))
        return lengthvalue(roundmilli(number.milli * (((int)fontsize * ((context->style->monospace) ? 1229 : 1139) + 1024) / 2048)), CSS_UNIT_PX, 1);

    if (matchword(unit, unitlength, "pt"))
        return lengthvalue(roundmilli(number.milli * 4 / 3), CSS_UNIT_PX, 1);

    if (viewportbase(context, unit, unitlength))
        return lengthvalue(roundmilli(number.milli / 100 * viewportbase(context, unit, unitlength)), CSS_UNIT_PX, 1);

    if (isabsoluteunit(unit, unitlength))
        return lengthvalue(roundmilli(absolutemilli(unit, unitlength, number.milli)), CSS_UNIT_PX, 1);

    return lengthvalue(0, CSS_UNIT_PX, 0);

}

static void copylength(struct css_length *to, struct css_length *from)
{

    to->value = from->value;
    to->unit = from->unit;
    to->offset = from->offset;
    to->low = from->low;
    to->high = from->high;
    to->limits = from->limits;

}

static struct colorvalue colorvalue(unsigned int value, unsigned int valid)
{

    struct colorvalue result;

    result.value = value;
    result.valid = valid;

    return result;

}

static unsigned int hexdigit(char c)
{

    if (c >= '0' && c <= '9')
        return c - '0';

    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;

    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;

    return 16;

}

static unsigned int clampbyte(int value)
{

    return (value < 0) ? 0 : (value > 255) ? 255 : value;

}

static struct channel readchannel(char *text, unsigned int length)
{

    struct channel channel;
    struct number number;

    channel.milli = 0;
    channel.length = 0;
    channel.percent = 0;

    if (length > 4 && (buffer_match(text, "calc(", 5) || buffer_match(text, "min(", 4) || buffer_match(text, "max(", 4) || buffer_match(text, "clamp(", 6)))
    {

        unsigned int close = findclose(text, buffer_findbyte(text, length, '('), length);
        struct evaluator evaluator;
        struct quantity result;

        evaluator.context = 0;
        evaluator.text = text;
        evaluator.offset = 0;
        evaluator.count = (close < length) ? close + 1 : length;
        evaluator.fontsize = 16;
        evaluator.valid = 1;
        evaluator.depth = 0;
        result = evaluatevalue(&evaluator);

        if (!evaluator.valid || (result.length && (result.milli || !result.percent)))
            return channel;

        channel.milli = (result.length) ? result.percent : result.milli;
        channel.percent = result.length;
        channel.length = evaluator.count;

        return channel;

    }

    number = parsenumber(text, length);
    channel.milli = number.milli;
    channel.length = number.length;

    if (number.length && number.length < length && text[number.length] == '%')
    {

        channel.percent = 1;
        channel.length++;

    }

    return channel;

}

static struct colorvalue parsefunctioncolor(char *text, unsigned int length)
{

    unsigned int channels[4];
    unsigned int count = 0;
    unsigned int i = 0;

    channels[3] = 255;

    while (i < length && text[i] != '(')
        i++;

    i++;

    while (i < length && count < 4)
    {

        struct channel channel;

        while (i < length && (isspace(text[i]) || text[i] == ',' || text[i] == '/'))
            i++;

        channel = readchannel(text + i, length - i);

        if (!channel.length)
            break;

        i += channel.length;

        if (channel.percent)
            channels[count] = clampbyte(channel.milli * 255 / 100000);
        else
            channels[count] = (count == 3) ? clampbyte(channel.milli * 255 / 1000) : clampbyte(roundmilli(channel.milli));

        count++;

    }

    if (count < 3)
        return colorvalue(0, 0);

    return colorvalue((channels[3] << 24) | (channels[0] << 16) | (channels[1] << 8) | channels[2], 1);

}

static double clampunit(double value)
{

    return (value < 0.0) ? 0.0 : (value > 1.0) ? 1.0 : value;

}

static double decodegamma(double value)
{

    double sign = (value < 0.0) ? -1.0 : 1.0;
    double magnitude = value * sign;

    return sign * ((magnitude <= 0.04045) ? magnitude / 12.92 : number_pow((magnitude + 0.055) / 1.055, 2.4));

}

static double encodegamma(double value)
{

    double sign = (value < 0.0) ? -1.0 : 1.0;
    double magnitude = value * sign;

    return sign * ((magnitude <= 0.0031308) ? magnitude * 12.92 : 1.055 * number_pow(magnitude, 1.0 / 2.4) - 0.055);

}

static double cuberoot(double value)
{

    return (value < 0.0) ? -number_pow(-value, 1.0 / 3.0) : number_pow(value, 1.0 / 3.0);

}

static unsigned int packcolor(double r, double g, double b, double alpha)
{

    unsigned int rb = (unsigned int)(clampunit(r) * 255.0 + 0.5);
    unsigned int gb = (unsigned int)(clampunit(g) * 255.0 + 0.5);
    unsigned int bb = (unsigned int)(clampunit(b) * 255.0 + 0.5);
    unsigned int ab = (unsigned int)(clampunit(alpha) * 255.0 + 0.5);

    return (ab << 24) | (rb << 16) | (gb << 8) | bb;

}

static unsigned int packlinear(double r, double g, double b, double alpha)
{

    return packcolor(encodegamma(r), encodegamma(g), encodegamma(b), alpha);

}

static unsigned int packoklab(struct oklab *lab)
{

    double l = lab->l + 0.3963377774 * lab->a + 0.2158037573 * lab->b;
    double m = lab->l - 0.1055613458 * lab->a - 0.0638541728 * lab->b;
    double s = lab->l - 0.0894841775 * lab->a - 1.2914855480 * lab->b;

    l = l * l * l;
    m = m * m * m;
    s = s * s * s;

    return packlinear(4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s, -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s, -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s, lab->alpha);

}

static void unpackoklab(struct oklab *lab, unsigned int color)
{

    double r = decodegamma(((color >> 16) & 0xFF) / 255.0);
    double g = decodegamma(((color >> 8) & 0xFF) / 255.0);
    double b = decodegamma((color & 0xFF) / 255.0);
    double l = cuberoot(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
    double m = cuberoot(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
    double s = cuberoot(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);

    lab->l = 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s;
    lab->a = 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s;
    lab->b = 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s;
    lab->alpha = ((color >> 24) & 0xFF) / 255.0;

}

static double labcube(double value)
{

    double cube = value * value * value;

    return (cube > 216.0 / 24389.0) ? cube : (116.0 * value - 16.0) / (24389.0 / 27.0);

}

static unsigned int packlab(double lightness, double a, double b, double alpha)
{

    double fy = (lightness + 16.0) / 116.0;
    double x = 0.3457 / 0.3585 * labcube(fy + a / 500.0);
    double y = (lightness > 8.0) ? fy * fy * fy : lightness / (24389.0 / 27.0);
    double z = (1.0 - 0.3457 - 0.3585) / 0.3585 * labcube(fy - b / 200.0);

    return packlinear(3.1341359569958707 * x - 1.6173863321612538 * y - 0.4906619460083532 * z, -0.978795502912089 * x + 1.916254567259524 * y + 0.03344273116131949 * z, 0.07195537988411677 * x - 0.2289768264158322 * y + 1.405386058324125 * z, alpha);

}

static double huevalue(double degrees, unsigned int sine)
{

    double radians = degrees * NUMBER_PI / 180.0;

    return (sine) ? number_sin(radians) : number_cos(radians);

}

static double hslchannel(double hue, double saturation, double lightness, double n)
{

    double k = number_mod(n + hue / 30.0, 12.0);
    double a = saturation * ((lightness < 1.0 - lightness) ? lightness : 1.0 - lightness);
    double low = (k - 3.0 < 9.0 - k) ? k - 3.0 : 9.0 - k;

    low = (low < 1.0) ? low : 1.0;

    return lightness - a * ((low > -1.0) ? low : -1.0);

}

static unsigned int packhwb(double hue, double white, double black, double alpha)
{

    double scale = 1.0 - white - black;

    if (white + black >= 1.0)
    {

        double gray = white / (white + black);

        return packcolor(gray, gray, gray, alpha);

    }

    hue = number_mod(number_mod(hue, 360.0) + 360.0, 360.0);

    return packcolor(hslchannel(hue, 1.0, 0.5, 0.0) * scale + white, hslchannel(hue, 1.0, 0.5, 8.0) * scale + white, hslchannel(hue, 1.0, 0.5, 4.0) * scale + white, alpha);

}

static unsigned int readcolorargs(struct colorargs *args, char *text, unsigned int length, unsigned int i)
{

    args->count = 0;

    while (i < length && args->count < COLORARGS)
    {

        struct number_parsed parsed;
        unsigned int index;

        while (i < length && (isspace(text[i]) || text[i] == ','))
            i++;

        index = args->count;

        if (i < length && text[i] == '/')
        {

            i++;

            while (i < length && isspace(text[i]))
                i++;

            index = 3;

        }

        if (i >= length || text[i] == ')')
            break;

        args->percent[index] = 0;

        if (length - i >= 4 && buffer_match(text + i, "none", 4))
        {

            args->values[index] = 0.0;
            args->count = index + 1;
            i += 4;

            continue;

        }

        if (length - i > 4 && (buffer_match(text + i, "calc(", 5) || buffer_match(text + i, "min(", 4) || buffer_match(text + i, "max(", 4) || buffer_match(text + i, "clamp(", 6)))
        {

            struct channel channel = readchannel(text + i, length - i);

            if (!channel.length)
                return 0;

            args->values[index] = channel.milli / 1000.0;
            args->percent[index] = channel.percent;
            args->count = index + 1;
            i += channel.length;

            continue;

        }

        parsed = number_parse(text + i, length - i);

        if (!parsed.used)
            return 0;

        args->values[index] = parsed.value;
        i += parsed.used;

        if (i < length && text[i] == '%')
        {

            args->percent[index] = 1;
            i++;

        }

        else if (length - i >= 4 && buffer_match(text + i, "turn", 4))
            args->values[index] *= 360.0;
        else if (length - i >= 4 && buffer_match(text + i, "grad", 4))
            args->values[index] *= 0.9;
        else if (length - i >= 3 && buffer_match(text + i, "rad", 3))
            args->values[index] *= 180.0 / NUMBER_PI;

        while (i < length && cstring_isalpha(text[i]))
            i++;

        args->count = index + 1;

    }

    return args->count >= 3;

}

static double colorarg(struct colorargs *args, unsigned int index, double percentscale)
{

    return (args->percent[index]) ? args->values[index] * percentscale / 100.0 : args->values[index];

}

static double coloralpha(struct colorargs *args)
{

    return (args->count > 3) ? colorarg(args, 3, 1.0) : 1.0;

}

static unsigned int parsespacecolor(struct colorargs *args, char *text, unsigned int length)
{

    unsigned int open = buffer_findbyte(text, length, '(');
    unsigned int start = open + 1;
    char *space;
    unsigned int spacelength;

    if (open >= length)
        return 0;

    if (open == 5 && buffer_match(text, "color", 5))
    {

        while (start < length && isspace(text[start]))
            start++;

        space = text + start;

        while (start < length && (cstring_isalpha(text[start]) || cstring_isdigit(text[start]) || text[start] == '-'))
            start++;

        spacelength = start - (unsigned int)(space - text);

        if (!readcolorargs(args, text, length, start))
            return 0;

        if (matchword(space, spacelength, "srgb"))
            args->color = packcolor(colorarg(args, 0, 1.0), colorarg(args, 1, 1.0), colorarg(args, 2, 1.0), coloralpha(args));
        else if (matchword(space, spacelength, "srgb-linear"))
            args->color = packlinear(colorarg(args, 0, 1.0), colorarg(args, 1, 1.0), colorarg(args, 2, 1.0), coloralpha(args));
        else if (matchword(space, spacelength, "display-p3"))
        {

            double r = decodegamma(colorarg(args, 0, 1.0));
            double g = decodegamma(colorarg(args, 1, 1.0));
            double b = decodegamma(colorarg(args, 2, 1.0));

            args->color = packlinear(1.2249401 * r - 0.2249404 * g, -0.0420569 * r + 1.0420571 * g, -0.0196376 * r - 0.0786361 * g + 1.0982735 * b, coloralpha(args));

        }

        else if (matchword(space, spacelength, "xyz") || matchword(space, spacelength, "xyz-d65"))
        {

            double x = colorarg(args, 0, 1.0);
            double y = colorarg(args, 1, 1.0);
            double z = colorarg(args, 2, 1.0);

            args->color = packlinear(3.2409699 * x - 1.5373832 * y - 0.4986108 * z, -0.9692436 * x + 1.8759675 * y + 0.0415551 * z, 0.0556301 * x - 0.2039770 * y + 1.0569715 * z, coloralpha(args));

        }

        else
            return 0;

        return 1;

    }

    if (!readcolorargs(args, text, length, start))
        return 0;

    if (open == 5 && buffer_match(text, "oklab", 5))
    {

        struct oklab lab;

        lab.l = clampunit(colorarg(args, 0, 1.0));
        lab.a = colorarg(args, 1, 0.4);
        lab.b = colorarg(args, 2, 0.4);
        lab.alpha = coloralpha(args);
        args->color = packoklab(&lab);

        return 1;

    }

    if (open == 5 && buffer_match(text, "oklch", 5))
    {

        struct oklab lab;
        double chroma = colorarg(args, 1, 0.4);

        lab.l = clampunit(colorarg(args, 0, 1.0));
        lab.a = chroma * huevalue(args->values[2], 0);
        lab.b = chroma * huevalue(args->values[2], 1);
        lab.alpha = coloralpha(args);
        args->color = packoklab(&lab);

        return 1;

    }

    if (open == 3 && buffer_match(text, "lab", 3))
    {

        args->color = packlab(clampunit(colorarg(args, 0, 100.0) / 100.0) * 100.0, colorarg(args, 1, 125.0), colorarg(args, 2, 125.0), coloralpha(args));

        return 1;

    }

    if (open == 3 && buffer_match(text, "lch", 3))
    {

        double chroma = colorarg(args, 1, 150.0);

        args->color = packlab(clampunit(colorarg(args, 0, 100.0) / 100.0) * 100.0, chroma * huevalue(args->values[2], 0), chroma * huevalue(args->values[2], 1), coloralpha(args));

        return 1;

    }

    if ((open == 3 && buffer_match(text, "hsl", 3)) || (open == 4 && buffer_match(text, "hsla", 4)))
    {

        double hue = number_mod(number_mod(args->values[0], 360.0) + 360.0, 360.0);
        double saturation = (args->values[1] < 0.0) ? 0.0 : args->values[1] / 100.0;
        double lightness = args->values[2] / 100.0;

        args->color = packcolor(hslchannel(hue, saturation, lightness, 0.0), hslchannel(hue, saturation, lightness, 8.0), hslchannel(hue, saturation, lightness, 4.0), coloralpha(args));

        return 1;

    }

    if (open == 3 && buffer_match(text, "hwb", 3))
    {

        args->color = packhwb(args->values[0], colorarg(args, 1, 1.0), colorarg(args, 2, 1.0), coloralpha(args));

        return 1;

    }

    return 0;

}

static struct colorvalue parsecolor(char *text, unsigned int length);

static struct colorvalue parsemixpart(char *text, unsigned int start, unsigned int end, int *percent)
{

    unsigned int stop;

    start = skipspace(text, start, end);

    while (end > start && isspace(text[end - 1]))
        end--;

    stop = end;

    if (stop > start && text[stop - 1] == '%')
    {

        while (stop > start && !isspace(text[stop - 1]))
            stop--;

        *percent = parsenumber(text + stop, end - stop).milli / 1000;

        while (stop > start && isspace(text[stop - 1]))
            stop--;

    }

    return parsecolor(text + start, stop - start);

}

static void mixhue(struct oklab *mixed, struct oklab *a, struct oklab *b, double weight, unsigned int space)
{

    double ca = number_sqrt(a->a * a->a + a->b * a->b);
    double cb = number_sqrt(b->a * b->a + b->b * b->b);
    double ha = number_atan2(a->b, a->a);
    double hb = number_atan2(b->b, b->a);
    double chroma;
    double hue;

    if (ca < 0.0001)
        ha = hb;

    if (cb < 0.0001)
        hb = ha;

    if (space == CSS_SPACE_OKLCHLONGER && hb - ha > 0.0 && hb - ha < NUMBER_PI)
        hb -= 2.0 * NUMBER_PI;
    else if (space == CSS_SPACE_OKLCHLONGER && hb - ha <= 0.0 && hb - ha > -NUMBER_PI)
        hb += 2.0 * NUMBER_PI;
    else if (space == CSS_SPACE_OKLCHINCREASING && hb < ha)
        hb += 2.0 * NUMBER_PI;
    else if (space == CSS_SPACE_OKLCHDECREASING && hb > ha)
        hb -= 2.0 * NUMBER_PI;
    else if (space == CSS_SPACE_OKLCH && hb - ha > NUMBER_PI)
        hb -= 2.0 * NUMBER_PI;
    else if (space == CSS_SPACE_OKLCH && ha - hb > NUMBER_PI)
        hb += 2.0 * NUMBER_PI;

    chroma = (ca * a->alpha * weight + cb * b->alpha * (1.0 - weight)) / mixed->alpha;
    hue = ha * weight + hb * (1.0 - weight);
    mixed->a = chroma * number_cos(hue);
    mixed->b = chroma * number_sin(hue);

}

static unsigned int mixcolors(unsigned int first, unsigned int second, double weight, double scale, unsigned int space)
{

    struct oklab a;
    struct oklab b;
    struct oklab mixed;

    if (space == CSS_SPACE_SRGB)
    {

        a.l = ((first >> 16) & 0xFF) / 255.0;
        a.a = ((first >> 8) & 0xFF) / 255.0;
        a.b = (first & 0xFF) / 255.0;
        a.alpha = ((first >> 24) & 0xFF) / 255.0;
        b.l = ((second >> 16) & 0xFF) / 255.0;
        b.a = ((second >> 8) & 0xFF) / 255.0;
        b.b = (second & 0xFF) / 255.0;
        b.alpha = ((second >> 24) & 0xFF) / 255.0;

    }

    else
    {

        unpackoklab(&a, first);
        unpackoklab(&b, second);

    }

    mixed.alpha = a.alpha * weight + b.alpha * (1.0 - weight);

    if (mixed.alpha > 0.0)
    {

        mixed.l = (a.l * a.alpha * weight + b.l * b.alpha * (1.0 - weight)) / mixed.alpha;
        mixed.a = (a.a * a.alpha * weight + b.a * b.alpha * (1.0 - weight)) / mixed.alpha;
        mixed.b = (a.b * a.alpha * weight + b.b * b.alpha * (1.0 - weight)) / mixed.alpha;

        if (space >= CSS_SPACE_OKLCH)
            mixhue(&mixed, &a, &b, weight, space);

    }

    else
    {

        mixed.l = 0.0;
        mixed.a = 0.0;
        mixed.b = 0.0;

    }

    mixed.alpha *= scale;

    return (space == CSS_SPACE_SRGB) ? packcolor(mixed.l, mixed.a, mixed.b, mixed.alpha) : packoklab(&mixed);

}

static unsigned int parsespace(char *text, unsigned int length)
{

    if (matchword(text, length, "srgb"))
        return CSS_SPACE_SRGB;

    if (matchword(text, length, "oklch") || matchword(text, length, "lch") || matchword(text, length, "hsl") || matchword(text, length, "hwb"))
        return CSS_SPACE_OKLCH;

    return CSS_SPACE_OKLAB;

}

static unsigned int parsehuemethod(char *text, unsigned int length)
{

    if (matchword(text, length, "longer"))
        return CSS_SPACE_OKLCHLONGER;

    if (matchword(text, length, "increasing"))
        return CSS_SPACE_OKLCHINCREASING;

    if (matchword(text, length, "decreasing"))
        return CSS_SPACE_OKLCHDECREASING;

    return CSS_SPACE_OKLCH;

}

unsigned int css_mixcolors(unsigned int first, unsigned int second, unsigned int weight, unsigned int space)
{

    return mixcolors(first, second, weight / 1000.0, 1.0, space);

}

static struct colorvalue parsemix(char *text, unsigned int length)
{

    unsigned int open = buffer_findbyte(text, length, '(');
    unsigned int close = findclose(text, open, length);
    unsigned int first = findstop(text, open + 1, close, ",");
    unsigned int second = findstop(text, first + 1, close, ",");
    unsigned int space = skipspace(text, open + 1, first);
    unsigned int spaceend = first;
    unsigned int method;
    unsigned int mode;
    int p1 = -1;
    int p2 = -1;
    struct colorvalue a;
    struct colorvalue b;
    int weight;
    int total;

    if (close >= length || second >= close)
        return colorvalue(0, 0);

    a = parsemixpart(text, first + 1, second, &p1);
    b = parsemixpart(text, second + 1, close, &p2);

    if (!a.valid || !b.valid || a.value == CSS_CURRENTCOLOR || b.value == CSS_CURRENTCOLOR)
        return colorvalue(0, 0);

    while (spaceend > space && isspace(text[spaceend - 1]))
        spaceend--;

    total = (p1 >= 0 && p2 >= 0) ? p1 + p2 : 100;
    weight = (p1 >= 0 && p2 >= 0 && total > 0) ? p1 * 100 / total : (p1 >= 0) ? p1 : (p2 >= 0) ? 100 - p2 : 50;
    weight = (weight < 0) ? 0 : (weight > 100) ? 100 : weight;
    total = (total > 100) ? 100 : (total < 0) ? 0 : total;

    space = skipspace(text, space + 2, spaceend);
    method = findstop(text, space, spaceend, " ");
    mode = parsespace(text + space, method - space);
    method = skipspace(text, method, spaceend);

    if (mode == CSS_SPACE_OKLCH && method < spaceend)
        mode = parsehuemethod(text + method, findstop(text, method, spaceend, " ") - method);

    return colorvalue(mixcolors(a.value, b.value, weight / 100.0, total / 100.0, mode), 1);

}

static struct colorvalue parsecolor(char *text, unsigned int length)
{

    unsigned int i;

    if (length && text[0] == '#')
    {

        unsigned int digits[8];

        if (length != 4 && length != 5 && length != 7 && length != 9)
            return colorvalue(0, 0);

        for (i = 1; i < length; i++)
        {

            digits[i - 1] = hexdigit(text[i]);

            if (digits[i - 1] > 15)
                return colorvalue(0, 0);

        }

        if (length == 4 || length == 5)
        {

            unsigned int alpha = (length == 5) ? digits[3] * 17 : 255;

            return colorvalue((alpha << 24) | (digits[0] * 17 << 16) | (digits[1] * 17 << 8) | (digits[2] * 17), 1);

        }

        return colorvalue((((length == 9) ? digits[6] * 16 + digits[7] : 255) << 24) | ((digits[0] * 16 + digits[1]) << 16) | ((digits[2] * 16 + digits[3]) << 8) | (digits[4] * 16 + digits[5]), 1);

    }

    if (length > 4 && (buffer_match(text, "rgb(", 4) || buffer_match(text, "rgba(", 5)))
        return parsefunctioncolor(text, length);

    if (length > 4 && (buffer_match(text, "oklab(", 6) || buffer_match(text, "oklch(", 6) || buffer_match(text, "lab(", 4) || buffer_match(text, "lch(", 4) || buffer_match(text, "hwb(", 4) || buffer_match(text, "hsl(", 4) || buffer_match(text, "hsla(", 5) || buffer_match(text, "color(", 6)))
    {

        struct colorargs args;

        return (parsespacecolor(&args, text, length)) ? colorvalue(args.color, 1) : colorvalue(0, 0);

    }

    if (length > 10 && buffer_match(text, "color-mix(", 10))
        return parsemix(text, length);

    if (length > 11 && buffer_match(text, "light-dark(", 11))
        return parsecolor(text + 11, findstop(text, 11, length, ",") - 11);

    if (matchword(text, length, "transparent"))
        return colorvalue(0, 1);

    if (matchword(text, length, "currentcolor"))
        return colorvalue(CSS_CURRENTCOLOR, 1);

    for (i = 0; i < COLORS; i++)
    {

        if (matchword(text, length, colors[i].name))
            return colorvalue(0xFF000000 | colors[i].value, 1);

    }

    return colorvalue(0, 0);

}

static struct span nexttoken(char *text, unsigned int offset)
{

    struct span span;
    unsigned int depth = 0;

    while (text[offset] == ' ' || text[offset] == ',')
        offset++;

    span.start = offset;

    while (text[offset] && (depth || (text[offset] != ' ' && text[offset] != ',')))
    {

        if (text[offset] == '(')
            depth++;

        if (text[offset] == ')' && depth)
            depth--;

        offset++;

    }

    span.length = offset - span.start;

    return span;

}

static unsigned int countspans(char *text, struct span *spans, unsigned int max)
{

    unsigned int count = 0;
    unsigned int offset = 0;

    while (count < max)
    {

        struct span span = nexttoken(text, offset);

        if (!span.length)
            break;

        spans[count++] = span;
        offset = span.start + span.length;

    }

    return count;

}

static unsigned int fontkeyword(struct context *context, char *text, unsigned int length)
{

    unsigned int parent = context->parent->fontsize;

    if (matchword(text, length, "xx-small"))
        return 9;

    if (matchword(text, length, "x-small"))
        return 10;

    if (matchword(text, length, "small"))
        return 13;

    if (matchword(text, length, "medium"))
        return 16;

    if (matchword(text, length, "large"))
        return 18;

    if (matchword(text, length, "x-large"))
        return 24;

    if (matchword(text, length, "xx-large"))
        return 32;

    if (matchword(text, length, "smaller"))
        return parent * 5 / 6;

    if (matchword(text, length, "larger"))
        return parent * 6 / 5;

    return 0;

}

static unsigned int setfontsize(struct context *context, char *text, unsigned int length)
{

    unsigned int size = fontkeyword(context, text, length);

    if (size && !matchword(text, length, "smaller") && !matchword(text, length, "larger"))
        context->style->keyword = 1;

    if (!size)
    {

        struct lengthvalue value = parselength(context, text, length, context->parent->fontsize);

        if (!value.valid || value.length.unit == CSS_UNIT_AUTO || value.length.unit == CSS_UNIT_NONE || value.length.value < 0)
            return 0;

        size = (value.length.unit == CSS_UNIT_PERCENT) ? (unsigned int)roundmilli(value.length.value * (int)context->parent->fontsize / 100) : (unsigned int)value.length.value;

        if (value.length.unit != CSS_UNIT_PERCENT && !(length > 2 && matchword(text + length - 2, 2, "em") && text[length - 3] != 'r'))
            context->style->keyword = 0;

    }

    context->style->fontsize = (!size) ? 0 : (size < 6) ? 6 : (size > 200) ? 200 : size;

    return 1;

}

static void setclip(struct context *context, char *text, unsigned int length)
{

    unsigned int offset = 5;
    unsigned int clipauto = 0;
    short values[CSS_SIDES];
    unsigned int side;

    if (matchword(text, length, "auto"))
    {

        context->style->clipping = 0;

        return;

    }

    if (length < 6 || !buffer_match(text, "rect(", 5) || text[length - 1] != ')')
        return;

    length--;

    for (side = 0; side < CSS_SIDES; side++)
    {

        unsigned int start;
        struct lengthvalue value;

        while (offset < length && (isspace(text[offset]) || text[offset] == ','))
            offset++;

        start = offset;

        while (offset < length && !isspace(text[offset]) && text[offset] != ',')
            offset++;

        if (offset == start)
            return;

        if (matchword(text + start, offset - start, "auto"))
        {

            clipauto |= 1 << side;
            values[side] = 0;

            continue;

        }

        value = parselength(context, text + start, offset - start, context->style->fontsize);

        if (!value.valid || value.length.unit != CSS_UNIT_PX)
            return;

        values[side] = value.length.value;

    }

    while (offset < length && isspace(text[offset]))
        offset++;

    if (offset != length)
        return;

    context->style->clipping = 1;
    context->style->clipauto = clipauto;

    for (side = 0; side < CSS_SIDES; side++)
        context->style->clip[side] = values[side];

}

static unsigned int setlineheight(struct context *context, char *text, unsigned int length)
{

    struct lengthvalue value;
    struct number number;

    if (matchword(text, length, "normal"))
    {

        context->style->lineheight = 0;
        context->style->lineheightfactor = 0;
        context->style->lineheightset = 0;

        return 1;

    }

    number = parsenumber(text, length);

    if (number.length && number.length == length && number.milli >= 0)
    {

        context->style->lineheight = 0;
        context->style->lineheightfactor = (number.milli > 10000) ? 10000 : number.milli;
        context->style->lineheightset = 1;

        return 1;

    }

    value = parselength(context, text, length, context->style->fontsize);

    if (!value.valid || value.length.unit > CSS_UNIT_PERCENT || value.length.value < 0)
        return 0;

    context->style->lineheightfactor = 0;
    context->style->lineheightset = 1;
    context->style->lineheight = (value.length.unit == CSS_UNIT_PERCENT) ? roundmilli(value.length.value * (int)context->style->fontsize / 100) : value.length.value;

    return 1;

}

static unsigned int setweight(struct context *context, char *text, unsigned int length)
{

    struct number number = parsenumber(text, length);

    if (matchword(text, length, "bold") || matchword(text, length, "bolder"))
        context->style->bold = 1;
    else if (matchword(text, length, "normal") || matchword(text, length, "lighter"))
        context->style->bold = 0;
    else if (number.length == length)
        context->style->bold = number.milli >= 600000;
    else
        return 0;

    return 1;

}

static void setfont(struct context *context, char *value)
{

    struct span spans[FONTTOKENS];
    unsigned int count = countspans(value, spans, FONTTOKENS);
    unsigned int size;
    unsigned int i;

    for (size = 0; size < count; size++)
    {

        char *text = value + spans[size].start;
        unsigned int length = buffer_findbyte(text, spans[size].length, '/');
        struct number number = parsenumber(text, length);

        if (number.length && number.length == length)
            continue;

        if (cstring_isdigit(text[0]) || text[0] == '.' || fontkeyword(context, text, length))
            break;

    }

    if (size == count)
        return;

    context->style->bold = 0;
    context->style->italic = 0;
    context->style->lineheight = 0;
    context->style->lineheightfactor = 0;
    context->style->lineheightset = 0;

    for (i = 0; i < size; i++)
    {

        char *text = value + spans[i].start;
        unsigned int length = spans[i].length;

        if (matchword(text, length, "italic") || matchword(text, length, "oblique"))
            context->style->italic = 1;
        else
            setweight(context, text, length);

    }

    {

        char *text = value + spans[size].start;
        unsigned int length = spans[size].length;
        unsigned int slash = buffer_findbyte(text, length, '/');
        unsigned int next = size + 1;

        if (!setfontsize(context, text, slash))
            return;

        if (slash == length && next < count && value[spans[next].start] == '/')
        {

            text = value + spans[next].start;
            length = spans[next].length;
            slash = 0;
            next++;

        }

        if (slash + 1 < length)
        {

            setlineheight(context, text + slash + 1, length - slash - 1);

        }

        else if (slash < length && next < count)
        {

            setlineheight(context, value + spans[next].start, spans[next].length);

            next++;

        }

        context->style->monospace = (next < count) ? getmonospace(value + spans[next].start, spans[count - 1].start + spans[count - 1].length - spans[next].start) : 0;

    }

}

static unsigned int parseflexalign(char *text, unsigned int length)
{

    if (length > 5 && buffer_match(text, "safe ", 5))
        return parseflexalign(text + 5, length - 5);

    if (length > 7 && buffer_match(text, "unsafe ", 7))
        return parseflexalign(text + 7, length - 7);

    if (matchword(text, length, "flex-start") || matchword(text, length, "start") || matchword(text, length, "self-start") || matchword(text, length, "left") || matchword(text, length, "last baseline"))
        return CSS_FLEX_START;

    if (matchword(text, length, "baseline") || matchword(text, length, "first baseline"))
        return CSS_FLEX_BASELINE;

    if (matchword(text, length, "flex-end") || matchword(text, length, "end") || matchword(text, length, "self-end") || matchword(text, length, "right"))
        return CSS_FLEX_END;

    if (matchword(text, length, "center"))
        return CSS_FLEX_CENTER;

    if (matchword(text, length, "stretch"))
        return CSS_FLEX_STRETCH;

    if (matchword(text, length, "space-between"))
        return CSS_FLEX_BETWEEN;

    if (matchword(text, length, "space-around"))
        return CSS_FLEX_AROUND;

    if (matchword(text, length, "space-evenly"))
        return CSS_FLEX_EVENLY;

    if (matchword(text, length, "auto") || matchword(text, length, "normal"))
        return CSS_FLEX_AUTO;

    return 0xFF;

}

static unsigned int isphysicalalign(char *text, unsigned int length)
{

    if (length > 5 && buffer_match(text, "safe ", 5))
        return isphysicalalign(text + 5, length - 5);

    if (length > 7 && buffer_match(text, "unsafe ", 7))
        return isphysicalalign(text + 7, length - 7);

    return matchword(text, length, "start") || matchword(text, length, "end") || matchword(text, length, "left") || matchword(text, length, "right");

}

static unsigned int setbasis(struct context *context, char *text, unsigned int length)
{

    struct lengthvalue value;

    if (matchword(text, length, "auto") || matchword(text, length, "content") || matchword(text, length, "max-content") || matchword(text, length, "fit-content"))
    {

        context->style->basis.unit = CSS_UNIT_AUTO;
        context->style->basis.value = 0;

        return 1;

    }

    if (matchword(text, length, "min-content"))
    {

        context->style->basis.unit = CSS_UNIT_MINCONTENT;
        context->style->basis.value = 0;

        return 1;

    }

    value = parselength(context, text, length, context->style->fontsize);

    if (!value.valid || value.length.unit == CSS_UNIT_AUTO || value.length.value < 0)
        return 0;

    copylength(&context->style->basis, &value.length);

    return 1;

}

static void setflex(struct context *context, char *value)
{

    struct css_style *style = context->style;
    struct span spans[FONTTOKENS];
    unsigned int count = countspans(value, spans, FONTTOKENS);
    unsigned int numbers = 0;
    unsigned int based = 0;
    unsigned short grow;
    unsigned short shrink;
    struct css_length basis;
    unsigned int i;

    if (count == 1 && matchword(value + spans[0].start, spans[0].length, "none"))
    {

        style->grow = 0;
        style->shrink = 0;
        style->basis.unit = CSS_UNIT_AUTO;

        return;

    }

    if (count == 1 && matchword(value + spans[0].start, spans[0].length, "auto"))
    {

        style->grow = 100;
        style->shrink = 100;
        style->basis.unit = CSS_UNIT_AUTO;

        return;

    }

    if (count == 1 && matchword(value + spans[0].start, spans[0].length, "initial"))
    {

        style->grow = 0;
        style->shrink = 100;
        style->basis.unit = CSS_UNIT_AUTO;

        return;

    }

    grow = style->grow;
    shrink = style->shrink;

    copylength(&basis, &style->basis);

    style->grow = 100;
    style->shrink = 100;

    for (i = 0; i < count; i++)
    {

        char *text = value + spans[i].start;
        struct number number = parsenumber(text, spans[i].length);

        if (number.length == spans[i].length && number.milli == 0 && numbers == 2 && !based)
        {

            style->basis.unit = CSS_UNIT_PX;
            style->basis.value = 0;
            based = 1;

        }

        else if (number.length == spans[i].length && (number.milli < 0 || numbers == 2))
        {

            style->grow = grow;
            style->shrink = shrink;

            copylength(&style->basis, &basis);

            return;

        }

        else if (number.length == spans[i].length && number.milli >= 0 && numbers < 2)
        {

            unsigned int factor = (number.milli > 655000) ? 65500 : number.milli / 10;

            if (numbers++)
                style->shrink = factor;
            else
                style->grow = factor;

        }

        else if (!based && setbasis(context, text, spans[i].length))
        {

            based = 1;

        }

        else
        {

            style->grow = grow;
            style->shrink = shrink;

            copylength(&style->basis, &basis);

            return;

        }

    }

    if (!based)
    {

        style->basis.unit = CSS_UNIT_PERCENT;
        style->basis.value = 0;

    }

}

static void setflexflow(struct context *context, char *value)
{

    struct span spans[FONTTOKENS];
    unsigned int count = countspans(value, spans, FONTTOKENS);
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        char *text = value + spans[i].start;
        unsigned int length = spans[i].length;

        if (matchword(text, length, "row") || matchword(text, length, "row-reverse"))
            context->style->column = 0;
        else if (matchword(text, length, "column") || matchword(text, length, "column-reverse"))
            context->style->column = 1;

        if (matchword(text, length, "row") || matchword(text, length, "column"))
            context->style->reverse = 0;
        else if (matchword(text, length, "row-reverse") || matchword(text, length, "column-reverse"))
            context->style->reverse = 1;
        else if (matchword(text, length, "nowrap"))
            context->style->wrap = 0;
        else if (matchword(text, length, "wrap") || matchword(text, length, "wrap-reverse"))
            context->style->wrap = 1;

    }

}

static unsigned int parsedisplay(char *text, unsigned int length)
{

    if (matchword(text, length, "block") || matchword(text, length, "flow-root") || matchword(text, length, "table-caption") || matchword(text, length, "-webkit-box"))
        return CSS_DISPLAY_BLOCK;

    if (matchword(text, length, "grid"))
        return CSS_DISPLAY_GRID;

    if (matchword(text, length, "inline") || matchword(text, length, "contents"))
        return CSS_DISPLAY_INLINE;

    if (matchword(text, length, "inline-block") || matchword(text, length, "-webkit-inline-box") || matchword(text, length, "inline-flex") || matchword(text, length, "inline-grid") || matchword(text, length, "inline-table"))
        return CSS_DISPLAY_INLINEBLOCK;

    if (matchword(text, length, "list-item"))
        return CSS_DISPLAY_LISTITEM;

    if (matchword(text, length, "none") || matchword(text, length, "table-column") || matchword(text, length, "table-column-group"))
        return CSS_DISPLAY_NONE;

    if (matchword(text, length, "table"))
        return CSS_DISPLAY_TABLE;

    if (matchword(text, length, "table-row-group") || matchword(text, length, "table-header-group") || matchword(text, length, "table-footer-group"))
        return CSS_DISPLAY_ROWGROUP;

    if (matchword(text, length, "table-row"))
        return CSS_DISPLAY_ROW;

    if (matchword(text, length, "table-cell"))
        return CSS_DISPLAY_CELL;

    if (matchword(text, length, "flex"))
        return CSS_DISPLAY_FLEX;

    return 0xFF;

}

static unsigned int parseliststyle(char *text, unsigned int length)
{

    if (matchword(text, length, "none"))
        return CSS_LIST_NONE;

    if (matchword(text, length, "disc"))
        return CSS_LIST_DISC;

    if (matchword(text, length, "circle"))
        return CSS_LIST_CIRCLE;

    if (matchword(text, length, "square"))
        return CSS_LIST_SQUARE;

    if (matchword(text, length, "disclosure-closed"))
        return CSS_LIST_DISCLOSURECLOSED;

    if (matchword(text, length, "disclosure-open"))
        return CSS_LIST_DISCLOSUREOPEN;

    if (matchword(text, length, "decimal"))
        return CSS_LIST_DECIMAL;

    if (matchword(text, length, "decimal-leading-zero"))
        return CSS_LIST_DECIMALZERO;

    if (matchword(text, length, "lower-alpha") || matchword(text, length, "lower-latin"))
        return CSS_LIST_LOWERALPHA;

    if (matchword(text, length, "upper-alpha") || matchword(text, length, "upper-latin"))
        return CSS_LIST_UPPERALPHA;

    if (matchword(text, length, "lower-roman"))
        return CSS_LIST_LOWERROMAN;

    if (matchword(text, length, "upper-roman"))
        return CSS_LIST_UPPERROMAN;

    return 0xFF;

}

static unsigned int parseborderstyle(char *text, unsigned int length)
{

    if (matchword(text, length, "none") || matchword(text, length, "hidden"))
        return 0;

    if (matchword(text, length, "solid") || matchword(text, length, "dashed") || matchword(text, length, "dotted") || matchword(text, length, "double") || matchword(text, length, "groove") || matchword(text, length, "ridge") || matchword(text, length, "inset") || matchword(text, length, "outset"))
        return 1;

    return 0xFF;

}

static unsigned int parseborderwidth(struct context *context, char *text, unsigned int length)
{

    struct lengthvalue value;

    if (matchword(text, length, "thin"))
        return 1;

    if (matchword(text, length, "medium"))
        return 3;

    if (matchword(text, length, "thick"))
        return 5;

    value = parselength(context, text, length, context->style->fontsize);

    if (!value.valid || value.length.unit != CSS_UNIT_PX || value.length.value < 0)
        return 0xFFFF;

    return (value.length.value > 255) ? 255 : value.length.value;

}

static void setborderside(struct context *context, unsigned int side, char *value)
{

    struct span spans[4];
    unsigned int count = countspans(value, spans, 4);
    unsigned int width = 3;
    unsigned int style = 0;
    unsigned int color = CSS_CURRENTCOLOR;
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        char *text = value + spans[i].start;
        unsigned int length = spans[i].length;
        unsigned int parsedstyle = parseborderstyle(text, length);
        unsigned int parsedwidth = parseborderwidth(context, text, length);
        struct colorvalue parsedcolor = parsecolor(text, length);

        if (parsedstyle != 0xFF)
            style = parsedstyle;
        else if (parsedwidth != 0xFFFF)
            width = parsedwidth;
        else if (parsedcolor.valid)
            color = parsedcolor.value;
        else
            return;

    }

    context->style->borderwidth[side] = width;
    context->style->borderstyle[side] = style;
    context->style->bordercolor[side] = color;

}

static unsigned int sideindex(unsigned int count, unsigned int side)
{

    switch (count)
    {

    case 1:
        return 0;

    case 2:
        return side % 2;

    case 3:
        return (side == CSS_LEFT) ? 1 : side;

    }

    return side;

}

static void setsides(struct context *context, unsigned int property, char *value)
{

    struct span spans[CSS_SIDES];
    unsigned int count = countspans(value, spans, CSS_SIDES);
    struct css_style *style = context->style;
    unsigned int side;

    if (!count)
        return;

    for (side = 0; side < CSS_SIDES; side++)
    {

        struct span *span = &spans[sideindex(count, side)];
        char *text = value + span->start;

        if (property == PROP_MARGIN || property == PROP_PADDING)
        {

            struct lengthvalue length = parselength(context, text, span->length, style->fontsize);

            if (!length.valid || length.length.unit == CSS_UNIT_NONE || (property == PROP_PADDING && (length.length.unit == CSS_UNIT_AUTO || length.length.value < 0)))
                return;

        }

        else if (property == PROP_BORDERWIDTH)
        {

            if (parseborderwidth(context, text, span->length) == 0xFFFF)
                return;

        }

        else if (property == PROP_BORDERSTYLE)
        {

            if (parseborderstyle(text, span->length) == 0xFF)
                return;

        }

        else if (!parsecolor(text, span->length).valid)
        {

            return;

        }

    }

    for (side = 0; side < CSS_SIDES; side++)
    {

        struct span *span = &spans[sideindex(count, side)];
        char *text = value + span->start;
        struct lengthvalue length = parselength(context, text, span->length, style->fontsize);

        if (property == PROP_MARGIN)
            copylength(&style->margin[side], &length.length);
        else if (property == PROP_PADDING)
            copylength(&style->padding[side], &length.length);
        else if (property == PROP_BORDERWIDTH)
            style->borderwidth[side] = parseborderwidth(context, text, span->length);
        else if (property == PROP_BORDERSTYLE)
            style->borderstyle[side] = parseborderstyle(text, span->length);
        else
            style->bordercolor[side] = parsecolor(text, span->length).value;

    }

}

static void setlength(struct context *context, struct css_length *length, char *value, unsigned int noauto)
{

    struct lengthvalue parsed = parselength(context, value, cstring_length(value), context->style->fontsize);

    if (parsed.valid && parsed.length.value < 0 && cstring_length(value) > 5 && buffer_match(value, "calc(", 5))
        parsed.length.value = 0;

    if (parsed.valid && parsed.length.value >= 0 && !(noauto && parsed.length.unit == CSS_UNIT_AUTO))
        copylength(length, &parsed.length);

}

static void setclippath(struct context *context, char *value, unsigned int length)
{

    struct span spans[CSS_SIDES + 1];
    char token[EXPANDSIZE];
    unsigned int close;
    unsigned int count;
    unsigned int side;

    context->style->clippath = 0;

    if (length < 7 || !buffer_match(value, "inset(", 6) || length >= EXPANDSIZE)
        return;

    close = findclose(value, 5, length);

    if (close >= length)
        return;

    buffer_copy(token, value + 6, close - 6);

    token[close - 6] = '\0';
    count = countspans(token, spans, CSS_SIDES + 1);

    for (side = 0; side < count; side++)
    {

        if (matchword(token + spans[side].start, spans[side].length, "round"))
            break;

    }

    count = side;

    if (!count || count > CSS_SIDES)
        return;

    for (side = 0; side < count; side++)
        token[spans[side].start + spans[side].length] = '\0';

    for (side = 0; side < CSS_SIDES; side++)
    {

        unsigned int index = (count == 1) ? 0 : (count == 2) ? side % 2 : (count == 3) ? ((side == CSS_LEFT) ? 1 : side) : side;

        context->style->clippathinset[side].unit = CSS_UNIT_NONE;

        setlength(context, &context->style->clippathinset[side], token + spans[index].start, 1);

        if (context->style->clippathinset[side].unit != CSS_UNIT_PX && context->style->clippathinset[side].unit != CSS_UNIT_PERCENT)
            return;

    }

    context->style->clippath = 1;

}

static void setheight(struct context *context, struct css_length *length, char *value, unsigned int noauto)
{

    unsigned int count = cstring_length(value);

    if (matchword(value, count, "stretch") || matchword(value, count, "-webkit-fill-available") || matchword(value, count, "-moz-available"))
    {

        length->unit = CSS_UNIT_STRETCH;
        length->value = 0;
        length->offset = 0;
        length->limits = 0;

    }

    else
    {

        setlength(context, length, value, noauto);

    }

}

static unsigned int isgradient(char *text, unsigned int length)
{

    if (length > 8 && buffer_match(text, "-webkit-", 8))
    {

        text += 8;
        length -= 8;

    }

    if (length > 10 && buffer_match(text, "repeating-", 10))
    {

        text += 10;
        length -= 10;

    }

    return (length > 16 && buffer_match(text, "linear-gradient(", 16)) || (length > 16 && buffer_match(text, "radial-gradient(", 16)) || (length > 15 && buffer_match(text, "conic-gradient(", 15));

}

static int parsepercent(char *text, unsigned int length, int fallback)
{

    struct number number = parsenumber(text, length);

    if (matchword(text, length, "left") || matchword(text, length, "top"))
        return 0;

    if (matchword(text, length, "center"))
        return 500;

    if (matchword(text, length, "right") || matchword(text, length, "bottom"))
        return 1000;

    if (number.length && number.length + 1 == length && text[number.length] == '%')
        return number.milli / 100;

    if (number.length == length && !number.milli)
        return 0;

    return fallback;

}

static int parseangle(char *text, unsigned int length)
{

    struct number number = parsenumber(text, length);
    unsigned int horizontal = contains(text, length, "left") ? 270 : contains(text, length, "right") ? 90 : 0;
    unsigned int vertical = contains(text, length, "top") ? 1 : contains(text, length, "bottom") ? 2 : 0;

    if (number.length && matchword(text + number.length, length - number.length, "deg"))
        return roundmilli(number.milli);

    if (number.length && matchword(text + number.length, length - number.length, "turn"))
        return roundmilli(number.milli * 360);

    if (length < 3 || !buffer_match(text, "to ", 3))
        return -1;

    if (!vertical)
        return horizontal;

    if (!horizontal)
        return (vertical == 1) ? 0 : 180;

    if (vertical == 1)
        return (horizontal == 90) ? 45 : 315;

    return (horizontal == 90) ? 135 : 225;

}

static void parseshape(struct css_gradient *gradient, char *text)
{

    struct span spans[GRADIENTARGS];
    unsigned int count = countspans(text, spans, GRADIENTARGS);
    unsigned int at = count;
    unsigned int sizes = 0;
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        char *token = text + spans[i].start;
        unsigned int length = spans[i].length;

        if (matchword(token, length, "at"))
        {

            at = i;

            break;

        }

        if (parsepercent(token, length, -1) >= 0 && sizes < 2)
        {

            if (sizes == 0)
                gradient->width = gradient->height = parsepercent(token, length, -1);
            else
                gradient->height = parsepercent(token, length, -1);

            sizes++;

        }

    }

    if (at + 1 < count)
        gradient->x = parsepercent(text + spans[at + 1].start, spans[at + 1].length, 500);

    if (at + 2 < count)
        gradient->y = parsepercent(text + spans[at + 2].start, spans[at + 2].length, 500);

}

static void addstop(struct css_gradient *gradient, unsigned int color, int position, unsigned int pixels)
{

    if (gradient->count < CSS_STOPS)
    {

        gradient->stops[gradient->count].color = color;
        gradient->stops[gradient->count].position = position;
        gradient->stops[gradient->count].pixels = pixels;
        gradient->count++;

    }

}

static unsigned int islegacycolor(char *text, unsigned int length)
{

    return !(length > 4 && (buffer_match(text, "oklab(", 6) || buffer_match(text, "oklch(", 6) || buffer_match(text, "lab(", 4) || buffer_match(text, "lch(", 4) || buffer_match(text, "color(", 6) || buffer_match(text, "color-mix(", 10)));

}

static unsigned int parsestop(struct context *context, struct css_gradient *gradient, char *text, unsigned int length)
{

    struct span spans[3];
    char token[EXPANDSIZE];
    struct colorvalue color;
    unsigned int count;
    unsigned int i;

    if (length >= EXPANDSIZE)
        return 0;

    buffer_copy(token, text, length);

    token[length] = '\0';
    count = countspans(token, spans, 3);
    color = (count) ? parsecolor(token + spans[0].start, spans[0].length) : colorvalue(0, 0);

    if (!color.valid)
        return 0;

    if (color.value == CSS_CURRENTCOLOR)
        color.value = context->style->color;

    if (count == 1)
        addstop(gradient, color.value, -1, 0);

    for (i = 1; i < count; i++)
    {

        struct css_length position;

        position.unit = CSS_UNIT_NONE;
        position.value = 0;
        token[spans[i].start + spans[i].length] = '\0';

        setlength(context, &position, token + spans[i].start, 1);

        if (gradient->conic && parseangle(token + spans[i].start, spans[i].length) >= 0)
            addstop(gradient, color.value, parseangle(token + spans[i].start, spans[i].length) * 1000 / 360, 0);
        else if (position.unit == CSS_UNIT_PX && position.value)
            addstop(gradient, color.value, position.value, 1);
        else
            addstop(gradient, color.value, parsepercent(token + spans[i].start, spans[i].length, -1), 0);

    }

    return (islegacycolor(token + spans[0].start, spans[0].length)) ? 1 : 2;

}

static unsigned int parseinterpolation(struct css_gradient *gradient, char *text, unsigned int length, char *rest)
{

    struct span spans[INTERPOLATIONSPANS];
    char source[EXPANDSIZE];
    unsigned int count;
    unsigned int found = 0;
    unsigned int used = 0;
    unsigned int i;

    rest[0] = '\0';

    if (length >= EXPANDSIZE)
        return 0;

    buffer_copy(source, text, length);

    source[length] = '\0';
    count = countspans(source, spans, INTERPOLATIONSPANS);

    for (i = 0; i < count; i++)
    {

        if (matchword(source + spans[i].start, spans[i].length, "in") && i + 1 < count)
        {

            gradient->space = parsespace(source + spans[i + 1].start, spans[i + 1].length);
            found = 1;
            i++;

            if (gradient->space == CSS_SPACE_OKLCH && i + 2 < count && matchword(source + spans[i + 2].start, spans[i + 2].length, "hue"))
            {

                gradient->space = parsehuemethod(source + spans[i + 1].start, spans[i + 1].length);
                i += 2;

            }

            continue;

        }

        if (used)
            rest[used++] = ' ';

        buffer_copy(rest + used, source + spans[i].start, spans[i].length);

        used += spans[i].length;

    }

    rest[used] = '\0';

    return found;

}

static unsigned int matchprefix(char *text, unsigned int length, char *prefix)
{

    unsigned int prefixlength = cstring_length(prefix);

    return length >= prefixlength && buffer_match(text, prefix, prefixlength);

}

static void parseconic(struct css_gradient *gradient, char *text, unsigned int length)
{

    char shape[EXPANDSIZE];
    struct span spans[INTERPOLATIONSPANS];
    unsigned int count;
    unsigned int i;

    if (length >= EXPANDSIZE)
        return;

    buffer_copy(shape, text, length);

    shape[length] = '\0';
    count = countspans(shape, spans, INTERPOLATIONSPANS);

    for (i = 0; i + 1 < count; i++)
    {

        if (matchword(shape + spans[i].start, spans[i].length, "from") && parseangle(shape + spans[i + 1].start, spans[i + 1].length) >= 0)
            gradient->angle = parseangle(shape + spans[i + 1].start, spans[i + 1].length);

    }

    parseshape(gradient, shape);

}

static unsigned int parsegradient(struct context *context, char *text, unsigned int length)
{

    struct css_sheet *sheet = context->sheet;
    struct css_gradient *gradient;
    unsigned int open = buffer_findbyte(text, length, '(');
    unsigned int close = findclose(text, open, length);
    unsigned int start = open + 1;
    unsigned int first = 1;
    unsigned int interpolated = 0;
    unsigned int modern = 0;

    if (sheet->gradientcount >= CSS_GRADIENTS || close >= length)
        return 0;

    gradient = &sheet->gradients[sheet->gradientcount];
    gradient->radial = contains(text, open, "radial");
    gradient->conic = contains(text, open, "conic");
    gradient->repeating = contains(text, open, "repeating");
    gradient->space = CSS_SPACE_SRGB;
    gradient->count = 0;
    gradient->angle = (gradient->conic) ? 0 : 180;
    gradient->x = 500;
    gradient->y = 500;
    gradient->width = 707;
    gradient->height = 707;

    while (start < close)
    {

        unsigned int stop = findstop(text, start, close, ",");
        char rest[EXPANDSIZE];
        unsigned int added = 0;

        start = skipspace(text, start, stop);

        if (first && parseinterpolation(gradient, text + start, stop - start, rest))
        {

            unsigned int restlength = cstring_length(rest);

            interpolated = 1;

            if (restlength && gradient->conic)
                parseconic(gradient, rest, restlength);
            else if (restlength && !gradient->radial && parseangle(rest, restlength) >= 0)
                gradient->angle = parseangle(rest, restlength);
            else if (restlength && gradient->radial)
                parseshape(gradient, rest);

        }

        else if (first && gradient->conic && (matchprefix(text + start, stop - start, "from ") || matchprefix(text + start, stop - start, "at ")))
        {

            parseconic(gradient, text + start, stop - start);

        }

        else if (first && !gradient->radial && !gradient->conic && parseangle(text + start, stop - start) >= 0)
        {

            gradient->angle = parseangle(text + start, stop - start);

        }

        else if (!(added = parsestop(context, gradient, text + start, stop - start)))
        {

            if (!first || !(gradient->radial || gradient->conic))
                return 0;

            if (stop - start < EXPANDSIZE)
            {

                char shape[EXPANDSIZE];

                buffer_copy(shape, text + start, stop - start);

                shape[stop - start] = '\0';

                parseshape(gradient, shape);

            }

        }

        if (added == 2)
            modern = 1;

        first = 0;
        start = stop + 1;

    }

    if (gradient->count < 2)
        return 0;

    if (modern && !interpolated)
        gradient->space = CSS_SPACE_OKLAB;

    return ++sheet->gradientcount;

}

static unsigned int storeurl(struct context *context, char *text, unsigned int length)
{

    struct css_sheet *sheet = context->sheet;
    unsigned int start = 4;
    unsigned int end = length;
    unsigned int url;

    if (end && text[end - 1] == ')')
        end--;

    while (start < end && (isspace(text[start]) || text[start] == '"' || text[start] == '\''))
        start++;

    while (end > start && (isspace(text[end - 1]) || text[end - 1] == '"' || text[end - 1] == '\''))
        end--;

    if (end == start || sheet->urltextcount + end - start + 1 > CSS_URLTEXT)
        return 0;

    buffer_copy(sheet->urltext + sheet->urltextcount, text + start, end - start);

    url = sheet->urltextcount + 1;
    sheet->urltextcount += end - start;
    sheet->urltext[sheet->urltextcount++] = '\0';

    return url;

}

static unsigned int bgkeyword(char *text, unsigned int length, unsigned int *vertical)
{

    vertical[0] = matchword(text, length, "top") || matchword(text, length, "bottom");

    if (matchword(text, length, "left") || matchword(text, length, "top"))
        return 1;

    if (matchword(text, length, "center"))
        return 50001;

    if (matchword(text, length, "right") || matchword(text, length, "bottom"))
        return 100001;

    return 0;

}

static void setbgposition(struct context *context, struct css_length *x, struct css_length *y, struct span *spans, unsigned int count, char *value)
{

    unsigned int filled = 0;
    unsigned int i;

    for (i = 0; i < count && i < 4; i++)
    {

        char *text = value + spans[i].start;
        unsigned int vertical = 0;
        unsigned int keyword = bgkeyword(text, spans[i].length, &vertical);
        unsigned int axis = (vertical) ? 1 : (filled & 1) ? 1 : 0;
        struct css_length *position = (axis) ? y : x;

        if (keyword)
        {

            position->unit = CSS_UNIT_PERCENT;
            position->value = keyword - 1;
            position->offset = 0;
            position->limits = 0;

            if (keyword != 50001 && count >= 3 && i + 1 < count && !bgkeyword(value + spans[i + 1].start, spans[i + 1].length, &vertical))
            {

                struct lengthvalue length = parselength(context, value + spans[i + 1].start, spans[i + 1].length, context->style->fontsize);

                vertical = (keyword - 1 == 0) ? 0 : 1;

                if (length.valid && length.length.unit == CSS_UNIT_PX)
                {

                    position->offset = (vertical) ? -length.length.value : length.length.value;

                    i++;

                }

            }

        }

        else
        {

            struct lengthvalue length = parselength(context, text, spans[i].length, context->style->fontsize);

            if (!length.valid)
                continue;

            copylength(position, &length.length);

        }

        filled |= 1 << axis;

    }

    if (filled == 1)
    {

        y->unit = CSS_UNIT_PERCENT;
        y->value = 50000;

    }

    if (filled == 2)
    {

        x->unit = CSS_UNIT_PERCENT;
        x->value = 50000;

    }

}

static void setbgaxis(struct context *context, unsigned int axis, char *value, unsigned int length)
{

    unsigned int vertical = 0;
    unsigned int keyword = bgkeyword(value, length, &vertical);
    struct lengthvalue parsed;

    if (keyword)
    {

        if (vertical != axis && keyword != 50001)
            return;

        context->style->bgposition[axis].unit = CSS_UNIT_PERCENT;
        context->style->bgposition[axis].value = keyword - 1;
        context->style->bgposition[axis].offset = 0;
        context->style->bgposition[axis].limits = 0;

        return;

    }

    parsed = parselength(context, value, length, context->style->fontsize);

    if (parsed.valid)
        copylength(&context->style->bgposition[axis], &parsed.length);

}

static unsigned int setbgsize(struct context *context, struct css_length *w, struct css_length *h, struct span *spans, unsigned int count, char *value)
{

    unsigned int mode = CSS_SIZE_AUTO;
    unsigned int i;

    if (count && matchword(value + spans[0].start, spans[0].length, "cover"))
        return CSS_SIZE_COVER;

    if (count && matchword(value + spans[0].start, spans[0].length, "contain"))
        return CSS_SIZE_CONTAIN;

    for (i = 0; i < count && i < 2; i++)
    {

        struct css_length *size = (i) ? h : w;
        struct lengthvalue length = parselength(context, value + spans[i].start, spans[i].length, context->style->fontsize);

        if (length.valid)
        {

            copylength(size, &length.length);

            mode = CSS_SIZE_LENGTH;

        }

        else
        {

            size->unit = CSS_UNIT_AUTO;

        }

    }

    if (count == 1)
        h->unit = CSS_UNIT_AUTO;

    return mode;

}

static unsigned int parserepeat(char *text, unsigned int length)
{

    if (matchword(text, length, "no-repeat"))
        return 0;

    if (matchword(text, length, "repeat-x"))
        return CSS_REPEAT_X;

    if (matchword(text, length, "repeat-y"))
        return CSS_REPEAT_Y;

    if (matchword(text, length, "repeat") || matchword(text, length, "space") || matchword(text, length, "round"))
        return CSS_REPEAT_X | CSS_REPEAT_Y;

    return 0xFF;

}

static void resetbackground(struct css_style *style)
{

    style->bgurl = 0;
    style->bgsizemode = CSS_SIZE_AUTO;
    style->bgrepeat = CSS_REPEAT_X | CSS_REPEAT_Y;
    style->bgposition[0].unit = CSS_UNIT_PERCENT;
    style->bgposition[0].value = 0;
    style->bgposition[1].unit = CSS_UNIT_PERCENT;
    style->bgposition[1].value = 0;

}

static void resetmask(struct css_layer *mask)
{

    mask->url = 0;
    mask->sizemode = CSS_SIZE_AUTO;
    mask->repeat = CSS_REPEAT_X | CSS_REPEAT_Y;
    mask->position[0].unit = CSS_UNIT_PERCENT;
    mask->position[0].value = 0;
    mask->position[1].unit = CSS_UNIT_PERCENT;
    mask->position[1].value = 0;

}

static void setmask(struct context *context, char *value)
{

    struct css_layer *mask = &context->style->mask;
    struct span spans[12];
    unsigned int count = countspans(value, spans, 12);
    struct span positions[4];
    unsigned int positioncount = 0;
    struct span sizes[2];
    unsigned int sizecount = 0;
    unsigned int insize = 0;
    unsigned int vertical;
    unsigned int i;

    resetmask(mask);

    for (i = 0; i < count; i++)
    {

        char *text = value + spans[i].start;
        unsigned int length = spans[i].length;
        unsigned int slash = buffer_findbyte(text, length, '/');

        if (length > 4 && buffer_match(text, "url(", 4))
        {

            mask->url = storeurl(context, text, length);
            mask->base = context->base;

            continue;

        }

        if (slash < length)
        {

            if (slash && positioncount < 4)
            {

                positions[positioncount].start = spans[i].start;
                positions[positioncount++].length = slash;

            }

            if (slash + 1 < length && sizecount < 2)
            {

                sizes[sizecount].start = spans[i].start + slash + 1;
                sizes[sizecount++].length = length - slash - 1;

            }

            insize = 1;

            continue;

        }

        if (parserepeat(text, length) != 0xFF)
        {

            mask->repeat = parserepeat(text, length);
            insize = 0;

            continue;

        }

        if (insize && sizecount < 2)
        {

            sizes[sizecount].start = spans[i].start;
            sizes[sizecount++].length = length;

            continue;

        }

        if ((bgkeyword(text, length, &vertical) || cstring_isdigit(text[0]) || text[0] == '-' || text[0] == '.') && positioncount < 4)
        {

            positions[positioncount].start = spans[i].start;
            positions[positioncount++].length = length;

        }

    }

    if (positioncount)
        setbgposition(context, &mask->position[0], &mask->position[1], positions, positioncount, value);

    if (sizecount)
        mask->sizemode = setbgsize(context, &mask->size[0], &mask->size[1], sizes, sizecount, value);

}

static void setbackground(struct context *context, char *value, unsigned int image)
{

    struct span spans[12];
    unsigned int count = countspans(value, spans, 12);
    unsigned int color = 0;
    unsigned int gradient = 0;
    unsigned int layers = 0;
    unsigned int url = 0;
    unsigned int top = 0;
    struct span positions[4];
    unsigned int positioncount = 0;
    struct span sizes[2];
    unsigned int sizecount = 0;
    unsigned int insize = 0;
    unsigned int i;

    if (!image)
        resetbackground(context->style);
    else
        context->style->bgurl = 0;

    for (i = 0; i < count; i++)
    {

        char *text = value + spans[i].start;
        unsigned int length = spans[i].length;
        unsigned int slash = buffer_findbyte(text, length, '/');
        struct colorvalue parsed = parsecolor(text, length);

        if (length > 4 && buffer_match(text, "url(", 4))
        {

            context->style->bgurl = storeurl(context, text, length);
            context->style->bgbase = context->base;

            url = 1;
            top = (gradient) ? 1 : 0;

            continue;

        }

        if (isgradient(text, length))
        {

            unsigned int parsed = parsegradient(context, text, length);

            if (parsed && !gradient)
                gradient = parsed;

            if (parsed && parsed == gradient + layers)
                layers++;

            continue;

        }

        if (image)
            continue;

        if (slash < length && !parsed.valid)
        {

            if (slash && positioncount < 4)
            {

                positions[positioncount].start = spans[i].start;
                positions[positioncount++].length = slash;

            }

            if (slash + 1 < length && sizecount < 2)
            {

                sizes[sizecount].start = spans[i].start + slash + 1;
                sizes[sizecount++].length = length - slash - 1;

            }

            insize = 1;

            continue;

        }

        if (parserepeat(text, length) != 0xFF)
        {

            context->style->bgrepeat = parserepeat(text, length);

            continue;

        }

        if (parsed.valid)
        {

            color = (parsed.value == CSS_CURRENTCOLOR) ? context->style->color : parsed.value;

            continue;

        }

        if (insize && sizecount < 2)
        {

            sizes[sizecount++] = spans[i];

            continue;

        }

        if (positioncount < 4)
            positions[positioncount++] = spans[i];

    }

    if (!image)
    {

        context->style->background = color;

        if (positioncount)
            setbgposition(context, &context->style->bgposition[0], &context->style->bgposition[1], positions, positioncount, value);

        if (sizecount)
            context->style->bgsizemode = setbgsize(context, &context->style->bgsize[0], &context->style->bgsize[1], sizes, sizecount, value);

    }

    context->style->gradient = gradient;
    context->style->gradientlayers = layers;
    context->style->gradienttop = url && top;

}

static unsigned int parsedecorationstyle(char *text, unsigned int length)
{

    if (matchword(text, length, "solid"))
        return CSS_DECORATIONSTYLE_SOLID;

    if (matchword(text, length, "dotted"))
        return CSS_DECORATIONSTYLE_DOTTED;

    if (matchword(text, length, "dashed"))
        return CSS_DECORATIONSTYLE_DASHED;

    if (matchword(text, length, "double"))
        return CSS_DECORATIONSTYLE_DOUBLE;

    if (matchword(text, length, "wavy"))
        return CSS_DECORATIONSTYLE_WAVY;

    return 0xFF;

}

static void setdecoration(struct context *context, unsigned int property, char *value)
{

    struct span spans[4];
    unsigned int count = countspans(value, spans, 4);
    unsigned int decoration = 0;
    unsigned int i;

    if (property == PROP_TEXTDECORATION)
    {

        context->style->decorationcolor = CSS_CURRENTCOLOR;
        context->style->decorationstyle = CSS_DECORATIONSTYLE_SOLID;

    }

    for (i = 0; i < count; i++)
    {

        char *text = value + spans[i].start;
        struct colorvalue color;

        if (matchword(text, spans[i].length, "underline"))
            decoration |= CSS_DECORATION_UNDERLINE;

        if (matchword(text, spans[i].length, "line-through"))
            decoration |= CSS_DECORATION_LINETHROUGH;

        if (property != PROP_TEXTDECORATION)
            continue;

        if (parsedecorationstyle(text, spans[i].length) != 0xFF)
            context->style->decorationstyle = parsedecorationstyle(text, spans[i].length);

        color = parsecolor(text, spans[i].length);

        if (color.valid)
            context->style->decorationcolor = color.value;

    }

    context->style->decoration = decoration;

}

static void setunderlineoffset(struct context *context, char *value, unsigned int length)
{

    struct lengthvalue parsed;

    if (matchword(value, length, "auto"))
    {

        context->style->underlineoffsetset = 0;

        return;

    }

    parsed = parselength(context, value, length, context->style->fontsize);

    if (!parsed.valid || parsed.length.unit != CSS_UNIT_PX)
        return;

    context->style->underlineoffset = parsed.length.value;
    context->style->underlineoffsetset = 1;

}

static int gaplength(struct context *context, char *text, unsigned int length, struct css_length *size)
{

    struct lengthvalue gap = parselength(context, text, length, context->style->fontsize);

    size->unit = CSS_UNIT_NONE;

    if (matchword(text, length, "normal"))
        return 0;

    if (gap.valid && gap.length.unit == CSS_UNIT_PERCENT && gap.length.value > 0)
        copylength(size, &gap.length);

    return (gap.valid && gap.length.unit == CSS_UNIT_PX && gap.length.value > 0) ? gap.length.value : 0;

}

struct tracksize
{

    unsigned int kind;
    int value;
    unsigned int valid;

};

struct linepart
{

    unsigned int start;
    unsigned int end;

};

static unsigned int hashname(char *text, unsigned int length)
{

    unsigned int hash = 2166136261u;
    unsigned int i;

    for (i = 0; i < length; i++)
        hash = (hash ^ (unsigned char)text[i]) * 16777619u;

    return (hash) ? hash : 1;

}

static struct css_grid *getgrid(struct context *context)
{

    struct css_sheet *sheet = context->sheet;
    struct css_grid *grid;

    if (context->style->grid)
        return &sheet->grids[context->style->grid - 1];

    if (sheet->gridcount >= CSS_GRIDS)
        return 0;

    grid = &sheet->grids[sheet->gridcount++];

    buffer_clear(grid, sizeof (struct css_grid));

    context->style->grid = sheet->gridcount;

    return grid;

}

static struct tracksize parsetracksize(struct context *context, char *text, unsigned int length)
{

    struct tracksize size;
    struct lengthvalue parsed;

    size.kind = CSS_TRACK_AUTO;
    size.value = 0;
    size.valid = 1;

    if (matchword(text, length, "auto"))
        return size;

    size.kind = (matchword(text, length, "min-content")) ? CSS_TRACK_MINCONTENT : (matchword(text, length, "max-content")) ? CSS_TRACK_MAXCONTENT : CSS_TRACK_AUTO;

    if (size.kind != CSS_TRACK_AUTO)
        return size;

    if (length > 2 && text[length - 2] == 'f' && text[length - 1] == 'r')
    {

        struct number number = parsenumber(text, length - 2);

        size.kind = CSS_TRACK_FR;
        size.value = number.milli;
        size.valid = number.length == length - 2;

        return size;

    }

    parsed = parselength(context, text, length, context->style->fontsize);
    size.kind = (parsed.length.unit == CSS_UNIT_PERCENT) ? CSS_TRACK_PERCENT : CSS_TRACK_PX;
    size.value = parsed.length.value;
    size.valid = parsed.valid && parsed.length.unit <= CSS_UNIT_PERCENT;

    if (parsed.length.limits)
    {

        size.kind = CSS_TRACK_PX;
        size.value = (parsed.length.limits & CSS_LIMIT_HIGH) ? parsed.length.high : parsed.length.low;

    }

    return size;

}

static struct css_track parsetrack(struct context *context, char *text, unsigned int length)
{

    struct css_track track;
    struct tracksize low;
    struct tracksize high;

    if (length > 7 && (buffer_match(text, "minmax(", 7) || buffer_match(text, "fit-content(", 12)))
    {

        unsigned int open = buffer_findbyte(text, length, '(');
        unsigned int close = findclose(text, open, length);
        unsigned int comma = findstop(text, open + 1, close, ",");
        unsigned int start = skipspace(text, comma + 1, close);

        if (text[0] == 'f')
        {

            low.kind = CSS_TRACK_AUTO;
            low.value = 0;
            low.valid = 1;
            high = parsetracksize(context, text + skipspace(text, open + 1, close), close - skipspace(text, open + 1, close));

        }

        else
        {

            low = parsetracksize(context, text + skipspace(text, open + 1, comma), comma - skipspace(text, open + 1, comma));
            high = parsetracksize(context, text + start, close - start);

        }

    }

    else
    {

        low = parsetracksize(context, text, length);
        high = low;

        if (low.kind == CSS_TRACK_FR)
            low.kind = CSS_TRACK_AUTO;

    }

    track.minkind = (low.valid) ? low.kind : CSS_TRACK_AUTO;
    track.minvalue = low.value;
    track.maxkind = (high.valid) ? high.kind : CSS_TRACK_AUTO;
    track.maxvalue = high.value;

    return track;

}

static unsigned int addtracks(struct context *context, struct css_grid *grid, struct css_track *tracks, unsigned int count, char *value, unsigned int columns)
{

    struct span spans[CSS_TRACKS * 2];
    unsigned int total = countspans(value, spans, CSS_TRACKS * 2);
    unsigned int naming = 0;
    unsigned int i;

    for (i = 0; i < total; i++)
    {

        char *text = value + spans[i].start;
        unsigned int length = spans[i].length;

        if (text[0] == '[' || naming)
        {

            naming = text[length - 1] != ']';

            continue;

        }

        if (length > 7 && buffer_match(text, "repeat(", 7))
        {

            unsigned int close = findclose(text, 6, length);
            unsigned int comma = findstop(text, 7, close, ",");
            unsigned int start = skipspace(text, comma + 1, close);
            char inner[VALUESIZE];
            unsigned int times;

            if (comma >= close || close - start >= VALUESIZE)
                continue;

            buffer_copy(inner, text + start, close - start);

            inner[close - start] = '\0';

            if (columns && (buffer_match(text + 7, "auto-fill", 9) || buffer_match(text + 7, "auto-fit", 8)))
            {

                grid->repeat = (text[12] == 'f' && text[13] == 'i' && text[14] == 't') ? CSS_REPEAT_FIT : CSS_REPEAT_FILL;
                tracks[0] = parsetrack(context, inner, close - start);

                return 1;

            }

            for (times = cstring_read_value(text + 7, comma - 7, 10); times && count < CSS_TRACKS; times--)
                count = addtracks(context, grid, tracks, count, inner, 0);

            continue;

        }

        if (count < CSS_TRACKS)
            tracks[count++] = parsetrack(context, text, length);

    }

    return count;

}

static void settracks(struct context *context, char *value, unsigned int columns)
{

    struct css_grid *grid = getgrid(context);

    if (!grid)
        return;

    if (columns)
    {

        grid->repeat = CSS_REPEAT_NONE;
        grid->columncount = (matchword(value, cstring_length(value), "none")) ? 0 : addtracks(context, grid, grid->columns, 0, value, 1);

    }

    else
    {

        grid->rowcount = (matchword(value, cstring_length(value), "none")) ? 0 : addtracks(context, grid, grid->rows, 0, value, 0);

    }

}

static void setautotracks(struct context *context, char *value, unsigned int columns)
{

    struct css_grid *grid = getgrid(context);
    struct span spans[1];

    if (!grid || !countspans(value, spans, 1))
        return;

    if (columns)
        grid->autocolumn = parsetrack(context, value + spans[0].start, spans[0].length);
    else
        grid->autorow = parsetrack(context, value + spans[0].start, spans[0].length);

}

static void setautoflow(struct context *context, char *value)
{

    struct css_grid *grid = getgrid(context);
    struct span spans[2];
    unsigned int count = countspans(value, spans, 2);
    unsigned int i;

    if (!grid)
        return;

    grid->flow = 0;

    for (i = 0; i < count; i++)
    {

        if (matchword(value + spans[i].start, spans[i].length, "column"))
            grid->flow |= CSS_GRIDFLOW_COLUMN;

        if (matchword(value + spans[i].start, spans[i].length, "dense"))
            grid->flow |= CSS_GRIDFLOW_DENSE;

    }

}

static void setareas(struct context *context, char *value)
{

    struct css_grid *grid = getgrid(context);
    unsigned int i = 0;

    if (!grid)
        return;

    grid->arearows = 0;
    grid->areacolumns = 0;

    while (value[i])
    {

        char quote = value[i++];
        unsigned int column = 0;

        if (quote != '"' && quote != '\'')
            continue;

        while (value[i] && value[i] != quote)
        {

            unsigned int start = i;

            while (value[i] && value[i] != quote && !isspace(value[i]))
                i++;

            if (i > start && grid->arearows < CSS_TRACKS && column < CSS_TRACKS)
                grid->areas[grid->arearows][column++] = (value[start] == '.') ? 0 : hashname(value + start, i - start);

            while (value[i] && isspace(value[i]))
                i++;

        }

        if (value[i])
            i++;

        if (grid->arearows < CSS_TRACKS)
            grid->arearows++;

        grid->areacolumns = (column > grid->areacolumns) ? column : grid->areacolumns;

    }

}

static void setgridtemplate(struct context *context, char *value)
{

    char areas[TEMPLATESIZE];
    char rows[TEMPLATESIZE];
    unsigned int arealength = 0;
    unsigned int rowlength = 0;
    unsigned int depth = 0;
    unsigned int quoted = 0;
    unsigned int slash = 0;
    unsigned int i;

    if (matchword(value, cstring_length(value), "none"))
    {

        settracks(context, value, 0);
        settracks(context, value, 1);
        setareas(context, value);

        return;

    }

    for (i = 0; value[i] && !slash; i++)
    {

        if (value[i] == '(')
            depth++;
        else if (value[i] == ')' && depth)
            depth--;
        else if (value[i] == '/' && !depth)
            slash = i;

        if (value[i] == '"' || value[i] == '\'')
            quoted = 1;

    }

    if (!slash)
        return;

    if (!quoted)
    {

        buffer_copy(rows, value, slash);

        rows[slash] = '\0';

        settracks(context, rows, 0);
        settracks(context, value + slash + 1, 1);

        return;

    }

    for (i = 0; i < slash && arealength + 8 < TEMPLATESIZE && rowlength + 8 < TEMPLATESIZE;)
    {

        if (value[i] == '"' || value[i] == '\'')
        {

            char quote = value[i];
            unsigned int start = i;
            unsigned int j;

            for (i++; i < slash && value[i] != quote; i++);

            if (i < slash)
                i++;

            if (arealength + (i - start) + 2 >= TEMPLATESIZE)
                break;

            buffer_copy(areas + arealength, value + start, i - start);

            arealength += i - start;
            areas[arealength++] = ' ';

            for (j = i; j < slash && isspace(value[j]); j++);

            if (j >= slash || value[j] == '"' || value[j] == '\'')
            {

                buffer_copy(rows + rowlength, "auto ", 5);

                rowlength += 5;

            }

        }

        else if (!isspace(value[i]))
        {

            unsigned int start = i;

            for (; i < slash && !isspace(value[i]) && value[i] != '"' && value[i] != '\''; i++);

            if (rowlength + (i - start) + 2 >= TEMPLATESIZE)
                break;

            buffer_copy(rows + rowlength, value + start, i - start);

            rowlength += i - start;
            rows[rowlength++] = ' ';

        }

        else
        {

            i++;

        }

    }

    areas[arealength] = '\0';
    rows[rowlength] = '\0';

    setareas(context, areas);
    settracks(context, rows, 0);
    settracks(context, value + slash + 1, 1);

}

static unsigned int copytracks(char *target, char *value, unsigned int start, unsigned int stop)
{

    struct span spans[CSS_TRACKS];
    unsigned int count = countspans(value + start, spans, CSS_TRACKS);
    unsigned int length = 0;
    unsigned int flow = 0;
    unsigned int i;

    for (i = 0; i < count && start + spans[i].start < stop; i++)
    {

        char *text = value + start + spans[i].start;
        unsigned int size = (spans[i].length < stop - start - spans[i].start) ? spans[i].length : stop - start - spans[i].start;

        if (matchword(text, size, "auto-flow"))
            flow |= 1;
        else if (matchword(text, size, "dense"))
            flow |= 2;
        else if (length + size + 2 < TEMPLATESIZE)
        {

            if (length)
                target[length++] = ' ';

            buffer_copy(target + length, text, size);

            length += size;

        }

    }

    target[length] = '\0';

    return flow;

}

static void setgrid(struct context *context, char *value)
{

    char first[TEMPLATESIZE];
    char second[TEMPLATESIZE];
    unsigned int length = cstring_length(value);
    unsigned int depth = 0;
    unsigned int slash = 0;
    unsigned int before;
    unsigned int after;
    unsigned int i;

    for (i = 0; value[i] && !slash; i++)
    {

        if (value[i] == '(')
            depth++;
        else if (value[i] == ')' && depth)
            depth--;
        else if (value[i] == '/' && !depth)
            slash = i;

    }

    setautotracks(context, "auto", 0);
    setautotracks(context, "auto", 1);

    if (!slash)
    {

        setautoflow(context, "row");
        setgridtemplate(context, value);

        return;

    }

    before = copytracks(first, value, 0, slash);
    after = copytracks(second, value, slash + 1, length);

    if (before & 1)
    {

        setautoflow(context, (before & 2) ? "row dense" : "row");
        settracks(context, "none", 0);
        settracks(context, second, 1);

        if (first[0])
            setautotracks(context, first, 0);

    }

    else if (after & 1)
    {

        setautoflow(context, (after & 2) ? "column dense" : "column");
        settracks(context, first, 0);
        settracks(context, "none", 1);

        if (second[0])
            setautotracks(context, second, 1);

    }

    else
    {

        setautoflow(context, "row");
        setgridtemplate(context, value);

    }

}

static struct css_gridline parseline(char *text, unsigned int length)
{

    struct css_gridline line;
    struct number number;

    line.value = 0;
    line.span = 0;

    if (length > 4 && buffer_match(text, "span", 4) && isspace(text[4]))
    {

        unsigned int start = skipspace(text, 4, length);

        line.span = (start < length) ? cstring_read_value(text + start, length - start, 10) : 1;

        return line;

    }

    number = parsenumber(text, length);

    if (number.length == length)
        line.value = number.milli / 1000;

    return line;

}

static struct linepart nextpart(char *value, unsigned int offset, unsigned int length)
{

    struct linepart part;

    part.start = skipspace(value, offset, length);
    part.end = findstop(value, part.start, length, "/");

    while (part.end > part.start && isspace(value[part.end - 1]))
        part.end--;

    return part;

}

static void setlines(struct context *context, char *value, unsigned int first, unsigned int second)
{

    unsigned int length = cstring_length(value);
    struct linepart start = nextpart(value, 0, length);
    unsigned int slash = findstop(value, start.start, length, "/");
    struct linepart end;

    context->style->gridlines[first] = parseline(value + start.start, start.end - start.start);
    context->style->gridlines[second].value = 0;
    context->style->gridlines[second].span = 0;

    if (slash >= length)
        return;

    end = nextpart(value, slash + 1, length);
    context->style->gridlines[second] = parseline(value + end.start, end.end - end.start);

}

static void setarea(struct context *context, char *value)
{

    unsigned int length = cstring_length(value);
    struct linepart part = nextpart(value, 0, length);
    unsigned int index;

    context->style->gridarea = 0;

    for (index = 0; index < CSS_GRIDLINES; index++)
    {

        context->style->gridlines[index].value = 0;
        context->style->gridlines[index].span = 0;

    }

    if (part.end > part.start && cstring_isalpha(value[part.start]) && !buffer_match(value + part.start, "span", 4) && findstop(value, 0, length, "/") >= length)
    {

        context->style->gridarea = hashname(value + part.start, part.end - part.start);

        return;

    }

    for (index = 0; index < CSS_GRIDLINES && part.start < length; index++)
    {

        context->style->gridlines[index] = parseline(value + part.start, part.end - part.start);
        part = nextpart(value, findstop(value, part.start, length, "/") + 1, length);

    }

}

static void setgap(struct context *context, char *value, unsigned int rows, unsigned int columns)
{

    struct span spans[2];
    unsigned int count = countspans(value, spans, 2);

    if (!count)
        return;

    if (rows)
        context->style->rowgap = gaplength(context, value + spans[0].start, spans[0].length, &context->style->rowgapsize);

    if (columns)
        context->style->columngap = gaplength(context, value + spans[(rows && count > 1) ? 1 : 0].start, spans[(rows && count > 1) ? 1 : 0].length, &context->style->columngapsize);

}

static void copyproperty(struct css_style *style, struct css_style *from, unsigned int property)
{

    unsigned int side;

    switch (property)
    {

    case PROP_DISPLAY:
        style->display = from->display;
        style->flexbox = from->flexbox;
        style->gridbox = from->gridbox;
        style->contents = from->contents;

        break;

    case PROP_COLOR:
        style->color = from->color;

        break;

    case PROP_FILL:
        style->fill = from->fill;

        break;

    case PROP_BACKGROUND:
        style->background = from->background;
        style->gradient = from->gradient;
        style->gradientlayers = from->gradientlayers;
        style->gradienttop = from->gradienttop;

        break;

    case PROP_BACKGROUNDCOLOR:
        style->background = from->background;

        break;

    case PROP_BACKGROUNDIMAGE:
        style->gradient = from->gradient;
        style->gradientlayers = from->gradientlayers;
        style->gradienttop = from->gradienttop;

        break;

    case PROP_BORDERRADIUS:
        copylength(&style->radius[CSS_TOPLEFT], &from->radius[CSS_TOPLEFT]);
        copylength(&style->radius[CSS_TOPRIGHT], &from->radius[CSS_TOPRIGHT]);
        copylength(&style->radius[CSS_BOTTOMRIGHT], &from->radius[CSS_BOTTOMRIGHT]);
        copylength(&style->radius[CSS_BOTTOMLEFT], &from->radius[CSS_BOTTOMLEFT]);

        break;

    case PROP_TOPLEFTRADIUS:
    case PROP_TOPRIGHTRADIUS:
    case PROP_BOTTOMRIGHTRADIUS:
    case PROP_BOTTOMLEFTRADIUS:
        copylength(&style->radius[property - PROP_TOPLEFTRADIUS], &from->radius[property - PROP_TOPLEFTRADIUS]);

        break;

    case PROP_TEXTTRANSFORM:
        style->transform = from->transform;

        break;

    case PROP_GRIDTEMPLATECOLUMNS:
    case PROP_GRID:
        style->grid = from->grid;

        break;

    case PROP_GAP:
    case PROP_GRIDGAP:
        style->rowgap = from->rowgap;
        style->columngap = from->columngap;

        copylength(&style->rowgapsize, &from->rowgapsize);
        copylength(&style->columngapsize, &from->columngapsize);

        break;

    case PROP_ROWGAP:
        style->rowgap = from->rowgap;

        copylength(&style->rowgapsize, &from->rowgapsize);

        break;

    case PROP_COLUMNGAP:
        style->columngap = from->columngap;

        copylength(&style->columngapsize, &from->columngapsize);

        break;

    case PROP_FONTSIZE:
        style->fontsize = from->fontsize;

        break;

    case PROP_FONTWEIGHT:
        style->bold = from->bold;

        break;

    case PROP_FONTSTYLE:
        style->italic = from->italic;

        break;

    case PROP_FONT:
        style->fontsize = from->fontsize;
        style->bold = from->bold;
        style->italic = from->italic;
        style->lineheight = from->lineheight;
        style->lineheightfactor = from->lineheightfactor;
        style->lineheightset = from->lineheightset;

        break;

    case PROP_LINEHEIGHT:
        style->lineheight = from->lineheight;
        style->lineheightfactor = from->lineheightfactor;
        style->lineheightset = from->lineheightset;

        break;

    case PROP_TEXTALIGN:
        style->align = from->align;

        break;

    case PROP_TEXTDECORATION:
        style->decoration = from->decoration;
        style->decorationcolor = from->decorationcolor;
        style->decorationstyle = from->decorationstyle;

        break;

    case PROP_TEXTDECORATIONSTYLE:
        style->decorationstyle = from->decorationstyle;

        break;

    case PROP_TEXTDECORATIONLINE:
        style->decoration = from->decoration;

        break;

    case PROP_TEXTDECORATIONCOLOR:
        style->decorationcolor = from->decorationcolor;

        break;

    case PROP_TEXTUNDERLINEOFFSET:
        style->underlineoffset = from->underlineoffset;
        style->underlineoffsetset = from->underlineoffsetset;

        break;

    case PROP_WHITESPACE:
        style->whitespace = from->whitespace;

        break;

    case PROP_OBJECTFIT:
        style->objectfit = from->objectfit;

        break;

    case PROP_OBJECTPOSITION:
        copylength(&style->objectposition[0], &from->objectposition[0]);
        copylength(&style->objectposition[1], &from->objectposition[1]);

        break;

    case PROP_POINTEREVENTS:
        style->nopointer = from->nopointer;

        break;

    case PROP_APPEARANCE:
        style->appearance = from->appearance;

        break;

    case PROP_LISTSTYLE:
        style->liststyle = from->liststyle;
        style->listinside = from->listinside;

        break;

    case PROP_LISTSTYLETYPE:
        style->liststyle = from->liststyle;

        break;

    case PROP_LISTSTYLEPOSITION:
        style->listinside = from->listinside;

        break;

    case PROP_VISIBILITY:
        style->hidden = from->hidden;

        break;

    case PROP_OPACITY:
        style->faded = from->faded;
        style->opacity = from->opacity;

        break;

    case PROP_WIDTH:
        copylength(&style->width, &from->width);

        break;

    case PROP_HEIGHT:
        copylength(&style->height, &from->height);

        break;

    case PROP_MINWIDTH:
        copylength(&style->minwidth, &from->minwidth);

        break;

    case PROP_MAXWIDTH:
        copylength(&style->maxwidth, &from->maxwidth);

        break;

    case PROP_MINHEIGHT:
        copylength(&style->minheight, &from->minheight);

        break;

    case PROP_MAXHEIGHT:
        copylength(&style->maxheight, &from->maxheight);

        break;

    case PROP_BOXSIZING:
        style->borderbox = from->borderbox;

        break;

    case PROP_POSITION:
        style->position = from->position;
        style->sticky = from->sticky;

        break;

    case PROP_FONTFAMILY:
        style->monospace = from->monospace;

        break;

    case PROP_BORDERSPACING:
        style->spacing = from->spacing;

        break;

    case PROP_BORDERCOLLAPSE:
        style->collapse = from->collapse;

        break;

    case PROP_TABLELAYOUT:
        style->tablefixed = from->tablefixed;

        break;

    case PROP_CLIPPATH:
        style->clippath = from->clippath;
        copylength(&style->clippathinset[CSS_TOP], &from->clippathinset[CSS_TOP]);
        copylength(&style->clippathinset[CSS_RIGHT], &from->clippathinset[CSS_RIGHT]);
        copylength(&style->clippathinset[CSS_BOTTOM], &from->clippathinset[CSS_BOTTOM]);
        copylength(&style->clippathinset[CSS_LEFT], &from->clippathinset[CSS_LEFT]);

        break;

    case PROP_CLIP:
        style->clipping = from->clipping;
        style->clipauto = from->clipauto;
        style->clip[CSS_TOP] = from->clip[CSS_TOP];
        style->clip[CSS_RIGHT] = from->clip[CSS_RIGHT];
        style->clip[CSS_BOTTOM] = from->clip[CSS_BOTTOM];
        style->clip[CSS_LEFT] = from->clip[CSS_LEFT];

        break;

    case PROP_FLOAT:
        style->floating = from->floating;

        break;

    case PROP_CLEAR:
        style->clear = from->clear;

        break;

    case PROP_OVERFLOW:
    case PROP_OVERFLOWX:
    case PROP_OVERFLOWY:
        style->overflow = from->overflow;

        break;

    case PROP_FLEXDIRECTION:
        style->column = from->column;
        style->reverse = from->reverse;

        break;

    case PROP_ORDER:
        style->order = from->order;

        break;

    case PROP_ZINDEX:
        style->stacked = from->stacked;
        style->zindex = from->zindex;

        break;

    case PROP_BACKGROUNDCLIP:
    case PROP_WEBKITBACKGROUNDCLIP:
        style->textclip = from->textclip;
        style->backgroundclip = from->backgroundclip;

        break;

    case PROP_ASPECTRATIO:
        style->aspect = from->aspect;
        style->aspectauto = from->aspectauto;

        break;

    case PROP_TRANSFORM:
        copylength(&style->shift[0], &from->shift[0]);
        copylength(&style->shift[1], &from->shift[1]);

        style->matrix[0] = from->matrix[0];
        style->matrix[1] = from->matrix[1];
        style->matrix[2] = from->matrix[2];
        style->matrix[3] = from->matrix[3];
        style->turned = from->turned;

        break;

    case PROP_WORDBREAK:
    case PROP_OVERFLOWWRAP:
    case PROP_WORDWRAP:
        style->breaking = from->breaking;

        break;

    case PROP_LETTERSPACING:
        style->letterspacing = from->letterspacing;

        break;

    case PROP_WORDSPACING:
        style->wordspacing = from->wordspacing;

        break;

    case PROP_TEXTINDENT:
        copylength(&style->indent, &from->indent);

        break;

    case PROP_BACKGROUNDSIZE:
        style->bgsizemode = from->bgsizemode;

        copylength(&style->bgsize[0], &from->bgsize[0]);
        copylength(&style->bgsize[1], &from->bgsize[1]);

        break;

    case PROP_BACKGROUNDPOSITION:
        copylength(&style->bgposition[0], &from->bgposition[0]);
        copylength(&style->bgposition[1], &from->bgposition[1]);

        break;

    case PROP_MASK:
    case PROP_MASKIMAGE:
    case PROP_MASKSIZE:
    case PROP_MASKPOSITION:
    case PROP_MASKREPEAT:
        style->mask.url = from->mask.url;
        style->mask.base = from->mask.base;
        style->mask.sizemode = from->mask.sizemode;
        style->mask.repeat = from->mask.repeat;
        copylength(&style->mask.size[0], &from->mask.size[0]);
        copylength(&style->mask.size[1], &from->mask.size[1]);
        copylength(&style->mask.position[0], &from->mask.position[0]);
        copylength(&style->mask.position[1], &from->mask.position[1]);

        break;

    case PROP_BACKGROUNDPOSITIONX:
        copylength(&style->bgposition[0], &from->bgposition[0]);

        break;

    case PROP_BACKGROUNDPOSITIONY:
        copylength(&style->bgposition[1], &from->bgposition[1]);

        break;

    case PROP_BACKGROUNDREPEAT:
        style->bgrepeat = from->bgrepeat;

        break;

    case PROP_TRANSFORMORIGIN:
        copylength(&style->origin[0], &from->origin[0]);
        copylength(&style->origin[1], &from->origin[1]);

        break;

    case PROP_OUTLINE:
    case PROP_OUTLINEWIDTH:
    case PROP_OUTLINESTYLE:
    case PROP_OUTLINECOLOR:
    case PROP_OUTLINEOFFSET:
        style->outlinewidth = from->outlinewidth;
        style->outlinestyle = from->outlinestyle;
        style->outlinecolor = from->outlinecolor;
        style->outlineoffset = from->outlineoffset;

        break;

    case PROP_TEXTSHADOW:
        style->textshadow = from->textshadow;
        style->textshadowx = from->textshadowx;
        style->textshadowy = from->textshadowy;
        style->textshadowblur = from->textshadowblur;
        style->textshadowcurrent = from->textshadowcurrent;

        break;

    case PROP_CONTAINER:
    case PROP_CONTAINERTYPE:
        style->container = from->container;

        break;

    case PROP_FILTER:
        style->filtered = from->filtered;
        style->grayscale = from->grayscale;
        style->sepia = from->sepia;
        style->invert = from->invert;
        style->brightness = from->brightness;
        style->contrast = from->contrast;
        style->saturate = from->saturate;
        style->filteropacity = from->filteropacity;

        break;

    case PROP_TEXTOVERFLOW:
        style->ellipsis = from->ellipsis;

        break;

    case PROP_WEBKITLINECLAMP:
    case PROP_LINECLAMP:
        style->lineclamp = from->lineclamp;

        break;

    case PROP_ANIMATION:
    case PROP_ANIMATIONNAME:
    case PROP_ANIMATIONFILLMODE:
    case PROP_ANIMATIONITERATIONCOUNT:
        style->animation = from->animation;
        style->animationfill = from->animationfill;
        style->animationinfinite = from->animationinfinite;

        break;

    case PROP_VERTICALALIGN:
        style->valign = from->valign;
        style->valignoffset = from->valignoffset;

        break;

    case PROP_BOXSHADOW:
        style->shadow = from->shadow;
        style->shadowx = from->shadowx;
        style->shadowy = from->shadowy;
        style->shadowblur = from->shadowblur;
        style->shadowspread = from->shadowspread;
        style->insetshadow = from->insetshadow;
        style->insetx = from->insetx;
        style->insety = from->insety;
        style->insetspread = from->insetspread;

        break;

    case PROP_JUSTIFYCONTENT:
        style->justify = from->justify;
        style->justifyphysical = from->justifyphysical;

        break;

    case PROP_ALIGNITEMS:
        style->alignitems = from->alignitems;

        break;

    case PROP_ALIGNSELF:
        style->alignself = from->alignself;

        break;

    case PROP_JUSTIFYITEMS:
        style->justifyitems = from->justifyitems;

        break;

    case PROP_JUSTIFYSELF:
        style->justifyself = from->justifyself;

        break;

    case PROP_ALIGNCONTENT:
        style->aligncontent = from->aligncontent;

        break;

    case PROP_PLACEITEMS:
        style->alignitems = from->alignitems;
        style->justifyitems = from->justifyitems;

        break;

    case PROP_PLACECONTENT:
        style->aligncontent = from->aligncontent;
        style->justify = from->justify;
        style->justifyphysical = from->justifyphysical;

        break;

    case PROP_PLACESELF:
        style->alignself = from->alignself;
        style->justifyself = from->justifyself;

        break;

    case PROP_FLEXGROW:
    case PROP_FLEXSHRINK:
    case PROP_FLEXBASIS:
    case PROP_FLEX:
        style->grow = from->grow;
        style->shrink = from->shrink;
        copylength(&style->basis, &from->basis);

        break;

    case PROP_FLEXWRAP:
    case PROP_FLEXFLOW:
        style->wrap = from->wrap;
        style->column = from->column;
        style->reverse = from->reverse;

        break;

    default:
        for (side = 0; side < CSS_SIDES; side++)
        {

            if (property == PROP_MARGIN || property == PROP_MARGINTOP + side)
                copylength(&style->margin[side], &from->margin[side]);

            if (property == PROP_PADDING || property == PROP_PADDINGTOP + side)
                copylength(&style->padding[side], &from->padding[side]);

            if (property == PROP_TOP + side)
                copylength(&style->inset[side], &from->inset[side]);

            if (property == PROP_BORDER || property == PROP_BORDERTOP + side || property == PROP_BORDERWIDTH || property == PROP_BORDERTOPWIDTH + side)
                style->borderwidth[side] = from->borderwidth[side];

            if (property == PROP_BORDER || property == PROP_BORDERTOP + side || property == PROP_BORDERSTYLE || property == PROP_BORDERTOPSTYLE + side)
                style->borderstyle[side] = from->borderstyle[side];

            if (property == PROP_BORDER || property == PROP_BORDERTOP + side || property == PROP_BORDERCOLOR || property == PROP_BORDERTOPCOLOR + side)
                style->bordercolor[side] = from->bordercolor[side];

        }

        break;

    }

}

static void initstyle(struct css_style *style)
{

    unsigned int side;

    buffer_clear(style, sizeof (struct css_style));

    style->color = 0xFF000000;
    style->decorationcolor = CSS_CURRENTCOLOR;
    style->mask.repeat = CSS_REPEAT_X | CSS_REPEAT_Y;
    style->objectposition[0].unit = CSS_UNIT_PERCENT;
    style->objectposition[0].value = 50000;
    style->objectposition[1].unit = CSS_UNIT_PERCENT;
    style->objectposition[1].value = 50000;
    style->mask.position[0].unit = CSS_UNIT_PERCENT;
    style->mask.position[1].unit = CSS_UNIT_PERCENT;
    style->fontsize = 16;
    style->keyword = 1;
    style->liststyle = CSS_LIST_DISC;
    style->width.unit = CSS_UNIT_AUTO;
    style->height.unit = CSS_UNIT_AUTO;
    style->minwidth.unit = CSS_UNIT_AUTO;
    style->minheight.unit = CSS_UNIT_AUTO;
    style->maxwidth.unit = CSS_UNIT_NONE;
    style->maxheight.unit = CSS_UNIT_NONE;
    style->basis.unit = CSS_UNIT_AUTO;
    style->shrink = 100;
    style->alignitems = CSS_FLEX_STRETCH;
    style->alignself = CSS_FLEX_AUTO;
    style->justifyitems = CSS_FLEX_AUTO;
    style->justifyself = CSS_FLEX_AUTO;
    style->aligncontent = CSS_FLEX_AUTO;
    style->opacity = 0xFF;
    style->outlinewidth = 3;
    style->bgrepeat = CSS_REPEAT_X | CSS_REPEAT_Y;
    style->bgposition[0].unit = CSS_UNIT_PERCENT;
    style->bgposition[1].unit = CSS_UNIT_PERCENT;
    style->matrix[0] = 1000;
    style->matrix[3] = 1000;
    style->origin[0].unit = CSS_UNIT_PERCENT;
    style->origin[0].value = 50000;
    style->origin[1].unit = CSS_UNIT_PERCENT;
    style->origin[1].value = 50000;

    for (side = 0; side < CSS_SIDES; side++)
    {

        style->borderwidth[side] = 3;
        style->bordercolor[side] = CSS_CURRENTCOLOR;
        style->inset[side].unit = CSS_UNIT_AUTO;

    }

}

static void setopacity(struct context *context, char *value, unsigned int length)
{

    struct number number = parsenumber(value, length);
    int milli = number.milli;

    if (!number.length)
        return;

    if (number.length < length && value[number.length] == '%')
        milli /= 100;

    milli = (milli < 0) ? 0 : (milli > 1000) ? 1000 : milli;

    context->style->opacity = context->parent->opacity * milli / 1000;

    context->style->faded = !milli;

}

static unsigned int setradius(struct context *context, char *value, unsigned int length, unsigned int corner)
{

    struct lengthvalue radius = parselength(context, value, length, context->style->fontsize);

    if (!radius.valid || radius.length.unit > CSS_UNIT_PERCENT || radius.length.value < 0)
        return 0;

    copylength(&context->style->radius[corner], &radius.length);

    return 1;

}

static void setradii(struct context *context, char *value)
{

    struct span spans[CSS_CORNERS];
    unsigned int count = countspans(value, spans, CSS_CORNERS);
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        if (value[spans[i].start] == '/')
            break;

    }

    count = i;

    if (!count)
        return;

    for (i = 0; i < CSS_CORNERS; i++)
    {

        unsigned int source = (i < count) ? i : (i == CSS_BOTTOMRIGHT) ? CSS_TOPLEFT : (i == CSS_BOTTOMLEFT && count > 1) ? CSS_TOPRIGHT : 0;

        setradius(context, value + spans[source].start, spans[source].length, i);

    }

}

static void addshift(struct context *context, unsigned int axis, char *text, unsigned int length)
{

    struct css_length *shift = &context->style->shift[axis];
    struct lengthvalue parsed = parselength(context, text, length, context->style->fontsize);

    if (!parsed.valid || parsed.length.unit > CSS_UNIT_PERCENT)
        return;

    if (parsed.length.unit == CSS_UNIT_PERCENT)
    {

        shift->offset = (shift->unit == CSS_UNIT_PERCENT) ? shift->offset + parsed.length.offset : shift->value + parsed.length.offset;
        shift->value = (shift->unit == CSS_UNIT_PERCENT) ? shift->value + parsed.length.value : parsed.length.value;
        shift->unit = CSS_UNIT_PERCENT;

    }

    else if (shift->unit == CSS_UNIT_PERCENT)
    {

        shift->offset += parsed.length.value;

    }

    else
    {

        shift->value += parsed.length.value;
        shift->unit = CSS_UNIT_PX;

    }

}

static int sinetenths(int tenths)
{

    unsigned int x;
    unsigned int product;
    int sign = 1;

    tenths %= 3600;

    if (tenths < 0)
        tenths += 3600;

    if (tenths >= 1800)
    {

        tenths -= 1800;
        sign = -1;

    }

    x = (unsigned int)tenths;
    product = x * (1800 - x);

    return sign * (int)(4000 * product / (4050000 - product));

}

static int readangle(char *text, unsigned int length)
{

    struct number number = parsenumber(text, length);
    char *unit = text + number.length;
    unsigned int rest = length - number.length;

    if (rest >= 4 && buffer_match(unit, "turn", 4))
        return number.milli * 36 / 10;

    if (rest >= 4 && buffer_match(unit, "grad", 4))
        return number.milli * 9 / 1000;

    if (rest >= 3 && buffer_match(unit, "rad", 3))
        return number.milli * 573 / 1000;

    return number.milli / 100;

}

static short clampstep(int value)
{

    return (value > 32000) ? 32000 : (value < -32000) ? -32000 : value;

}

static void addstep(struct css_style *style, int a, int b, int c, int d)
{

    int m0 = style->matrix[0];
    int m1 = style->matrix[1];
    int m2 = style->matrix[2];
    int m3 = style->matrix[3];

    style->matrix[0] = clampstep((m0 * a + m2 * b) / 1000);
    style->matrix[1] = clampstep((m1 * a + m3 * b) / 1000);
    style->matrix[2] = clampstep((m0 * c + m2 * d) / 1000);
    style->matrix[3] = clampstep((m1 * c + m3 * d) / 1000);
    style->turned = !(style->matrix[0] == 1000 && style->matrix[1] == 0 && style->matrix[2] == 0 && style->matrix[3] == 1000);

}

static int readscale(char *text, unsigned int length)
{

    struct number number = parsenumber(text, length);

    if (!number.length)
        return 1000;

    return (number.length < length && text[number.length] == '%') ? number.milli / 100 : number.milli;

}

static void addmatrix(struct context *context, char *name, unsigned int namelength, char *arguments, unsigned int length)
{

    struct span spans[6];
    unsigned int count = 0;
    unsigned int i = 0;

    while (namelength && isspace(name[0]))
    {

        name++;
        namelength--;

    }

    while (i < length && count < 6)
    {

        while (i < length && (arguments[i] == ',' || isspace(arguments[i])))
            i++;

        if (i >= length)
            break;

        spans[count].start = i;

        while (i < length && arguments[i] != ',' && !isspace(arguments[i]))
            i++;

        spans[count].length = i - spans[count].start;
        count++;

    }

    if (!count)
        return;

    if (matchword(name, namelength, "rotate") || matchword(name, namelength, "rotatez"))
    {

        int angle = readangle(arguments + spans[0].start, spans[0].length);
        int sine = sinetenths(angle);
        int cosine = sinetenths(angle + 900);

        addstep(context->style, cosine, sine, -sine, cosine);

    }

    else if (matchword(name, namelength, "scale") || matchword(name, namelength, "scale3d"))
    {

        int x = readscale(arguments + spans[0].start, spans[0].length);
        int y = (count > 1) ? readscale(arguments + spans[1].start, spans[1].length) : x;

        addstep(context->style, x, 0, 0, y);

    }

    else if (matchword(name, namelength, "scalex"))
    {

        addstep(context->style, readscale(arguments + spans[0].start, spans[0].length), 0, 0, 1000);

    }

    else if (matchword(name, namelength, "scaley"))
    {

        addstep(context->style, 1000, 0, 0, readscale(arguments + spans[0].start, spans[0].length));

    }

    else if (matchword(name, namelength, "skew") || matchword(name, namelength, "skewx") || matchword(name, namelength, "skewy"))
    {

        int ax = (matchword(name, namelength, "skewy")) ? 0 : readangle(arguments + spans[0].start, spans[0].length);
        int ay = (matchword(name, namelength, "skewy")) ? readangle(arguments + spans[0].start, spans[0].length) : (count > 1) ? readangle(arguments + spans[1].start, spans[1].length) : 0;
        int cx = sinetenths(ax + 900);
        int cy = sinetenths(ay + 900);

        addstep(context->style, 1000, (cy) ? sinetenths(ay) * 1000 / cy : 0, (cx) ? sinetenths(ax) * 1000 / cx : 0, 1000);

    }

    else if (matchword(name, namelength, "matrix") && count == 6)
    {

        addstep(context->style, readscale(arguments + spans[0].start, spans[0].length), readscale(arguments + spans[1].start, spans[1].length), readscale(arguments + spans[2].start, spans[2].length), readscale(arguments + spans[3].start, spans[3].length));
        addshift(context, 0, arguments + spans[4].start, spans[4].length);
        addshift(context, 1, arguments + spans[5].start, spans[5].length);

    }

}

static void setorigin(struct context *context, char *value, unsigned int length)
{

    struct span spans[3];
    unsigned int count = countspans(value, spans, 3);
    unsigned int i;

    for (i = 0; i < count && i < 2; i++)
    {

        char *text = value + spans[i].start;
        unsigned int vertical = 0;
        unsigned int keyword = bgkeyword(text, spans[i].length, &vertical);
        unsigned int axis = (keyword && vertical) ? 1 : (keyword && !vertical && !matchword(text, spans[i].length, "center")) ? 0 : i;

        if (keyword)
        {

            context->style->origin[axis].unit = CSS_UNIT_PERCENT;
            context->style->origin[axis].value = keyword - 1;
            context->style->origin[axis].offset = 0;

        }

        else
        {

            struct lengthvalue parsed = parselength(context, text, spans[i].length, context->style->fontsize);

            if (parsed.valid)
                copylength(&context->style->origin[axis], &parsed.length);

        }

    }

}

static void setoutline(struct context *context, unsigned int property, char *value, unsigned int length)
{

    struct span spans[4];
    unsigned int count = countspans(value, spans, 4);
    unsigned int i;

    if (property == PROP_OUTLINE)
    {

        context->style->outlinewidth = 3;
        context->style->outlinestyle = 0;
        context->style->outlinecolor = context->style->color;

    }

    for (i = 0; i < count; i++)
    {

        char *text = value + spans[i].start;
        unsigned int size = spans[i].length;
        struct colorvalue color = parsecolor(text, size);

        if (matchword(text, size, "none") || matchword(text, size, "hidden"))
        {

            context->style->outlinestyle = 0;

            continue;

        }

        if (matchword(text, size, "thin") || matchword(text, size, "medium") || matchword(text, size, "thick"))
        {

            context->style->outlinewidth = (text[1] == 'h' && text[2] == 'i' && text[3] == 'n') ? 1 : (text[0] == 'm') ? 3 : 5;

            continue;

        }

        if (color.valid && property != PROP_OUTLINEWIDTH && property != PROP_OUTLINEOFFSET)
        {

            context->style->outlinecolor = (color.value == CSS_CURRENTCOLOR) ? context->style->color : color.value;

            continue;

        }

        if (cstring_isdigit(text[0]) || text[0] == '-' || text[0] == '+' || text[0] == '.')
        {

            struct lengthvalue parsed = parselength(context, text, size, context->style->fontsize);

            if (!parsed.valid || parsed.length.unit != CSS_UNIT_PX)
                continue;

            if (property == PROP_OUTLINEOFFSET)
                context->style->outlineoffset = parsed.length.value;
            else
                context->style->outlinewidth = (parsed.length.value > 255) ? 255 : (parsed.length.value < 0) ? 0 : parsed.length.value;

            continue;

        }

        if (property != PROP_OUTLINECOLOR && (matchword(text, size, "solid") || matchword(text, size, "dashed") || matchword(text, size, "dotted") || matchword(text, size, "double") || matchword(text, size, "auto") || matchword(text, size, "groove") || matchword(text, size, "ridge") || matchword(text, size, "inset") || matchword(text, size, "outset")))
        {

            context->style->outlinestyle = (matchword(text, size, "dashed")) ? CSS_DECORATIONSTYLE_DASHED + 1 : (matchword(text, size, "dotted")) ? CSS_DECORATIONSTYLE_DOTTED + 1 : (matchword(text, size, "double")) ? CSS_DECORATIONSTYLE_DOUBLE + 1 : CSS_DECORATIONSTYLE_SOLID + 1;

        }

    }

}

static void settextshadow(struct context *context, char *value, unsigned int length)
{

    struct span spans[6];
    unsigned int end = findstop(value, 0, length, ",");
    unsigned int count = countspans(value, spans, 6);
    int lengths[3];
    unsigned int found = 0;
    unsigned int color = CSS_CURRENTCOLOR;
    unsigned int i;

    context->style->textshadow = 0;
    context->style->textshadowcurrent = 0;

    for (i = 0; i < count && spans[i].start < end; i++)
    {

        char *text = value + spans[i].start;
        unsigned int size = (spans[i].start + spans[i].length > end) ? end - spans[i].start : spans[i].length;
        struct colorvalue parsed = parsecolor(text, size);

        if (parsed.valid)
            color = parsed.value;
        else if (found < 3)
        {

            struct lengthvalue number = parselength(context, text, size, context->style->fontsize);

            if (number.valid && number.length.unit == CSS_UNIT_PX)
                lengths[found++] = number.length.value;

        }

    }

    if (found >= 2)
    {

        context->style->textshadow = color;
        context->style->textshadowcurrent = color == CSS_CURRENTCOLOR;
        context->style->textshadowx = lengths[0];
        context->style->textshadowy = lengths[1];
        context->style->textshadowblur = (found > 2) ? lengths[2] : 0;

    }

}

static int filteramount(char *text, unsigned int length, int fallback)
{

    struct number number = parsenumber(text, length);

    if (!number.length)
        return fallback;

    return (number.length < length && text[number.length] == '%') ? number.milli / 100 : number.milli;

}

static void setfilter(struct context *context, char *value, unsigned int length)
{

    struct css_style *style = context->style;
    unsigned int offset = 0;

    style->grayscale = 0;
    style->sepia = 0;
    style->invert = 0;
    style->brightness = 1000;
    style->contrast = 1000;
    style->saturate = 1000;
    style->filteropacity = 1000;

    while (offset < length)
    {

        unsigned int open = offset + buffer_findbyte(value + offset, length - offset, '(');
        unsigned int close;
        unsigned int start = skipspace(value, offset, open);
        char *name = value + start;
        unsigned int size = open - start;
        int amount;
        int capped;

        if (open >= length)
            break;

        close = findclose(value, open, length);
        amount = filteramount(value + open + 1, close - open - 1, 1000);
        amount = (amount < 0) ? 0 : (amount > 60000) ? 60000 : amount;
        capped = (amount > 1000) ? 1000 : amount;

        if (matchword(name, size, "grayscale"))
            style->grayscale = capped;
        else if (matchword(name, size, "sepia"))
            style->sepia = capped;
        else if (matchword(name, size, "invert"))
            style->invert = capped;
        else if (matchword(name, size, "brightness"))
            style->brightness = amount;
        else if (matchword(name, size, "contrast"))
            style->contrast = amount;
        else if (matchword(name, size, "saturate"))
            style->saturate = amount;
        else if (matchword(name, size, "opacity"))
            style->filteropacity = capped;

        offset = close + 1;

    }

    style->filtered = style->grayscale || style->sepia || style->invert || style->brightness != 1000 || style->contrast != 1000 || style->saturate != 1000 || style->filteropacity != 1000;

}

static void settransform(struct context *context, char *value, unsigned int length)
{

    unsigned int offset = 0;
    unsigned int axis;

    for (axis = 0; axis < 2; axis++)
    {

        context->style->shift[axis].unit = CSS_UNIT_PX;
        context->style->shift[axis].value = 0;
        context->style->shift[axis].offset = 0;

    }

    context->style->matrix[0] = 1000;
    context->style->matrix[1] = 0;
    context->style->matrix[2] = 0;
    context->style->matrix[3] = 1000;
    context->style->turned = 0;
    while (offset < length)
    {

        unsigned int open = offset + buffer_findbyte(value + offset, length - offset, '(');
        unsigned int close;
        unsigned int comma;
        unsigned int start;

        if (open >= length)
            break;

        close = findclose(value, open, length);
        comma = findstop(value, open + 1, close, ",");
        start = skipspace(value, open + 1, close);

        if (open - offset >= 9 && buffer_match(value + open - 9, "translate", 9))
        {

            addshift(context, 0, value + start, comma - start);

            if (comma < close)
                addshift(context, 1, value + skipspace(value, comma + 1, close), findstop(value, skipspace(value, comma + 1, close), close, ",") - skipspace(value, comma + 1, close));

        }

        else if (open - offset >= 10 && buffer_match(value + open - 10, "translatex", 10))
        {

            addshift(context, 0, value + start, close - start);

        }

        else if (open - offset >= 10 && buffer_match(value + open - 10, "translatey", 10))
        {

            addshift(context, 1, value + start, close - start);

        }

        else if (open - offset >= 11 && buffer_match(value + open - 11, "translate3d", 11))
        {

            addshift(context, 0, value + start, comma - start);

            if (comma < close)
                addshift(context, 1, value + skipspace(value, comma + 1, close), findstop(value, skipspace(value, comma + 1, close), close, ",") - skipspace(value, comma + 1, close));

        }

        else
        {

            addmatrix(context, value + offset, open - offset, value + open + 1, close - open - 1);

        }

        offset = close + 1;

    }

}

static void setaspect(struct context *context, char *value, unsigned int length)
{

    unsigned int start = (length > 4 && buffer_match(value, "auto", 4)) ? skipspace(value, 4, length) : 0;
    unsigned int slash = findstop(value, start, length, "/");
    struct number width = parsenumber(value + start, slash - start);
    struct number height;

    context->style->aspect = 0;
    context->style->aspectauto = start != 0;

    if (!width.length || width.milli <= 0)
        return;

    if (slash >= length)
    {

        context->style->aspect = width.milli;

        return;

    }

    start = skipspace(value, slash + 1, length);
    height = parsenumber(value + start, length - start);

    if (height.length && height.milli > 0)
        context->style->aspect = width.milli * 10 / (height.milli / 100);

}

static void setwordspacing(struct context *context, char *value, unsigned int length)
{

    struct lengthvalue parsed = parselength(context, value, length, context->style->fontsize);

    if (matchword(value, length, "normal"))
        context->style->wordspacing = 0;
    else if (parsed.valid && parsed.length.unit == CSS_UNIT_PX)
        context->style->wordspacing = parsed.length.value;

}

static void setletterspacing(struct context *context, char *value, unsigned int length)
{

    struct lengthvalue parsed = parselength(context, value, length, context->style->fontsize);

    if (matchword(value, length, "normal"))
        context->style->letterspacing = 0;
    else if (parsed.valid && parsed.length.unit == CSS_UNIT_PX)
        context->style->letterspacing = parsed.length.value;

}

static void setvalign(struct context *context, char *value, unsigned int length)
{

    struct css_style *style = context->style;
    int size = context->parent->fontsize;
    struct lengthvalue parsed;

    style->valign = CSS_VALIGN_BASELINE;
    style->valignoffset = 0;

    if (matchword(value, length, "top") || matchword(value, length, "text-top"))
        style->valign = CSS_VALIGN_TOP;
    else if (matchword(value, length, "bottom") || matchword(value, length, "text-bottom"))
        style->valign = CSS_VALIGN_BOTTOM;
    else if (matchword(value, length, "middle"))
        style->valign = CSS_VALIGN_MIDDLE;
    else if (matchword(value, length, "super"))
        style->valignoffset = size / 3;
    else if (matchword(value, length, "sub"))
        style->valignoffset = -size / 5;

    if (style->valign != CSS_VALIGN_BASELINE || style->valignoffset)
        return;

    parsed = parselength(context, value, length, style->fontsize);

    if (parsed.valid && parsed.length.unit == CSS_UNIT_PX)
        style->valignoffset = parsed.length.value;

}

static void parseshadow(struct context *context, char *value, unsigned int start, unsigned int end)
{

    struct css_style *style = context->style;
    unsigned int color = CSS_CURRENTCOLOR;
    int lengths[4];
    unsigned int count = 0;
    unsigned int offset = start;
    unsigned int inset = 0;

    while (offset < end)
    {

        struct span span = nexttoken(value, offset);
        char *text = value + span.start;
        struct lengthvalue parsed;
        struct colorvalue parsedcolor;

        if (!span.length || span.start >= end)
            break;

        offset = span.start + span.length;

        if (matchword(text, span.length, "inset"))
        {

            inset = 1;

            continue;

        }

        parsed = parselength(context, text, span.length, style->fontsize);

        if (parsed.valid && parsed.length.unit == CSS_UNIT_PX && count < 4)
        {

            lengths[count++] = parsed.length.value;

            continue;

        }

        parsedcolor = parsecolor(text, span.length);

        if (!parsedcolor.valid)
            return;

        color = parsedcolor.value;

    }

    if (count < 2)
        return;

    if (inset)
    {

        if (style->insetshadow || (count > 2 && lengths[2] > 0))
            return;

        style->insetshadow = color;
        style->insetx = lengths[0];
        style->insety = lengths[1];
        style->insetspread = (count > 3) ? lengths[3] : 0;

        return;

    }

    if (style->shadow)
        return;

    style->shadow = color;
    style->shadowx = lengths[0];
    style->shadowy = lengths[1];
    style->shadowblur = (count > 2 && lengths[2] > 0) ? lengths[2] : 0;
    style->shadowspread = (count > 3) ? lengths[3] : 0;

}

static unsigned int findkeyframes(struct css_sheet *sheet, char *name, unsigned int length)
{

    unsigned int i;

    for (i = sheet->keyframecount; i > 0; i--)
    {

        if (matchword(name, length, poolstring(sheet, sheet->keyframes[i - 1].name)))
            return i;

    }

    return 0;

}

static void setanimation(struct context *context, unsigned int property, char *value, unsigned int length)
{

    struct css_style *style = context->style;
    unsigned int end = findstop(value, 0, length, ",");
    unsigned int offset = 0;

    if (property == PROP_ANIMATION)
    {

        style->animation = 0;
        style->animationfill = 0;
        style->animationinfinite = 0;

    }

    while (offset < end)
    {

        unsigned int start = skipspace(value, offset, end);
        unsigned int stop = start;

        while (stop < end && !isspace(value[stop]))
            stop++;

        if (stop == start)
            break;

        if (matchword(value + start, stop - start, "forwards") || matchword(value + start, stop - start, "both"))
            style->animationfill = 1;
        else if (matchword(value + start, stop - start, "none") || matchword(value + start, stop - start, "backwards"))
            style->animationfill = (property == PROP_ANIMATIONFILLMODE) ? 0 : style->animationfill;
        else if (matchword(value + start, stop - start, "infinite"))
            style->animationinfinite = 1;
        else if (property == PROP_ANIMATIONITERATIONCOUNT)
            style->animationinfinite = 0;
        else if (property == PROP_ANIMATION || property == PROP_ANIMATIONNAME)
        {

            unsigned int keyframes = findkeyframes(context->sheet, value + start, stop - start);

            if (keyframes)
                style->animation = keyframes;

        }

        offset = stop;

    }

}

static void setshadow(struct context *context, char *value, unsigned int length)
{

    unsigned int start = 0;

    context->style->shadow = 0;
    context->style->insetshadow = 0;

    while (start < length)
    {

        unsigned int end = findstop(value, start, length, ",");

        parseshadow(context, value, start, end);

        start = end + 1;

    }

}

static void addcodepoint(struct content *content, unsigned int codepoint)
{

    content->length += utf8_write(content->text + content->length, CONTENTSIZE - 1 - content->length, codepoint);

}

static void addcontent(struct content *content, char *text, unsigned int length)
{

    unsigned int offset = 0;

    while (offset < length)
    {

        unsigned int codepoint;
        unsigned int count = utf8_read(text + offset, length - offset, &codepoint);

        if (!count)
            break;

        addcodepoint(content, codepoint);

        offset += count;

    }

}

static unsigned int readcontentstring(struct content *content, char *text, unsigned int offset, unsigned int end)
{

    char quote = text[offset++];

    while (offset < end && text[offset] != quote)
    {

        unsigned int codepoint = 0;
        unsigned int digits = 0;

        if (text[offset] != '\\' || offset + 1 >= end)
        {

            unsigned int count = utf8_read(text + offset, end - offset, &codepoint);

            offset += (count) ? count : 1;

            addcodepoint(content, codepoint);

            continue;

        }

        offset++;

        while (offset < end && digits < 6 && hexdigit(text[offset]) < 16)
        {

            codepoint = codepoint * 16 + hexdigit(text[offset++]);
            digits++;

        }

        if (digits)
        {

            if (offset < end && isspace(text[offset]))
                offset++;

            addcodepoint(content, codepoint);

        }

        else
        {

            unsigned int count = utf8_read(text + offset, end - offset, &codepoint);

            offset += (count) ? count : 1;

            if (codepoint != '\n')
                addcodepoint(content, codepoint);

        }

    }

    return offset + 1;

}

static unsigned int formatroman(char *out, unsigned int size, int value, unsigned int upper)
{

    char *symbols[ROMANSYMBOLS] = {"m", "cm", "d", "cd", "c", "xc", "l", "xl", "x", "ix", "v", "iv", "i"};
    int values[ROMANSYMBOLS] = {1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < ROMANSYMBOLS; i++)
    {

        while (value >= values[i] && count + 2 < size)
        {

            unsigned int j;

            for (j = 0; symbols[i][j]; j++)
                out[count++] = (upper) ? symbols[i][j] - 'a' + 'A' : symbols[i][j];

            value -= values[i];

        }

    }

    return count;

}

static unsigned int formatalpha(char *out, unsigned int size, int value, char first)
{

    char reversed[ALPHADIGITS];
    unsigned int count = 0;
    unsigned int i;

    while (value > 0 && count < ALPHADIGITS)
    {

        value--;
        reversed[count++] = first + value % 26;
        value /= 26;

    }

    for (i = 0; i < count && i < size; i++)
        out[i] = reversed[count - 1 - i];

    return i;

}

static unsigned int formatcounter(char *out, unsigned int size, int value, char *style, unsigned int length)
{

    if (matchword(style, length, "none"))
        return 0;

    if (matchword(style, length, "disc"))
        return cstring_write(out, size, "\xe2\x80\xa2", 0);

    if (matchword(style, length, "circle"))
        return cstring_write(out, size, "\xe2\x97\xa6", 0);

    if (matchword(style, length, "square"))
        return cstring_write(out, size, "\xe2\x96\xaa", 0);

    if (value > 0 && value < 4000 && (matchword(style, length, "lower-roman") || matchword(style, length, "upper-roman")))
        return formatroman(out, size, value, matchword(style, length, "upper-roman"));

    if (value > 0 && (matchword(style, length, "lower-alpha") || matchword(style, length, "lower-latin")))
        return formatalpha(out, size, value, 'a');

    if (value > 0 && (matchword(style, length, "upper-alpha") || matchword(style, length, "upper-latin")))
        return formatalpha(out, size, value, 'A');

    if (matchword(style, length, "decimal-leading-zero") && value >= 0 && value < 10)
        return cstring_write_fmt(out, size, 0, "0%i", &value);

    return cstring_write_fmt(out, size, 0, "%i", &value);

}

static unsigned int findcounter(char *name, unsigned int length, unsigned int below)
{

    unsigned int i;

    for (i = below; i > 0; i--)
    {

        if (cstring_length(counters[i - 1].name) == length && buffer_match(counters[i - 1].name, name, length))
            return i;

    }

    return 0;

}

static unsigned int readcontentcounter(struct context *context, char *text, unsigned int offset, unsigned int end)
{

    unsigned int all = buffer_match(text + offset, "counters(", 9);
    unsigned int close = findclose(text, offset + ((all) ? 8 : 7), end);
    unsigned int start = skipspace(text, offset + ((all) ? 9 : 8), close);
    unsigned int stop = readident(text, start, close);
    char *separator = "";
    unsigned int separatorlength = 0;
    char *style = "decimal";
    unsigned int stylelength = 7;
    unsigned int next = skipspace(text, stop, close);
    char buffer[CONTENTSIZE];
    unsigned int found;

    context->content->counted = 1;

    if (all && next < close && text[next] == ',')
    {

        unsigned int quote;

        next = skipspace(text, next + 1, close);
        quote = next;

        if (quote < close && (text[quote] == '"' || text[quote] == '\''))
        {

            next = quote + 1;

            while (next < close && text[next] != text[quote])
                next++;

            separator = text + quote + 1;
            separatorlength = next - quote - 1;
            next = skipspace(text, next + 1, close);

        }

    }

    if (next < close && text[next] == ',')
    {

        unsigned int begin = skipspace(text, next + 1, close);

        style = text + begin;
        stylelength = readident(text, begin, close) - begin;

    }

    found = findcounter(text + start, stop - start, countercount);

    if (!found)
    {

        addcontent(context->content, buffer, formatcounter(buffer, CONTENTSIZE, 0, style, stylelength));

        return close + 1;

    }

    if (all)
    {

        unsigned int levels[COUNTERS];
        unsigned int count = 0;
        unsigned int i;

        while (found && count < COUNTERS)
        {

            levels[count++] = found;
            found = findcounter(text + start, stop - start, found - 1);

        }

        for (i = count; i > 0; i--)
        {

            addcontent(context->content, buffer, formatcounter(buffer, CONTENTSIZE, counters[levels[i - 1] - 1].value, style, stylelength));

            if (i > 1)
                addcontent(context->content, separator, separatorlength);

        }

    }

    else
    {

        addcontent(context->content, buffer, formatcounter(buffer, CONTENTSIZE, counters[found - 1].value, style, stylelength));

    }

    return close + 1;

}

static unsigned int readcontentattribute(struct context *context, char *text, unsigned int offset, unsigned int end)
{

    unsigned int close = findclose(text, offset + 4, end);
    unsigned int start = skipspace(text, offset + 5, close);
    unsigned int stop = readident(text, start, close);
    char name[NAMESIZE];
    char *value;
    unsigned int i;

    if (stop - start >= NAMESIZE)
        return close + 1;

    for (i = start; i < stop; i++)
        name[i - start] = lower(text[i]);

    name[stop - start] = '\0';
    value = html_getattribute(context->document, context->node, name);

    if (value)
        addcontent(context->content, value, cstring_length(value));

    return close + 1;

}

static unsigned int addquote(struct content *content, unsigned int offset, unsigned int type)
{

    if (content->quotecount < QUOTEMARKS)
    {

        content->quoteoffsets[content->quotecount] = content->length;
        content->quotetypes[content->quotecount] = type;
        content->quotecount++;

    }

    return offset;

}

static void resolvequotes(struct content *content)
{

    char text[CONTENTSIZE];
    unsigned int length = 0;
    unsigned int mark = 0;
    unsigned int i;

    for (i = 0; i <= content->length && length + 3 < CONTENTSIZE; i++)
    {

        while (mark < content->quotecount && content->quoteoffsets[mark] == i)
        {

            unsigned int type = content->quotetypes[mark++];

            if (type == QUOTEOPEN)
            {

                buffer_copy(text + length, (quotedepth % 2) ? "\xE2\x80\x98" : "\xE2\x80\x9C", 3);

                length += 3;
                quotedepth++;

            }

            else if (type == QUOTECLOSE && quotedepth)
            {

                quotedepth--;

                buffer_copy(text + length, (quotedepth % 2) ? "\xE2\x80\x99" : "\xE2\x80\x9D", 3);

                length += 3;

            }

            else if (type == QUOTESKIPOPEN)
                quotedepth++;
            else if (type == QUOTESKIPCLOSE && quotedepth)
                quotedepth--;

        }

        if (i < content->length)
            text[length++] = content->text[i];

    }

    buffer_copy(content->text, text, length);

    content->length = length;
    content->text[length] = '\0';

}

static void setcontent(struct context *context, char *value, unsigned int length)
{

    struct content *content = context->content;
    unsigned int offset = 0;

    content->length = 0;
    content->counted = 0;
    content->quotecount = 0;
    content->valid = !matchword(value, length, "none") && !matchword(value, length, "normal");

    if (length < CONTENTSIZE && value != content->raw)
    {

        buffer_copy(content->raw, value, length);

        content->raw[length] = '\0';

    }

    while (offset < length && content->valid)
    {

        char c = value[offset];

        if (c == '"' || c == '\'')
            offset = readcontentstring(content, value, offset, length);
        else if (offset + 5 < length && buffer_match(value + offset, "attr(", 5))
            offset = readcontentattribute(context, value, offset, length);
        else if ((offset + 8 < length && buffer_match(value + offset, "counter(", 8)) || (offset + 9 < length && buffer_match(value + offset, "counters(", 9)))
            offset = readcontentcounter(context, value, offset, length);
        else if (c == '(')
            offset = findclose(value, offset, length) + 1;
        else if (offset + 13 <= length && buffer_match(value + offset, "no-open-quote", 13))
            offset = addquote(content, offset + 13, QUOTESKIPOPEN);
        else if (offset + 14 <= length && buffer_match(value + offset, "no-close-quote", 14))
            offset = addquote(content, offset + 14, QUOTESKIPCLOSE);
        else if (offset + 10 <= length && buffer_match(value + offset, "open-quote", 10))
            offset = addquote(content, offset + 10, QUOTEOPEN);
        else if (offset + 11 <= length && buffer_match(value + offset, "close-quote", 11))
            offset = addquote(content, offset + 11, QUOTECLOSE);
        else
            offset++;

    }

    content->text[content->length] = '\0';

}

static void apply(struct context *context, unsigned int property, char *value);
static unsigned int hasword(char *list, char *word);

static void applyspan(struct context *context, unsigned int property, char *value, struct span *span)
{

    char buffer[VALUESIZE];

    if (span->length >= VALUESIZE)
        return;

    buffer_copy(buffer, value + span->start, span->length);

    buffer[span->length] = '\0';

    apply(context, property, buffer);

}

static void setpair(struct context *context, unsigned int start, unsigned int end, char *value)
{

    struct span spans[2];
    unsigned int count = countspans(value, spans, 2);

    if (!count)
        return;

    applyspan(context, start, value, &spans[0]);
    applyspan(context, end, value, &spans[count - 1]);

}

static void setfour(struct context *context, unsigned int first, char *value)
{

    struct span spans[CSS_SIDES];
    unsigned int count = countspans(value, spans, CSS_SIDES);
    unsigned int side;

    if (!count)
        return;

    for (side = 0; side < CSS_SIDES; side++)
    {

        unsigned int source = (side < count) ? side : (side == CSS_BOTTOM) ? CSS_TOP : (count > 1) ? CSS_RIGHT : CSS_TOP;

        applyspan(context, first + side, value, &spans[source]);

    }

}

static void apply(struct context *context, unsigned int property, char *value)
{

    struct css_style *style = context->style;
    unsigned int length = cstring_length(value);
    struct colorvalue color;
    unsigned int parsed;

    if (cstring_match(value, "inherit"))
    {

        copyproperty(style, context->parent, property);

        return;

    }

    if (cstring_match(value, "initial") || cstring_match(value, "unset") || cstring_match(value, "revert"))
    {

        struct css_style initial;

        initstyle(&initial);
        copyproperty(style, &initial, property);

        return;

    }

    switch (property)
    {

    case PROP_DISPLAY:
        parsed = parsedisplay(value, length);

        if (parsed != 0xFF)
        {

            style->display = parsed;
            style->flexbox = matchword(value, length, "flex") || matchword(value, length, "inline-flex");
            style->gridbox = matchword(value, length, "grid") || matchword(value, length, "inline-grid");
            style->contents = matchword(value, length, "contents");

        }

        break;

    case PROP_COLOR:
        color = parsecolor(value, length);

        if (color.valid)
            style->color = (color.value == CSS_CURRENTCOLOR) ? context->parent->color : color.value;

        break;

    case PROP_FILL:
        color = parsecolor(value, length);

        if (matchword(value, length, "none"))
            style->fill = 0x00FFFFFF;
        else if (color.valid)
            style->fill = (color.value) ? color.value : 0x00FFFFFF;

        break;

    case PROP_BACKGROUND:
        setbackground(context, value, 0);

        break;

    case PROP_BACKGROUNDIMAGE:
        setbackground(context, value, 1);

        break;

    case PROP_GRIDTEMPLATECOLUMNS:
        settracks(context, value, 1);

        break;

    case PROP_GRIDTEMPLATEROWS:
        settracks(context, value, 0);

        break;

    case PROP_GRIDTEMPLATEAREAS:
        setareas(context, value);

        break;

    case PROP_GRIDAUTOROWS:
        setautotracks(context, value, 0);

        break;

    case PROP_GRIDAUTOCOLUMNS:
        setautotracks(context, value, 1);

        break;

    case PROP_GRIDAUTOFLOW:
        setautoflow(context, value);

        break;

    case PROP_GRIDTEMPLATE:
        setgridtemplate(context, value);

        break;

    case PROP_GRID:
        setgrid(context, value);

        break;

    case PROP_GRIDCOLUMN:
        setlines(context, value, CSS_GRIDCOLUMNSTART, CSS_GRIDCOLUMNEND);

        break;

    case PROP_GRIDROW:
        setlines(context, value, CSS_GRIDROWSTART, CSS_GRIDROWEND);

        break;

    case PROP_GRIDCOLUMNSTART:
    case PROP_GRIDCOLUMNEND:
    case PROP_GRIDROWSTART:
    case PROP_GRIDROWEND:
        context->style->gridlines[(property == PROP_GRIDROWSTART) ? CSS_GRIDROWSTART : (property == PROP_GRIDCOLUMNSTART) ? CSS_GRIDCOLUMNSTART : (property == PROP_GRIDROWEND) ? CSS_GRIDROWEND : CSS_GRIDCOLUMNEND] = parseline(value, length);

        break;

    case PROP_ASPECTRATIO:
        setaspect(context, value, length);

        break;

    case PROP_TRANSFORM:
        settransform(context, value, length);

        break;

    case PROP_WORDBREAK:
        style->breaking = (matchword(value, length, "break-all") || matchword(value, length, "break-word")) ? style->breaking | CSS_BREAK_WORDBREAK : style->breaking & ~CSS_BREAK_WORDBREAK;

        break;

    case PROP_OVERFLOWWRAP:
    case PROP_WORDWRAP:
        style->breaking = (matchword(value, length, "anywhere")) ? style->breaking | CSS_BREAK_OVERFLOWWRAP : style->breaking & ~CSS_BREAK_OVERFLOWWRAP;
        style->breaking = (matchword(value, length, "break-word")) ? style->breaking | CSS_BREAK_BREAKWORD : style->breaking & ~CSS_BREAK_BREAKWORD;

        break;

    case PROP_GRIDAREA:
        setarea(context, value);

        break;

    case PROP_GAP:
    case PROP_GRIDGAP:
        setgap(context, value, 1, 1);

        break;

    case PROP_ROWGAP:
        setgap(context, value, 1, 0);

        break;

    case PROP_COLUMNGAP:
        setgap(context, value, 0, 1);

        break;

    case PROP_TEXTTRANSFORM:
        if (matchword(value, length, "uppercase"))
            style->transform = CSS_TRANSFORM_UPPERCASE;
        else if (matchword(value, length, "lowercase"))
            style->transform = CSS_TRANSFORM_LOWERCASE;
        else if (matchword(value, length, "capitalize"))
            style->transform = CSS_TRANSFORM_CAPITALIZE;
        else if (matchword(value, length, "none"))
            style->transform = CSS_TRANSFORM_NONE;

        break;

    case PROP_BORDERRADIUS:
        setradii(context, value);

        break;

    case PROP_TOPLEFTRADIUS:
    case PROP_TOPRIGHTRADIUS:
    case PROP_BOTTOMRIGHTRADIUS:
    case PROP_BOTTOMLEFTRADIUS:
        setradius(context, value, length, property - PROP_TOPLEFTRADIUS);

        break;

    case PROP_BACKGROUNDCOLOR:
        color = parsecolor(value, length);

        if (color.valid)
            style->background = (color.value == CSS_CURRENTCOLOR) ? style->color : color.value;

        break;

    case PROP_FONTSIZE:
        setfontsize(context, value, length);

        break;

    case PROP_FONTWEIGHT:
        setweight(context, value, length);

        break;

    case PROP_FONTSTYLE:
        style->italic = matchword(value, length, "italic") || matchword(value, length, "oblique");

        break;

    case PROP_FONT:
        setfont(context, value);

        break;

    case PROP_LINEHEIGHT:
        setlineheight(context, value, length);

        break;

    case PROP_TEXTALIGN:
        if (matchword(value, length, "-webkit-center"))
            style->align = CSS_ALIGN_WEBKITCENTER;
        else if (matchword(value, length, "center"))
            style->align = CSS_ALIGN_CENTER;
        else if (matchword(value, length, "right") || matchword(value, length, "end"))
            style->align = CSS_ALIGN_RIGHT;
        else if (matchword(value, length, "justify"))
            style->align = CSS_ALIGN_JUSTIFY;
        else if (matchword(value, length, "left") || matchword(value, length, "start"))
            style->align = CSS_ALIGN_LEFT;

        break;

    case PROP_TEXTDECORATION:
    case PROP_TEXTDECORATIONLINE:
        setdecoration(context, property, value);

        break;

    case PROP_TEXTDECORATIONCOLOR:
        color = parsecolor(value, length);

        if (color.valid)
            style->decorationcolor = color.value;

        break;

    case PROP_TEXTUNDERLINEOFFSET:
        setunderlineoffset(context, value, length);

        break;

    case PROP_TEXTDECORATIONSTYLE:
        if (parsedecorationstyle(value, length) != 0xFF)
            style->decorationstyle = parsedecorationstyle(value, length);

        break;

    case PROP_WHITESPACE:
        if (matchword(value, length, "normal"))
            style->whitespace = CSS_WHITESPACE_NORMAL;
        else if (matchword(value, length, "pre"))
            style->whitespace = CSS_WHITESPACE_PRE;
        else if (matchword(value, length, "nowrap"))
            style->whitespace = CSS_WHITESPACE_NOWRAP;
        else if (matchword(value, length, "pre-wrap") || matchword(value, length, "break-spaces"))
            style->whitespace = CSS_WHITESPACE_PREWRAP;
        else if (matchword(value, length, "pre-line"))
            style->whitespace = CSS_WHITESPACE_PRELINE;

        break;

    case PROP_OBJECTPOSITION:
        {

            struct span spans[4];
            unsigned int count = countspans(value, spans, 4);

            setbgposition(context, &style->objectposition[0], &style->objectposition[1], spans, count, value);

        }

        break;

    case PROP_OBJECTFIT:
        if (matchword(value, length, "fill"))
            style->objectfit = CSS_FIT_FILL;
        else if (matchword(value, length, "contain"))
            style->objectfit = CSS_FIT_CONTAIN;
        else if (matchword(value, length, "cover"))
            style->objectfit = CSS_FIT_COVER;
        else if (matchword(value, length, "none"))
            style->objectfit = CSS_FIT_NONE;
        else if (matchword(value, length, "scale-down"))
            style->objectfit = CSS_FIT_SCALEDOWN;

        break;

    case PROP_LISTSTYLE:
    case PROP_LISTSTYLETYPE:
        {

            struct span spans[4];
            unsigned int count = countspans(value, spans, 4);
            unsigned int i;

            if (property == PROP_LISTSTYLE)
                style->listinside = 0;

            for (i = 0; i < count; i++)
            {

                parsed = parseliststyle(value + spans[i].start, spans[i].length);

                if (parsed != 0xFF)
                    style->liststyle = parsed;

                if (matchword(value + spans[i].start, spans[i].length, "inside"))
                    style->listinside = 1;
                else if (matchword(value + spans[i].start, spans[i].length, "outside"))
                    style->listinside = 0;

            }

        }

        break;

    case PROP_VISIBILITY:
        style->hidden = matchword(value, length, "hidden") || matchword(value, length, "collapse");

        break;

    case PROP_POINTEREVENTS:
        style->nopointer = matchword(value, length, "none");

        break;

    case PROP_APPEARANCE:
        style->appearance = matchword(value, length, "none");

        break;

    case PROP_LISTSTYLEPOSITION:
        style->listinside = matchword(value, length, "inside");

        break;

    case PROP_OPACITY:
        setopacity(context, value, length);

        break;

    case PROP_INSET:
        setfour(context, PROP_TOP, value);

        break;

    case PROP_MARGININLINE:
        setpair(context, PROP_MARGINTOP + CSS_LEFT, PROP_MARGINTOP + CSS_RIGHT, value);

        break;

    case PROP_MARGINBLOCK:
        setpair(context, PROP_MARGINTOP + CSS_TOP, PROP_MARGINTOP + CSS_BOTTOM, value);

        break;

    case PROP_PADDINGINLINE:
        setpair(context, PROP_PADDINGTOP + CSS_LEFT, PROP_PADDINGTOP + CSS_RIGHT, value);

        break;

    case PROP_PADDINGBLOCK:
        setpair(context, PROP_PADDINGTOP + CSS_TOP, PROP_PADDINGTOP + CSS_BOTTOM, value);

        break;

    case PROP_INSETINLINE:
        setpair(context, PROP_TOP + CSS_LEFT, PROP_TOP + CSS_RIGHT, value);

        break;

    case PROP_INSETBLOCK:
        setpair(context, PROP_TOP + CSS_TOP, PROP_TOP + CSS_BOTTOM, value);

        break;

    case PROP_BORDERINLINE:
        apply(context, PROP_BORDERTOP + CSS_LEFT, value);
        apply(context, PROP_BORDERTOP + CSS_RIGHT, value);

        break;

    case PROP_BORDERBLOCK:
        apply(context, PROP_BORDERTOP + CSS_TOP, value);
        apply(context, PROP_BORDERTOP + CSS_BOTTOM, value);

        break;

    case PROP_MARGIN:
    case PROP_PADDING:
    case PROP_BORDERWIDTH:
    case PROP_BORDERSTYLE:
    case PROP_BORDERCOLOR:
        setsides(context, property, value);

        break;

    case PROP_BORDER:
        setborderside(context, CSS_TOP, value);
        setborderside(context, CSS_RIGHT, value);
        setborderside(context, CSS_BOTTOM, value);
        setborderside(context, CSS_LEFT, value);

        break;

    case PROP_WIDTH:
        setlength(context, &style->width, value, 0);

        break;

    case PROP_HEIGHT:
        setheight(context, &style->height, value, 0);

        break;

    case PROP_MINWIDTH:
        setlength(context, &style->minwidth, value, 0);

        break;

    case PROP_MAXWIDTH:
        setlength(context, &style->maxwidth, value, 1);

        break;

    case PROP_MINHEIGHT:
        setheight(context, &style->minheight, value, 0);

        break;

    case PROP_MAXHEIGHT:
        setheight(context, &style->maxheight, value, 1);

        break;

    case PROP_BOXSIZING:
        style->borderbox = matchword(value, length, "border-box");

        break;

    case PROP_POSITION:
        style->sticky = matchword(value, length, "sticky");

        if (matchword(value, length, "static"))
            style->position = CSS_POSITION_STATIC;
        else if (matchword(value, length, "relative") || matchword(value, length, "sticky"))
            style->position = CSS_POSITION_RELATIVE;
        else if (matchword(value, length, "absolute"))
            style->position = CSS_POSITION_ABSOLUTE;
        else if (matchword(value, length, "fixed"))
            style->position = CSS_POSITION_FIXED;

        break;

    case PROP_FONTFAMILY:
        style->monospace = getmonospace(value, length);

        break;

    case PROP_BORDERSPACING:
        {

            struct span spans[FONTTOKENS];
            struct lengthvalue spacing;

            if (!countspans(value, spans, FONTTOKENS))
                break;

            spacing = parselength(context, value + spans[0].start, spans[0].length, style->fontsize);

            if (spacing.valid && spacing.length.unit == CSS_UNIT_PX && spacing.length.value >= 0)
                style->spacing = (spacing.length.value > 255) ? 255 : spacing.length.value;

        }

        break;

    case PROP_BORDERCOLLAPSE:
        style->collapse = matchword(value, length, "collapse");

        break;

    case PROP_TABLELAYOUT:
        style->tablefixed = matchword(value, length, "fixed");

        break;

    case PROP_CLIP:
        setclip(context, value, length);

        break;

    case PROP_CLIPPATH:
        setclippath(context, value, length);

        break;

    case PROP_COUNTERRESET:
        if (length < COUNTERTEXT)
            cstring_write_fmt(context->counterreset, COUNTERTEXT, 0, "%w\\0", value, &length);

        break;

    case PROP_COUNTERINCREMENT:
        if (length < COUNTERTEXT)
            cstring_write_fmt(context->counterincrement, COUNTERTEXT, 0, "%w\\0", value, &length);

        break;

    case PROP_COUNTERSET:
        if (length < COUNTERTEXT)
            cstring_write_fmt(context->counterset, COUNTERTEXT, 0, "%w\\0", value, &length);

        break;

    case PROP_FLOAT:
        if (matchword(value, length, "none"))
            style->floating = CSS_FLOAT_NONE;
        else if (matchword(value, length, "left") || matchword(value, length, "inline-start"))
            style->floating = CSS_FLOAT_LEFT;
        else if (matchword(value, length, "right") || matchword(value, length, "inline-end"))
            style->floating = CSS_FLOAT_RIGHT;

        break;

    case PROP_CLEAR:
        if (matchword(value, length, "none"))
            style->clear = 0;
        else if (matchword(value, length, "left") || matchword(value, length, "inline-start"))
            style->clear = CSS_CLEAR_LEFT;
        else if (matchword(value, length, "right") || matchword(value, length, "inline-end"))
            style->clear = CSS_CLEAR_RIGHT;
        else if (matchword(value, length, "both") || matchword(value, length, "all"))
            style->clear = CSS_CLEAR_LEFT | CSS_CLEAR_RIGHT;

        break;

    case PROP_OVERFLOW:
    case PROP_OVERFLOWX:
    case PROP_OVERFLOWY:
        if (contains(value, length, "hidden") || contains(value, length, "clip") || contains(value, length, "auto") || contains(value, length, "scroll"))
            style->overflow = 1;
        else if (matchword(value, length, "visible"))
            style->overflow = 0;

        break;

    case PROP_FLEXDIRECTION:
        style->column = matchword(value, length, "column") || matchword(value, length, "column-reverse");
        style->reverse = matchword(value, length, "row-reverse") || matchword(value, length, "column-reverse");

        break;

    case PROP_ORDER:
        {

            struct number number = parsenumber(value, length);

            if (number.length == length && number.milli >= -32000000 && number.milli <= 32000000)
                style->order = number.milli / 1000;

        }

        break;

    case PROP_BOXSHADOW:
        setshadow(context, value, length);

        break;

    case PROP_BACKGROUNDCLIP:
    case PROP_WEBKITBACKGROUNDCLIP:
        style->textclip = matchword(value, length, "text");
        style->backgroundclip = (matchword(value, length, "padding-box")) ? CSS_CLIP_PADDING : (matchword(value, length, "content-box")) ? CSS_CLIP_CONTENT : CSS_CLIP_BORDER;

        break;

    case PROP_VERTICALALIGN:
        setvalign(context, value, length);

        break;

    case PROP_LETTERSPACING:
        setletterspacing(context, value, length);

        break;

    case PROP_WORDSPACING:
        setwordspacing(context, value, length);

        break;

    case PROP_BACKGROUNDSIZE:
    case PROP_BACKGROUNDPOSITION:
        {

            struct span spans[4];
            unsigned int count = countspans(value, spans, 4);

            if (property == PROP_BACKGROUNDSIZE)
                style->bgsizemode = setbgsize(context, &style->bgsize[0], &style->bgsize[1], spans, count, value);
            else
                setbgposition(context, &style->bgposition[0], &style->bgposition[1], spans, count, value);

        }

        break;

    case PROP_BACKGROUNDPOSITIONX:
    case PROP_BACKGROUNDPOSITIONY:
        setbgaxis(context, property == PROP_BACKGROUNDPOSITIONY, value, length);

        break;

    case PROP_MASK:
        setmask(context, value);

        break;

    case PROP_MASKIMAGE:
        style->mask.url = (length > 4 && buffer_match(value, "url(", 4)) ? storeurl(context, value, length) : 0;
        style->mask.base = context->base;

        break;

    case PROP_MASKSIZE:
    case PROP_MASKPOSITION:
        {

            struct span spans[4];
            unsigned int count = countspans(value, spans, 4);

            if (property == PROP_MASKSIZE)
                style->mask.sizemode = setbgsize(context, &style->mask.size[0], &style->mask.size[1], spans, count, value);
            else
                setbgposition(context, &style->mask.position[0], &style->mask.position[1], spans, count, value);

        }

        break;

    case PROP_MASKREPEAT:
        if (parserepeat(value, length) != 0xFF)
            style->mask.repeat = parserepeat(value, length);

        break;

    case PROP_BACKGROUNDREPEAT:
        if (parserepeat(value, length) != 0xFF)
            style->bgrepeat = parserepeat(value, length);

        break;

    case PROP_TRANSFORMORIGIN:
        setorigin(context, value, length);

        break;

    case PROP_OUTLINE:
    case PROP_OUTLINEWIDTH:
    case PROP_OUTLINESTYLE:
    case PROP_OUTLINECOLOR:
    case PROP_OUTLINEOFFSET:
        setoutline(context, property, value, length);

        break;

    case PROP_TEXTSHADOW:
        settextshadow(context, value, length);

        break;

    case PROP_FILTER:
        setfilter(context, value, length);

        break;

    case PROP_CONTAINER:
    case PROP_CONTAINERTYPE:
        style->container = hasword(value, "size") || hasword(value, "inline-size");

        break;

    case PROP_TEXTOVERFLOW:
        style->ellipsis = matchword(value, length, "ellipsis");

        break;

    case PROP_WEBKITLINECLAMP:
    case PROP_LINECLAMP:
        {

            struct number number = parsenumber(value, length);

            style->lineclamp = (number.length && number.milli > 0) ? number.milli / 1000 : 0;

        }

        break;

    case PROP_ANIMATION:
    case PROP_ANIMATIONNAME:
    case PROP_ANIMATIONFILLMODE:
    case PROP_ANIMATIONITERATIONCOUNT:
        setanimation(context, property, value, length);

        break;

    case PROP_TEXTINDENT:
        {

            struct span spans[1];
            struct lengthvalue indent;

            if (!countspans(value, spans, 1))
                break;

            indent = parselength(context, value + spans[0].start, spans[0].length, style->fontsize);

            if (indent.valid && indent.length.unit <= CSS_UNIT_PERCENT)
                copylength(&style->indent, &indent.length);

        }

        break;

    case PROP_CONTENT:
        if (context->content)
            setcontent(context, value, length);

        break;

    case PROP_ZINDEX:
        if (matchword(value, length, "auto"))
        {

            style->stacked = 0;
            style->zindex = 0;

        }

        else
        {

            struct number number = parsenumber(value, length);

            if (number.length == length)
            {

                style->stacked = 1;
                style->zindex = (number.milli < -32000000) ? -32000 : (number.milli > 32000000) ? 32000 : number.milli / 1000;

            }

        }

        break;

    case PROP_JUSTIFYCONTENT:
        parsed = parseflexalign(value, length);

        if (parsed != 0xFF && parsed != CSS_FLEX_STRETCH && parsed != CSS_FLEX_BASELINE)
        {

            style->justify = (parsed == CSS_FLEX_AUTO) ? CSS_FLEX_START : parsed;
            style->justifyphysical = isphysicalalign(value, length);

        }

        break;

    case PROP_ALIGNITEMS:
        parsed = parseflexalign(value, length);

        if (parsed != 0xFF && parsed != CSS_FLEX_BETWEEN && parsed != CSS_FLEX_AROUND && parsed != CSS_FLEX_EVENLY)
            style->alignitems = (parsed == CSS_FLEX_AUTO) ? CSS_FLEX_STRETCH : parsed;

        break;

    case PROP_ALIGNSELF:
        parsed = parseflexalign(value, length);

        if (parsed != 0xFF && parsed != CSS_FLEX_BETWEEN && parsed != CSS_FLEX_AROUND && parsed != CSS_FLEX_EVENLY)
            style->alignself = parsed;

        break;

    case PROP_JUSTIFYITEMS:
        parsed = parseflexalign(value, length);

        if (parsed != 0xFF && parsed != CSS_FLEX_BETWEEN && parsed != CSS_FLEX_AROUND && parsed != CSS_FLEX_EVENLY)
            style->justifyitems = parsed;

        break;

    case PROP_JUSTIFYSELF:
        parsed = parseflexalign(value, length);

        if (parsed != 0xFF && parsed != CSS_FLEX_BETWEEN && parsed != CSS_FLEX_AROUND && parsed != CSS_FLEX_EVENLY)
            style->justifyself = parsed;

        break;

    case PROP_ALIGNCONTENT:
        parsed = parseflexalign(value, length);

        if (parsed != 0xFF)
            style->aligncontent = parsed;

        break;

    case PROP_PLACEITEMS:
        setpair(context, PROP_ALIGNITEMS, PROP_JUSTIFYITEMS, value);

        break;

    case PROP_PLACECONTENT:
        setpair(context, PROP_ALIGNCONTENT, PROP_JUSTIFYCONTENT, value);

        break;

    case PROP_PLACESELF:
        setpair(context, PROP_ALIGNSELF, PROP_JUSTIFYSELF, value);

        break;

    case PROP_FLEXGROW:
    case PROP_FLEXSHRINK:
        {

            struct number number = parsenumber(value, length);

            if (number.length == length && number.milli >= 0)
            {

                unsigned int factor = (number.milli > 655000) ? 65500 : number.milli / 10;

                if (property == PROP_FLEXGROW)
                    style->grow = factor;
                else
                    style->shrink = factor;

            }

        }

        break;

    case PROP_FLEXBASIS:
        setbasis(context, value, length);

        break;

    case PROP_FLEX:
        setflex(context, value);

        break;

    case PROP_FLEXWRAP:
        style->wrap = matchword(value, length, "wrap") || matchword(value, length, "wrap-reverse");

        break;

    case PROP_FLEXFLOW:
        setflexflow(context, value);

        break;

    default:
        if (property >= PROP_MARGINTOP && property < PROP_MARGINTOP + CSS_SIDES)
        {

            struct lengthvalue parsedlength = parselength(context, value, length, style->fontsize);

            if (parsedlength.valid && parsedlength.length.unit != CSS_UNIT_NONE)
                copylength(&style->margin[property - PROP_MARGINTOP], &parsedlength.length);

        }

        else if (property >= PROP_PADDINGTOP && property < PROP_PADDINGTOP + CSS_SIDES)
        {

            struct lengthvalue parsedlength = parselength(context, value, length, style->fontsize);

            if (parsedlength.valid && parsedlength.length.unit <= CSS_UNIT_PERCENT && parsedlength.length.value >= 0)
                copylength(&style->padding[property - PROP_PADDINGTOP], &parsedlength.length);

        }

        else if (property >= PROP_BORDERTOP && property < PROP_BORDERTOP + CSS_SIDES)
        {

            setborderside(context, property - PROP_BORDERTOP, value);

        }

        else if (property >= PROP_TOP && property < PROP_TOP + CSS_SIDES)
        {

            struct lengthvalue parsedlength = parselength(context, value, length, style->fontsize);

            if (parsedlength.valid && parsedlength.length.unit != CSS_UNIT_NONE)
                copylength(&style->inset[property - PROP_TOP], &parsedlength.length);

        }

        else if (property >= PROP_BORDERTOPWIDTH && property < PROP_BORDERTOPWIDTH + CSS_SIDES)
        {

            parsed = parseborderwidth(context, value, length);

            if (parsed != 0xFFFF)
                style->borderwidth[property - PROP_BORDERTOPWIDTH] = parsed;

        }

        else if (property >= PROP_BORDERTOPSTYLE && property < PROP_BORDERTOPSTYLE + CSS_SIDES)
        {

            parsed = parseborderstyle(value, length);

            if (parsed != 0xFF)
                style->borderstyle[property - PROP_BORDERTOPSTYLE] = parsed;

        }

        else if (property >= PROP_BORDERTOPCOLOR && property < PROP_BORDERTOPCOLOR + CSS_SIDES)
        {

            color = parsecolor(value, length);

            if (color.valid)
                style->bordercolor[property - PROP_BORDERTOPCOLOR] = color.value;

        }

        break;

    }

}

static unsigned int phaseof(unsigned int property)
{

    if (property == PROP_CUSTOM)
        return PHASE_CUSTOM;

    if (property == PROP_FONTSIZE || property == PROP_FONT || property == PROP_FONTFAMILY || property == PROP_FONTSTYLE || property == PROP_FONTWEIGHT)
        return PHASE_FONT;

    return PHASE_OTHER;

}

static unsigned int parentelement(struct html_document *document, unsigned int node)
{

    unsigned int parent = document->nodes[node].parent;

    return (parent && document->nodes[parent].type == HTML_NODE_ELEMENT) ? parent : 0;

}

static unsigned int prevelement(struct html_document *document, unsigned int node)
{

    unsigned int prev = document->nodes[node].prev;

    while (prev && document->nodes[prev].type != HTML_NODE_ELEMENT)
        prev = document->nodes[prev].prev;

    return prev;

}

static unsigned int nextelement(struct html_document *document, unsigned int node)
{

    unsigned int next = document->nodes[node].next;

    while (next && document->nodes[next].type != HTML_NODE_ELEMENT)
        next = document->nodes[next].next;

    return next;

}

static unsigned int hasword(char *list, char *word)
{

    unsigned int length = cstring_length(word);

    while (list && list[0])
    {

        unsigned int wordlength = 0;

        while (list[0] && isspace(list[0]))
            list++;

        while (list[wordlength] && !isspace(list[wordlength]))
            wordlength++;

        if (wordlength == length && buffer_match(list, word, length))
            return 1;

        list += wordlength;

    }

    return 0;

}

static unsigned int hasprefix(char *text, char *prefix)
{

    unsigned int length = cstring_length(prefix);

    return cstring_length(text) >= length && buffer_match(text, prefix, length);

}

static unsigned int hassuffix(char *text, char *suffix)
{

    unsigned int length = cstring_length(suffix);
    unsigned int textlength = cstring_length(text);

    return textlength >= length && buffer_match(text + textlength - length, suffix, length);

}

static unsigned int matchattribute(struct matcher *matcher, struct css_part *part, unsigned int node)
{

    char *value = html_getattribute(matcher->document, node, poolstring(matcher->sheet, part->name));
    char *expected = poolstring(matcher->sheet, part->value);

    if (!value)
        return 0;

    switch (part->op)
    {

    case OP_EXISTS:
        return 1;

    case OP_EQUAL:
        return cstring_match(value, expected);

    case OP_INCLUDES:
        return hasword(value, expected);

    case OP_DASH:
        return cstring_match(value, expected) || (hasprefix(value, expected) && value[cstring_length(expected)] == '-');

    case OP_PREFIX:
        return expected[0] && hasprefix(value, expected);

    case OP_SUFFIX:
        return expected[0] && hassuffix(value, expected);

    case OP_SUBSTRING:
        return expected[0] && contains(value, cstring_length(value), expected);

    }

    return 0;

}

static unsigned int elementindex(struct html_document *document, unsigned int node, unsigned int sametype)
{

    unsigned int index = 1;
    unsigned int prev = prevelement(document, node);

    while (prev)
    {

        if (!sametype || (document->nodes[prev].tag == document->nodes[node].tag && cstring_match(html_getstring(document, document->nodes[prev].name), html_getstring(document, document->nodes[node].name))))
            index++;

        prev = prevelement(document, prev);

    }

    return index;

}

static unsigned int lastelementindex(struct html_document *document, unsigned int node, unsigned int sametype)
{

    unsigned int index = 1;
    unsigned int next = nextelement(document, node);

    while (next)
    {

        if (!sametype || (document->nodes[next].tag == document->nodes[node].tag && cstring_match(html_getstring(document, document->nodes[next].name), html_getstring(document, document->nodes[node].name))))
            index++;

        next = nextelement(document, next);

    }

    return index;

}

static unsigned int islasttype(struct html_document *document, unsigned int node)
{

    unsigned int next = nextelement(document, node);

    while (next)
    {

        if (cstring_match(html_getstring(document, document->nodes[next].name), html_getstring(document, document->nodes[node].name)))
            return 0;

        next = nextelement(document, next);

    }

    return 1;

}

static unsigned int matchnth(int a, int b, int index)
{

    int d = index - b;

    if (!a)
        return d == 0;

    return d == 0 || ((d > 0) == (a > 0) && d % a == 0);

}

static unsigned int matchpart(struct matcher *matcher, struct css_part *part, unsigned int node)
{

    struct html_document *document = matcher->document;
    struct html_node *element = &document->nodes[node];
    unsigned int child;

    switch (part->type)
    {

    case PART_TAG:
        return cstring_match(html_getstring(document, element->name), poolstring(matcher->sheet, part->name));

    case PART_UNIVERSAL:
        return 1;

    case PART_ID:
        return cstring_match(html_getattribute(document, node, "id") ? html_getattribute(document, node, "id") : "", poolstring(matcher->sheet, part->name));

    case PART_CLASS:
        return hasword(html_getattribute(document, node, "class"), poolstring(matcher->sheet, part->name));

    case PART_ATTRIBUTE:
        return matchattribute(matcher, part, node);

    case PART_FIRSTCHILD:
        return !prevelement(document, node);

    case PART_LASTCHILD:
        return !nextelement(document, node);

    case PART_FIRSTOFTYPE:
        return elementindex(document, node, 1) == 1;

    case PART_LASTOFTYPE:
        return islasttype(document, node);

    case PART_LINK:
        return (element->tag == HTML_TAG_A || cstring_match(html_getstring(document, element->name), "area")) && html_getattribute(document, node, "href");

    case PART_ROOT:
        return node == document->html;

    case PART_HOST:
        return matcher->scope && node == matcher->scope;

    case PART_NTHCHILD:
        return matchnth((int)part->name, (int)part->value, elementindex(document, node, 0));

    case PART_NTHOFTYPE:
        return matchnth((int)part->name, (int)part->value, elementindex(document, node, 1));

    case PART_NTHLASTCHILD:
        return matchnth((int)part->name, (int)part->value, lastelementindex(document, node, 0));

    case PART_NTHLASTOFTYPE:
        return matchnth((int)part->name, (int)part->value, lastelementindex(document, node, 1));

    case PART_ONLYCHILD:
        return !prevelement(document, node) && !nextelement(document, node);

    case PART_ONLYOFTYPE:
        return elementindex(document, node, 1) == 1 && islasttype(document, node);

    case PART_PLACEHOLDERSHOWN:
        if (element->tag != HTML_TAG_INPUT && element->tag != HTML_TAG_TEXTAREA)
            return 0;

        return html_getattribute(document, node, "placeholder") && html_isfieldempty(document, node);

    case PART_VALID:
        return html_getvalidity(document, node) == HTML_VALID;

    case PART_INVALID:
        return html_getvalidity(document, node) == HTML_INVALID;

    case PART_REQUIRED:
        return html_isrequired(document, node);

    case PART_OPTIONAL:
        return html_isfield(document, node) && !html_isrequired(document, node);

    case PART_CHECKED:
        return html_getattribute(document, node, "checked") || html_getattribute(document, node, "selected");

    case PART_DISABLED:
        return html_getattribute(document, node, "disabled") != 0;

    case PART_EMPTY:
        for (child = element->first; child; child = document->nodes[child].next)
        {

            if (document->nodes[child].type == HTML_NODE_ELEMENT || (document->nodes[child].type == HTML_NODE_TEXT && document->nodes[child].length))
                return 0;

        }

        return 1;

    }

    return 0;

}

static unsigned int matchcompound(struct matcher *matcher, unsigned int start, unsigned int end, unsigned int node);
static unsigned int matchhas(struct matcher *matcher, unsigned int index, unsigned int node);
static unsigned int matchselector(struct matcher *matcher, unsigned int first, unsigned int end, unsigned int node);

static unsigned int matchlist(struct matcher *matcher, unsigned int start, unsigned int end, unsigned int node)
{

    unsigned int i;

    for (i = start; i < end; i += matcher->sheet->parts[i].name + 1)
    {

        if (matchselector(matcher, i + 1, i + 1 + matcher->sheet->parts[i].name, node))
            return 1;

    }

    return 0;

}

static unsigned int matchcompound(struct matcher *matcher, unsigned int start, unsigned int end, unsigned int node)
{

    unsigned int i;

    for (i = start; i < end; i++)
    {

        struct css_part *part = &matcher->sheet->parts[i];
        unsigned int matched = (part->type == PART_IS) ? matchlist(matcher, i + 1, i + 1 + part->name, node) : (part->type == PART_HAS) ? matchhas(matcher, i, node) : matchpart(matcher, part, node);

        if (matched == part->negate)
            return 0;

        if (part->type == PART_IS || part->type == PART_HAS)
            i += part->name;

    }

    return 1;

}

static unsigned int matchhas(struct matcher *matcher, unsigned int index, unsigned int node)
{

    struct html_document *document = matcher->document;
    struct css_part *part = &matcher->sheet->parts[index];
    unsigned int other;

    if (part->value == HAS_NEXT || part->value == HAS_LATER)
    {

        for (other = document->nodes[node].next; other; other = document->nodes[other].next)
        {

            if (document->nodes[other].type != HTML_NODE_ELEMENT)
                continue;

            if (matchlist(matcher, index + 1, index + 1 + part->name, other))
                return 1;

            if (part->value == HAS_NEXT)
                return 0;

        }

        return 0;

    }

    for (other = html_next(document, node, node); other; other = (part->value == HAS_CHILD) ? document->nodes[other].next : html_next(document, other, node))
    {

        if (document->nodes[other].type == HTML_NODE_ELEMENT && matchlist(matcher, index + 1, index + 1 + part->name, other))
            return 1;

    }

    return 0;

}

static unsigned int matchselector(struct matcher *matcher, unsigned int first, unsigned int end, unsigned int node)
{

    struct css_part *parts = matcher->sheet->parts;
    unsigned int start = findcompound(parts, first, end);
    unsigned int other;

    if (!matchcompound(matcher, start, end, node))
        return 0;

    switch (parts[start].combinator)
    {

    case COMBINATOR_DESCENDANT:
        for (other = parentelement(matcher->document, node); other; other = parentelement(matcher->document, other))
        {

            if (matchselector(matcher, first, start, other))
                return 1;

        }

        return 0;

    case COMBINATOR_CHILD:
        other = parentelement(matcher->document, node);

        return other && matchselector(matcher, first, start, other);

    case COMBINATOR_ADJACENT:
        other = prevelement(matcher->document, node);

        return other && matchselector(matcher, first, start, other);

    case COMBINATOR_SIBLING:
        for (other = prevelement(matcher->document, node); other; other = prevelement(matcher->document, other))
        {

            if (matchselector(matcher, first, start, other))
                return 1;

        }

        return 0;

    }

    return 1;

}

static unsigned int matchkey(struct css_sheet *sheet, struct css_selector *selector, char *name, char *id, char *classes)
{

    switch (selector->keytype)
    {

    case KEY_TAG:
        return cstring_match(name, poolstring(sheet, selector->key));

    case KEY_ID:
        return id && cstring_match(id, poolstring(sheet, selector->key));

    case KEY_CLASS:
        return hasword(classes, poolstring(sheet, selector->key));

    }

    return 1;

}

static unsigned int before(struct match *a, struct match *b)
{

    if (a->origin != b->origin)
        return a->origin < b->origin;

    if (a->inner != b->inner)
        return a->inner > b->inner;

    if (a->layer != b->layer)
        return a->layer < b->layer;

    if (a->specificity != b->specificity)
        return a->specificity < b->specificity;

    return a->rule < b->rule;

}

static unsigned int hashost(struct css_sheet *sheet, struct css_selector *selector)
{

    unsigned int i;

    for (i = selector->part; i < selector->part + selector->count; i++)
    {

        if (sheet->parts[i].type == PART_HOST)
            return 1;

    }

    return 0;

}

static unsigned int collect(struct css_sheet *sheet, struct html_document *document, unsigned int node, unsigned int width, int containerwidth, unsigned int scheme, unsigned int pseudo, struct match matches[MATCHES])
{

    struct matcher matcher;
    char *name = html_getstring(document, document->nodes[node].name);
    char *id = html_getattribute(document, node, "id");
    char *classes = html_getattribute(document, node, "class");
    unsigned int tree = html_treehost(document, node);
    unsigned int count = 0;
    unsigned int i;

    matcher.sheet = sheet;
    matcher.document = document;

    for (i = 0; i < sheet->selectorcount && count < MATCHES; i++)
    {

        struct css_selector *selector = &sheet->selectors[i];
        struct css_rule *rule = &sheet->rules[selector->rule];

        if (rule->origin == CSS_ORIGIN_AUTHOR && rule->scope != tree && !(node == rule->scope && hashost(sheet, selector)))
            continue;

        matcher.scope = rule->scope;

        if (selector->pseudo != pseudo || (int)width < rule->minwidth || (int)width > rule->maxwidth || (rule->scheme && rule->scheme != scheme))
            continue;

        if ((rule->containermin > 0 || rule->containermax < NOLIMIT) && (containerwidth < rule->containermin || containerwidth > rule->containermax))
            continue;

        if (matchkey(sheet, selector, name, id, classes) && matchselector(&matcher, selector->part, selector->part + selector->count, node))
        {

            unsigned int j = count;

            matches[count].origin = rule->origin;
            matches[count].inner = rule->origin == CSS_ORIGIN_AUTHOR && rule->scope != tree;
            matches[count].layer = (rule->layer < CSS_LAYERS) ? sheet->layerorder[rule->layer] : CSS_LAYERS;
            matches[count].specificity = selector->specificity;
            matches[count].rule = selector->rule;

            while (j > 0 && before(&matches[count], &matches[j - 1]))
                j--;

            if (j < count)
            {

                struct match match;
                unsigned int k;

                buffer_copy(&match, &matches[count], sizeof (struct match));

                for (k = count; k > j; k--)
                    buffer_copy(&matches[k], &matches[k - 1], sizeof (struct match));

                buffer_copy(&matches[j], &match, sizeof (struct match));

            }

            count++;

        }

    }

    return count;

}

static unsigned int matchcustom(char *name, unsigned int length, char *stored)
{

    unsigned int i;

    for (i = 0; i < length && stored[i]; i++)
    {

        if (lower(name[i]) != lower(stored[i]))
            return 0;

    }

    return i == length && !stored[i];

}

static void setcustom(struct context *context, unsigned int name, unsigned int value)
{

    struct css_sheet *sheet = context->sheet;
    unsigned int start = sheet->customstart[context->node];
    unsigned int i;

    for (i = start; i < start + sheet->customcount[context->node]; i++)
    {

        if (matchcustom(poolstring(sheet, name), cstring_length(poolstring(sheet, name)), poolstring(sheet, sheet->customs[i].name)))
        {

            sheet->customs[i].value = value;

            return;

        }

    }

    if (sheet->customtotal >= CSS_CUSTOMS || sheet->customtotal != start + sheet->customcount[context->node])
    {

        sheet->full = 1;

        return;

    }

    sheet->customs[sheet->customtotal].name = name;
    sheet->customs[sheet->customtotal].value = value;
    sheet->customtotal++;
    sheet->customcount[context->node]++;

}

char *css_findcustom(struct css_sheet *sheet, struct html_document *document, unsigned int node, char *name, unsigned int length)
{

    while (node)
    {

        unsigned int start = sheet->customstart[node];
        unsigned int i;

        for (i = start; i < start + sheet->customcount[node]; i++)
        {

            if (matchcustom(name, length, poolstring(sheet, sheet->customs[i].name)))
                return (cstring_match(poolstring(sheet, sheet->customs[i].value), "initial")) ? 0 : poolstring(sheet, sheet->customs[i].value);

        }

        node = parentelement(document, node);

    }

    return 0;

}

static char *findcustom(struct context *context, char *name, unsigned int length)
{

    return css_findcustom(context->sheet, context->document, context->node, name, length);

}

static unsigned int isjoining(char c)
{

    return isidentchar(c) || c == '.' || c == '%' || c == '#';

}

static void addspace(struct expansion *expansion)
{

    if (expansion->length + 1 >= EXPANDSIZE)
        expansion->valid = 0;
    else
        expansion->text[expansion->length++] = ' ';

}

static void expand(struct context *context, struct expansion *expansion, char *text, unsigned int length, unsigned int depth)
{

    unsigned int i = 0;

    while (i < length && expansion->valid)
    {

        if (i + 4 < length && buffer_match(text + i, "var(", 4))
        {

            unsigned int close = findclose(text, i + 3, length);
            unsigned int start = skipspace(text, i + 4, close);
            unsigned int comma = findstop(text, start, close, ",");
            unsigned int end = comma;
            char *value;

            while (end > start && isspace(text[end - 1]))
                end--;

            if (expansion->length && isjoining(expansion->text[expansion->length - 1]))
                addspace(expansion);

            value = findcustom(context, text + start, end - start);

            if (value && value[0] && depth < EXPANDDEPTH)
                expand(context, expansion, value, cstring_length(value), depth + 1);
            else if (comma < close && depth < EXPANDDEPTH)
                expand(context, expansion, text + skipspace(text, comma + 1, close), close - skipspace(text, comma + 1, close), depth + 1);
            else
                expansion->valid = 0;

            i = close + 1;

            if (i < length && isjoining(text[i]))
                addspace(expansion);

            continue;

        }

        if (expansion->length + 1 >= EXPANDSIZE)
        {

            expansion->valid = 0;

            return;

        }

        expansion->text[expansion->length++] = text[i++];

    }

}

static void applyvalue(struct context *context, unsigned int property, char *value)
{

    struct expansion expansion;

    if (!contains(value, cstring_length(value), "var("))
    {

        apply(context, property, value);

        return;

    }

    expansion.length = 0;
    expansion.valid = 1;

    expand(context, &expansion, value, cstring_length(value), 0);

    if (expansion.valid)
    {

        expansion.text[expansion.length] = '\0';

        apply(context, property, expansion.text);

    }

}

static void applydeclarations(struct context *context, struct css_sheet *sheet, unsigned int start, unsigned int count, unsigned int important, unsigned int phase)
{

    unsigned int i;

    for (i = start; i < start + count; i++)
    {

        struct css_declaration *declaration = &sheet->declarations[i];

        if (declaration->important != important || phaseof(declaration->property) != phase)
            continue;

        context->base = declaration->base;

        if (phase == PHASE_CUSTOM)
            setcustom(context, declaration->name, declaration->value);
        else
            applyvalue(context, declaration->property, poolstring(sheet, declaration->value));

    }

}

static void markwidget(struct context *context, struct css_sheet *sheet, unsigned int start, unsigned int count)
{

    unsigned int i;

    for (i = start; i < start + count; i++)
    {

        unsigned int property = sheet->declarations[i].property;

        if (property < PROPERTIES && ((cstring_length(properties[property]) >= 10 && buffer_match(properties[property], "background", 10)) || (cstring_length(properties[property]) >= 6 && buffer_match(properties[property], "border", 6))))
            context->style->widgetfallback = 1;

    }

}

static void applyrules(struct context *context, struct css_sheet *sheet, struct match *matches, unsigned int count, unsigned int origin, unsigned int important, unsigned int phase)
{

    unsigned int i;

    for (i = 0; i < count; i++)
    {

        struct css_rule *rule = &sheet->rules[matches[i].rule];

        if (matches[i].origin != origin)
            continue;

        applydeclarations(context, sheet, rule->declaration, rule->declarations, important, phase);

        if (origin == CSS_ORIGIN_AUTHOR)
            markwidget(context, sheet, rule->declaration, rule->declarations);

    }

}

static void applyhint(struct context *context, unsigned int property, char *value, char *suffix)
{

    char buffer[VALUESIZE];
    unsigned int length = cstring_length(value);
    unsigned int i;

    if (length + cstring_length(suffix) + 1 > VALUESIZE)
        return;

    for (i = 0; i < length; i++)
        buffer[i] = lower(value[i]);

    buffer[length] = '\0';

    if (length && cstring_isdigit(buffer[length - 1]))
        length += cstring_write(buffer, VALUESIZE, suffix, length);

    buffer[length] = '\0';

    apply(context, property, buffer);

}

static unsigned int findtable(struct html_document *document, unsigned int node)
{

    while (node && document->nodes[node].tag != HTML_TAG_TABLE)
        node = parentelement(document, node);

    return node;

}

static unsigned int isalttext(struct html_document *document, unsigned int node)
{

    char *src = html_getattribute(document, node, "src");
    char *alt = html_getattribute(document, node, "alt");

    return document->nodes[node].tag == HTML_TAG_IMG && (!src || !src[0]) && alt && alt[0];

}

static void applyhints(struct context *context, struct html_document *document, unsigned int node, unsigned int fonts)
{

    struct html_node *element = &document->nodes[node];
    char *value;

    if (fonts)
    {

        if (element->tag == HTML_TAG_FONT && (value = html_getattribute(document, node, "size")))
        {

            static unsigned int sizes[FONTSIZES] = {10, 10, 13, 16, 18, 24, 32, 48};
            int size = (value[0] == '+' || value[0] == '-') ? 3 : 0;
            int number = (int)cstring_read_value(value + (size ? 1 : 0), cstring_length(value + (size ? 1 : 0)), 10);

            size = (value[0] == '-') ? size - number : size + number;
            size = (size < 1) ? 1 : (size > 7) ? 7 : size;
            context->style->fontsize = sizes[size];

        }

        return;

    }

    if ((value = html_getattribute(document, node, "bgcolor")))
        applyhint(context, PROP_BACKGROUNDCOLOR, value, "");

    if (element->tag == HTML_TAG_FONT && (value = html_getattribute(document, node, "color")))
        applyhint(context, PROP_COLOR, value, "");

    if (node == document->body && (value = html_getattribute(document, node, "text")))
        applyhint(context, PROP_COLOR, value, "");

    if (element->tag != HTML_TAG_FONT && element->tag != HTML_TAG_CANVAS && !isalttext(document, node) && (value = html_getattribute(document, node, "width")))
        applyhint(context, PROP_WIDTH, value, "px");

    if (element->tag != HTML_TAG_FONT && element->tag != HTML_TAG_CANVAS && !isalttext(document, node) && (value = html_getattribute(document, node, "height")))
        applyhint(context, PROP_HEIGHT, value, "px");

    if ((value = html_getattribute(document, node, "align")))
    {

        if (element->tag == HTML_TAG_TABLE || element->tag == HTML_TAG_IMG)
        {

            if (cstring_match(value, "center"))
                apply(context, PROP_MARGIN, "0 auto");
            else if (cstring_match(value, "left") || cstring_match(value, "right"))
                applyhint(context, PROP_FLOAT, value, "");

        }

        else
        {

            applyhint(context, PROP_TEXTALIGN, (cstring_match(value, "center") || cstring_match(value, "middle")) ? "-webkit-center" : value, "");

        }

    }

    if (element->tag == HTML_TAG_BR && (value = html_getattribute(document, node, "clear")))
        applyhint(context, PROP_CLEAR, value, "");

    if (element->tag == HTML_TAG_TD || element->tag == HTML_TAG_TH)
    {

        unsigned int table = findtable(document, node);

        if (html_getattribute(document, node, "nowrap"))
            apply(context, PROP_WHITESPACE, "nowrap");

        if (table && (value = html_getattribute(document, table, "cellpadding")))
            applyhint(context, PROP_PADDING, value, "px");

        if (table && (value = html_getattribute(document, table, "border")) && cstring_read_value(value, cstring_length(value), 10))
            apply(context, PROP_BORDER, "1px solid gray");

    }

    if (element->tag == HTML_TAG_TABLE && (value = html_getattribute(document, node, "border")) && cstring_read_value(value, cstring_length(value), 10))
        apply(context, PROP_BORDER, "1px outset gray");

    if (element->tag == HTML_TAG_IFRAME && (value = html_getattribute(document, node, "frameborder")) && (cstring_match(value, "0") || cstring_match(value, "no")))
        apply(context, PROP_BORDER, "none");

}

static void quirktable(struct css_style *style, struct css_style *initial)
{

    style->fontsize = initial->fontsize;
    style->keyword = initial->keyword;
    style->lineheight = initial->lineheight;
    style->lineheightfactor = initial->lineheightfactor;
    style->lineheightset = initial->lineheightset;
    style->bold = initial->bold;
    style->italic = initial->italic;
    style->align = initial->align;
    style->whitespace = initial->whitespace;

}

static void inherit(struct css_style *style, struct css_style *parent)
{

    initstyle(style);

    style->color = parent->color;
    style->fill = parent->fill;
    style->fontsize = parent->fontsize;
    style->monospace = parent->monospace;
    style->keyword = parent->keyword;
    style->spacing = parent->spacing;
    style->collapse = parent->collapse;
    style->lineheight = parent->lineheight;
    style->lineheightfactor = parent->lineheightfactor;
    style->lineheightset = parent->lineheightset;
    style->bold = parent->bold;
    style->italic = parent->italic;
    style->align = parent->align;
    style->whitespace = parent->whitespace;
    style->liststyle = parent->liststyle;
    style->listinside = parent->listinside;
    style->decoration = parent->decoration;
    style->decorationcolor = parent->decorationcolor;
    style->decorationstyle = parent->decorationstyle;
    style->underlineoffset = parent->underlineoffset;
    style->underlineoffsetset = parent->underlineoffsetset;
    style->hidden = parent->hidden;
    style->nopointer = parent->nopointer;
    style->transform = parent->transform;
    style->opacity = parent->opacity;
    style->letterspacing = parent->letterspacing;
    style->wordspacing = parent->wordspacing;
    style->breaking = parent->breaking;
    style->textshadow = parent->textshadow;
    style->textshadowx = parent->textshadowx;
    style->textshadowy = parent->textshadowy;
    style->textshadowblur = parent->textshadowblur;
    style->textshadowcurrent = parent->textshadowcurrent;

    copylength(&style->indent, &parent->indent);

}

static void finish(struct css_style *style)
{

    unsigned int side;

    if (style->faded)
        style->hidden = 1;

    if (style->lineheightfactor)
        style->lineheight = style->fontsize * style->lineheightfactor / 1000;

    for (side = 0; side < CSS_SIDES; side++)
    {

        if (!style->borderstyle[side])
            style->borderwidth[side] = 0;

        if (style->bordercolor[side] == CSS_CURRENTCOLOR)
            style->bordercolor[side] = style->color;

    }

    if (style->decorationcolor == CSS_CURRENTCOLOR)
        style->decorationcolor = style->color;

    if (style->textshadowcurrent)
        style->textshadow = style->color;

    if (!style->outlinestyle)
        style->outlinewidth = 0;

    if (style->shadow == CSS_CURRENTCOLOR)
        style->shadow = style->color;

    if (style->insetshadow == CSS_CURRENTCOLOR)
        style->insetshadow = style->color;

}

static void blockify(struct css_style *style, struct css_style *parent)
{

    unsigned int outside = style->floating || style->position == CSS_POSITION_ABSOLUTE || style->position == CSS_POSITION_FIXED;
    unsigned int item = parent->display == CSS_DISPLAY_FLEX || parent->display == CSS_DISPLAY_GRID;

    if (outside && (style->display == CSS_DISPLAY_INLINE || style->display == CSS_DISPLAY_INLINEBLOCK))
        style->display = CSS_DISPLAY_BLOCK;

    if (item && style->display == CSS_DISPLAY_INLINE && !style->contents)
        style->display = CSS_DISPLAY_BLOCK;

}

static unsigned int isatomic(unsigned int tag)
{

    return tag == HTML_TAG_IMG || tag == HTML_TAG_INPUT || tag == HTML_TAG_SELECT || tag == HTML_TAG_TEXTAREA || tag == HTML_TAG_BUTTON;

}

static void quirkmargins(struct context *context, struct html_document *document, unsigned int node)
{

    unsigned int parent = parentelement(document, node);
    unsigned int tag = (parent) ? document->nodes[parent].tag : HTML_TAG_OTHER;

    if (tag != HTML_TAG_BODY && tag != HTML_TAG_TD && tag != HTML_TAG_TH)
        return;

    if (!prevelement(document, node))
    {

        context->style->margin[CSS_TOP].unit = CSS_UNIT_PX;
        context->style->margin[CSS_TOP].value = 0;

    }

    if (!nextelement(document, node))
    {

        context->style->margin[CSS_BOTTOM].unit = CSS_UNIT_PX;
        context->style->margin[CSS_BOTTOM].value = 0;

    }

}

static void computeelement(struct css_sheet *sheet, struct html_document *document, struct context *context, unsigned int node)
{

    struct match matches[MATCHES];
    unsigned int count = collect(sheet, document, node, context->width, context->containerwidth, context->scheme, CSS_PSEUDO_NONE, matches);
    char *styleattr = html_getattribute(document, node, "style");
    unsigned int declarationmark = sheet->declarationcount;
    unsigned int phase;

    sheet->customstart[node] = sheet->customtotal;
    sheet->customcount[node] = 0;

    if (styleattr)
        parsedeclarations(sheet, styleattr, 0, cstring_length(styleattr));

    for (phase = 0; phase < PHASES; phase++)
    {

        applyrules(context, sheet, matches, count, CSS_ORIGIN_AGENT, 0, phase);

        if (document->quirks)
            quirkmargins(context, document, node);

        if (phase != PHASE_CUSTOM)
            applyhints(context, document, node, phase == PHASE_FONT);

        applyrules(context, sheet, matches, count, CSS_ORIGIN_AUTHOR, 0, phase);
        applydeclarations(context, sheet, declarationmark, sheet->declarationcount - declarationmark, 0, phase);
        markwidget(context, sheet, declarationmark, sheet->declarationcount - declarationmark);

        if (phase == PHASE_OTHER && context->style->animation && context->style->animationfill && !context->style->animationinfinite)
        {

            struct css_keyframes *keyframes = &sheet->keyframes[context->style->animation - 1];

            applydeclarations(context, sheet, keyframes->declaration, keyframes->declarations, 0, phase);

        }

        applyrules(context, sheet, matches, count, CSS_ORIGIN_AUTHOR, 1, phase);
        applydeclarations(context, sheet, declarationmark, sheet->declarationcount - declarationmark, 1, phase);

        if (phase == PHASE_FONT && context->style->keyword && (context->style->monospace == CSS_MONOSPACE_GENERIC) != (context->parent->monospace == CSS_MONOSPACE_GENERIC))
            context->style->fontsize = (context->style->monospace == CSS_MONOSPACE_GENERIC) ? context->style->fontsize * 13 / 16 : context->style->fontsize * 16 / 13;

    }

    sheet->declarationcount = declarationmark;

    if (context->style->display == CSS_DISPLAY_INLINE && isatomic(document->nodes[node].tag))
        context->style->display = CSS_DISPLAY_INLINEBLOCK;

    if (document->nodes[node].tag == HTML_TAG_OTHER && cstring_match(html_getstring(document, document->nodes[node].name), "noscript"))
        context->style->display = CSS_DISPLAY_NONE;

    blockify(context->style, context->container);
    finish(context->style);

}

static unsigned int hasgenerated(unsigned int tag)
{

    return tag != HTML_TAG_IMG && tag != HTML_TAG_INPUT && tag != HTML_TAG_SELECT && tag != HTML_TAG_TEXTAREA && tag != HTML_TAG_SVG && tag != HTML_TAG_CANVAS && tag != HTML_TAG_VIDEO && tag != HTML_TAG_IFRAME;

}

static unsigned int containsnode(struct html_document *document, unsigned int owner, unsigned int node)
{

    if (!owner)
        return 1;

    for (; node; node = document->nodes[node].parent)
    {

        if (node == owner)
            return 1;

    }

    return 0;

}

static void popcounters(struct html_document *document, unsigned int node)
{

    while (countercount && !containsnode(document, counters[countercount - 1].owner, node))
        countercount--;

}

static void changecounters(char *list, unsigned int mode, unsigned int owner)
{

    unsigned int length = cstring_length(list);
    unsigned int offset = skipspace(list, 0, length);

    if (matchword(list, length, "none"))
        return;

    while (offset < length)
    {

        unsigned int start = offset;
        unsigned int stop = readident(list, start, length);
        int amount = (mode == PROP_COUNTERINCREMENT) ? 1 : 0;
        unsigned int found;

        if (stop == start || stop - start >= COUNTERNAME)
            return;

        offset = skipspace(list, stop, length);

        if (offset < length && (cstring_isdigit(list[offset]) || list[offset] == '-' || list[offset] == '+'))
        {

            unsigned int sign = offset;
            unsigned int digits = (list[offset] == '-' || list[offset] == '+') ? offset + 1 : offset;

            offset = digits;

            while (offset < length && cstring_isdigit(list[offset]))
                offset++;

            amount = (int)cstring_read_value(list + digits, offset - digits, 10);

            if (list[sign] == '-')
                amount = -amount;

            offset = skipspace(list, offset, length);

        }

        found = findcounter(list + start, stop - start, countercount);

        if (mode == PROP_COUNTERRESET && found && counters[found - 1].owner != owner)
            found = 0;

        if (!found && countercount < COUNTERS)
        {

            buffer_copy(counters[countercount].name, list + start, stop - start);

            counters[countercount].name[stop - start] = '\0';
            counters[countercount].value = 0;
            counters[countercount].owner = (mode == PROP_COUNTERRESET) ? owner : 0;
            found = ++countercount;

        }

        if (!found)
            return;

        if (mode == PROP_COUNTERINCREMENT)
            counters[found - 1].value += amount;
        else
            counters[found - 1].value = amount;

    }

}

static void processcounters(struct context *context, unsigned int owner)
{

    changecounters(context->counterreset, PROP_COUNTERRESET, owner);
    changecounters(context->counterincrement, PROP_COUNTERINCREMENT, owner);
    changecounters(context->counterset, PROP_COUNTERSET, owner);

}

static void computepseudo(struct css_sheet *sheet, struct html_document *document, struct context *context, struct css_style *styles, unsigned int pseudo)
{

    struct match matches[MATCHES];
    unsigned int count = collect(sheet, document, context->node, context->width, context->containerwidth, context->scheme, pseudo, matches);
    struct context pseudocontext;
    struct content content;
    struct css_style style;
    unsigned int generated;
    unsigned int phase;

    if (!count)
        return;

    buffer_copy(&pseudocontext, context, sizeof (struct context));

    pseudocontext.style = &style;
    pseudocontext.parent = context->style;
    pseudocontext.container = context->style;
    pseudocontext.content = &content;
    pseudocontext.counterreset[0] = '\0';
    pseudocontext.counterincrement[0] = '\0';
    pseudocontext.counterset[0] = '\0';
    content.length = 0;
    content.valid = 0;
    content.counted = 0;
    content.quotecount = 0;

    inherit(&style, context->style);

    for (phase = PHASE_FONT; phase < PHASES; phase++)
    {

        applyrules(&pseudocontext, sheet, matches, count, CSS_ORIGIN_AGENT, 0, phase);
        applyrules(&pseudocontext, sheet, matches, count, CSS_ORIGIN_AUTHOR, 0, phase);
        applyrules(&pseudocontext, sheet, matches, count, CSS_ORIGIN_AUTHOR, 1, phase);

    }

    if (!content.valid || style.display == CSS_DISPLAY_NONE)
        return;

    processcounters(&pseudocontext, context->node);

    if (content.counted)
        setcontent(&pseudocontext, content.raw, cstring_length(content.raw));

    resolvequotes(&content);
    blockify(&style, (context->style->contents) ? context->container : context->style);
    finish(&style);

    generated = html_addgenerated(document, context->node, (pseudo == CSS_PSEUDO_BEFORE) ? HTML_TAG_BEFORE : HTML_TAG_AFTER, content.text, content.length);

    if (generated)
        buffer_copy(&styles[generated], &style, sizeof (struct css_style));

}

static void computeplaceholder(struct css_sheet *sheet, struct html_document *document, struct context *context)
{

    struct match matches[MATCHES];
    unsigned int count = collect(sheet, document, context->node, context->width, context->containerwidth, context->scheme, CSS_PSEUDO_PLACEHOLDER, matches);
    struct context pseudocontext;
    struct content content;
    struct css_style style;
    unsigned int phase;

    context->style->placeholder = context->style->color;

    if (!count)
        return;

    buffer_copy(&pseudocontext, context, sizeof (struct context));

    pseudocontext.style = &style;
    pseudocontext.parent = context->style;
    pseudocontext.container = context->style;
    pseudocontext.content = &content;
    pseudocontext.counterreset[0] = '\0';
    pseudocontext.counterincrement[0] = '\0';
    pseudocontext.counterset[0] = '\0';
    content.length = 0;
    content.valid = 0;
    content.counted = 0;
    content.quotecount = 0;

    inherit(&style, context->style);

    for (phase = PHASE_FONT; phase < PHASES; phase++)
    {

        applyrules(&pseudocontext, sheet, matches, count, CSS_ORIGIN_AGENT, 0, phase);
        applyrules(&pseudocontext, sheet, matches, count, CSS_ORIGIN_AUTHOR, 0, phase);
        applyrules(&pseudocontext, sheet, matches, count, CSS_ORIGIN_AUTHOR, 1, phase);

    }

    finish(&style);

    context->style->placeholder = style.color;

}

struct mediabounds
{

    int minwidth;
    int maxwidth;

};

static int mediamilli(char *text, unsigned int start, unsigned int end)
{

    struct number number;

    start = skipspace(text, start, end);

    while (end > start && isspace(text[end - 1]))
        end--;

    if (end - start > 6 && buffer_match(text + start, "calc(", 5) && text[end - 1] == ')')
    {

        unsigned int i;

        for (i = start + 5; i + 2 < end - 1; i++)
        {

            if (isspace(text[i]) && (text[i + 1] == '-' || text[i + 1] == '+') && isspace(text[i + 2]))
            {

                int left = mediamilli(text, start + 5, i);
                int right = mediamilli(text, i + 3, end - 1);

                if (left < 0 || right < 0)
                    return -1;

                return (text[i + 1] == '-') ? left - right : left + right;

            }

        }

        return mediamilli(text, start + 5, end - 1);

    }

    number = parsenumber(text + start, end - start);

    if (!number.length || number.milli < 0)
        return -1;

    if (matchword(text + start + number.length, end - start - number.length, "em") || matchword(text + start + number.length, end - start - number.length, "rem"))
        return number.milli * 16;

    return number.milli;

}

static unsigned int boundwidth(struct mediabounds *bounds, char *op, unsigned int oplength, int milli)
{

    int floor = milli / 1000;
    int ceil = (milli + 999) / 1000;

    if (milli < 0)
        return 0;

    if (op[0] == '>' || op[0] == '=')
    {

        int least = (op[0] == '>' && oplength == 1) ? floor + 1 : ceil;

        if (least > bounds->minwidth)
            bounds->minwidth = least;

    }

    if (op[0] == '<' || op[0] == '=')
    {

        int most = (op[0] == '<' && oplength == 1) ? ceil - 1 : floor;

        if (most < bounds->maxwidth)
            bounds->maxwidth = most;

    }

    return 1;

}

static unsigned int findoperator(char *text, unsigned int start, unsigned int end)
{

    while (start < end && text[start] != '<' && text[start] != '>' && text[start] != '=')
        start++;

    return start;

}

static unsigned int operatorlength(char *text, unsigned int offset, unsigned int end)
{

    return (offset + 1 < end && text[offset] != '=' && text[offset + 1] == '=') ? 2 : 1;

}

static unsigned int evaluaterange(struct mediabounds *bounds, char *text, unsigned int start, unsigned int end)
{

    unsigned int first = findoperator(text, start, end);
    unsigned int firstlength = operatorlength(text, first, end);
    unsigned int second = findoperator(text, first + firstlength, end);
    unsigned int namestart = skipspace(text, start, first);
    char mirrored[2];

    if (first - namestart >= 5 && buffer_match(text + namestart, "width", 5) && (first - namestart == 5 || isspace(text[namestart + 5])))
        return boundwidth(bounds, text + first, firstlength, mediamilli(text, first + firstlength, end));

    namestart = skipspace(text, first + firstlength, second);

    if (second - namestart >= 5 && buffer_match(text + namestart, "width", 5))
    {

        mirrored[0] = (text[first] == '<') ? '>' : (text[first] == '>') ? '<' : '=';
        mirrored[1] = '=';

        if (!boundwidth(bounds, mirrored, firstlength, mediamilli(text, start, first)))
            return 0;

        if (second < end)
            return boundwidth(bounds, text + second, operatorlength(text, second, end), mediamilli(text, second + operatorlength(text, second, end), end));

        return 1;

    }

    return 1;

}

static unsigned int matchfeature(char *name, char *text, unsigned int start, unsigned int end)
{

    unsigned int length = end - start;
    char *value = text + start;

    if (cstring_match(name, "hover") || cstring_match(name, "any-hover"))
        return !length || matchword(value, length, "hover");

    if (cstring_match(name, "pointer") || cstring_match(name, "any-pointer"))
        return !length || matchword(value, length, "fine");

    if (cstring_match(name, "forced-colors"))
        return length && matchword(value, length, "none");

    if (cstring_match(name, "prefers-reduced-motion") || cstring_match(name, "prefers-contrast") || cstring_match(name, "prefers-reduced-transparency"))
        return length && matchword(value, length, "no-preference");

    if (cstring_match(name, "orientation"))
        return !length || matchword(value, length, "landscape");

    if (cstring_match(name, "display-mode"))
        return !length || matchword(value, length, "browser");

    if (cstring_match(name, "-webkit-min-device-pixel-ratio") || cstring_match(name, "min-resolution"))
        return 0;

    return 1;

}

static unsigned int evaluatequery(struct parser *parser, char *text, unsigned int start, unsigned int end)
{

    unsigned int offset = skipspace(text, start, end);
    unsigned int scheme = parser->scheme;
    struct mediabounds bounds;

    bounds.minwidth = 0;
    bounds.maxwidth = NOLIMIT;

    while (offset < end)
    {

        unsigned int stop;

        if (text[offset] == '(')
        {

            unsigned int close = findclose(text, offset, end);
            unsigned int colon = findstop(text, offset + 1, close, ":");
            unsigned int namestart = skipspace(text, offset + 1, colon);
            unsigned int nameend = namestart;
            unsigned int valuestart = skipspace(text, colon + 1, close);
            unsigned int valueend = close;
            char name[32];
            unsigned int i;

            if (colon == close && findoperator(text, offset + 1, close) < close)
            {

                if (!evaluaterange(&bounds, text, offset + 1, close))
                    return 0;

                offset = skipspace(text, close + 1, end);

                continue;

            }

            while (nameend < colon && !isspace(text[nameend]) && nameend - namestart < 31)
                nameend++;

            while (valueend > valuestart && isspace(text[valueend - 1]))
                valueend--;

            if (colon == close)
                valuestart = valueend = close;

            for (i = namestart; i < nameend; i++)
                name[i - namestart] = lower(text[i]);

            name[nameend - namestart] = '\0';

            if (cstring_match(name, "min-width"))
            {

                if (!boundwidth(&bounds, ">=", 2, mediamilli(text, valuestart, valueend)))
                    return 0;

            }

            else if (cstring_match(name, "max-width"))
            {

                if (!boundwidth(&bounds, "<=", 2, mediamilli(text, valuestart, valueend)))
                    return 0;

            }

            else if (cstring_match(name, "prefers-color-scheme") && valueend > valuestart)
            {

                unsigned int wanted = (lower(text[valuestart]) == 'd') ? CSS_SCHEME_DARK : CSS_SCHEME_LIGHT;

                if (scheme && scheme != wanted)
                    return 0;

                scheme = wanted;

            }

            else if (!matchfeature(name, text, valuestart, valueend))
            {

                return 0;

            }

            offset = skipspace(text, close + 1, end);

            continue;

        }

        stop = readident(text, offset, end);

        if (stop == offset)
            return 0;

        if (!(matchword(text + offset, stop - offset, "all") || matchword(text + offset, stop - offset, "screen") || matchword(text + offset, stop - offset, "only") || matchword(text + offset, stop - offset, "and")))
            return 0;

        offset = skipspace(text, stop, end);

    }

    parser->scheme = scheme;
    parser->minwidth = (bounds.minwidth > parser->minwidth) ? bounds.minwidth : parser->minwidth;
    parser->maxwidth = (bounds.maxwidth < parser->maxwidth) ? bounds.maxwidth : parser->maxwidth;

    return 1;

}

static unsigned int evaluatemedia(struct parser *parser, char *text, unsigned int start, unsigned int end)
{

    if (skipspace(text, start, end) == end)
        return 1;

    while (start < end)
    {

        unsigned int stop = findstop(text, start, end, ",");

        if (evaluatequery(parser, text, start, stop))
            return 1;

        start = stop + 1;

    }

    return 0;

}

static unsigned int evaluatecontainer(struct parser *parser, char *text, unsigned int start, unsigned int end)
{

    int minwidth = parser->minwidth;
    int maxwidth = parser->maxwidth;
    unsigned int offset = skipspace(text, start, end);
    unsigned int matched;

    if (offset >= end || text[offset] != '(')
        return 0;

    parser->minwidth = parser->containermin;
    parser->maxwidth = parser->containermax;
    matched = evaluatequery(parser, text, offset, end);

    if (matched)
    {

        parser->containermin = parser->minwidth;
        parser->containermax = parser->maxwidth;

    }

    parser->minwidth = minwidth;
    parser->maxwidth = maxwidth;

    return matched;

}

static void parseblock(struct parser *parser, unsigned int start, unsigned int end);

static void parsekeyframes(struct css_sheet *sheet, char *text, unsigned int namestart, unsigned int nameend, unsigned int close)
{

    struct css_keyframes *keyframes;
    unsigned int offset = nameend + 1;

    if (sheet->keyframecount >= CSS_KEYFRAMES)
        return;

    namestart = skipspace(text, namestart, nameend);

    while (nameend > namestart && (isspace(text[nameend - 1]) || text[nameend - 1] == '"' || text[nameend - 1] == '\''))
        nameend--;

    if (text[namestart] == '"' || text[namestart] == '\'')
        namestart++;

    keyframes = &sheet->keyframes[sheet->keyframecount];
    keyframes->name = pooladd(sheet, text + namestart, nameend - namestart, POOL_LOWER);
    keyframes->declarations = 0;

    while (offset < close)
    {

        unsigned int stop = findstop(text, offset, close, "{");
        unsigned int end;

        if (stop >= close)
            break;

        end = findclose(text, stop, close);

        if (contains(text + offset, stop - offset, "to") || contains(text + offset, stop - offset, "100%"))
        {

            keyframes->declaration = sheet->declarationcount;

            parsedeclarations(sheet, text, stop + 1, end);

            keyframes->declarations = sheet->declarationcount - keyframes->declaration;

        }

        offset = end + 1;

    }

    sheet->keyframecount++;

}

static unsigned int orderlayers(struct css_sheet *sheet, unsigned int parent, unsigned int next)
{

    unsigned int i;

    for (i = 0; i < sheet->layercount; i++)
    {

        if (sheet->layerparent[i] != parent)
            continue;

        next = orderlayers(sheet, i, next);
        sheet->layerorder[i] = next++;

    }

    return next;

}

static unsigned int findlayer(struct css_sheet *sheet, char *name, unsigned int length)
{

    unsigned int parent = CSS_LAYERS;
    unsigned int dot = length;
    unsigned int i;

    for (i = 0; i < sheet->layercount; i++)
    {

        if (matchword(name, length, poolstring(sheet, sheet->layers[i])))
            return i;

    }

    if (sheet->layercount >= CSS_LAYERS)
        return CSS_LAYERS - 1;

    while (dot && name[dot - 1] != '.')
        dot--;

    if (dot > 1)
        parent = findlayer(sheet, name, dot - 1);

    if (sheet->layercount >= CSS_LAYERS)
        return CSS_LAYERS - 1;

    sheet->layers[sheet->layercount] = pooladd(sheet, name, length, POOL_EXACT);
    sheet->layerparent[sheet->layercount] = parent;
    sheet->layercount++;

    orderlayers(sheet, CSS_LAYERS, 0);

    return sheet->layercount - 1;

}

static unsigned int layerof(struct parser *parser, char *text, unsigned int start, unsigned int end)
{

    char name[LAYERNAME];
    unsigned int count = 0;

    start = skipspace(text, start, end);

    while (end > start && isspace(text[end - 1]))
        end--;

    if (parser->layername)
        count = cstring_write(name, LAYERNAME - 1, poolstring(parser->sheet, parser->layername), 0);

    if (count)
        count += cstring_write(name, LAYERNAME - 1, ".", count);

    if (start == end)
        count += cstring_write_fmt(name, LAYERNAME - 1, count, "@%u", &parser->sheet->layercount);
    else
        count += buffer_write(name, LAYERNAME - 1, text + start, end - start, count);

    return findlayer(parser->sheet, name, count);

}

static void parselayers(struct parser *parser, char *text, unsigned int start, unsigned int end)
{

    while (start < end)
    {

        unsigned int stop = findstop(text, start, end, ",");

        layerof(parser, text, start, stop);

        start = stop + 1;

    }

}

static unsigned int supportsdisplay(char *text, unsigned int length)
{

    return matchword(text, length, "block") || matchword(text, length, "inline") || matchword(text, length, "inline-block") || matchword(text, length, "flex") || matchword(text, length, "inline-flex") || matchword(text, length, "grid") || matchword(text, length, "inline-grid") || matchword(text, length, "contents") || matchword(text, length, "none") || matchword(text, length, "flow-root") || matchword(text, length, "list-item") || matchword(text, length, "table") || matchword(text, length, "table-row") || matchword(text, length, "table-cell");

}

static unsigned int hasbang(char *text, unsigned int start, unsigned int end)
{

    unsigned int i;

    for (i = start; i < end; i++)
    {

        if (text[i] == '!' && !(i > start && text[i - 1] == '<' && i + 2 < end && text[i + 1] == '-' && text[i + 2] == '-'))
            return 1;

    }

    return 0;

}

static unsigned int supportsdeclaration(char *text, unsigned int start, unsigned int end)
{

    unsigned int colon = findstop(text, start, end, ":");
    unsigned int nameend = colon;
    unsigned int value;
    unsigned int valueend = end;
    unsigned int property;

    if (colon >= end)
        return 0;

    while (nameend > start && isspace(text[nameend - 1]))
        nameend--;

    value = skipspace(text, colon + 1, end);

    while (valueend > value && isspace(text[valueend - 1]))
        valueend--;

    if (valueend - value > 10 && text[valueend - 10] == '!' && (matchword(text + valueend - 9, 9, "important") || matchword(text + valueend - 9, 9, "IMPORTANT")))
        valueend -= 10;

    while (valueend > value && isspace(text[valueend - 1]))
        valueend--;

    if (findstop(text, value, valueend, ";") < valueend || hasbang(text, value, valueend))
        return 0;

    if (nameend - start > 2 && text[start] == '-' && text[start + 1] == '-')
        return 1;

    property = findproperty(text + start, nameend - start);

    if (!property || property >= PROPERTIES || valueend <= value)
        return 0;

    if (contains(text + value, valueend - value, "var(") || contains(text + value, valueend - value, "VAR("))
        return 1;

    if (property == PROP_DISPLAY)
        return supportsdisplay(text + value, valueend - value);

    if (nameend - start >= 5 && matchword(text + nameend - 5, 5, "color"))
        return parsecolor(text + value, valueend - value).valid;

    return 1;

}

static unsigned int supportsatrule(char *text, unsigned int start, unsigned int end)
{

    start = skipspace(text, start, end);

    while (end > start && isspace(text[end - 1]))
        end--;

    if (start >= end || text[start] != '@')
        return 0;

    start++;

    return matchword(text + start, end - start, "media") || matchword(text + start, end - start, "supports") || matchword(text + start, end - start, "container") || matchword(text + start, end - start, "layer") || matchword(text + start, end - start, "keyframes") || matchword(text + start, end - start, "import");

}

static unsigned int evaluatesupports(char *text, unsigned int start, unsigned int end)
{

    unsigned int result = 0;
    unsigned int combine = 0;
    unsigned int first = 1;

    start = skipspace(text, start, end);

    while (end > start && isspace(text[end - 1]))
        end--;

    if (end - start > 4 && matchword(text + start, 3, "not") && isspace(text[start + 3]))
    {

        unsigned int operand = skipspace(text, start + 3, end);

        if (text[operand] != '(' || findclose(text, operand, end) + 1 != end)
            return 0;

        return !evaluatesupports(text, operand, end);

    }

    while (start < end)
    {

        unsigned int current = 0;

        start = skipspace(text, start, end);

        if (start >= end)
            break;

        if (!first)
        {

            if (end - start > 3 && matchword(text + start, 3, "and") && isspace(text[start + 3]))
            {

                combine = 1;
                start = skipspace(text, start + 3, end);

            }

            else if (end - start > 2 && matchword(text + start, 2, "or") && isspace(text[start + 2]))
            {

                combine = 2;
                start = skipspace(text, start + 2, end);

            }

            else
            {

                return 0;

            }

        }

        if (text[start] == '(')
        {

            unsigned int close = findclose(text, start, end);
            unsigned int inner = skipspace(text, start + 1, close);

            if (close >= end)
                return 0;

            if (text[inner] == '(' || (close - inner > 3 && matchword(text + inner, 3, "not") && isspace(text[inner + 3])))
                current = evaluatesupports(text, inner, close);
            else
                current = supportsdeclaration(text, inner, close);

            start = close + 1;

        }

        else if (end - start > 9 && buffer_match(text + start, "selector(", 9))
        {

            unsigned int close = findclose(text, start + 8, end);

            if (close >= end)
                return 0;

            current = 1;
            start = close + 1;

        }

        else if (end - start > 8 && buffer_match(text + start, "at-rule(", 8))
        {

            unsigned int close = findclose(text, start + 7, end);

            if (close >= end)
                return 0;

            current = supportsatrule(text, start + 8, close);
            start = close + 1;

        }

        else
        {

            unsigned int name = start;

            while (name < end && isidentchar(text[name]))
                name++;

            if (name == start || name >= end || text[name] != '(')
                return 0;

            current = 0;
            start = findclose(text, name, end) + 1;

        }

        result = (first) ? current : (combine == 1) ? (result && current) : (result || current);
        first = 0;

    }

    return result;

}

unsigned int css_supports(char *text, unsigned int length)
{

    return evaluatesupports(text, 0, length);

}

static void parseinlayer(struct parser *parser, char *text, unsigned int nameend, unsigned int stop, unsigned int start, unsigned int close)
{

    unsigned int layer = parser->layer;
    unsigned int layername = parser->layername;

    parser->layer = layerof(parser, text, nameend, stop);
    parser->layername = parser->sheet->layers[(parser->layer < parser->sheet->layercount) ? parser->layer : parser->sheet->layercount - 1];

    parseblock(parser, start, close);

    parser->layer = layer;
    parser->layername = layername;

}

static void parseatrule(struct parser *parser, unsigned int end)
{

    char *text = parser->text;
    unsigned int namestart = parser->offset + 1;
    unsigned int nameend = readident(text, namestart, end);
    unsigned int stop = findstop(text, nameend, end, ";{");
    unsigned int close;

    if (stop >= end || text[stop] == ';')
    {

        if (stop < end && matchword(text + namestart, nameend - namestart, "layer"))
            parselayers(parser, text, nameend, stop);

        parser->offset = stop + 1;

        return;

    }

    close = findclose(text, stop, end);
    parser->offset = close + 1;

    if (matchword(text + namestart, nameend - namestart, "media"))
    {

        unsigned int scheme = parser->scheme;
        int minwidth = parser->minwidth;
        int maxwidth = parser->maxwidth;

        if (evaluatemedia(parser, text, nameend, stop))
            parseblock(parser, stop + 1, close);

        parser->scheme = scheme;
        parser->minwidth = minwidth;
        parser->maxwidth = maxwidth;

    }

    else if (matchword(text + namestart, nameend - namestart, "container"))
    {

        int containermin = parser->containermin;
        int containermax = parser->containermax;

        if (evaluatecontainer(parser, text, nameend, stop))
            parseblock(parser, stop + 1, close);

        parser->containermin = containermin;
        parser->containermax = containermax;

    }

    else if (matchword(text + namestart, nameend - namestart, "supports"))
    {

        if (evaluatesupports(text, nameend, stop))
            parseblock(parser, stop + 1, close);

    }

    else if (matchword(text + namestart, nameend - namestart, "layer"))
    {

        parseinlayer(parser, text, nameend, stop, stop + 1, close);

    }

    else if (matchword(text + namestart, nameend - namestart, "keyframes") || matchword(text + namestart, nameend - namestart, "-webkit-keyframes"))
    {

        parsekeyframes(parser->sheet, text, nameend, stop, close);

    }

}

static void parseblock(struct parser *parser, unsigned int start, unsigned int end)
{

    char *text = parser->text;

    parser->offset = start;

    while (parser->offset < end)
    {

        unsigned int offset = skipspace(text, parser->offset, end);
        unsigned int stop;
        unsigned int close;

        parser->offset = offset;

        if (offset >= end)
            break;

        if (offset + 4 <= end && buffer_match(text + offset, "<!--", 4))
        {

            parser->offset += 4;

            continue;

        }

        if (offset + 3 <= end && buffer_match(text + offset, "-->", 3))
        {

            parser->offset += 3;

            continue;

        }

        if (offset + 9 <= end && buffer_match(text + offset, "<![CDATA[", 9))
        {

            parser->offset += 9;

            continue;

        }

        if (offset + 3 <= end && buffer_match(text + offset, "]]>", 3))
        {

            parser->offset += 3;

            continue;

        }

        if (text[offset] == '}' || text[offset] == ';')
        {

            parser->offset++;

            continue;

        }

        if (text[offset] == '@')
        {

            parseatrule(parser, end);

            continue;

        }

        stop = findstop(text, offset, end, "{;");

        if (stop >= end)
            break;

        if (text[stop] == ';')
        {

            parser->offset = stop + 1;

            continue;

        }

        close = findclose(text, stop, end);

        parsebody(parser, parser->text, offset, stop, stop + 1, close, 0);

        parser->offset = close + 1;

    }

}

static unsigned int writefraction(char *out, unsigned int size, unsigned int offset, unsigned int value, unsigned int scale, unsigned int places)
{

    unsigned int step = (places == 2) ? 10 : 1;
    unsigned int thousandths = (value * 1000 / step + scale / 2) / scale * step;
    unsigned int whole = thousandths / 1000;
    unsigned int fraction = thousandths % 1000;
    char digits[4];
    unsigned int count = 3;

    offset += cstring_write_fmt(out, size, offset, "%u", &whole);

    if (!fraction)
        return offset;

    digits[0] = '0' + fraction / 100;
    digits[1] = '0' + fraction / 10 % 10;
    digits[2] = '0' + fraction % 10;

    while (count > 1 && digits[count - 1] == '0')
        count--;

    digits[count] = '\0';

    return offset + cstring_write_fmt(out, size, offset, ".%s", digits);

}

static unsigned int writecolor(char *out, unsigned int size, unsigned int color)
{

    unsigned int alpha = color >> 24;
    unsigned int r = (color >> 16) & 0xFF;
    unsigned int g = (color >> 8) & 0xFF;
    unsigned int b = color & 0xFF;
    unsigned int offset;

    if (alpha == 0xFF)
        return cstring_write_fmt(out, size, 0, "rgb(%u, %u, %u)", &r, &g, &b);

    offset = cstring_write_fmt(out, size, 0, "rgba(%u, %u, %u, ", &r, &g, &b);
    offset = writefraction(out, size, offset, alpha, 255, 2);

    return offset + cstring_write_fmt(out, size, offset, ")");

}

static unsigned int writelength(char *out, unsigned int size, struct css_length *length)
{

    unsigned int offset;

    if (length->unit == CSS_UNIT_AUTO)
        return cstring_write_fmt(out, size, 0, "auto");

    if (length->unit == CSS_UNIT_PERCENT)
    {

        offset = writefraction(out, size, 0, (length->value < 0) ? -length->value : length->value, 1000, 3);

        return offset + cstring_write_fmt(out, size, offset, "%s", "%");

    }

    if (length->unit != CSS_UNIT_PX)
        return 0;

    return cstring_write_fmt(out, size, 0, "%ipx", &length->value);

}

static unsigned int matchname(char *text, unsigned int length, char *part, char *suffix)
{

    unsigned int partlength = cstring_length(part);

    return length >= partlength && buffer_match(text, part, partlength) && cstring_match(text + partlength, suffix);

}

static int findcorner(char *property)
{

    unsigned int length = cstring_length(property);
    unsigned int corner;

    if (length < 7 || !buffer_match(property, "border-", 7))
        return -1;

    for (corner = 0; corner < CSS_CORNERS; corner++)
    {

        if (matchname(property + 7, length - 7, cornernames[corner], "-radius") || matchname(property + 7, length - 7, logicalcorners[corner], "-radius"))
            return corner;

    }

    return -1;

}

static int findside(char *property, char *prefix, char *suffix)
{

    unsigned int prefixlength = cstring_length(prefix);
    unsigned int length = cstring_length(property);
    unsigned int side;

    if (length < prefixlength || !buffer_match(property, prefix, prefixlength))
        return -1;

    for (side = 0; side < CSS_SIDES; side++)
    {

        if (matchname(property + prefixlength, length - prefixlength, sidenames[side], suffix) || matchname(property + prefixlength, length - prefixlength, logicalsides[side], suffix))
            return side;

    }

    return -1;

}

static char *displayname(struct css_style *style)
{

    if (style->contents)
        return "contents";

    if (style->flexbox)
        return (style->display == CSS_DISPLAY_INLINEBLOCK) ? "inline-flex" : "flex";

    if (style->gridbox)
        return (style->display == CSS_DISPLAY_INLINEBLOCK) ? "inline-grid" : "grid";

    switch (style->display)
    {

    case CSS_DISPLAY_INLINE:
        return "inline";

    case CSS_DISPLAY_LISTITEM:
        return "list-item";

    case CSS_DISPLAY_INLINEBLOCK:
        return "inline-block";

    case CSS_DISPLAY_NONE:
        return "none";

    case CSS_DISPLAY_TABLE:
        return "table";

    case CSS_DISPLAY_ROWGROUP:
        return "table-row-group";

    case CSS_DISPLAY_ROW:
        return "table-row";

    case CSS_DISPLAY_CELL:
        return "table-cell";

    }

    return "block";

}

static char *keywordvalue(struct css_style *style, char *property)
{

    if (cstring_match(property, "display"))
        return displayname(style);

    if (cstring_match(property, "position"))
        return (style->sticky) ? "sticky" : (style->position == CSS_POSITION_RELATIVE) ? "relative" : (style->position == CSS_POSITION_ABSOLUTE) ? "absolute" : (style->position == CSS_POSITION_FIXED) ? "fixed" : "static";

    if (cstring_match(property, "visibility"))
        return (style->hidden) ? "hidden" : "visible";

    if (cstring_match(property, "float"))
        return (style->floating == CSS_FLOAT_LEFT) ? "left" : (style->floating == CSS_FLOAT_RIGHT) ? "right" : "none";

    if (cstring_match(property, "overflow") || cstring_match(property, "overflow-x") || cstring_match(property, "overflow-y"))
        return (style->overflow) ? "hidden" : "visible";

    if (cstring_match(property, "text-align"))
        return (style->align == CSS_ALIGN_CENTER) ? "center" : (style->align == CSS_ALIGN_RIGHT) ? "right" : (style->align == CSS_ALIGN_WEBKITCENTER) ? "-webkit-center" : (style->align == CSS_ALIGN_JUSTIFY) ? "justify" : "start";

    if (cstring_match(property, "font-weight"))
        return (style->bold) ? "700" : "400";

    if (cstring_match(property, "font-style"))
        return (style->italic) ? "italic" : "normal";

    if (cstring_match(property, "pointer-events"))
        return (style->nopointer) ? "none" : "auto";

    if (cstring_match(property, "box-sizing"))
        return (style->borderbox) ? "border-box" : "content-box";

    if (cstring_match(property, "background-image"))
        return (!style->bgurl && !style->gradient) ? "none" : 0;

    if (cstring_match(property, "appearance"))
        return (style->appearance) ? "none" : "auto";

    if (cstring_match(property, "background-attachment"))
        return "scroll";

    if (cstring_match(property, "background-clip"))
        return (style->backgroundclip) ? "text" : "border-box";

    if (cstring_match(property, "background-origin"))
        return "padding-box";

    if (cstring_match(property, "background-repeat"))
        return "repeat";

    if (cstring_match(property, "background-size"))
        return "auto";

    if (cstring_match(property, "background-position"))
        return "0% 0%";

    if (cstring_match(property, "border-image-source"))
        return "none";

    if (cstring_match(property, "border-image-slice"))
        return "100%";

    if (cstring_match(property, "border-image-width"))
        return "1";

    if (cstring_match(property, "border-image-outset"))
        return "0";

    if (cstring_match(property, "border-image-repeat"))
        return "stretch";

    if (findside(property, "border-", "-style") >= 0)
        return (style->borderstyle[findside(property, "border-", "-style")]) ? "solid" : "none";

    return 0;

}

unsigned int css_serialize(struct css_style *style, char *property, char *out, unsigned int size)
{

    char *keyword = keywordvalue(style, property);
    unsigned int fontsize = style->fontsize;
    int zindex = style->zindex;
    int side;

    if (keyword)
        return cstring_write_fmt(out, size, 0, "%s", keyword);

    if (cstring_match(property, "color"))
        return writecolor(out, size, style->color);

    if (cstring_match(property, "background-color"))
        return writecolor(out, size, style->background);

    if (cstring_match(property, "opacity"))
        return writefraction(out, size, 0, style->opacity, 255, 2);

    if (cstring_match(property, "font-size"))
        return cstring_write_fmt(out, size, 0, "%upx", &fontsize);

    if (cstring_match(property, "z-index"))
        return (style->stacked) ? cstring_write_fmt(out, size, 0, "%i", &zindex) : cstring_write_fmt(out, size, 0, "auto");

    side = findside(property, "margin-", "");

    if (side >= 0)
        return writelength(out, size, &style->margin[side]);

    side = findside(property, "padding-", "");

    if (side >= 0)
        return writelength(out, size, &style->padding[side]);

    side = findside(property, "", "");

    if (side >= 0)
        return writelength(out, size, &style->inset[side]);

    side = findside(property, "border-", "-width");

    if (side >= 0)
    {

        unsigned int width = (style->borderstyle[side]) ? style->borderwidth[side] : 0;

        return cstring_write_fmt(out, size, 0, "%upx", &width);

    }

    side = findside(property, "border-", "-color");

    if (side >= 0)
        return writecolor(out, size, style->bordercolor[side]);

    side = findcorner(property);

    if (side >= 0)
        return writelength(out, size, &style->radius[side]);

    return 0;

}

struct css_color css_parsecolor(char *text, unsigned int length)
{

    struct css_color result;
    struct colorvalue color;
    char lowered[64];
    unsigned int i;

    result.value = 0;
    result.valid = 0;

    if (length >= 64)
        return result;

    for (i = 0; i < length; i++)
        lowered[i] = (text[i] >= 'A' && text[i] <= 'Z') ? text[i] + 32 : text[i];

    color = parsecolor(lowered, length);
    result.value = color.value;
    result.valid = color.valid;

    return result;

}

void css_setbase(struct css_sheet *sheet, char *url)
{

    sheet->currentbase = 0;

    if (url && sheet->basecount < CSS_BASES)
    {

        sheet->bases[sheet->basecount++] = pooladd(sheet, url, cstring_length(url), POOL_EXACT);
        sheet->currentbase = sheet->basecount;

    }

}

void css_setscope(struct css_sheet *sheet, unsigned int host)
{

    sheet->currentscope = host;

}

char *css_backgroundurl(struct css_sheet *sheet, struct css_style *style)
{

    return (style->bgurl) ? sheet->urltext + style->bgurl - 1 : 0;

}

char *css_maskurl(struct css_sheet *sheet, struct css_style *style)
{

    return (style->mask.url) ? sheet->urltext + style->mask.url - 1 : 0;

}

char *css_maskbase(struct css_sheet *sheet, struct css_style *style)
{

    return (style->mask.base) ? poolstring(sheet, sheet->bases[style->mask.base - 1]) : 0;

}

char *css_backgroundbase(struct css_sheet *sheet, struct css_style *style)
{

    return (style->bgbase) ? poolstring(sheet, sheet->bases[style->bgbase - 1]) : 0;

}

unsigned int css_matchviewport(char *media, int width, unsigned int dark)
{

    unsigned int length = cstring_length(media);
    unsigned int start = 0;

    if (skipspace(media, 0, length) == length)
        return 1;

    while (start < length)
    {

        unsigned int stop = findstop(media, start, length, ",");
        struct parser parser;

        parser.scheme = CSS_SCHEME_ANY;
        parser.minwidth = 0;
        parser.maxwidth = NOLIMIT;
        parser.containermin = 0;
        parser.containermax = NOLIMIT;

        if (evaluatequery(&parser, media, start, stop) && width >= parser.minwidth && width <= parser.maxwidth && (parser.scheme == CSS_SCHEME_ANY || parser.scheme == ((dark) ? CSS_SCHEME_DARK : CSS_SCHEME_LIGHT)))
            return 1;

        start = stop + 1;

    }

    return 0;

}

unsigned int css_matchmedia(char *media)
{

    struct parser parser;

    parser.scheme = CSS_SCHEME_ANY;
    parser.minwidth = 0;
    parser.maxwidth = NOLIMIT;
    parser.containermin = 0;
    parser.containermax = NOLIMIT;

    return !media || evaluatemedia(&parser, media, 0, cstring_length(media));

}

void css_parse(struct css_sheet *sheet, char *media, char *text, unsigned int count, unsigned int origin)
{

    struct parser parser;

    parser.sheet = sheet;
    parser.text = text;
    parser.offset = 0;
    parser.origin = origin;
    parser.scheme = CSS_SCHEME_ANY;
    parser.minwidth = 0;
    parser.maxwidth = NOLIMIT;
    parser.containermin = 0;
    parser.containermax = NOLIMIT;
    parser.layer = CSS_LAYERS;
    parser.layername = 0;

    if (!media || evaluatemedia(&parser, media, 0, cstring_length(media)))
        parseblock(&parser, (count >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) ? 3 : 0, count);

}

void css_reset(struct css_sheet *sheet)
{

    unsigned int i;

    sheet->partcount = 0;
    sheet->selectorcount = 0;
    sheet->declarationcount = 0;
    sheet->rulecount = 0;
    sheet->keyframecount = 0;
    sheet->layercount = 0;
    sheet->basecount = 0;
    sheet->currentbase = 0;
    sheet->poolcount = 1;
    sheet->pool[0] = '\0';
    sheet->full = 0;
    sheet->containerrules = 0;
    sheet->currentscope = 0;

    for (i = 0; i < HTML_NODES; i++)
        sheet->containerwidth[i] = -1;

    css_parse(sheet, 0, agent, cstring_length(agent), CSS_ORIGIN_AGENT);

}

static int containerwidth(struct css_sheet *sheet, struct html_document *document, struct css_style *styles, unsigned int node)
{

    for (; node; node = parentelement(document, node))
    {

        if (styles[node].container)
            return sheet->containerwidth[node];

    }

    return -1;

}

void css_compute(struct css_sheet *sheet, struct html_document *document, struct css_style *styles, unsigned int width, unsigned int height, unsigned int scheme)
{

    struct css_style root;
    struct context context;
    unsigned int full = sheet->full;
    unsigned int poolmark = sheet->poolcount;
    unsigned int node;

    html_dropgenerated(document);
    initstyle(&root);

    countercount = 0;
    quotedepth = 0;
    sheet->customtotal = 0;
    sheet->gradientcount = 0;
    sheet->urltextcount = 0;
    sheet->gridcount = 0;
    context.sheet = sheet;
    context.document = document;
    context.rootsize = 16;
    context.width = width;
    context.height = height;
    context.scheme = scheme;
    context.content = 0;

    for (node = html_next(document, 0, 0); node; node = html_next(document, node, 0))
    {

        unsigned int parent = parentelement(document, node);
        unsigned int outer;

        if (document->nodes[node].type == HTML_NODE_TEXT)
        {

            inherit(&styles[node], (parent) ? &styles[parent] : &root);
            finish(&styles[node]);

            if (parent && document->nodes[parent].type == HTML_NODE_ELEMENT && cstring_match(html_getstring(document, document->nodes[parent].name), "details") && !html_getattribute(document, parent, "open"))
                styles[node].display = CSS_DISPLAY_NONE;

        }

        if (document->nodes[node].type != HTML_NODE_ELEMENT)
            continue;

        context.node = node;
        context.style = &styles[node];
        context.parent = (parent) ? &styles[parent] : &root;
        context.container = context.parent;
        outer = parent;

        while (outer && styles[outer].contents)
        {

            outer = parentelement(document, outer);
            context.container = (outer) ? &styles[outer] : &root;

        }

        context.containerwidth = (sheet->containerrules) ? containerwidth(sheet, document, styles, parent) : -1;

        inherit(context.style, context.parent);

        if (document->quirks && document->nodes[node].tag == HTML_TAG_TABLE)
            quirktable(context.style, &root);

        if (document->nodes[node].tag == HTML_TAG_TABLE && context.style->align == CSS_ALIGN_WEBKITCENTER)
            context.style->align = CSS_ALIGN_LEFT;

        popcounters(document, node);

        context.counterreset[0] = '\0';
        context.counterincrement[0] = '\0';
        context.counterset[0] = '\0';

        computeelement(sheet, document, &context, node);

        if (context.style->display != CSS_DISPLAY_NONE)
            processcounters(&context, parentelement(document, node));

        if (node == document->html)
            context.rootsize = context.style->fontsize;

        if (context.style->display != CSS_DISPLAY_NONE && hasgenerated(document->nodes[node].tag))
        {

            computepseudo(sheet, document, &context, styles, CSS_PSEUDO_BEFORE);
            computepseudo(sheet, document, &context, styles, CSS_PSEUDO_AFTER);

        }

        if (document->nodes[node].tag == HTML_TAG_INPUT || document->nodes[node].tag == HTML_TAG_TEXTAREA)
            computeplaceholder(sheet, document, &context);

    }

    html_linkgenerated(document);

    sheet->poolcount = poolmark;
    sheet->full = full;

}

