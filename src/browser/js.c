#include <fudge.h>
#include <hash.h>
#include "html.h"
#include "css.h"
#include "number.h"
#include "date.h"
#include "js.h"

#define ARGUMENTS                       16
#define IDENTIFIERSIZE                  256
#define ARRAYLIKE                       0x100000
#define STEPLIMIT                       2000000
#define DEPTHLIMIT                      1000
#define NUMBERSIZE                      16
#define PUNCTUATORS                     49
#define BINARIES                        25
#define NODE_NUMBER                     1
#define NODE_STRING                     2
#define NODE_NAME                       3
#define NODE_ARRAY                      4
#define NODE_OBJECT                     5
#define NODE_PROPERTY                   6
#define NODE_FUNCTION                   7
#define NODE_MEMBER                     8
#define NODE_INDEX                      9
#define NODE_CALL                       10
#define NODE_ASSIGN                     11
#define NODE_BINARY                     12
#define NODE_LOGICAL                    13
#define NODE_UNARY                      14
#define NODE_UPDATE                     15
#define NODE_CONDITIONAL                16
#define NODE_VAR                        20
#define NODE_DECLARATOR                 21
#define NODE_EXPRESSION                 22
#define NODE_RETURN                     23
#define NODE_IF                         24
#define NODE_BLOCK                      25
#define NODE_WHILE                      26
#define NODE_DO                         27
#define NODE_FOR                        28
#define NODE_TRY                        29
#define NODE_THROW                      30
#define NODE_DECLARATION                31
#define NODE_BREAK                      32
#define NODE_CONTINUE                   33
#define NODE_EMPTY                      34
#define NODE_FOREACH                    35
#define NODE_SWITCH                     36
#define NODE_CASE                       37
#define NODE_SEQUENCE                   38
#define NODE_CLASS                      39
#define NODE_SPREAD                     40
#define NODE_REGEX                      41
#define NODE_YIELD                      42
#define NODE_LABEL                      43
#define NODE_AWAIT                      44
#define NODE_IMPORT                     45
#define NODE_EXPORT                     46
#define NODE_SPECIFIER                  47
#define EXPORT_LOCAL                    0
#define EXPORT_DEFAULT                  1
#define EXPORT_FROM                     2
#define EXPORT_ALL                      3
#define FUNCTION_DERIVED                1
#define FUNCTION_ARROW                  2
#define FUNCTION_ARGUMENTS              4
#define FUNCTION_CLASS                  8
#define FUNCTION_NEWTARGET              16
#define FUNCTION_GENERATOR              32
#define FUNCTION_ASYNC                  64
#define GENERATORLIMIT                  1024
#define MEMBER_STATIC                   1
#define MEMBER_COMPUTED                 2
#define MEMBER_BLOCK                    4
#define LOOP_OF                         1
#define LOOP_IN                         2
#define PATTERN_ARRAY                   1
#define PATTERN_OBJECT                  2
#define OP_ADD                          1
#define OP_SUBTRACT                     2
#define OP_MULTIPLY                     3
#define OP_DIVIDE                       4
#define OP_MODULO                       5
#define OP_EQUAL                        6
#define OP_NOTEQUAL                     7
#define OP_STRICTEQUAL                  8
#define OP_STRICTNOTEQUAL               9
#define OP_LESS                         10
#define OP_GREATER                      11
#define OP_LESSEQUAL                    12
#define OP_GREATEREQUAL                 13
#define OP_AND                          14
#define OP_OR                           15
#define OP_NULLISH                      16
#define OP_BITAND                       17
#define OP_BITOR                        18
#define OP_BITXOR                       19
#define OP_SHIFTLEFT                    20
#define OP_SHIFTRIGHT                   21
#define OP_NOT                          22
#define OP_NEGATE                       23
#define OP_PLUS                         24
#define OP_TYPEOF                       25
#define OP_VOID                         26
#define OP_BITNOT                       27
#define OP_INCREMENT                    28
#define OP_DECREMENT                    29
#define OP_ASSIGN                       30
#define OP_INSTANCEOF                   31
#define OP_IN                           32
#define OP_USHIFTRIGHT                  33
#define OP_POWER                        34
#define OP_DELETE                       35
#define TOKEN_END                       0
#define TOKEN_NUMBER                    1
#define TOKEN_STRING                    2
#define TOKEN_NAME                      3
#define TOKEN_PUNCTUATOR                4
#define TOKEN_TEMPLATE                  5
#define TOKEN_REGEX                     6
#define COMPLETION_NORMAL               0
#define COMPLETION_RETURN               1
#define COMPLETION_BREAK                2
#define COMPLETION_CONTINUE             3
#define KIND_PLAIN                      1
#define KIND_ARRAY                      2
#define KIND_FUNCTION                   3
#define KIND_NATIVE                     4
#define KIND_SCOPE                      5
#define KIND_WINDOW                     6
#define KIND_DOCUMENT                   7
#define KIND_ELEMENT                    8
#define KIND_STORAGE                    9
#define KIND_MEDIA                      10
#define KIND_CONSOLE                    11
#define KIND_CLASSLIST                  12
#define KIND_STYLE                      13
#define KIND_BOUND                      14
#define KIND_REGEX                      15
#define KIND_DATASET                    16
#define KIND_MAP                        17
#define KIND_SET                        18
#define KIND_GETTER                     19
#define KIND_ATTRIBUTES                 20
#define KIND_PROMISE                    21
#define KIND_BINDING                    22
#define BINDINGDEPTH                    16
#define MODULE_LOADING                  1
#define MODULE_DONE                     2
#define MODULE_FAILED                   3
#define PROMISE_PENDING                 0
#define PROMISE_FULFILLED               1
#define PROMISE_REJECTED                2
#define REACTION_THEN                   0
#define REACTION_FINALLY                1
#define REACTION_ADOPT                  2
#define REACTION_ALL                    3
#define REACTION_ALLSETTLED             4
#define REACTION_RACE                   5
#define REACTION_ANY                    6
#define JOB_REACTION                    0
#define JOB_THENABLE                    1
#define JOB_CALL                        2
#define ACCESSOR_GET                    1
#define ACCESSOR_SET                    2
#define NATIVE_NOOP                     0
#define NATIVE_GETELEMENTBYID           1
#define NATIVE_ADDEVENTLISTENER         2
#define NATIVE_SETATTRIBUTE             3
#define NATIVE_GETATTRIBUTE             4
#define NATIVE_REMOVEATTRIBUTE          5
#define NATIVE_HASATTRIBUTE             6
#define NATIVE_MATCHMEDIA               7
#define NATIVE_GETITEM                  8
#define NATIVE_SETITEM                  9
#define NATIVE_REMOVEITEM               10
#define NATIVE_INDEXOF                  11
#define NATIVE_PUSH                     12
#define NATIVE_JOIN                     13
#define NATIVE_TOUPPERCASE              14
#define NATIVE_TOLOWERCASE              15
#define NATIVE_QUERYSELECTOR            16
#define NATIVE_CLASSADD                 17
#define NATIVE_CLASSREMOVE              18
#define NATIVE_CLASSTOGGLE              19
#define NATIVE_CLASSCONTAINS            20
#define NATIVE_QUERYSELECTORALL         21
#define NATIVE_BYCLASS                  22
#define NATIVE_BYTAG                    23
#define NATIVE_FOREACH                  24
#define NATIVE_CLOSEST                  25
#define NATIVE_MATCHES                  26
#define NATIVE_STARTSWITH               27
#define NATIVE_ENDSWITH                 28
#define NATIVE_INCLUDES                 29
#define NATIVE_TRIM                     30
#define NATIVE_SPLIT                    31
#define NATIVE_SLICE                    32
#define NATIVE_REPLACE                  33
#define NATIVE_SETTIMEOUT               38
#define NATIVE_CHARAT                   39
#define NATIVE_CREATEELEMENT            40
#define NATIVE_CREATETEXTNODE           41
#define NATIVE_APPEND                   42
#define NATIVE_PREPEND                  43
#define NATIVE_INSERTBEFORE             44
#define NATIVE_REMOVECHILD              45
#define NATIVE_REMOVE                   46
#define NATIVE_INSERTADJACENTHTML       47
#define NATIVE_CALL                     48
#define NATIVE_APPLY                    49
#define NATIVE_BIND                     50
#define NATIVE_HASOWNPROPERTY           51
#define NATIVE_ARRAY                    52
#define NATIVE_ISARRAY                  53
#define NATIVE_ARRAYFROM                54
#define NATIVE_OBJECT                   55
#define NATIVE_KEYS                     56
#define NATIVE_VALUES                   57
#define NATIVE_ASSIGN                   58
#define NATIVE_CREATE                   59
#define NATIVE_IDENTITY                 60
#define NATIVE_DEFINEPROPERTY           61
#define NATIVE_STRINGIFY                62
#define NATIVE_PARSE                    63
#define NATIVE_CLEARTIMER               67
#define NATIVE_PARSEINT                 68
#define NATIVE_NUMBER                   69
#define NATIVE_STRING                   70
#define NATIVE_BOOLEAN                  71
#define NATIVE_ERROR                    72
#define NATIVE_DATE                     73
#define NATIVE_ZERO                     74
#define NATIVE_TOFIXED                  75
#define NATIVE_TOSTRING                 76
#define NATIVE_REPEAT                   77
#define NATIVE_PADSTART                 78
#define NATIVE_PADEND                   79
#define NATIVE_CHARCODEAT               80
#define NATIVE_FROMCHARCODE             81
#define NATIVE_LASTINDEXOF              82
#define NATIVE_MAP                      83
#define NATIVE_FILTER                   84
#define NATIVE_FIND                     85
#define NATIVE_FINDINDEX                86
#define NATIVE_SOME                     87
#define NATIVE_EVERY                    88
#define NATIVE_REDUCE                   89
#define NATIVE_SORT                     90
#define NATIVE_REVERSE                  91
#define NATIVE_CONCAT                   92
#define NATIVE_POP                      93
#define NATIVE_SHIFT                    94
#define NATIVE_UNSHIFT                  95
#define NATIVE_SPLICE                   96
#define NATIVE_ISNAN                    97
#define NATIVE_SUBSTR                   98
#define NATIVE_ARRAYITEM                100
#define NATIVE_TEST                     101
#define NATIVE_EXEC                     102
#define NATIVE_MATCH                    103
#define NATIVE_SEARCH                   104
#define NATIVE_REPLACEALL               105
#define NATIVE_REGEXP                   106
#define NATIVE_FUNCTION                 107
#define NATIVE_DOMPARSER                108
#define NATIVE_PARSEFROMSTRING          109
#define NATIVE_REPLACECHILDREN          110
#define NATIVE_CLICK                    111
#define NATIVE_REMOVEEVENTLISTENER      113
#define NATIVE_NEWMAP                   114
#define NATIVE_NEWSET                   115
#define NATIVE_COLLECTIONSET            116
#define NATIVE_COLLECTIONGET            117
#define NATIVE_COLLECTIONHAS            118
#define NATIVE_COLLECTIONDELETE         119
#define NATIVE_COLLECTIONCLEAR          120
#define NATIVE_COLLECTIONFOREACH        121
#define NATIVE_COLLECTIONKEYS           122
#define NATIVE_COLLECTIONVALUES         123
#define NATIVE_COLLECTIONENTRIES        124
#define NATIVE_ENTRIES                  125
#define NATIVE_SYMBOL                   126
#define NATIVE_ELEMENT                  127
#define NATIVE_OBJECTTOSTRING           128
#define NATIVE_EVENT                    129
#define NATIVE_DISPATCHEVENT            130
#define NATIVE_COMPUTEDSTYLE            131
#define NATIVE_PROPERTYVALUE            132
#define NATIVE_FALSE                    133
#define NATIVE_GETPROTOTYPE             134
#define NATIVE_SETPROTOTYPE             135
#define NATIVE_ISINTEGER                136
#define NATIVE_GETOWNDESCRIPTOR         137
#define NATIVE_NEWURL                   138
#define NATIVE_HASOWN                   139
#define NATIVE_FETCH                    140
#define NATIVE_THEN                     141
#define NATIVE_PROMISE                  142
#define NATIVE_PROMISERESOLVE           143
#define NATIVE_PROMISEREJECT            144
#define NATIVE_CATCH                    145
#define NATIVE_OBSERVER                 146
#define NATIVE_NORECORDS                147
#define NATIVE_CONTAINS                 148
#define NATIVE_DEFINEPROPERTIES         149
#define NATIVE_TYPEERROR                150
#define NATIVE_RANGEERROR               151
#define NATIVE_REFERENCEERROR           152
#define NATIVE_SYNTAXERROR              153
#define NATIVE_ERRORTOSTRING            154
#define NATIVE_GENERATORNEXT            155
#define NATIVE_GENERATORRETURN          156
#define NATIVE_PARSEFLOAT               157
#define NATIVE_ISFINITE                 158
#define NATIVE_NUMBERISNAN              159
#define NATIVE_NUMBERISFINITE           160
#define NATIVE_TOPRECISION              162
#define NATIVE_TOLOCALESTRING           163
#define NATIVE_FINDLAST                 164
#define NATIVE_FINDLASTINDEX            165
#define NATIVE_REDUCERIGHT              166
#define NATIVE_AT                       167
#define NATIVE_FLAT                     168
#define NATIVE_FLATMAP                  169
#define NATIVE_ARRAYENTRIES             170
#define NATIVE_TOSORTED                 171
#define NATIVE_TOREVERSED               172
#define NATIVE_ARRAYOF                  173
#define NATIVE_FROMENTRIES              174
#define NATIVE_MATCHALL                 175
#define NATIVE_LOCALECOMPARE            176
#define NATIVE_CODEPOINTAT              177
#define NATIVE_SELF                     178
#define NATIVE_ENCODEURI                179
#define NATIVE_ENCODEURICOMPONENT       180
#define NATIVE_DECODEURI                181
#define NATIVE_BTOA                     182
#define NATIVE_ATOB                     183
#define NATIVE_STRUCTUREDCLONE          184
#define ENCODE_URI                      0
#define ENCODE_COMPONENT                1
#define ENCODE_FORM                     2
#define NATIVE_DATENOW                  185
#define NATIVE_BEFORE                   188
#define NATIVE_AFTER                    189
#define NATIVE_REPLACEWITH              190
#define NATIVE_CLONENODE                191
#define NATIVE_TOGGLEATTRIBUTE          192
#define NATIVE_CREATEFRAGMENT           193
#define NATIVE_IMPORTNODE               194
#define NATIVE_CREATEELEMENTNS          195
#define NATIVE_PREVENTDEFAULT           196
#define NATIVE_STOPPROPAGATION          197
#define NATIVE_STOPIMMEDIATE            198
#define NATIVE_SETSTYLEPROPERTY         199
#define NATIVE_REMOVESTYLEPROPERTY      200
#define NATIVE_RECT                     201
#define NATIVE_CLIENTRECTS              202
#define RECTFIELDS                      8
#define TIMINGS                         12
#define NATIVE_SEARCHPARAMS             203
#define NATIVE_FORMDATA                 204
#define NATIVE_PARAMSGET                205
#define NATIVE_PARAMSGETALL             206
#define NATIVE_PARAMSHAS                207
#define NATIVE_PARAMSSET                208
#define NATIVE_PARAMSAPPEND             209
#define NATIVE_PARAMSDELETE             210
#define NATIVE_PARAMSTOSTRING           211
#define NATIVE_PARAMSFOREACH            212
#define NATIVE_PARAMSENTRIES            213
#define NATIVE_PARAMSKEYS               214
#define NATIVE_PARAMSVALUES             215
#define NATIVE_PERFORMANCENOW           216
#define NATIVE_RANDOMVALUES             217
#define NATIVE_RANDOMUUID               218
#define NATIVE_HISTORYSTATE             219
#define NATIVE_XHR                      220
#define NATIVE_ABORTCONTROLLER          221
#define NATIVE_ABORT                    222
#define NATIVE_TEXTENCODER              223
#define NATIVE_ENCODE                   224
#define NATIVE_DECODE                   225
#define NATIVE_DEFINEELEMENT            226
#define NATIVE_GETELEMENT               227
#define NATIVE_WHENDEFINED              228
#define NATIVE_FREEZE                   229
#define NATIVE_ISFROZEN                 230
#define NATIVE_NUMBERFORMAT             231
#define NATIVE_FORMATNUMBER             232
#define NATIVE_DATETIMEFORMAT           233
#define NATIVE_FORMATDATE               234
#define NATIVE_PLURALRULES              235
#define NATIVE_PLURALSELECT             236
#define NATIVE_RELATIVETIME             237
#define NATIVE_FORMATRELATIVE           238
#define NATIVE_COLLATOR                 239
#define PARAMSMETHODS                   12
#define VIEWFIELDS                      9
#define VIEW_WIDTH                      0
#define VIEW_HEIGHT                     1
#define VIEW_ONE                        2
#define VIEW_ZERO                       3
#define NATIVE_DATEPARSE                186
#define NATIVE_DATEUTC                  187
/* ordinary natives stay below 240, canvas methods begin at 320, where the ranges of date methods and math functions begin, location methods follow the canvas */
#define NATIVE_NAVIGATE                 356
#define NATIVE_RELOAD                   357
#define NATIVE_FINALLY                  358
#define NATIVE_RESOLVEFUNCTION          359
#define NATIVE_REJECTFUNCTION           360
#define NATIVE_PROMISEALL               361
#define NATIVE_PROMISEALLSETTLED        362
#define NATIVE_PROMISERACE              363
#define NATIVE_PROMISEANY               364
#define NATIVE_QUEUEMICROTASK           365
#define NATIVE_RESPONSETEXT             366
#define NATIVE_RESPONSEJSON             367
#define NATIVE_HEADERSGET               368
#define NATIVE_XHROPEN                  369
#define NATIVE_XHRSEND                  370
#define NATIVE_XHRFINISH                371
#define NATIVE_XHRLISTEN                372
#define NATIVE_ENUMERABLE               373
#define NATIVE_SUBMIT                   374
#define NATIVE_RESOLVEDOPTIONS          375
#define NATIVE_IDLECALLBACK             376
#define NATIVE_IDLERUN                  377
#define NATIVE_POSTMESSAGE              378
#define NATIVE_MESSAGERUN               379
#define NATIVE_IDLELEFT                 380
#define NATIVE_WRITE                    381
#define NATIVE_WRITELN                  382
#define NATIVE_XHRHEADER                383
#define NATIVE_URLHREF                  384
#define NATIVE_NAMEDITEM                385
#define NATIVE_BYNAME                   386
#define NATIVE_ROOTNODE                 387
#define NATIVE_HASCHILDREN              388
#define NATIVE_ISPROTOTYPEOF            389
#define NATIVE_SUBSTRING                390
#define NATIVE_TRIMSTART                391
#define NATIVE_TRIMEND                  392
#define NATIVE_OWNSYMBOLS               393
#define NATIVE_INSERTRULE               394
#define NATIVE_IMAGE                    395
#define NATIVE_CREATEEVENT              396
#define NATIVE_INITEVENT                397
#define NATIVE_IMPORT                   398
#define NATIVE_IMPORTLOAD               399
#define NATIVE_SIGNALABORT              400
#define NATIVE_SIGNALOPEN               401
#define NATIVE_DOCUMENTTYPE             402
#define NATIVE_DATEMETHOD               240
#define DATEMETHODS                     46
#define DATE_GET                        0
#define DATE_SET                        1
#define DATE_SHOW                       2
#define DATE_TIME                       3
#define DATE_SETTIME                    4
#define DATE_ZONE                       5
#define FIELD_YEAR                      0
#define FIELD_MONTH                     1
#define FIELD_DAY                       2
#define FIELD_WEEKDAY                   3
#define FIELD_HOURS                     4
#define FIELD_MINUTES                   5
#define FIELD_SECONDS                   6
#define FIELD_MILLISECONDS              7
#define FIELD_SHORTYEAR                 8
#define FLATDEPTH                       1000
#define NATIVE_MATH                     290
#define NATIVE_CANVAS                   320
#define CANVASMETHODS                   36
#define NATIVE_GETCONTEXT               34
#define NATIVE_ADDCOLORSTOP             35
#define CANVASSTACK                     16
#define ARCSEGMENTS                     32
#define CANVAS_FILLRECT                  0
#define CANVAS_STROKERECT                1
#define CANVAS_CLEARRECT                 2
#define CANVAS_BEGINPATH                 3
#define CANVAS_CLOSEPATH                 4
#define CANVAS_MOVETO                    5
#define CANVAS_LINETO                    6
#define CANVAS_ARC                       7
#define CANVAS_RECT                      8
#define CANVAS_FILL                      9
#define CANVAS_STROKE                    10
#define CANVAS_SAVE                      11
#define CANVAS_RESTORE                   12
#define CANVAS_TRANSLATE                 13
#define CANVAS_SCALE                     14
#define CANVAS_ROTATE                    15
#define CANVAS_SETTRANSFORM              16
#define CANVAS_RESETTRANSFORM            17
#define CANVAS_TRANSFORM                 18
#define CANVAS_QUADRATICCURVETO          19
#define CANVAS_BEZIERCURVETO             20
#define CANVAS_ELLIPSE                   21
#define CANVAS_ARCTO                     22
#define CANVAS_ROUNDRECT                 23
#define CANVAS_CREATELINEARGRADIENT      24
#define CANVAS_CREATERADIALGRADIENT      25
#define CANVAS_CREATEPATTERN             26
#define CANVAS_MEASURETEXT               27
#define CANVAS_FILLTEXT                  28
#define CANVAS_STROKETEXT                29
#define CANVAS_DRAWIMAGE                 30
#define CANVAS_SETLINEDASH               31
#define CANVAS_CLIP                      32
#define CANVAS_GETIMAGEDATA              33
#define CANVAS_PUTIMAGEDATA              34
#define CANVAS_ISPOINTINPATH             35
#define MATHFUNCTIONS                   24
#define MATHCONSTANTS                   8
#define MATH_FLOOR                      0
#define MATH_CEIL                       1
#define MATH_ROUND                      2
#define MATH_TRUNC                      3
#define MATH_SIGN                       4
#define MATH_ABS                        5
#define MATH_SQRT                       6
#define MATH_CBRT                       7
#define MATH_EXP                        8
#define MATH_LOG                        9
#define MATH_LOG2                       10
#define MATH_LOG10                      11
#define MATH_SIN                        12
#define MATH_COS                        13
#define MATH_TAN                        14
#define MATH_ASIN                       15
#define MATH_ACOS                       16
#define MATH_ATAN                       17
#define MATH_ATAN2                      18
#define MATH_POW                        19
#define MATH_HYPOT                      20
#define MATH_RANDOM                     21
#define MATH_MAX                        22
#define MATH_MIN                        23
#define NUMBERCONSTANTS                 8
#define ERRORS                          5
#define ELEMENTTYPES                    16
#define NATIVE_FILL                     99
#define SELECTORSIZE                    128
#define STYLESIZE                       512
#define TEXTSIZE                        1024
#define VOIDS                           13
#define STRINGMETHODS                   31
#define ARRAYMETHODS                    35
#define LOCATIONFIELDS                  8
#define NAVIGATORFIELDS                 4
#define NODETYPES                       5
#define TIMERCHAIN                      32
#define JOBCHAIN                        16384
#define AWAITROUNDS                     256
#define COLLECTIONMETHODS               11
#define SYMBOLS                         4
#define REPEATMAX                       0x7FFF
#define REGEXDEPTH                      2048
#define RE_CHAR                         1
#define RE_ANY                          2
#define RE_CLASS                        3
#define RE_START                        4
#define RE_END                          5
#define RE_BOUNDARY                     6
#define RE_NOTBOUNDARY                  7
#define RE_GROUP                        8
#define RE_ALTERNATIVE                  9
#define RE_DIGIT                        10
#define RE_WORD                         11
#define RE_SPACE                        12
#define RE_LOOK                         13
#define RE_AT                           14
#define RE_BACKREF                      15
#define LOOK_BEHIND                     1
#define JSONDEPTH                       1000

struct token
{

    unsigned int type;
    unsigned int start;
    unsigned int length;
    int value;
    double real;

};

struct parser
{

    struct js_engine *js;
    char *source;
    unsigned int count;
    unsigned int offset;
    struct token token;
    unsigned int failed;
    unsigned int more;
    unsigned int noin;
    unsigned int uses;
    unsigned int star;
    unsigned int async;
    unsigned int functions;
    unsigned int module;

};

struct completion
{

    unsigned int type;
    unsigned int label;
    struct js_value value;

};

struct binary
{

    char *text;
    unsigned int op;
    unsigned int precedence;
    unsigned int logical;

};

struct declaration
{

    unsigned int start;
    unsigned int length;

};

struct method
{

    char *name;
    unsigned int native;

};

struct constant
{

    char *name;
    double value;

};

struct datemethod
{

    char *name;
    unsigned int kind;
    unsigned int field;

};

struct classitem
{

    unsigned int codepoint;
    unsigned int next;
    unsigned int escaped;
    char shorthand;

};

struct frame
{

    unsigned int node;
    unsigned int count;
    int start;
    struct frame *parent;

};

struct output
{

    struct js_engine *js;
    char *data;
    unsigned int count;
    unsigned int size;
    unsigned int full;
    char *gap;
    unsigned int gaplength;
    unsigned int cyclic;
    unsigned int path[JSONDEPTH];

};

struct reader
{

    char *text;
    unsigned int offset;
    unsigned int failed;

};

struct call
{

    struct js_value function;
    struct js_value self;
    struct js_value arguments[ARGUMENTS];
    unsigned int count;

};

static char *punctuators[PUNCTUATORS] = {
    ">>>=", "===", "!==", "**=", "...", "<<=", ">>=", ">>>", "&&=", "||=", "?\?=", "=>", "==", "!=", "<=", ">=", "&&", "||", "??",
    "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<", ">>", "**", "?.", "{", "}",
    "(", ")", "[", "]", ";", ",", "<", ">", "+", "-", "*", "/", "%", "&"
};
static char *singles = "|^!~?:=.";
static struct method stringmethods[STRINGMETHODS] = {
    {"indexOf", NATIVE_INDEXOF}, {"lastIndexOf", NATIVE_LASTINDEXOF}, {"toUpperCase", NATIVE_TOUPPERCASE}, {"toLowerCase", NATIVE_TOLOWERCASE},
    {"startsWith", NATIVE_STARTSWITH}, {"endsWith", NATIVE_ENDSWITH}, {"includes", NATIVE_INCLUDES}, {"trim", NATIVE_TRIM},
    {"split", NATIVE_SPLIT}, {"slice", NATIVE_SLICE}, {"substring", NATIVE_SUBSTRING}, {"substr", NATIVE_SUBSTR},
    {"replace", NATIVE_REPLACE}, {"charAt", NATIVE_CHARAT}, {"charCodeAt", NATIVE_CHARCODEAT}, {"repeat", NATIVE_REPEAT},
    {"padStart", NATIVE_PADSTART}, {"padEnd", NATIVE_PADEND}, {"concat", NATIVE_CONCAT}, {"toString", NATIVE_TOSTRING},
    {"at", NATIVE_AT}, {"matchAll", NATIVE_MATCHALL}, {"localeCompare", NATIVE_LOCALECOMPARE}, {"codePointAt", NATIVE_CODEPOINTAT},
    {"normalize", NATIVE_SELF}, {"valueOf", NATIVE_SELF},
    {"match", NATIVE_MATCH}, {"search", NATIVE_SEARCH}, {"replaceAll", NATIVE_REPLACEALL}, {"trimStart", NATIVE_TRIMSTART}, {"trimEnd", NATIVE_TRIMEND}
};
static struct method arraymethods[ARRAYMETHODS] = {
    {"indexOf", NATIVE_INDEXOF}, {"lastIndexOf", NATIVE_LASTINDEXOF}, {"push", NATIVE_PUSH}, {"join", NATIVE_JOIN},
    {"forEach", NATIVE_FOREACH}, {"includes", NATIVE_INCLUDES}, {"slice", NATIVE_SLICE}, {"map", NATIVE_MAP},
    {"filter", NATIVE_FILTER}, {"find", NATIVE_FIND}, {"findIndex", NATIVE_FINDINDEX}, {"some", NATIVE_SOME},
    {"every", NATIVE_EVERY}, {"reduce", NATIVE_REDUCE}, {"sort", NATIVE_SORT}, {"reverse", NATIVE_REVERSE},
    {"concat", NATIVE_CONCAT}, {"pop", NATIVE_POP}, {"shift", NATIVE_SHIFT}, {"unshift", NATIVE_UNSHIFT},
    {"splice", NATIVE_SPLICE}, {"fill", NATIVE_FILL}, {"toString", NATIVE_TOSTRING}, {"item", NATIVE_ARRAYITEM}, {"keys", NATIVE_KEYS},
    {"findLast", NATIVE_FINDLAST}, {"findLastIndex", NATIVE_FINDLASTINDEX}, {"reduceRight", NATIVE_REDUCERIGHT}, {"at", NATIVE_AT},
    {"flat", NATIVE_FLAT}, {"flatMap", NATIVE_FLATMAP}, {"entries", NATIVE_ARRAYENTRIES}, {"values", NATIVE_VALUES},
    {"toSorted", NATIVE_TOSORTED}, {"toReversed", NATIVE_TOREVERSED}
};
static char *locationfields[LOCATIONFIELDS] = {"href", "hash", "search", "pathname", "host", "hostname", "origin", "protocol"};
static char *mathfunctions[MATHFUNCTIONS] = {
    "floor", "ceil", "round", "trunc", "sign", "abs", "sqrt", "cbrt", "exp", "log", "log2", "log10",
    "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "pow", "hypot", "random", "max", "min"
};
static struct constant mathconstants[MATHCONSTANTS] = {
    {"PI", NUMBER_PI}, {"E", NUMBER_E}, {"LN2", 0.6931471805599453}, {"LN10", 2.302585092994046},
    {"LOG2E", 1.4426950408889634}, {"LOG10E", 0.4342944819032518}, {"SQRT2", 1.4142135623730951}, {"SQRT1_2", 0.7071067811865476}
};
static struct constant numberconstants[NUMBERCONSTANTS] = {
    {"EPSILON", 2.220446049250313e-16}, {"MAX_SAFE_INTEGER", 9007199254740991.0}, {"MIN_SAFE_INTEGER", -9007199254740991.0}, {"MAX_VALUE", 1.7976931348623157e308},
    {"MIN_VALUE", 5e-324}, {"POSITIVE_INFINITY", 0}, {"NEGATIVE_INFINITY", 0}, {"NaN", 0}
};
static struct datemethod datemethods[DATEMETHODS] = {
    {"getTime", DATE_TIME, 0}, {"valueOf", DATE_TIME, 0}, {"getTimezoneOffset", DATE_ZONE, 0}, {"setTime", DATE_SETTIME, 0},
    {"getFullYear", DATE_GET, FIELD_YEAR}, {"getMonth", DATE_GET, FIELD_MONTH}, {"getDate", DATE_GET, FIELD_DAY}, {"getDay", DATE_GET, FIELD_WEEKDAY},
    {"getHours", DATE_GET, FIELD_HOURS}, {"getMinutes", DATE_GET, FIELD_MINUTES}, {"getSeconds", DATE_GET, FIELD_SECONDS}, {"getMilliseconds", DATE_GET, FIELD_MILLISECONDS},
    {"getUTCFullYear", DATE_GET, FIELD_YEAR}, {"getUTCMonth", DATE_GET, FIELD_MONTH}, {"getUTCDate", DATE_GET, FIELD_DAY}, {"getUTCDay", DATE_GET, FIELD_WEEKDAY},
    {"getUTCHours", DATE_GET, FIELD_HOURS}, {"getUTCMinutes", DATE_GET, FIELD_MINUTES}, {"getUTCSeconds", DATE_GET, FIELD_SECONDS}, {"getUTCMilliseconds", DATE_GET, FIELD_MILLISECONDS},
    {"getYear", DATE_GET, FIELD_SHORTYEAR},
    {"setFullYear", DATE_SET, FIELD_YEAR}, {"setMonth", DATE_SET, FIELD_MONTH}, {"setDate", DATE_SET, FIELD_DAY}, {"setHours", DATE_SET, FIELD_HOURS},
    {"setMinutes", DATE_SET, FIELD_MINUTES}, {"setSeconds", DATE_SET, FIELD_SECONDS}, {"setMilliseconds", DATE_SET, FIELD_MILLISECONDS},
    {"setUTCFullYear", DATE_SET, FIELD_YEAR}, {"setUTCMonth", DATE_SET, FIELD_MONTH}, {"setUTCDate", DATE_SET, FIELD_DAY}, {"setUTCHours", DATE_SET, FIELD_HOURS},
    {"setUTCMinutes", DATE_SET, FIELD_MINUTES}, {"setUTCSeconds", DATE_SET, FIELD_SECONDS}, {"setUTCMilliseconds", DATE_SET, FIELD_MILLISECONDS},
    {"toISOString", DATE_SHOW, DATE_ISO}, {"toJSON", DATE_SHOW, DATE_ISO}, {"toString", DATE_SHOW, DATE_STRING}, {"toDateString", DATE_SHOW, DATE_DATESTRING},
    {"toTimeString", DATE_SHOW, DATE_TIMESTRING}, {"toUTCString", DATE_SHOW, DATE_UTCSTRING}, {"toGMTString", DATE_SHOW, DATE_UTCSTRING},
    {"toLocaleString", DATE_SHOW, DATE_LOCALE}, {"toLocaleDateString", DATE_SHOW, DATE_LOCALEDATE}, {"toLocaleTimeString", DATE_SHOW, DATE_LOCALETIME},
    {"setYear", DATE_SET, FIELD_YEAR}
};
static struct method viewfields[VIEWFIELDS] = {
    {"innerWidth", VIEW_WIDTH}, {"outerWidth", VIEW_WIDTH}, {"innerHeight", VIEW_HEIGHT}, {"outerHeight", VIEW_HEIGHT}, {"devicePixelRatio", VIEW_ONE},
    {"scrollX", VIEW_ZERO}, {"scrollY", VIEW_ZERO}, {"pageXOffset", VIEW_ZERO}, {"pageYOffset", VIEW_ZERO}
};
static struct method paramsmethods[PARAMSMETHODS] = {
    {"get", NATIVE_PARAMSGET}, {"getAll", NATIVE_PARAMSGETALL}, {"has", NATIVE_PARAMSHAS}, {"set", NATIVE_PARAMSSET},
    {"append", NATIVE_PARAMSAPPEND}, {"delete", NATIVE_PARAMSDELETE}, {"toString", NATIVE_PARAMSTOSTRING}, {"forEach", NATIVE_PARAMSFOREACH},
    {"entries", NATIVE_PARAMSENTRIES}, {"keys", NATIVE_PARAMSKEYS}, {"values", NATIVE_PARAMSVALUES}, {"@@iterator", NATIVE_PARAMSENTRIES}
};
static char *rectfields[RECTFIELDS] = {"x", "y", "width", "height", "left", "top", "right", "bottom"};
static char *timings[TIMINGS] = {"navigationStart", "fetchStart", "requestStart", "responseStart", "responseEnd", "domLoading", "domInteractive", "domContentLoadedEventStart", "domContentLoadedEventEnd", "domComplete", "loadEventStart", "loadEventEnd"};
static char *canvasmethods[CANVASMETHODS] = {
    "fillRect", "strokeRect", "clearRect", "beginPath", "closePath", "moveTo", "lineTo", "arc", "rect", "fill", "stroke", "save", "restore", "translate", "scale", "rotate", "setTransform", "resetTransform", "transform", "quadraticCurveTo", "bezierCurveTo", "ellipse", "arcTo", "roundRect", "createLinearGradient", "createRadialGradient", "createPattern", "measureText", "fillText", "strokeText", "drawImage", "setLineDash", "clip", "getImageData", "putImageData", "isPointInPath"
};
static char *elementtypes[ELEMENTTYPES][2] = {{"HTMLAnchorElement", "a"}, {"HTMLAudioElement", "audio"}, {"HTMLButtonElement", "button"}, {"HTMLCanvasElement", "canvas"}, {"HTMLDivElement", "div"}, {"HTMLFormElement", "form"}, {"HTMLIFrameElement", "iframe"}, {"HTMLImageElement", "img"}, {"HTMLInputElement", "input"}, {"HTMLLinkElement", "link"}, {"HTMLScriptElement", "script"}, {"HTMLSelectElement", "select"}, {"HTMLSpanElement", "span"}, {"HTMLTemplateElement", "template"}, {"HTMLTextAreaElement", "textarea"}, {"HTMLVideoElement", "video"}};
static struct method errornames[ERRORS] = {{"Error", NATIVE_ERROR}, {"TypeError", NATIVE_TYPEERROR}, {"RangeError", NATIVE_RANGEERROR}, {"ReferenceError", NATIVE_REFERENCEERROR}, {"SyntaxError", NATIVE_SYNTAXERROR}};
static char *nodetypes[NODETYPES][2] = {{"ELEMENT_NODE", "1"}, {"TEXT_NODE", "3"}, {"COMMENT_NODE", "8"}, {"DOCUMENT_NODE", "9"}, {"DOCUMENT_FRAGMENT_NODE", "11"}};
static char *navigatorfields[NAVIGATORFIELDS][2] = {{"appVersion", "5.0 (fudge)"}, {"platform", "fudge"}, {"vendor", ""}, {"language", "en-US"}};
static struct method collectionmethods[COLLECTIONMETHODS] = {
    {"set", NATIVE_COLLECTIONSET}, {"add", NATIVE_COLLECTIONSET}, {"get", NATIVE_COLLECTIONGET}, {"has", NATIVE_COLLECTIONHAS},
    {"delete", NATIVE_COLLECTIONDELETE}, {"clear", NATIVE_COLLECTIONCLEAR}, {"forEach", NATIVE_COLLECTIONFOREACH}, {"keys", NATIVE_COLLECTIONKEYS},
    {"values", NATIVE_COLLECTIONVALUES}, {"entries", NATIVE_COLLECTIONENTRIES}, {"toString", NATIVE_TOSTRING}
};
static char *symbols[SYMBOLS] = {"iterator", "toStringTag", "asyncIterator", "hasInstance"};
static char *voids[VOIDS] = {"area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta", "source", "track", "wbr"};
static struct binary binaries[BINARIES] = {
    {"??", OP_NULLISH, 1, 1}, {"||", OP_OR, 2, 1}, {"&&", OP_AND, 3, 1}, {"|", OP_BITOR, 4, 0}, {"^", OP_BITXOR, 5, 0}, {"&", OP_BITAND, 6, 0},
    {"===", OP_STRICTEQUAL, 7, 0}, {"!==", OP_STRICTNOTEQUAL, 7, 0}, {"==", OP_EQUAL, 7, 0}, {"!=", OP_NOTEQUAL, 7, 0},
    {"<=", OP_LESSEQUAL, 8, 0}, {">=", OP_GREATEREQUAL, 8, 0}, {"<", OP_LESS, 8, 0}, {">", OP_GREATER, 8, 0},
    {">>>", OP_USHIFTRIGHT, 9, 0}, {"<<", OP_SHIFTLEFT, 9, 0}, {">>", OP_SHIFTRIGHT, 9, 0}, {"**", OP_POWER, 12, 0}, {"+", OP_ADD, 10, 0}, {"-", OP_SUBTRACT, 10, 0},
    {"*", OP_MULTIPLY, 11, 0}, {"/", OP_DIVIDE, 11, 0}, {"%", OP_MODULO, 11, 0}, {"instanceof", OP_INSTANCEOF, 8, 0}, {"in", OP_IN, 8, 0}
};

static struct js_value execlist(struct js_engine *js, unsigned int first, unsigned int scope, struct completion *completion);
static void execute(struct js_engine *js, unsigned int index, unsigned int scope, struct completion *completion);
static struct js_value evaluate(struct js_engine *js, unsigned int node, unsigned int scope);
static unsigned int parseexpression(struct parser *parser);
static unsigned int parseassignment(struct parser *parser);
static unsigned int parsestatement(struct parser *parser);
static unsigned int parseblock(struct parser *parser);
static struct js_value callfunction(struct js_engine *js, struct call *call);
static void initcall(struct call *call, struct js_value *function, struct js_value *self);
static void bindpattern(struct js_engine *js, unsigned int scope, unsigned int declarator, struct js_value *source);
static void runsource(struct js_engine *js, char *source, unsigned int count);
static struct js_value readbinding(struct js_engine *js, struct js_value result);
static void adoptnative(struct js_engine *js, struct js_value *self, struct js_value *made);
static unsigned int resolvespecifier(struct js_engine *js, unsigned int specifier, char *base);
static unsigned int fetchmodule(struct js_engine *js, unsigned int url);
static unsigned int loadmodule(struct js_engine *js, unsigned int specifier, char *base);
static unsigned int bubble(struct js_engine *js, unsigned int target, unsigned int name, struct js_value *given);
static unsigned int parsepostfix(struct parser *parser);
static void parsepattern(struct parser *parser, unsigned int declarator);
static unsigned int parseitem(struct parser *parser);
static unsigned int parseclass(struct parser *parser);

static int hexdigit(char c)
{

    return (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;

}

static unsigned int findword(char *text, unsigned int length, char *word)
{

    unsigned int count = cstring_length(word);
    unsigned int i;

    for (i = 0; i + count <= length; i++)
    {

        unsigned int j;

        for (j = 0; j < count && (text[i + j] | 0x20) == (word[j] | 0x20); j++);

        if (j == count)
            return 1;

    }

    return 0;

}

static unsigned int isspace(char c)
{

    return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f' || c == '\v';

}

static unsigned int isnamestart(char c)
{

    /* # starts private names, which are kept as ordinary ones */
    return cstring_isalpha(c) || c == '_' || c == '$' || c == '#' || (unsigned char)c >= 0x80;

}

static unsigned int isnamechar(char c)
{

    return isnamestart(c) || cstring_isdigit(c);

}

static char *getstring(struct js_engine *js, unsigned int offset)
{

    return js->strings + offset;

}

static unsigned int addstring(struct js_engine *js, char *text, unsigned int length)
{

    unsigned int offset = js->stringcount;

    if (offset + length + 1 > JS_STRINGSIZE)
        return 0;

    buffer_copy(js->strings + offset, text, length);

    js->strings[offset + length] = '\0';
    js->stringcount += length + 1;

    return offset;

}

static unsigned int intern(struct js_engine *js, char *text, unsigned int length)
{

    unsigned int slot = djb_hash(length, text) & (JS_INTERNS - 1);

    /* slots hold offset + 1 so an empty one is zero, and are probed one after another */
    while (js->interns[slot])
    {

        char *string = getstring(js, js->interns[slot] - 1);

        if (cstring_length(string) == length && buffer_match(string, text, length))
            return js->interns[slot] - 1;

        slot = (slot + 1) & (JS_INTERNS - 1);

    }

    if (js->interncount >= JS_INTERNS / 4 * 3)
        return addstring(js, text, length);

    js->interns[slot] = addstring(js, text, length) + 1;
    js->interncount++;

    return js->interns[slot] - 1;

}

static unsigned int internstring(struct js_engine *js, char *text)
{

    return intern(js, text, cstring_length(text));

}

static struct js_value value(unsigned int type, int number)
{

    struct js_value result;

    result.type = type;
    result.number = number;
    result.real = number;

    return result;

}

static struct js_value numbervalue(double real)
{

    struct js_value result;

    /* number keeps the integer part for what counts in whole steps, clamped where it would not fit */
    result.type = JS_NUMBER;
    result.real = real;
    result.number = (number_isnan(real)) ? 0 : (real >= 2147483647.0) ? 2147483647 : (real <= -2147483648.0) ? (-2147483647 - 1) : (int)real;

    return result;

}

static struct js_value undefined(void)
{

    return value(JS_UNDEFINED, 0);

}

static struct js_value stringvalue(struct js_engine *js, char *text)
{

    return value(JS_STRING, addstring(js, text, cstring_length(text)));

}

static void copyvalue(struct js_value *to, struct js_value *from)
{

    to->type = from->type;
    to->number = from->number;
    to->real = from->real;

}

static unsigned int newobject(struct js_engine *js, unsigned int kind, unsigned int parent, unsigned int data)
{

    struct js_object *object;

    if (js->objectcount >= JS_OBJECTS)
        return 0;

    object = &js->objects[js->objectcount];
    object->kind = kind;
    object->property = 0;
    object->parent = parent;
    object->data = data;

    return js->objectcount++;

}

static struct js_property *findproperty(struct js_engine *js, unsigned int object, unsigned int name)
{

    unsigned int property;

    for (property = js->objects[object].property; property; property = js->properties[property].next)
    {

        if (js->properties[property].name == name)
            return &js->properties[property];

    }

    return 0;

}

static void removeproperty(struct js_engine *js, unsigned int object, unsigned int name)
{

    unsigned int previous = 0;
    unsigned int property;

    for (property = js->objects[object].property; property; previous = property, property = js->properties[property].next)
    {

        if (js->properties[property].name != name)
            continue;

        if (previous)
            js->properties[previous].next = js->properties[property].next;
        else
            js->objects[object].property = js->properties[property].next;

        return;

    }

}

static void putproperty(struct js_engine *js, unsigned int object, unsigned int name, struct js_value *value)
{

    struct js_property *property = findproperty(js, object, name);

    if (!property)
    {

        if (js->propertycount >= JS_PROPERTIES || !object)
            return;

        property = &js->properties[js->propertycount];
        property->name = name;
        property->next = js->objects[object].property;
        js->objects[object].property = js->propertycount++;

    }

    copyvalue(&property->value, value);

}

static struct js_value newerror(struct js_engine *js, unsigned int kind, char *text)
{

    struct js_property *prototype = findproperty(js, js->natives[kind], internstring(js, "prototype"));
    struct js_value error = value(JS_OBJECT, newobject(js, KIND_PLAIN, (prototype) ? (unsigned int)prototype->value.number : 0, 0));
    struct js_value message = stringvalue(js, text);

    if (error.number)
        putproperty(js, error.number, internstring(js, "message"), &message);

    return error;

}

static void throwerror(struct js_engine *js, unsigned int kind, char *message)
{

    if (!js->throwing)
    {

        struct js_value error = newerror(js, kind, message);

        js->throwing = 1;
        js->thrown = (error.number) ? error : stringvalue(js, message);

    }

}

static unsigned int isfunction(struct js_engine *js, struct js_value *value)
{

    return value->type == JS_OBJECT && (js->objects[value->number].kind == KIND_FUNCTION || js->objects[value->number].kind == KIND_NATIVE || js->objects[value->number].kind == KIND_BOUND);

}

static unsigned int truthy(struct js_engine *js, struct js_value *value)
{

    switch (value->type)
    {

    case JS_BOOLEAN:
        return value->number != 0;

    case JS_NUMBER:
        return value->real != 0 && !number_isnan(value->real);

    case JS_STRING:
        return getstring(js, value->number)[0] != '\0';

    case JS_OBJECT:
        return 1;

    }

    return 0;

}

static int parseinteger(char *text)
{

    int sign = 1;
    int result = 0;

    while (isspace(text[0]))
        text++;

    if (text[0] == '-' || text[0] == '+')
    {

        sign = (text[0] == '-') ? -1 : 1;
        text++;

    }

    while (cstring_isdigit(text[0]))
    {

        result = result * 10 + (text[0] - '0');
        text++;

    }

    return sign * result;

}

static int tonumber(struct js_engine *js, struct js_value *value)
{

    if (value->type == JS_STRING)
        return parseinteger(getstring(js, value->number));

    if (value->type == JS_NUMBER || value->type == JS_BOOLEAN)
        return value->number;

    return 0;

}

static unsigned int tostring(struct js_engine *js, struct js_value *value);

static double stringreal(char *text)
{

    unsigned int length = cstring_length(text);
    unsigned int start = 0;
    struct number_parsed result;

    /* Number() ignores space around the number, reads an empty string as 0 and anything else as NaN */
    while (start < length && isspace(text[start]))
        start++;

    while (length > start && isspace(text[length - 1]))
        length--;

    if (start == length)
        return 0;

    if (length - start > 2 && text[start] == '0' && (text[start + 1] == 'x' || text[start + 1] == 'X' || text[start + 1] == 'b' || text[start + 1] == 'B' || text[start + 1] == 'o' || text[start + 1] == 'O'))
    {

        unsigned int base = (text[start + 1] == 'x' || text[start + 1] == 'X') ? 16 : (text[start + 1] == 'b' || text[start + 1] == 'B') ? 2 : 8;
        double value = 0;
        unsigned int i;

        for (i = start + 2; i < length; i++)
        {

            char c = text[i];
            int digit = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'z') ? c - 'a' + 10 : (c >= 'A' && c <= 'Z') ? c - 'A' + 10 : 99;

            if (digit >= (int)base)
                return number_nan();

            value = value * base + digit;

        }

        return value;

    }

    result = number_parse(text + start, length - start);

    return (result.used == length - start) ? result.value : number_nan();

}

static double timeof(struct js_engine *js, struct js_value *date)
{

    struct js_property *time = (date->type == JS_OBJECT) ? findproperty(js, date->number, internstring(js, "@@time")) : 0;

    return (time) ? time->value.real : number_nan();

}

static double toreal(struct js_engine *js, struct js_value *value)
{

    switch (value->type)
    {

    case JS_NUMBER:
        return value->real;

    case JS_BOOLEAN:
        return value->number;

    case JS_NULL:
        return 0;

    case JS_STRING:
        return stringreal(getstring(js, value->number));

    case JS_OBJECT:
        /* a date counts as its time */
        if (findproperty(js, value->number, internstring(js, "@@time")))
            return timeof(js, value);

        return stringreal(getstring(js, tostring(js, value)));

    }

    return number_nan();

}

static unsigned int numberstring(struct js_engine *js, int number)
{

    char text[NUMBERSIZE];
    unsigned int magnitude = (number < 0) ? (unsigned int)(-number) : (unsigned int)number;
    unsigned int length = cstring_write_fmt(text, NUMBERSIZE, 0, (number < 0) ? "-%u" : "%u", &magnitude);

    return intern(js, text, length);

}

static struct js_value getproperty(struct js_engine *js, struct js_value *target, unsigned int name);
static struct js_value newurl(struct js_engine *js, struct js_value *address, struct js_value *base);
static struct js_value paramsobject(struct js_engine *js, struct js_value *params);
static void parseparams(struct js_engine *js, struct js_value *entries, char *text);
static struct js_value callwith(struct js_engine *js, struct js_value *function, struct js_value *self);
static unsigned int nativefor(struct js_engine *js, unsigned int native);

static unsigned int concat(struct js_engine *js, unsigned int a, unsigned int b);

static unsigned int joinarray(struct js_engine *js, unsigned int array, char *separator)
{

    unsigned int glue = internstring(js, separator);
    unsigned int gluelength = cstring_length(separator);
    unsigned int result = internstring(js, "");
    unsigned int length = js->objects[array].data;
    unsigned int total = 0;
    unsigned int plain = 1;
    unsigned int i;

    /* without objects every piece is a string already kept, so the result is measured and then written once */
    for (i = 0; i < length && plain; i++)
    {

        struct js_property *property = findproperty(js, array, numberstring(js, i));

        if (property && property->value.type == JS_OBJECT)
            plain = 0;
        else if (property && property->value.type > JS_NULL)
            total += cstring_length(getstring(js, tostring(js, &property->value)));

        if (i)
            total += gluelength;

    }

    /* the second pass must not add strings, which only a full intern table would make it do */
    if (plain && js->interncount < JS_INTERNS / 4 * 3 && js->stringcount + total + 1 <= JS_STRINGSIZE)
    {

        unsigned int start = js->stringcount;
        unsigned int offset = start;

        for (i = 0; i < length; i++)
        {

            struct js_property *property = findproperty(js, array, numberstring(js, i));

            if (i)
            {

                buffer_copy(js->strings + offset, separator, gluelength);

                offset += gluelength;

            }

            if (property && property->value.type > JS_NULL)
            {

                char *piece = getstring(js, tostring(js, &property->value));
                unsigned int count = cstring_length(piece);

                buffer_copy(js->strings + offset, piece, count);

                offset += count;

            }

        }

        js->strings[offset] = '\0';
        js->stringcount = offset + 1;

        return start;

    }

    for (i = 0; i < length && !js->throwing; i++)
    {

        struct js_property *property = findproperty(js, array, numberstring(js, i));

        if (i)
            result = concat(js, result, glue);

        if (property && property->value.type > JS_NULL)
            result = concat(js, result, tostring(js, &property->value));

    }

    return result;

}

static unsigned int realstring(struct js_engine *js, double real)
{

    char text[NUMBER_TEXTSIZE + 8];

    number_format(real, text);

    return internstring(js, text);

}

static unsigned int tostring(struct js_engine *js, struct js_value *value)
{

    switch (value->type)
    {

    case JS_STRING:
        return value->number;

    case JS_NUMBER:
        return (value->real == (double)value->number) ? numberstring(js, value->number) : realstring(js, value->real);

    case JS_BOOLEAN:
        return internstring(js, (value->number) ? "true" : "false");

    case JS_NULL:
        return internstring(js, "null");

    case JS_OBJECT:
        if (js->objects[value->number].kind == KIND_ARRAY)
            return joinarray(js, value->number, ",");

        /* an object that has a toString of its own, or from its class, says what it is */
        if (js->objects[value->number].kind == KIND_PLAIN)
        {

            struct js_value method = getproperty(js, value, internstring(js, "toString"));

            if (isfunction(js, &method) && method.number != (int)nativefor(js, NATIVE_TOSTRING) && method.number != (int)nativefor(js, NATIVE_OBJECTTOSTRING))
            {

                struct js_value result = callwith(js, &method, value);

                if (result.type == JS_STRING)
                    return result.number;

            }

        }

        return internstring(js, (isfunction(js, value)) ? "function" : "[object Object]");

    }

    return internstring(js, "undefined");

}

static unsigned int concat(struct js_engine *js, unsigned int a, unsigned int b)
{

    unsigned int la = cstring_length(getstring(js, a));
    unsigned int lb = cstring_length(getstring(js, b));
    unsigned int offset = js->stringcount;

    if (offset + la + lb + 1 > JS_STRINGSIZE)
    {

        throwerror(js, NATIVE_TYPEERROR, "Out of string memory");

        return internstring(js, "");

    }

    buffer_copy(js->strings + offset, getstring(js, a), la);
    buffer_copy(js->strings + offset + la, getstring(js, b), lb);

    js->strings[offset + la + lb] = '\0';
    js->stringcount += la + lb + 1;

    return offset;

}

static unsigned int strictequal(struct js_engine *js, struct js_value *a, struct js_value *b)
{

    if (a->type != b->type)
        return 0;

    if (a->type == JS_STRING)
        return cstring_match(getstring(js, a->number), getstring(js, b->number));

    if (a->type == JS_UNDEFINED || a->type == JS_NULL)
        return 1;

    if (a->type == JS_NUMBER)
        return a->real == b->real;

    return a->number == b->number;

}

static unsigned int looseequal(struct js_engine *js, struct js_value *a, struct js_value *b)
{

    if (a->type <= JS_NULL && b->type <= JS_NULL)
        return 1;

    if (a->type <= JS_NULL || b->type <= JS_NULL)
        return 0;

    if (a->type != b->type && a->type != JS_OBJECT && b->type != JS_OBJECT)
        return toreal(js, a) == toreal(js, b);

    /* an object against a number or string is compared by what it turns into */
    if (a->type != b->type)
    {

        struct js_value left;
        struct js_value right;

        copyvalue(&left, a);
        copyvalue(&right, b);

        if (a->type == JS_OBJECT)
            left = value(JS_STRING, tostring(js, a));

        if (b->type == JS_OBJECT)
            right = value(JS_STRING, tostring(js, b));

        if (left.type == JS_STRING && right.type == JS_STRING)
            return cstring_match(getstring(js, left.number), getstring(js, right.number));

        return toreal(js, &left) == toreal(js, &right);

    }

    return strictequal(js, a, b);

}

static unsigned int readhex(struct parser *parser, unsigned int digits)
{

    unsigned int codepoint = 0;
    unsigned int i;

    for (i = 0; i < digits && parser->offset < parser->count; i++)
    {

        int digit = hexdigit(parser->source[parser->offset]);

        if (digit < 0)
            break;

        codepoint = codepoint * 16 + digit;
        parser->offset++;

    }

    return codepoint;

}

static unsigned int readunicode(struct parser *parser)
{

    unsigned int codepoint;
    unsigned int offset;
    unsigned int low;

    if (parser->offset < parser->count && parser->source[parser->offset] == '{')
    {

        parser->offset++;
        codepoint = readhex(parser, 6);

        if (parser->offset < parser->count && parser->source[parser->offset] == '}')
            parser->offset++;

        return codepoint;

    }

    codepoint = readhex(parser, 4);

    if (codepoint < 0xD800 || codepoint >= 0xDC00 || parser->offset + 6 > parser->count || parser->source[parser->offset] != '\\' || parser->source[parser->offset + 1] != 'u')
        return codepoint;

    /* a surrogate pair written as two escapes is one code point */
    offset = parser->offset;
    parser->offset += 2;
    low = readhex(parser, 4);

    if (low >= 0xDC00 && low < 0xE000)
        return 0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);

    parser->offset = offset;

    return codepoint;

}

static unsigned int isnameescape(struct parser *parser)
{

    return parser->offset + 1 < parser->count && parser->source[parser->offset] == '\\' && parser->source[parser->offset + 1] == 'u';

}

static unsigned int readescape(struct parser *parser)
{

    char c = parser->source[parser->offset++];

    switch (c)
    {

    case 'n':
        return '\n';

    case 't':
        return '\t';

    case 'r':
        return '\r';

    case 'b':
        return '\b';

    case 'f':
        return '\f';

    case 'v':
        return '\v';

    case 'x':
        return readhex(parser, 2);

    case 'u':
        return readunicode(parser);

    case '\r':
        if (parser->offset < parser->count && parser->source[parser->offset] == '\n')
            parser->offset++;

        return 0;

    case '\n':
        return 0;

    }

    return (unsigned char)c;

}

static unsigned int scanescaped(struct parser *parser)
{

    struct js_engine *js = parser->js;
    char c = parser->source[parser->offset++];

    if (js->stringcount + 5 >= JS_STRINGSIZE)
        return 0;

    if (c != '\\' || parser->offset >= parser->count)
        js->strings[js->stringcount++] = c;
    else
        js->stringcount += utf8_write(js->strings + js->stringcount, 4, readescape(parser));

    return 1;

}

static void scantemplate(struct parser *parser)
{

    struct js_engine *js = parser->js;
    char *source = parser->source;
    unsigned int start = js->stringcount;

    parser->more = 0;

    while (parser->offset < parser->count && source[parser->offset] != '`')
    {

        if (source[parser->offset] == '$' && parser->offset + 1 < parser->count && source[parser->offset + 1] == '{')
        {

            parser->more = 1;
            parser->offset++;

            break;

        }

        if (!scanescaped(parser))
        {

            parser->failed = 1;

            return;

        }

    }

    parser->offset++;
    js->strings[js->stringcount++] = '\0';
    parser->token.type = TOKEN_TEMPLATE;
    parser->token.value = start;
    parser->token.length = parser->offset - parser->token.start;

}

static unsigned int startsexpression(struct parser *parser)
{

    struct token *token = &parser->token;
    char *text = parser->source + token->start;

    if (token->type == TOKEN_END)
        return 1;

    if (token->type == TOKEN_PUNCTUATOR)
        return !(token->length == 1 && (text[0] == ')' || text[0] == ']' || text[0] == '}'));

    if (token->type == TOKEN_NAME)
    {

        char *word = getstring(parser->js, token->value);

        return cstring_match(word, "return") || cstring_match(word, "typeof") || cstring_match(word, "case") || cstring_match(word, "in") || cstring_match(word, "of") || cstring_match(word, "throw") || cstring_match(word, "else") || cstring_match(word, "do") || cstring_match(word, "void") || cstring_match(word, "delete") || cstring_match(word, "new") || cstring_match(word, "await") || cstring_match(word, "yield");

    }

    return 0;

}

static void scanregex(struct parser *parser)
{

    struct js_engine *js = parser->js;
    char *source = parser->source;
    unsigned int start = js->stringcount;
    unsigned int inclass = 0;

    parser->offset++;

    while (parser->offset < parser->count && source[parser->offset] != '\n' && (inclass || source[parser->offset] != '/'))
    {

        char c = source[parser->offset++];

        if (js->stringcount + 3 >= JS_STRINGSIZE)
        {

            parser->failed = 1;

            return;

        }

        js->strings[js->stringcount++] = c;

        if (c == '\\' && parser->offset < parser->count)
            js->strings[js->stringcount++] = source[parser->offset++];
        else if (c == '[')
            inclass = 1;
        else if (c == ']')
            inclass = 0;

    }

    if (parser->offset >= parser->count || source[parser->offset] != '/')
    {

        parser->failed = 1;

        return;

    }

    parser->offset++;
    js->strings[js->stringcount++] = '\0';

    /* the flags follow the pattern as a second string */
    while (parser->offset < parser->count && cstring_isalpha(source[parser->offset]) && js->stringcount + 2 < JS_STRINGSIZE)
        js->strings[js->stringcount++] = source[parser->offset++];

    js->strings[js->stringcount++] = '\0';
    parser->token.type = TOKEN_REGEX;
    parser->token.value = start;
    parser->token.length = parser->offset - parser->token.start;

}

static double literalreal(char *text, unsigned int length)
{

    char digits[NUMBER_TEXTSIZE * 2];
    unsigned int count = 0;
    unsigned int i;

    /* separators and a bigint's n are left out of what is read */
    for (i = 0; i < length && count < NUMBER_TEXTSIZE * 2; i++)
    {

        if (text[i] != '_' && text[i] != 'n')
            digits[count++] = text[i];

    }

    return number_parse(digits, count).value;

}

static void nexttoken(struct parser *parser)
{

    char *source = parser->source;
    struct token *token = &parser->token;
    unsigned int regexallowed = startsexpression(parser);
    unsigned int i;

    while (parser->offset < parser->count)
    {

        if (isspace(source[parser->offset]))
        {

            parser->offset++;

        }

        else if (parser->offset + 1 < parser->count && source[parser->offset] == '/' && source[parser->offset + 1] == '/')
        {

            while (parser->offset < parser->count && source[parser->offset] != '\n')
                parser->offset++;

        }

        else if (parser->offset + 1 < parser->count && source[parser->offset] == '/' && source[parser->offset + 1] == '*')
        {

            parser->offset += 2;

            while (parser->offset + 1 < parser->count && !(source[parser->offset] == '*' && source[parser->offset + 1] == '/'))
                parser->offset++;

            parser->offset += 2;

        }

        else
        {

            break;

        }

    }

    token->start = parser->offset;
    token->length = 0;
    token->value = 0;

    if (parser->offset >= parser->count)
    {

        token->type = TOKEN_END;

        return;

    }

    if (cstring_isdigit(source[parser->offset]) || (source[parser->offset] == '.' && parser->offset + 1 < parser->count && cstring_isdigit(source[parser->offset + 1])))
    {

        unsigned int base = 10;

        token->real = 0;

        if (source[parser->offset] == '0' && parser->offset + 1 < parser->count && (source[parser->offset + 1] == 'x' || source[parser->offset + 1] == 'X'))
        {

            base = 16;
            parser->offset += 2;

        }

        else if (source[parser->offset] == '0' && parser->offset + 1 < parser->count && (source[parser->offset + 1] == 'b' || source[parser->offset + 1] == 'B' || source[parser->offset + 1] == 'o' || source[parser->offset + 1] == 'O'))
        {

            base = (source[parser->offset + 1] == 'b' || source[parser->offset + 1] == 'B') ? 2 : 8;
            parser->offset += 2;

        }

        while (parser->offset < parser->count)
        {

            char c = source[parser->offset];
            int digit = (c >= '0' && c <= '9') ? c - '0' : (base == 16 && c >= 'a' && c <= 'f') ? c - 'a' + 10 : (base == 16 && c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;

            /* underscores only separate digits */
            if (c == '_')
            {

                parser->offset++;

                continue;

            }

            if (digit < 0 || digit >= (int)base)
                break;

            token->value = token->value * (int)base + digit;
            token->real = token->real * base + digit;
            parser->offset++;

        }

        /* one fraction and one exponent with its sign, so 1..x and 1.5.x are members and 1e-5 is one number */
        if (base == 10 && parser->offset < parser->count && source[parser->offset] == '.')
        {

            parser->offset++;

            while (parser->offset < parser->count && (cstring_isdigit(source[parser->offset]) || source[parser->offset] == '_'))
                parser->offset++;

        }

        if (base == 10 && parser->offset + 1 < parser->count && (source[parser->offset] == 'e' || source[parser->offset] == 'E'))
        {

            unsigned int exponent = parser->offset + 1;

            if (exponent + 1 < parser->count && (source[exponent] == '+' || source[exponent] == '-'))
                exponent++;

            if (cstring_isdigit(source[exponent]))
            {

                parser->offset = exponent;

                while (parser->offset < parser->count && (cstring_isdigit(source[parser->offset]) || source[parser->offset] == '_'))
                    parser->offset++;

            }

        }

        /* a bigint is kept as a number */
        if (parser->offset < parser->count && source[parser->offset] == 'n')
            parser->offset++;

        token->type = TOKEN_NUMBER;
        token->length = parser->offset - token->start;

        if (base == 10)
            token->real = literalreal(source + token->start, token->length);

        return;

    }

    if (source[parser->offset] == '`')
    {

        parser->offset++;

        scantemplate(parser);

        return;

    }

    if (source[parser->offset] == '/' && regexallowed)
    {

        scanregex(parser);

        return;

    }

    if (source[parser->offset] == '"' || source[parser->offset] == '\'')
    {

        char quote = source[parser->offset++];
        unsigned int start = parser->js->stringcount;

        while (parser->offset < parser->count && source[parser->offset] != quote)
        {

            if (!scanescaped(parser))
            {

                parser->failed = 1;

                return;

            }

        }

        parser->offset++;
        parser->js->strings[parser->js->stringcount++] = '\0';
        token->type = TOKEN_STRING;
        token->value = start;
        token->length = parser->offset - token->start;

        return;

    }

    if (isnamestart(source[parser->offset]) || isnameescape(parser))
    {

        char decoded[IDENTIFIERSIZE];
        unsigned int length = 0;
        unsigned int escaped = 0;

        /* a name can spell a letter as \u, and is then known by the letter */
        while (parser->offset < parser->count && (isnamechar(source[parser->offset]) || isnameescape(parser)))
        {

            if (source[parser->offset] == '\\')
            {

                unsigned int codepoint;

                parser->offset++;

                codepoint = readescape(parser);
                escaped = 1;

                if (length + 4 < IDENTIFIERSIZE)
                    length += utf8_write(decoded + length, 4, codepoint);

            }

            else
            {

                if (length + 1 < IDENTIFIERSIZE)
                    decoded[length++] = source[parser->offset];

                parser->offset++;

            }

        }

        token->type = TOKEN_NAME;
        token->length = parser->offset - token->start;
        token->value = (escaped) ? intern(parser->js, decoded, length) : intern(parser->js, source + token->start, token->length);

        return;

    }

    token->type = TOKEN_PUNCTUATOR;

    for (i = 0; i < PUNCTUATORS; i++)
    {

        unsigned int length = cstring_length(punctuators[i]);

        if (parser->offset + length <= parser->count && buffer_match(source + parser->offset, punctuators[i], length))
        {

            token->length = length;
            parser->offset += length;

            return;

        }

    }

    if (buffer_findbyte(singles, cstring_length(singles), source[parser->offset]) < cstring_length(singles))
    {

        token->length = 1;
        parser->offset++;

        return;

    }

    parser->failed = 1;
    token->type = TOKEN_END;

}

static unsigned int ispunctuator(struct parser *parser, char *text)
{

    unsigned int length = cstring_length(text);

    return parser->token.type == TOKEN_PUNCTUATOR && parser->token.length == length && buffer_match(parser->source + parser->token.start, text, length);

}

static unsigned int isword(struct parser *parser, char *text)
{

    return parser->token.type == TOKEN_NAME && cstring_match(getstring(parser->js, parser->token.value), text);

}

static unsigned int accept(struct parser *parser, char *text)
{

    if (!ispunctuator(parser, text))
        return 0;

    nexttoken(parser);

    return 1;

}

static void expect(struct parser *parser, char *text)
{

    if (!accept(parser, text))
        parser->failed = 1;

}

static unsigned int newnode(struct parser *parser, unsigned int type)
{

    struct js_engine *js = parser->js;
    struct js_node *node;

    if (js->nodecount >= JS_NODES)
    {

        parser->failed = 1;

        return 0;

    }

    node = &js->nodes[js->nodecount];

    buffer_clear(node, sizeof (struct js_node));

    node->type = type;

    if (type == NODE_FUNCTION || type == NODE_CLASS)
        parser->functions++;

    return js->nodecount++;

}

static unsigned int appendnode(struct parser *parser, unsigned int last, unsigned int node)
{

    if (last)
        parser->js->nodes[last].next = node;

    return node;

}

static struct token peektoken(struct parser *parser)
{

    unsigned int offset = parser->offset;
    struct token current;
    struct token next;

    buffer_copy(&current, &parser->token, sizeof (struct token));
    nexttoken(parser);
    buffer_copy(&next, &parser->token, sizeof (struct token));

    parser->offset = offset;

    buffer_copy(&parser->token, &current, sizeof (struct token));

    return next;

}

static unsigned int beginsoperand(struct parser *parser, struct token *token)
{

    char c = parser->source[token->start];

    if (token->type == TOKEN_PUNCTUATOR)
        return c == '(' || c == '[' || c == '{' || c == '!' || c == '-' || c == '+' || c == '~';

    return token->type != TOKEN_END;

}

static void skipasync(struct parser *parser)
{

    struct token next;

    if (!isword(parser, "async"))
        return;

    next = peektoken(parser);

    /* the function that follows is marked async when its body is parsed */
    if (next.type == TOKEN_NAME || (next.type == TOKEN_PUNCTUATOR && parser->source[next.start] == '('))
    {

        nexttoken(parser);

        parser->async = 1;

    }

}

static unsigned int parsename(struct parser *parser)
{

    int name = parser->token.value;

    if (parser->token.type != TOKEN_NAME)
    {

        parser->failed = 1;

        return 0;

    }

    nexttoken(parser);

    return name;

}

static unsigned int parseparameters(struct parser *parser)
{

    unsigned int first = 0;
    unsigned int last = 0;

    expect(parser, "(");

    while (!parser->failed && !ispunctuator(parser, ")"))
    {

        unsigned int node = newnode(parser, (ispunctuator(parser, "[") || ispunctuator(parser, "{")) ? NODE_DECLARATOR : NODE_NAME);

        if (!node)
            break;

        if (accept(parser, "..."))
            parser->js->nodes[node].op = 1;

        if (parser->js->nodes[node].type == NODE_DECLARATOR)
            parsepattern(parser, node);
        else
            parser->js->nodes[node].value = parsename(parser);

        if (accept(parser, "="))
            parser->js->nodes[node].a = parseassignment(parser);

        last = appendnode(parser, last, node);
        first = (first) ? first : node;

        if (!accept(parser, ","))
            break;

    }

    expect(parser, ")");

    return first;

}

static unsigned int parsebody(struct parser *parser, unsigned int node)
{

    unsigned int outer = parser->uses;
    unsigned int noin = parser->noin;
    unsigned int generator = (parser->star) ? FUNCTION_GENERATOR : 0;
    unsigned int async = (parser->async) ? FUNCTION_ASYNC : 0;

    parser->uses = 0;
    parser->noin = 0;
    parser->star = 0;
    parser->async = 0;

    if (node)
    {

        parser->js->nodes[node].a = parseparameters(parser);
        parser->js->nodes[node].b = parseblock(parser);

        parser->js->nodes[node].c |= parser->uses | generator | async;

    }

    parser->uses = outer;
    parser->noin = noin;

    return node;

}

static unsigned int parsefunction(struct parser *parser)
{

    unsigned int node = newnode(parser, NODE_FUNCTION);

    if (!node)
        return 0;

    if (parser->token.type == TOKEN_NAME)
        parser->js->nodes[node].value = parsename(parser);

    return parsebody(parser, node);

}

static unsigned int parsearrowbody(struct parser *parser, unsigned int node)
{

    parser->js->nodes[node].c |= FUNCTION_ARROW | ((parser->async) ? FUNCTION_ASYNC : 0);
    parser->async = 0;

    if (ispunctuator(parser, "{"))
    {

        parser->js->nodes[node].b = parseblock(parser);

    }

    else
    {

        parser->js->nodes[node].op = 1;
        parser->js->nodes[node].b = parseassignment(parser);

    }

    return node;

}

static unsigned int tryarrow(struct parser *parser)
{

    unsigned int offset = parser->offset;
    unsigned int nodecount = parser->js->nodecount;
    unsigned int async = parser->async;
    struct token token;
    unsigned int parameters;

    buffer_copy(&token, &parser->token, sizeof (struct token));

    parser->async = 0;
    parameters = parseparameters(parser);

    if (!parser->failed && ispunctuator(parser, "=>"))
    {

        unsigned int node = newnode(parser, NODE_FUNCTION);

        nexttoken(parser);

        if (!node)
            return 0;

        parser->js->nodes[node].a = parameters;
        parser->async = async;

        return parsearrowbody(parser, node);

    }

    parser->failed = 0;
    parser->offset = offset;
    parser->js->nodecount = nodecount;

    buffer_copy(&parser->token, &token, sizeof (struct token));

    return 0;

}

static unsigned int joinnodes(struct parser *parser, unsigned int left, unsigned int right)
{

    unsigned int node = newnode(parser, NODE_BINARY);

    if (node)
    {

        parser->js->nodes[node].op = OP_ADD;
        parser->js->nodes[node].a = left;
        parser->js->nodes[node].b = right;

    }

    return node;

}

static unsigned int parsetemplate(struct parser *parser)
{

    unsigned int node = newnode(parser, NODE_STRING);

    if (!node)
        return 0;

    parser->js->nodes[node].value = parser->token.value;

    while (parser->more && !parser->failed)
    {

        unsigned int part;

        nexttoken(parser);

        node = joinnodes(parser, node, parseexpression(parser));

        if (!ispunctuator(parser, "}"))
        {

            parser->failed = 1;

            return 0;

        }

        parser->offset = parser->token.start + 1;
        parser->token.start = parser->offset;

        scantemplate(parser);

        part = newnode(parser, NODE_STRING);

        if (!part)
            return 0;

        parser->js->nodes[part].value = parser->token.value;
        node = joinnodes(parser, node, part);

    }

    nexttoken(parser);

    return node;

}

static unsigned int numberkey(struct parser *parser)
{

    struct js_value number = numbervalue(parser->token.real);

    /* a number as a key is the name the number prints as, like 376000 for 376e3 */
    return internstring(parser->js, getstring(parser->js, tostring(parser->js, &number)));

}

static unsigned int parseaccessor(struct parser *parser)
{

    unsigned int accessor = (isword(parser, "get")) ? ACCESSOR_GET : (isword(parser, "set")) ? ACCESSOR_SET : 0;
    unsigned int offset = parser->offset;
    struct token token;

    if (!accessor)
        return 0;

    buffer_copy(&token, &parser->token, sizeof (struct token));
    nexttoken(parser);

    /* get and set are only accessors when a name follows; otherwise they are names themselves */
    if (parser->token.type == TOKEN_NAME || parser->token.type == TOKEN_STRING || parser->token.type == TOKEN_NUMBER || ispunctuator(parser, "["))
        return accessor;

    parser->offset = offset;

    buffer_copy(&parser->token, &token, sizeof (struct token));

    return 0;

}

static unsigned int parseclass(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int node = newnode(parser, NODE_CLASS);
    unsigned int last = 0;

    nexttoken(parser);

    if (!node)
        return 0;

    if (parser->token.type == TOKEN_NAME && !isword(parser, "extends"))
        js->nodes[node].value = parsename(parser);

    if (isword(parser, "extends"))
    {

        nexttoken(parser);

        js->nodes[node].c = parsepostfix(parser);

    }

    expect(parser, "{");

    while (!parser->failed && !ispunctuator(parser, "}") && parser->token.type != TOKEN_END)
    {

        unsigned int member;
        unsigned int isstatic = 0;
        unsigned int accessor;

        if (accept(parser, ";"))
            continue;

        parser->async = 0;

        while (isword(parser, "static") || isword(parser, "async"))
        {

            isstatic = isstatic || isword(parser, "static");
            parser->async = parser->async || isword(parser, "async");

            nexttoken(parser);

        }

        /* a static block runs once with the class as this, like a static field that keeps nothing */
        if (isstatic && ispunctuator(parser, "{"))
        {

            unsigned int block = newnode(parser, NODE_FUNCTION);

            member = newnode(parser, NODE_PROPERTY);

            if (!member || !block)
                break;

            js->nodes[block].b = parseblock(parser);
            js->nodes[member].a = block;
            js->nodes[member].b = 1;
            js->nodes[member].c = MEMBER_STATIC | MEMBER_BLOCK;
            last = appendnode(parser, last, member);

            if (!js->nodes[node].b)
                js->nodes[node].b = last;

            continue;

        }

        parser->star = accept(parser, "*");
        accessor = parseaccessor(parser);
        member = newnode(parser, NODE_PROPERTY);

        if (!member)
            break;

        js->nodes[member].c = (isstatic) ? MEMBER_STATIC : 0;
        js->nodes[member].op = accessor;

        /* a computed name keeps its expression in value until the class is made */
        if (accept(parser, "["))
        {

            js->nodes[member].value = parseassignment(parser);
            js->nodes[member].c |= MEMBER_COMPUTED;

            expect(parser, "]");

        }

        else if (parser->token.type == TOKEN_NAME || parser->token.type == TOKEN_STRING || parser->token.type == TOKEN_NUMBER)
        {

            js->nodes[member].value = (parser->token.type == TOKEN_NAME) ? parser->token.value : (parser->token.type == TOKEN_NUMBER) ? (int)numberkey(parser) : (int)internstring(js, getstring(js, parser->token.value));

            nexttoken(parser);

        }

        else
        {

            parser->failed = 1;

            break;

        }

        if (!ispunctuator(parser, "("))
        {

            /* a field keeps its initializer as the body of a function called with the new object as this */
            unsigned int initializer = newnode(parser, NODE_FUNCTION);

            if (!initializer)
                break;

            js->nodes[initializer].op = 1;
            js->nodes[member].a = initializer;
            js->nodes[member].b = 1;

            if (accept(parser, "="))
                js->nodes[initializer].b = parseassignment(parser);

            accept(parser, ";");

            last = appendnode(parser, last, member);

            if (!js->nodes[node].b)
                js->nodes[node].b = last;

            continue;

        }

        js->nodes[member].a = parsebody(parser, newnode(parser, NODE_FUNCTION));

        if (!js->nodes[member].c && cstring_match(getstring(js, js->nodes[member].value), "constructor"))
        {

            js->nodes[node].a = js->nodes[member].a;

            continue;

        }

        last = appendnode(parser, last, member);

        if (!js->nodes[node].b)
            js->nodes[node].b = last;

    }

    expect(parser, "}");

    if (!js->nodes[node].a)
    {

        unsigned int constructor = newnode(parser, NODE_FUNCTION);

        if (!constructor)
            return 0;

        js->nodes[constructor].b = newnode(parser, NODE_BLOCK);
        js->nodes[constructor].c = (js->nodes[node].c) ? FUNCTION_DERIVED : 0;
        js->nodes[node].a = constructor;

    }

    js->nodes[js->nodes[node].a].c |= FUNCTION_CLASS;

    return node;

}

static unsigned int parseprimary(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int node;

    /* import( calls the import function of the script, import.meta is the module's own object */
    if (isword(parser, "import"))
    {

        nexttoken(parser);

        node = newnode(parser, NODE_NAME);

        if (!node)
            return 0;

        js->nodes[node].value = internstring(js, "@@import");

        if (accept(parser, "."))
        {

            if (!isword(parser, "meta"))
                parser->failed = 1;

            nexttoken(parser);

            js->nodes[node].value = internstring(js, "@@importmeta");

        }

        return node;

    }

    if (parser->token.type == TOKEN_NUMBER || parser->token.type == TOKEN_STRING)
    {

        node = newnode(parser, (parser->token.type == TOKEN_NUMBER) ? NODE_NUMBER : NODE_STRING);

        if (node)
        {

            js->nodes[node].value = parser->token.value;

            /* a number that is not a whole int keeps its double in a table, the node holding its place */
            if (parser->token.type == TOKEN_NUMBER && parser->token.real != (double)parser->token.value)
            {

                if (js->realcount < JS_REALS)
                {

                    js->reals[js->realcount] = parser->token.real;
                    js->nodes[node].op = 1;
                    js->nodes[node].value = js->realcount++;

                }

                else
                {

                    parser->failed = 1;

                }

            }

        }

        nexttoken(parser);

        return node;

    }

    if (parser->token.type == TOKEN_TEMPLATE)
        return parsetemplate(parser);

    if (parser->token.type == TOKEN_REGEX)
    {

        node = newnode(parser, NODE_REGEX);

        if (node)
            js->nodes[node].value = parser->token.value;

        nexttoken(parser);

        return node;

    }

    if (isword(parser, "class"))
        return parseclass(parser);

    skipasync(parser);

    if (isword(parser, "function"))
    {

        nexttoken(parser);
        parser->star = accept(parser, "*");

        return parsefunction(parser);

    }

    if (parser->token.type == TOKEN_NAME)
    {

        unsigned int name = parsename(parser);

        if (ispunctuator(parser, "=>"))
        {

            unsigned int parameter = newnode(parser, NODE_NAME);

            nexttoken(parser);

            node = newnode(parser, NODE_FUNCTION);

            if (!node || !parameter)
                return 0;

            js->nodes[parameter].value = name;
            js->nodes[node].a = parameter;

            return parsearrowbody(parser, node);

        }

        parser->async = 0;
        node = newnode(parser, NODE_NAME);

        if (node)
            js->nodes[node].value = name;

        if (cstring_match(getstring(js, name), "arguments"))
            parser->uses |= FUNCTION_ARGUMENTS;

        return node;

    }

    if (ispunctuator(parser, "("))
    {

        node = tryarrow(parser);

        if (node)
            return node;

        nexttoken(parser);

        node = parseexpression(parser);

        expect(parser, ")");

        return node;

    }

    if (accept(parser, "["))
    {

        unsigned int last = 0;

        node = newnode(parser, NODE_ARRAY);

        while (node && !parser->failed && !ispunctuator(parser, "]"))
        {

            unsigned int item;

            /* a hole between commas holds undefined */
            if (ispunctuator(parser, ","))
            {

                item = newnode(parser, NODE_NAME);

                if (item)
                    js->nodes[item].value = internstring(js, "undefined");

            }

            else
            {

                item = parseitem(parser);

            }

            last = appendnode(parser, last, item);

            if (!js->nodes[node].a)
                js->nodes[node].a = last;

            if (!accept(parser, ","))
                break;

        }

        expect(parser, "]");

        return node;

    }

    if (accept(parser, "{"))
    {

        unsigned int last = 0;

        node = newnode(parser, NODE_OBJECT);

        while (node && !parser->failed && !ispunctuator(parser, "}"))
        {

            unsigned int property = newnode(parser, NODE_PROPERTY);

            if (!property)
                break;

            if (accept(parser, "..."))
            {

                js->nodes[property].c = 1;
                js->nodes[property].a = parseassignment(parser);
                last = appendnode(parser, last, property);

                if (!js->nodes[node].a)
                    js->nodes[node].a = last;

                if (!accept(parser, ","))
                    break;

                continue;

            }

            if (isword(parser, "async"))
            {

                unsigned int offset = parser->offset;
                struct token token;

                buffer_copy(&token, &parser->token, sizeof (struct token));
                nexttoken(parser);

                /* async before a method name marks the method, otherwise async is the name */
                if (parser->token.type == TOKEN_NAME || parser->token.type == TOKEN_STRING || parser->token.type == TOKEN_NUMBER || ispunctuator(parser, "[") || ispunctuator(parser, "*"))
                    parser->async = 1;
                else
                {

                    parser->offset = offset;

                    buffer_copy(&parser->token, &token, sizeof (struct token));

                }

            }

            parser->star = accept(parser, "*");
            js->nodes[property].op = parseaccessor(parser);

            if (accept(parser, "["))
            {

                js->nodes[property].c = 2;
                js->nodes[property].b = parseassignment(parser);

                if (!ispunctuator(parser, "]"))
                    parser->failed = 1;

            }

            else if (parser->token.type == TOKEN_STRING)
                js->nodes[property].value = intern(js, getstring(js, parser->token.value), cstring_length(getstring(js, parser->token.value)));
            else if (parser->token.type == TOKEN_NUMBER)
                js->nodes[property].value = numberkey(parser);
            else if (parser->token.type == TOKEN_NAME)
                js->nodes[property].value = parser->token.value;
            else
                parser->failed = 1;

            nexttoken(parser);

            if (accept(parser, ":"))
            {

                js->nodes[property].a = parseassignment(parser);

            }

            else if (ispunctuator(parser, "("))
            {

                js->nodes[property].a = parsebody(parser, newnode(parser, NODE_FUNCTION));

            }

            else
            {

                unsigned int name = newnode(parser, NODE_NAME);

                if (name)
                    js->nodes[name].value = js->nodes[property].value;

                js->nodes[property].a = name;

            }

            last = appendnode(parser, last, property);

            if (!js->nodes[node].a)
                js->nodes[node].a = last;

            if (!accept(parser, ","))
                break;

        }

        expect(parser, "}");

        return node;

    }

    parser->failed = 1;

    return 0;

}

static unsigned int parseitem(struct parser *parser)
{

    unsigned int node;

    if (!accept(parser, "..."))
        return parseassignment(parser);

    node = newnode(parser, NODE_SPREAD);

    if (node)
        parser->js->nodes[node].a = parseassignment(parser);

    return node;

}

static unsigned int parsetagged(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int strings = newnode(parser, NODE_ARRAY);
    unsigned int last = 0;
    unsigned int values = 0;
    unsigned int lastvalue = 0;
    unsigned int part = newnode(parser, NODE_STRING);

    /* a tag gets the array of the template's strings first and the values between them after it */
    if (!strings || !part)
        return 0;

    js->nodes[strings].op = 1;
    js->nodes[part].value = parser->token.value;
    last = appendnode(parser, 0, part);
    js->nodes[strings].a = last;

    while (parser->more && !parser->failed)
    {

        nexttoken(parser);

        lastvalue = appendnode(parser, lastvalue, parseexpression(parser));
        values = (values) ? values : lastvalue;

        if (!ispunctuator(parser, "}"))
        {

            parser->failed = 1;

            return 0;

        }

        parser->offset = parser->token.start + 1;
        parser->token.start = parser->offset;

        scantemplate(parser);

        part = newnode(parser, NODE_STRING);

        if (!part)
            return 0;

        js->nodes[part].value = parser->token.value;
        last = appendnode(parser, last, part);

    }

    nexttoken(parser);

    js->nodes[strings].next = values;

    return strings;

}

static unsigned int parsearguments(struct parser *parser)
{

    unsigned int first = 0;
    unsigned int last = 0;

    while (!parser->failed && !ispunctuator(parser, ")"))
    {

        last = appendnode(parser, last, parseitem(parser));
        first = (first) ? first : last;

        if (!accept(parser, ","))
            break;

    }

    expect(parser, ")");

    return first;

}

static unsigned int parsepostfix(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int chained = 0;
    unsigned int node;

    if (isword(parser, "new"))
    {

        unsigned int construct;

        nexttoken(parser);

        /* new.target is looked up like a name, each function call declares it */
        if (accept(parser, "."))
        {

            node = newnode(parser, NODE_NAME);

            if (node)
                js->nodes[node].value = internstring(js, "new.target");

            parser->uses |= FUNCTION_NEWTARGET;

            if (parser->token.type != TOKEN_NAME || !cstring_match(getstring(js, parsename(parser)), "target"))
                parser->failed = 1;

            return node;

        }

        construct = newnode(parser, NODE_CALL);
        node = parseprimary(parser);

        while (!parser->failed && (ispunctuator(parser, ".") || ispunctuator(parser, "[")))
        {

            unsigned int next = newnode(parser, (ispunctuator(parser, ".")) ? NODE_MEMBER : NODE_INDEX);

            if (!next)
                return 0;

            js->nodes[next].a = node;

            if (accept(parser, "."))
            {

                js->nodes[next].value = parsename(parser);

            }

            else
            {

                nexttoken(parser);

                js->nodes[next].b = parseexpression(parser);

                expect(parser, "]");

            }

            node = next;

        }

        if (!construct)
            return 0;

        js->nodes[construct].op = 1;
        js->nodes[construct].a = node;

        if (accept(parser, "("))
            js->nodes[construct].b = parsearguments(parser);

        node = construct;

    }

    else
    {

        node = parseprimary(parser);

    }

    /* once a link is optional the rest of the chain is skipped with it, so every later link carries the flag */
    while (!parser->failed)
    {

        unsigned int optional = accept(parser, "?.");
        unsigned int next;

        chained |= optional;

        if ((optional && parser->token.type == TOKEN_NAME) || accept(parser, "."))
        {

            next = newnode(parser, NODE_MEMBER);

            if (!next)
                break;

            js->nodes[next].a = node;
            js->nodes[next].op = chained;
            js->nodes[next].value = parsename(parser);
            node = next;

        }

        else if (accept(parser, "["))
        {

            next = newnode(parser, NODE_INDEX);

            if (!next)
                break;

            js->nodes[next].a = node;
            js->nodes[next].op = chained;
            js->nodes[next].b = parseexpression(parser);
            node = next;

            expect(parser, "]");

        }

        else if (accept(parser, "("))
        {

            next = newnode(parser, NODE_CALL);

            if (!next)
                break;

            js->nodes[next].a = node;
            js->nodes[next].c = chained;
            js->nodes[next].b = parsearguments(parser);
            node = next;

        }

        else if (parser->token.type == TOKEN_TEMPLATE && !optional)
        {

            next = newnode(parser, NODE_CALL);

            if (!next)
                break;

            js->nodes[next].a = node;
            js->nodes[next].c = chained;
            js->nodes[next].b = parsetagged(parser);
            node = next;

        }

        else
        {

            if (optional)
                parser->failed = 1;

            break;

        }

    }

    if (ispunctuator(parser, "++") || ispunctuator(parser, "--"))
    {

        unsigned int update = newnode(parser, NODE_UPDATE);

        if (update)
        {

            js->nodes[update].op = (ispunctuator(parser, "++")) ? OP_INCREMENT : OP_DECREMENT;
            js->nodes[update].a = node;

        }

        nexttoken(parser);

        return update;

    }

    return node;

}

static unsigned int parseunary(struct parser *parser)
{

    unsigned int op = 0;
    unsigned int node;

    if (isword(parser, "yield"))
    {

        struct token next = peektoken(parser);
        unsigned int yield;

        /* a plain yield is a name outside a generator, as it is in old scripts */
        if (beginsoperand(parser, &next) || (next.type == TOKEN_PUNCTUATOR && next.length == 1 && parser->source[next.start] == '*') || (next.type == TOKEN_PUNCTUATOR && (parser->source[next.start] == ')' || parser->source[next.start] == ';' || parser->source[next.start] == '}' || parser->source[next.start] == ',')))
        {

            nexttoken(parser);

            yield = newnode(parser, NODE_YIELD);

            if (!yield)
                return 0;

            parser->js->nodes[yield].op = accept(parser, "*");

            if (parser->token.type != TOKEN_END && beginsoperand(parser, &parser->token))
                parser->js->nodes[yield].a = parseassignment(parser);

            return yield;

        }

    }

    if (isword(parser, "await"))
    {

        struct token next = peektoken(parser);

        if (beginsoperand(parser, &next))
        {

            unsigned int await;

            nexttoken(parser);

            await = newnode(parser, NODE_AWAIT);

            if (await)
                parser->js->nodes[await].a = parseunary(parser);

            return await;

        }

    }

    if (ispunctuator(parser, "!"))
        op = OP_NOT;
    else if (ispunctuator(parser, "-"))
        op = OP_NEGATE;
    else if (ispunctuator(parser, "+"))
        op = OP_PLUS;
    else if (ispunctuator(parser, "~"))
        op = OP_BITNOT;
    else if (isword(parser, "typeof"))
        op = OP_TYPEOF;
    else if (isword(parser, "void"))
        op = OP_VOID;
    else if (isword(parser, "delete"))
        op = OP_DELETE;

    if (op)
    {

        nexttoken(parser);

        node = newnode(parser, NODE_UNARY);

        if (node)
        {

            parser->js->nodes[node].op = op;
            parser->js->nodes[node].a = parseunary(parser);

        }

        return node;

    }

    if (ispunctuator(parser, "++") || ispunctuator(parser, "--"))
    {

        op = (ispunctuator(parser, "++")) ? OP_INCREMENT : OP_DECREMENT;

        nexttoken(parser);

        node = newnode(parser, NODE_UPDATE);

        if (node)
        {

            parser->js->nodes[node].op = op;
            parser->js->nodes[node].value = 1;
            parser->js->nodes[node].a = parseunary(parser);

        }

        return node;

    }

    return parsepostfix(parser);

}

static struct binary *findbinary(struct parser *parser)
{

    unsigned int i;

    if (parser->token.type != TOKEN_PUNCTUATOR && parser->token.type != TOKEN_NAME)
        return 0;

    for (i = 0; i < BINARIES; i++)
    {

        if ((parser->token.type == TOKEN_NAME) ? isword(parser, binaries[i].text) && !(parser->noin && binaries[i].op == OP_IN) : ispunctuator(parser, binaries[i].text))
            return &binaries[i];

    }

    return 0;

}

static unsigned int parsebinary(struct parser *parser, unsigned int minimum)
{

    unsigned int left = parseunary(parser);

    while (!parser->failed)
    {

        struct binary *binary = findbinary(parser);
        unsigned int node;

        if (!binary || binary->precedence <= minimum)
            break;

        nexttoken(parser);

        node = newnode(parser, (binary->logical) ? NODE_LOGICAL : NODE_BINARY);

        if (!node)
            break;

        parser->js->nodes[node].op = binary->op;
        parser->js->nodes[node].a = left;
        parser->js->nodes[node].b = parsebinary(parser, (binary->op == OP_POWER) ? binary->precedence - 1 : binary->precedence);
        left = node;

    }

    return left;

}

static unsigned int parseassignment(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int node = parsebinary(parser, 0);
    unsigned int op = 0;

    if (accept(parser, "?"))
    {

        unsigned int conditional = newnode(parser, NODE_CONDITIONAL);

        if (!conditional)
            return 0;

        js->nodes[conditional].a = node;
        js->nodes[conditional].b = parseassignment(parser);

        expect(parser, ":");

        js->nodes[conditional].c = parseassignment(parser);

        return conditional;

    }

    if (ispunctuator(parser, "="))
        op = OP_ASSIGN;
    else if (ispunctuator(parser, "+="))
        op = OP_ADD;
    else if (ispunctuator(parser, "-="))
        op = OP_SUBTRACT;
    else if (ispunctuator(parser, "*="))
        op = OP_MULTIPLY;
    else if (ispunctuator(parser, "/="))
        op = OP_DIVIDE;
    else if (ispunctuator(parser, "%="))
        op = OP_MODULO;
    else if (ispunctuator(parser, "|="))
        op = OP_BITOR;
    else if (ispunctuator(parser, "&="))
        op = OP_BITAND;
    else if (ispunctuator(parser, "^="))
        op = OP_BITXOR;
    else if (ispunctuator(parser, "<<="))
        op = OP_SHIFTLEFT;
    else if (ispunctuator(parser, ">>="))
        op = OP_SHIFTRIGHT;
    else if (ispunctuator(parser, ">>>="))
        op = OP_USHIFTRIGHT;
    else if (ispunctuator(parser, "**="))
        op = OP_POWER;
    else if (ispunctuator(parser, "&&="))
        op = OP_AND;
    else if (ispunctuator(parser, "||="))
        op = OP_OR;
    else if (ispunctuator(parser, "?\?="))
        op = OP_NULLISH;

    if (op)
    {

        unsigned int assign;

        nexttoken(parser);

        assign = newnode(parser, NODE_ASSIGN);

        if (!assign)
            return 0;

        js->nodes[assign].op = op;
        js->nodes[assign].a = node;
        js->nodes[assign].b = parseassignment(parser);

        return assign;

    }

    return node;

}

static unsigned int parseexpression(struct parser *parser)
{

    unsigned int node = parseassignment(parser);

    while (!parser->failed && accept(parser, ","))
    {

        unsigned int sequence = newnode(parser, NODE_SEQUENCE);

        if (!sequence)
            break;

        parser->js->nodes[sequence].a = node;
        parser->js->nodes[sequence].b = parseassignment(parser);
        node = sequence;

    }

    return node;

}

static void endstatement(struct parser *parser)
{

    accept(parser, ";");

}

static void parsepattern(struct parser *parser, unsigned int declarator)
{

    unsigned int pattern = (ispunctuator(parser, "[")) ? PATTERN_ARRAY : PATTERN_OBJECT;
    char *close = (pattern == PATTERN_ARRAY) ? "]" : "}";
    unsigned int lastname = 0;

    nexttoken(parser);

    parser->js->nodes[declarator].c = pattern;

    while (!parser->failed && !ispunctuator(parser, close))
    {

        unsigned int rest = accept(parser, "...");
        unsigned int key = 0;
        unsigned int computed = 0;
        unsigned int name;

        /* in an object pattern the key comes first and may be followed by : and a target */
        if (pattern == PATTERN_OBJECT && !rest)
        {

            if (parser->token.type == TOKEN_NAME)
                key = parser->token.value;
            else if (parser->token.type == TOKEN_STRING)
                key = internstring(parser->js, getstring(parser->js, parser->token.value));
            else if (parser->token.type == TOKEN_NUMBER)
                key = numberkey(parser);
            else if (!ispunctuator(parser, "["))
                parser->failed = 1;

            /* a key in brackets is worked out when the pattern takes its values */
            if (ispunctuator(parser, "["))
            {

                nexttoken(parser);

                computed = parseassignment(parser);

                if (!ispunctuator(parser, "]"))
                    parser->failed = 1;

            }

            nexttoken(parser);

            if (computed && !ispunctuator(parser, ":"))
                parser->failed = 1;

            if (!accept(parser, ":"))
            {

                name = newnode(parser, NODE_NAME);

                if (!name)
                    break;

                parser->js->nodes[name].value = key;
                key = 0;

            }

            else
            {

                name = newnode(parser, (ispunctuator(parser, "[") || ispunctuator(parser, "{")) ? NODE_DECLARATOR : NODE_NAME);

            }

        }

        else
        {

            name = newnode(parser, (ispunctuator(parser, "[") || ispunctuator(parser, "{")) ? NODE_DECLARATOR : NODE_NAME);

        }

        if (!name)
            break;

        if (parser->js->nodes[name].type == NODE_DECLARATOR)
            parsepattern(parser, name);
        else if (!parser->js->nodes[name].value && !(pattern == PATTERN_ARRAY && ispunctuator(parser, ",")))
            parser->js->nodes[name].value = parsename(parser);

        /* a nested pattern has no room for a key in brackets */
        if (computed && parser->js->nodes[name].type == NODE_DECLARATOR)
            parser->failed = 1;
        else if (computed)
            parser->js->nodes[name].c = computed;

        /* a renamed name keeps its key in b; a nested pattern keeps it in value, as b holds its names */
        if (parser->js->nodes[name].type == NODE_DECLARATOR)
            parser->js->nodes[name].value = key;
        else
            parser->js->nodes[name].b = key;

        parser->js->nodes[name].op = rest;

        if (accept(parser, "="))
            parser->js->nodes[name].a = parseassignment(parser);

        lastname = appendnode(parser, lastname, name);

        if (!parser->js->nodes[declarator].b)
            parser->js->nodes[declarator].b = lastname;

        if (!accept(parser, ","))
            break;

    }

    expect(parser, close);

}

static unsigned int parsevariables(struct parser *parser)
{

    unsigned int node = newnode(parser, NODE_VAR);
    unsigned int last = 0;

    if (node)
        parser->js->nodes[node].op = !isword(parser, "var");

    nexttoken(parser);

    while (node && !parser->failed)
    {

        unsigned int declarator = newnode(parser, NODE_DECLARATOR);

        if (!declarator)
            break;

        if (ispunctuator(parser, "[") || ispunctuator(parser, "{"))
            parsepattern(parser, declarator);
        else
        {

            parser->js->nodes[declarator].value = parsename(parser);

        }

        if (!last && (isword(parser, "of") || isword(parser, "in")))
        {

            parser->js->nodes[node].a = declarator;
            parser->js->nodes[node].value = (isword(parser, "of")) ? LOOP_OF : LOOP_IN;

            break;

        }

        if (accept(parser, "="))
            parser->js->nodes[declarator].a = parseassignment(parser);

        last = appendnode(parser, last, declarator);

        if (!parser->js->nodes[node].a)
            parser->js->nodes[node].a = last;

        if (!accept(parser, ","))
            break;

    }

    return node;

}

static unsigned int parselist(struct parser *parser, char *end)
{

    unsigned int first = 0;
    unsigned int last = 0;

    while (!parser->failed && parser->token.type != TOKEN_END && !(end && ispunctuator(parser, end)))
    {

        unsigned int node = parsestatement(parser);

        if (node)
        {

            last = appendnode(parser, last, node);
            first = (first) ? first : node;

        }

    }

    return first;

}

static unsigned int parseblock(struct parser *parser)
{

    unsigned int node = newnode(parser, NODE_BLOCK);

    expect(parser, "{");

    if (node)
    {

        unsigned int statement;

        parser->js->nodes[node].a = parselist(parser, "}");

        /* a block that declares with let, const or class gets its own scope when it runs */
        for (statement = parser->js->nodes[node].a; statement; statement = parser->js->nodes[statement].next)
        {

            if (parser->js->nodes[statement].type == NODE_VAR && parser->js->nodes[statement].op)
                parser->js->nodes[node].c = 1;

        }

    }

    expect(parser, "}");

    return node;

}

static unsigned int parseexportname(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int name = (parser->token.type == TOKEN_STRING) ? internstring(js, getstring(js, parser->token.value)) : parser->token.value;

    if (parser->token.type != TOKEN_NAME && parser->token.type != TOKEN_STRING)
    {

        parser->failed = 1;

        return 0;

    }

    nexttoken(parser);

    return name;

}

static unsigned int newspecifier(struct parser *parser, unsigned int left, unsigned int right, unsigned int namespace)
{

    unsigned int node = newnode(parser, NODE_SPECIFIER);

    if (node)
    {

        parser->js->nodes[node].value = left;
        parser->js->nodes[node].b = right;
        parser->js->nodes[node].op = namespace;

    }

    return node;

}

static unsigned int parsespecifiers(struct parser *parser, unsigned int first)
{

    unsigned int last = first;

    while (last && parser->js->nodes[last].next)
        last = parser->js->nodes[last].next;

    /* a { a, b as c } list, where the name before as is the one the other module knows */
    while (!parser->failed && !ispunctuator(parser, "}"))
    {

        unsigned int left = parseexportname(parser);
        unsigned int right = left;
        unsigned int node;

        if (isword(parser, "as"))
        {

            nexttoken(parser);

            right = parseexportname(parser);

        }

        node = newspecifier(parser, left, right, 0);

        if (!node)
            break;

        if (last)
            parser->js->nodes[last].next = node;
        else
            first = node;

        last = node;

        if (!accept(parser, ","))
            break;

    }

    expect(parser, "}");

    return first;

}

static unsigned int parsefrom(struct parser *parser)
{

    unsigned int specifier = parser->token.value;

    if (!isword(parser, "from"))
    {

        parser->failed = 1;

        return 0;

    }

    nexttoken(parser);

    if (parser->token.type != TOKEN_STRING)
    {

        parser->failed = 1;

        return 0;

    }

    specifier = parser->token.value;

    nexttoken(parser);

    /* import attributes, like with { type: "json" }, are read and left out */
    if (isword(parser, "with") || isword(parser, "assert"))
    {

        nexttoken(parser);
        parseassignment(parser);

    }

    return specifier;

}

static unsigned int parseimport(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int node = newnode(parser, NODE_IMPORT);
    unsigned int first = 0;

    if (!node)
        return 0;

    nexttoken(parser);

    if (parser->token.type == TOKEN_STRING)
    {

        js->nodes[node].value = parser->token.value;

        nexttoken(parser);
        endstatement(parser);

        return node;

    }

    if (parser->token.type == TOKEN_NAME)
    {

        first = newspecifier(parser, internstring(js, "default"), parsename(parser), 0);

        accept(parser, ",");

    }

    if (accept(parser, "*"))
    {

        unsigned int namespace;

        if (!isword(parser, "as"))
            parser->failed = 1;

        nexttoken(parser);

        namespace = newspecifier(parser, 0, parsename(parser), 1);

        if (first)
            js->nodes[first].next = namespace;
        else
            first = namespace;

    }

    else if (accept(parser, "{"))
    {

        first = parsespecifiers(parser, first);

    }

    js->nodes[node].a = first;
    js->nodes[node].value = parsefrom(parser);

    endstatement(parser);

    return node;

}

struct chain
{

    unsigned int first;
    unsigned int last;

};

static struct chain addexported(struct parser *parser, struct chain chain, unsigned int name)
{

    unsigned int node = newspecifier(parser, name, name, 0);

    if (!node)
        return chain;

    if (chain.last)
        parser->js->nodes[chain.last].next = node;
    else
        chain.first = node;

    chain.last = node;

    return chain;

}

static struct chain exportpattern(struct parser *parser, unsigned int declarator, struct chain chain)
{

    struct js_engine *js = parser->js;
    unsigned int element;

    if (!js->nodes[declarator].c)
        return addexported(parser, chain, js->nodes[declarator].value);

    /* a hole in an array pattern has no name */
    for (element = js->nodes[declarator].b; element; element = js->nodes[element].next)
    {

        if (js->nodes[element].type == NODE_DECLARATOR)
            chain = exportpattern(parser, element, chain);
        else if (js->nodes[element].value)
            chain = addexported(parser, chain, js->nodes[element].value);

    }

    return chain;

}

static unsigned int exportdeclared(struct parser *parser, unsigned int statement)
{

    struct js_engine *js = parser->js;
    struct chain chain;
    unsigned int declarator;

    chain.first = 0;
    chain.last = 0;

    if (!statement)
        return 0;

    if (js->nodes[statement].type == NODE_DECLARATION)
        return addexported(parser, chain, js->nodes[js->nodes[statement].a].value).first;

    if (js->nodes[statement].type != NODE_VAR)
        return 0;

    for (declarator = js->nodes[statement].a; declarator; declarator = js->nodes[declarator].next)
        chain = exportpattern(parser, declarator, chain);

    return chain.first;

}

static unsigned int parseexport(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int node = newnode(parser, NODE_EXPORT);
    unsigned int fallback = internstring(js, "*default*");

    if (!node)
        return 0;

    nexttoken(parser);

    if (accept(parser, "*"))
    {

        js->nodes[node].op = EXPORT_ALL;

        if (isword(parser, "as"))
        {

            nexttoken(parser);

            js->nodes[node].op = EXPORT_FROM;
            js->nodes[node].b = newspecifier(parser, 0, parseexportname(parser), 1);

        }

        js->nodes[node].value = parsefrom(parser);

    }

    else if (accept(parser, "{"))
    {

        js->nodes[node].b = parsespecifiers(parser, 0);

        if (isword(parser, "from"))
        {

            js->nodes[node].op = EXPORT_FROM;
            js->nodes[node].value = parsefrom(parser);

        }

    }

    else if (isword(parser, "default"))
    {

        struct token next;

        nexttoken(parser);

        next = peektoken(parser);

        if (isword(parser, "function") || isword(parser, "class") || (isword(parser, "async") && next.type == TOKEN_NAME && next.length == 8 && buffer_match(parser->source + next.start, "function", 8)))
        {

            unsigned int statement = parsestatement(parser);
            unsigned int named = (statement) ? js->nodes[statement].a : 0;

            /* a function or class without a name is still a declaration, kept under a name nobody can write */
            if (named && !js->nodes[named].value)
                js->nodes[named].value = fallback;

            js->nodes[node].a = statement;
            js->nodes[node].b = (named) ? newspecifier(parser, js->nodes[named].value, internstring(js, "default"), 0) : 0;

            return node;

        }

        js->nodes[node].op = EXPORT_DEFAULT;
        js->nodes[node].c = parseassignment(parser);
        js->nodes[node].b = newspecifier(parser, fallback, internstring(js, "default"), 0);

    }

    else
    {

        js->nodes[node].a = parsestatement(parser);
        js->nodes[node].b = exportdeclared(parser, js->nodes[node].a);

        return node;

    }

    endstatement(parser);

    return node;

}

static unsigned int parsestatement(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int node;

    if (ispunctuator(parser, "{"))
        return parseblock(parser);

    /* import( and import.meta are expressions, any other import or export is only read in a module */
    if (parser->module && isword(parser, "import"))
    {

        struct token next = peektoken(parser);

        if (!(next.type == TOKEN_PUNCTUATOR && (parser->source[next.start] == '(' || parser->source[next.start] == '.')))
            return parseimport(parser);

    }

    if (parser->module && isword(parser, "export"))
        return parseexport(parser);

    if (accept(parser, ";"))
        return newnode(parser, NODE_EMPTY);

    if (isword(parser, "var") || isword(parser, "let") || isword(parser, "const"))
    {

        node = parsevariables(parser);

        endstatement(parser);

        return node;

    }

    if (isword(parser, "class"))
    {

        unsigned int declarator = newnode(parser, NODE_DECLARATOR);

        node = newnode(parser, NODE_VAR);

        if (!node || !declarator)
            return 0;

        js->nodes[declarator].a = parseclass(parser);
        js->nodes[declarator].value = js->nodes[js->nodes[declarator].a].value;
        js->nodes[node].a = declarator;
        js->nodes[node].op = 1;

        return node;

    }

    if (parser->token.type == TOKEN_NAME && !isword(parser, "default") && !isword(parser, "case"))
    {

        struct token next = peektoken(parser);

        /* a name and a colon label the statement after them */
        if (next.type == TOKEN_PUNCTUATOR && next.length == 1 && parser->source[next.start] == ':')
        {

            node = newnode(parser, NODE_LABEL);

            if (!node)
                return 0;

            js->nodes[node].value = parser->token.value;

            nexttoken(parser);
            nexttoken(parser);

            js->nodes[node].a = (ispunctuator(parser, "{")) ? parseblock(parser) : parsestatement(parser);

            return node;

        }

    }

    skipasync(parser);

    if (isword(parser, "function"))
    {

        nexttoken(parser);
        parser->star = accept(parser, "*");

        node = newnode(parser, NODE_DECLARATION);

        if (node)
            js->nodes[node].a = parsefunction(parser);

        return node;

    }

    if (isword(parser, "return"))
    {

        nexttoken(parser);

        node = newnode(parser, NODE_RETURN);

        if (node && !ispunctuator(parser, ";") && !ispunctuator(parser, "}") && parser->token.type != TOKEN_END)
            js->nodes[node].a = parseexpression(parser);

        endstatement(parser);

        return node;

    }

    if (isword(parser, "if"))
    {

        nexttoken(parser);
        expect(parser, "(");

        node = newnode(parser, NODE_IF);

        if (!node)
            return 0;

        js->nodes[node].a = parseexpression(parser);

        expect(parser, ")");

        js->nodes[node].b = parsestatement(parser);

        if (isword(parser, "else"))
        {

            nexttoken(parser);

            js->nodes[node].c = parsestatement(parser);

        }

        return node;

    }

    if (isword(parser, "while"))
    {

        nexttoken(parser);
        expect(parser, "(");

        node = newnode(parser, NODE_WHILE);

        if (!node)
            return 0;

        js->nodes[node].a = parseexpression(parser);

        expect(parser, ")");

        js->nodes[node].b = parsestatement(parser);

        return node;

    }

    if (isword(parser, "do"))
    {

        nexttoken(parser);

        node = newnode(parser, NODE_DO);

        if (!node)
            return 0;

        js->nodes[node].b = parsestatement(parser);

        if (!isword(parser, "while"))
            parser->failed = 1;

        nexttoken(parser);
        expect(parser, "(");

        js->nodes[node].a = parseexpression(parser);

        expect(parser, ")");
        endstatement(parser);

        return node;

    }

    if (isword(parser, "for"))
    {

        unsigned int functions = parser->functions;

        nexttoken(parser);
        expect(parser, "(");

        node = newnode(parser, NODE_FOR);

        if (!node)
            return 0;

        parser->noin = 1;

        if (isword(parser, "var") || isword(parser, "let") || isword(parser, "const"))
            js->nodes[node].a = parsevariables(parser);
        else if (!ispunctuator(parser, ";"))
            js->nodes[node].a = parseexpression(parser);

        parser->noin = 0;

        if (isword(parser, "of") || isword(parser, "in"))
        {

            js->nodes[node].type = NODE_FOREACH;
            js->nodes[node].c = (isword(parser, "of")) ? LOOP_OF : LOOP_IN;

            nexttoken(parser);

            /* for-in takes a whole expression, commas and all, for-of only one */
            js->nodes[node].b = (js->nodes[node].c == LOOP_OF) ? parseassignment(parser) : parseexpression(parser);

            expect(parser, ")");

            js->nodes[node].value = parsestatement(parser);

            return node;

        }

        expect(parser, ";");

        if (!ispunctuator(parser, ";"))
            js->nodes[node].b = parseexpression(parser);

        expect(parser, ";");

        if (!ispunctuator(parser, ")"))
            js->nodes[node].c = parseexpression(parser);

        expect(parser, ")");

        js->nodes[node].value = parsestatement(parser);

        /* closures made in the loop see each turn's own copy of its let variables */
        js->nodes[node].op = parser->functions != functions;

        return node;

    }

    if (isword(parser, "switch"))
    {

        unsigned int last = 0;

        nexttoken(parser);
        expect(parser, "(");

        node = newnode(parser, NODE_SWITCH);

        if (!node)
            return 0;

        js->nodes[node].a = parseexpression(parser);

        expect(parser, ")");
        expect(parser, "{");

        while (!parser->failed && !ispunctuator(parser, "}") && parser->token.type != TOKEN_END)
        {

            unsigned int clause = newnode(parser, NODE_CASE);
            unsigned int statement = 0;

            if (!clause)
                break;

            if (isword(parser, "case"))
            {

                nexttoken(parser);

                js->nodes[clause].a = parseexpression(parser);

            }

            else if (isword(parser, "default"))
            {

                nexttoken(parser);

                js->nodes[clause].c = 1;

            }

            else
            {

                parser->failed = 1;

                break;

            }

            expect(parser, ":");

            while (!parser->failed && !isword(parser, "case") && !isword(parser, "default") && !ispunctuator(parser, "}") && parser->token.type != TOKEN_END)
            {

                unsigned int parsed = parsestatement(parser);

                if (!parsed)
                    break;

                statement = appendnode(parser, statement, parsed);

                if (!js->nodes[clause].b)
                    js->nodes[clause].b = statement;

            }

            last = appendnode(parser, last, clause);

            if (!js->nodes[node].b)
                js->nodes[node].b = last;

        }

        expect(parser, "}");

        return node;

    }

    if (isword(parser, "try"))
    {

        nexttoken(parser);

        node = newnode(parser, NODE_TRY);

        if (!node)
            return 0;

        js->nodes[node].a = parseblock(parser);

        if (isword(parser, "catch"))
        {

            nexttoken(parser);

            if (accept(parser, "("))
            {

                js->nodes[node].value = parsename(parser);

                expect(parser, ")");

            }

            js->nodes[node].b = parseblock(parser);

        }

        if (isword(parser, "finally"))
        {

            nexttoken(parser);

            js->nodes[node].c = parseblock(parser);

        }

        return node;

    }

    if (isword(parser, "throw"))
    {

        nexttoken(parser);

        node = newnode(parser, NODE_THROW);

        if (node)
            js->nodes[node].a = parseexpression(parser);

        endstatement(parser);

        return node;

    }

    if (isword(parser, "break") || isword(parser, "continue"))
    {

        unsigned int end = parser->token.start + parser->token.length;

        node = newnode(parser, (isword(parser, "break")) ? NODE_BREAK : NODE_CONTINUE);

        nexttoken(parser);

        /* a label on the same line names the statement it is for, kept as its name plus one */
        if (parser->token.type == TOKEN_NAME && buffer_findbyte(parser->source + end, parser->token.start - end, '\n') == parser->token.start - end)
        {

            if (node)
                js->nodes[node].op = 1;

            if (node)
                js->nodes[node].value = parser->token.value;

            nexttoken(parser);

        }

        endstatement(parser);

        return node;

    }

    node = newnode(parser, NODE_EXPRESSION);

    if (node)
        js->nodes[node].a = parseexpression(parser);

    endstatement(parser);

    return node;

}

static unsigned int getelement(struct js_engine *js, unsigned int node)
{

    if (!node || node >= HTML_NODES || js->document->nodes[node].type == HTML_NODE_DOCUMENT || html_isgenerated(js->document, node))
        return 0;

    if (!js->elements[node])
        js->elements[node] = newobject(js, KIND_ELEMENT, 0, node);

    return js->elements[node];

}

static struct js_value nodevalue(struct js_engine *js, unsigned int node)
{

    unsigned int object = getelement(js, node);

    return (object) ? value(JS_OBJECT, object) : value(JS_NULL, 0);

}

static unsigned int topnode(struct js_engine *js, unsigned int node)
{

    while (node && js->document->nodes[node].parent)
        node = js->document->nodes[node].parent;

    return node;

}

static struct js_value elementvalue(struct js_engine *js, unsigned int node)
{

    if (node && js->document->nodes[node].type != HTML_NODE_ELEMENT)
        return value(JS_NULL, 0);

    return nodevalue(js, node);

}

static unsigned int nodeof(struct js_engine *js, struct js_value *target)
{

    if (target->type != JS_OBJECT || js->objects[target->number].kind != KIND_ELEMENT)
        return 0;

    return js->objects[target->number].data;

}

static unsigned int argumentnode(struct js_engine *js, struct js_value *argument)
{

    if (argument->type == JS_OBJECT)
        return nodeof(js, argument);

    if (argument->type == JS_UNDEFINED || argument->type == JS_NULL)
        return 0;

    return html_createtext(js->document, getstring(js, tostring(js, argument)));

}

static void moveall(struct js_engine *js, unsigned int from, unsigned int parent, unsigned int before)
{

    while (js->document->nodes[from].first)
    {

        if (!html_insert(js->document, parent, js->document->nodes[from].first, before))
            break;

    }

}

static void put(struct output *output, char *text, unsigned int length)
{

    if (output->full || output->count + length >= output->size)
    {

        output->full = 1;

        return;

    }

    buffer_copy(output->data + output->count, text, length);

    output->count += length;

}

static void putescaped(struct output *output, char *text, unsigned int length, unsigned int attribute)
{

    unsigned int start = 0;
    unsigned int i;

    for (i = 0; i < length; i++)
    {

        char *entity = (text[i] == '&') ? "&amp;" : (text[i] == '<' && !attribute) ? "&lt;" : (text[i] == '>' && !attribute) ? "&gt;" : (text[i] == '"' && attribute) ? "&quot;" : 0;

        if (!entity)
            continue;

        put(output, text + start, i - start);
        put(output, entity, cstring_length(entity));

        start = i + 1;

    }

    put(output, text + start, length - start);

}

static unsigned int isvoid(char *name)
{

    unsigned int i;

    for (i = 0; i < VOIDS; i++)
    {

        if (cstring_match(voids[i], name))
            return 1;

    }

    return 0;

}

static void serialize(struct output *output, unsigned int root, unsigned int depth);

static void serializenode(struct output *output, unsigned int node, unsigned int depth, unsigned int raw)
{

    struct html_document *document = output->js->document;
    struct html_node *child = &document->nodes[node];
    char *name;
    unsigned int i;

    if (child->type == HTML_NODE_TEXT)
    {

        if (raw)
            put(output, html_getstring(document, child->text), child->length);
        else
            putescaped(output, html_getstring(document, child->text), child->length, 0);

        return;

    }

    name = html_getstring(document, child->name);

    put(output, "<", 1);
    put(output, name, cstring_length(name));

    for (i = 0; i < child->attributes; i++)
    {

        struct html_attribute *attribute = &document->attributes[child->attribute + i];
        char *text = html_getstring(document, attribute->value);

        put(output, " ", 1);
        put(output, html_getstring(document, attribute->name), cstring_length(html_getstring(document, attribute->name)));
        put(output, "=\"", 2);
        putescaped(output, text, cstring_length(text), 1);
        put(output, "\"", 1);

    }

    put(output, ">", 1);

    if (isvoid(name))
        return;

    serialize(output, node, depth + 1);
    put(output, "</", 2);
    put(output, name, cstring_length(name));
    put(output, ">", 1);

}

static void serialize(struct output *output, unsigned int root, unsigned int depth)
{

    struct html_document *document = output->js->document;
    unsigned int raw = document->nodes[root].tag == HTML_TAG_SCRIPT || document->nodes[root].tag == HTML_TAG_STYLE;
    unsigned int node;

    if (depth > HTML_DEPTH)
        return;

    for (node = document->nodes[root].first; node; node = document->nodes[node].next)
    {

        if (!html_isgenerated(document, node))
            serializenode(output, node, depth, raw);

    }

}

static struct js_value innerhtml(struct js_engine *js, unsigned int node, unsigned int outer)
{

    struct output output;
    unsigned int start = js->stringcount;

    /* nothing else adds strings while the markup is written, so it goes straight after the last one */
    output.js = js;
    output.data = js->strings + start;
    output.count = 0;
    output.size = JS_STRINGSIZE - start;
    output.full = 0;

    if (outer)
        serializenode(&output, node, 0, 0);
    else
        serialize(&output, node, 0);

    if (output.full)
    {

        throwerror(js, NATIVE_TYPEERROR, "Out of string memory");

        return value(JS_STRING, internstring(js, ""));

    }

    js->strings[start + output.count] = '\0';
    js->stringcount += output.count + 1;

    return value(JS_STRING, start);

}

static unsigned int nativefor(struct js_engine *js, unsigned int id)
{

    return js->natives[id];

}

static char *attributename(char *name)
{

    if (cstring_match(name, "className"))
        return "class";

    if (cstring_match(name, "id") || cstring_match(name, "href") || cstring_match(name, "src") || cstring_match(name, "title") || cstring_match(name, "value") || cstring_match(name, "name") || cstring_match(name, "type") || cstring_match(name, "alt"))
        return name;

    return 0;

}

static unsigned int mediamatches(struct js_engine *js, char *query)
{

    unsigned int length = cstring_length(query);
    unsigned int i;

    for (i = 0; i + 4 <= length; i++)
    {

        if (buffer_match(query + i, "dark", 4))
            return js->dark;

        if (i + 5 <= length && buffer_match(query + i, "light", 5))
            return !js->dark;

    }

    return 0;

}

static unsigned int isselectorend(char c)
{

    return c == '#' || c == '.' || c == '[' || c == ':';

}

static unsigned int equalspan(char *text, char *span, unsigned int length)
{

    return cstring_length(text) == length && buffer_match(text, span, length);

}

static unsigned int hasword(char *list, char *word, unsigned int length)
{

    unsigned int i = 0;

    while (list && list[i])
    {

        unsigned int start;

        while (list[i] && isspace(list[i]))
            i++;

        start = i;

        while (list[i] && !isspace(list[i]))
            i++;

        if (i - start == length && length && buffer_match(list + start, word, length))
            return 1;

    }

    return 0;

}

static unsigned int matchattribute(struct js_engine *js, unsigned int node, char *text, unsigned int length)
{

    unsigned int equal = buffer_findbyte(text, length, '=');
    unsigned int nameend = equal;
    char op = 0;
    char name[SELECTORSIZE];
    char *attribute;
    unsigned int size;

    /* ~= is a word in the list, |= the value or its prefix with a dash, ^= $= and *= start, end and contain */
    if (equal && equal < length && buffer_findbyte("~|^$*", 5, text[equal - 1]) < 5)
    {

        op = text[equal - 1];
        nameend--;

    }

    while (nameend && isspace(text[nameend - 1]))
        nameend--;

    if (nameend >= SELECTORSIZE)
        return 0;

    buffer_copy(name, text, nameend);

    name[nameend] = '\0';
    attribute = html_getattribute(js->document, node, name);

    if (!attribute || equal >= length)
        return attribute != 0;

    text += equal + 1;
    length -= equal + 1;

    while (length && isspace(text[0]))
    {

        text++;
        length--;

    }

    while (length && isspace(text[length - 1]))
        length--;

    /* a case flag after the value is let go, matching stays exact */
    if (length > 2 && (text[length - 1] == 'i' || text[length - 1] == 's') && isspace(text[length - 2]))
    {

        length -= 2;

        while (length && isspace(text[length - 1]))
            length--;

    }

    if (length >= 2 && (text[0] == '"' || text[0] == '\''))
    {

        text++;
        length -= 2;

    }

    size = cstring_length(attribute);

    switch (op)
    {

    case '~':
        return hasword(attribute, text, length);

    case '|':
        return equalspan(attribute, text, length) || (size > length && buffer_match(attribute, text, length) && attribute[length] == '-');

    case '^':
        return length && size >= length && buffer_match(attribute, text, length);

    case '$':
        return length && size >= length && buffer_match(attribute + size - length, text, length);

    case '*':
        {

            unsigned int k;

            for (k = 0; length && k + length <= size; k++)
            {

                if (buffer_match(attribute + k, text, length))
                    return 1;

            }

            return 0;

        }

    }

    return equalspan(attribute, text, length);

}

static unsigned int matchspan(struct js_engine *js, unsigned int scope, unsigned int node, char *text, unsigned int length);

static unsigned int skipnested(char *text, unsigned int i, unsigned int length)
{

    unsigned int depth = 0;
    char quote = 0;

    /* from an opening bracket or parenthesis to just after the one closing it, quotes inside are skipped whole */
    for (; i < length; i++)
    {

        char c = text[i];

        if (quote)
            quote = (c == quote) ? 0 : quote;
        else if (c == '"' || c == '\'')
            quote = c;
        else if (c == '(' || c == '[')
            depth++;
        else if ((c == ')' || c == ']') && depth && !--depth)
            return i + 1;

    }

    return length;

}

static unsigned int elementsibling(struct js_engine *js, unsigned int node, unsigned int previous)
{

    struct html_document *document = js->document;

    do
        node = (previous) ? document->nodes[node].prev : document->nodes[node].next;
    while (node && (document->nodes[node].type != HTML_NODE_ELEMENT || html_isgenerated(document, node)));

    return node;

}

static unsigned int siblingindex(struct js_engine *js, unsigned int node, unsigned int last, unsigned int oftype)
{

    struct html_document *document = js->document;
    unsigned int index = 1;
    unsigned int sibling;

    for (sibling = elementsibling(js, node, !last); sibling; sibling = elementsibling(js, sibling, !last))
    {

        if (!oftype || cstring_match(html_getstring(document, document->nodes[sibling].name), html_getstring(document, document->nodes[node].name)))
            index++;

    }

    return index;

}

static unsigned int matchnth(char *text, unsigned int length, unsigned int index)
{

    char span[SELECTORSIZE];
    int a = 0;
    int b = 0;
    unsigned int n;

    while (length && isspace(text[length - 1]))
        length--;

    while (length && isspace(text[0]))
    {

        text++;
        length--;

    }

    if (!length || length >= SELECTORSIZE)
        return 0;

    buffer_copy(span, text, length);

    span[length] = '\0';

    /* an+b, with odd and even as 2n+1 and 2n, and a lone n or -n as a of one */
    if (cstring_match(span, "odd") || cstring_match(span, "even"))
    {

        a = 2;
        b = (span[0] == 'o') ? 1 : 0;

    }

    else
    {

        n = buffer_findbyte(span, length, 'n');

        if (n < length)
        {

            a = (n == 0 || (n == 1 && span[0] == '+')) ? 1 : (n == 1 && span[0] == '-') ? -1 : parseinteger(span);
            b = (n + 1 < length) ? parseinteger(span + n + 1) : 0;

        }

        else
        {

            b = parseinteger(span);

        }

    }

    if (!a)
        return (int)index == b;

    return ((int)index - b) / a >= 0 && ((int)index - b) % a == 0;

}

static unsigned int matchpseudo(struct js_engine *js, unsigned int scope, unsigned int node, char *name, unsigned int length, char *argument, unsigned int count)
{

    struct html_document *document = js->document;
    unsigned int tag = document->nodes[node].tag;
    char *tagname = html_getstring(document, document->nodes[node].name);

    if (equalspan("not", name, length))
        return !matchspan(js, scope, node, argument, count);

    if (equalspan("is", name, length) || equalspan("where", name, length) || equalspan("matches", name, length))
        return matchspan(js, scope, node, argument, count);

    if (equalspan("scope", name, length))
        return node == scope;

    if (equalspan("root", name, length))
        return node == document->html;

    if (equalspan("first-child", name, length))
        return !elementsibling(js, node, 1);

    if (equalspan("last-child", name, length))
        return !elementsibling(js, node, 0);

    if (equalspan("only-child", name, length))
        return !elementsibling(js, node, 1) && !elementsibling(js, node, 0);

    if (equalspan("first-of-type", name, length))
        return siblingindex(js, node, 0, 1) == 1;

    if (equalspan("last-of-type", name, length))
        return siblingindex(js, node, 1, 1) == 1;

    if (equalspan("only-of-type", name, length))
        return siblingindex(js, node, 0, 1) == 1 && siblingindex(js, node, 1, 1) == 1;

    if (equalspan("nth-child", name, length))
        return matchnth(argument, count, siblingindex(js, node, 0, 0));

    if (equalspan("nth-last-child", name, length))
        return matchnth(argument, count, siblingindex(js, node, 1, 0));

    if (equalspan("nth-of-type", name, length))
        return matchnth(argument, count, siblingindex(js, node, 0, 1));

    if (equalspan("nth-last-of-type", name, length))
        return matchnth(argument, count, siblingindex(js, node, 1, 1));

    if (equalspan("empty", name, length))
    {

        unsigned int child;

        for (child = document->nodes[node].first; child; child = document->nodes[child].next)
        {

            if (!html_isgenerated(document, child))
                return 0;

        }

        return 1;

    }

    if (equalspan("checked", name, length))
        return (tag == HTML_TAG_OPTION) ? html_getattribute(document, node, "selected") != 0 : html_getattribute(document, node, "checked") != 0;

    if (equalspan("disabled", name, length) || equalspan("enabled", name, length))
    {

        unsigned int field = tag == HTML_TAG_INPUT || tag == HTML_TAG_SELECT || tag == HTML_TAG_TEXTAREA || tag == HTML_TAG_BUTTON || tag == HTML_TAG_OPTION || cstring_match(tagname, "fieldset");

        return field && (html_getattribute(document, node, "disabled") != 0) == (name[0] == 'd');

    }

    if (equalspan("link", name, length) || equalspan("any-link", name, length))
        return (tag == HTML_TAG_A || cstring_match(tagname, "area")) && html_getattribute(document, node, "href");

    /* custom elements count as defined, nothing is hovered, focused, open as a popover or targeted */
    if (equalspan("defined", name, length))
        return 1;

    return 0;

}

static unsigned int matchcompound(struct js_engine *js, unsigned int scope, unsigned int node, char *text, unsigned int length)
{

    struct html_document *document = js->document;
    unsigned int i = 0;

    if (!node || document->nodes[node].type != HTML_NODE_ELEMENT)
        return 0;

    while (i < length && !isselectorend(text[i]))
        i++;

    if (i && !(i == 1 && text[0] == '*') && !equalspan(html_getstring(document, document->nodes[node].name), text, i))
        return 0;

    while (i < length)
    {

        char kind = text[i++];
        unsigned int start = i;

        if (kind == '[')
        {

            i = skipnested(text, start - 1, length);

            if (!matchattribute(js, node, text + start, i - start - 1))
                return 0;

            continue;

        }

        if (kind == ':')
        {

            unsigned int end;

            /* pseudo-elements are never elements of the document */
            if (i < length && text[i] == ':')
                return 0;

            while (i < length && !isselectorend(text[i]) && text[i] != '(')
                i++;

            end = i;

            if (i < length && text[i] == '(')
                i = skipnested(text, i, length);

            if (!matchpseudo(js, scope, node, text + start, end - start, text + end + 1, (i > end + 1) ? i - end - 2 : 0))
                return 0;

            continue;

        }

        while (i < length && !isselectorend(text[i]))
            i++;

        if (kind == '#' && !equalspan(html_getattribute(document, node, "id") ? html_getattribute(document, node, "id") : "", text + start, i - start))
            return 0;

        if (kind == '.' && !hasword(html_getattribute(document, node, "class"), text + start, i - start))
            return 0;

    }

    return 1;

}

static unsigned int matchselector(struct js_engine *js, unsigned int scope, unsigned int node, char *text, unsigned int length)
{

    struct html_document *document = js->document;
    unsigned int prefix = 0;
    unsigned int start = 0;
    unsigned int end = 0;
    unsigned int i = 0;
    char combinator = ' ';
    char seen = 0;

    /* the last compound is matched first, then what is before it through its combinator */
    while (i < length)
    {

        while (i < length && isspace(text[i]))
            i++;

        if (i >= length)
            break;

        if (text[i] == '>' || text[i] == '+' || text[i] == '~')
        {

            seen = text[i++];

            continue;

        }

        if (end)
        {

            prefix = end;
            combinator = (seen) ? seen : ' ';

        }

        seen = 0;
        start = i;

        while (i < length && !isspace(text[i]) && text[i] != '>' && text[i] != '+' && text[i] != '~')
            i = (text[i] == '(' || text[i] == '[') ? skipnested(text, i, length) : i + 1;

        end = i;

    }

    if (start == end || !matchcompound(js, scope, node, text + start, end - start))
        return 0;

    if (!prefix)
        return 1;

    switch (combinator)
    {

    case '>':
        return matchselector(js, scope, document->nodes[node].parent, text, prefix);

    case '+':
        return matchselector(js, scope, elementsibling(js, node, 1), text, prefix);

    case '~':
        for (node = elementsibling(js, node, 1); node; node = elementsibling(js, node, 1))
        {

            if (matchselector(js, scope, node, text, prefix))
                return 1;

        }

        return 0;

    }

    for (node = document->nodes[node].parent; node; node = document->nodes[node].parent)
    {

        if (matchselector(js, scope, node, text, prefix))
            return 1;

    }

    return 0;

}

static unsigned int matchspan(struct js_engine *js, unsigned int scope, unsigned int node, char *text, unsigned int length)
{

    unsigned int start = 0;

    while (start < length)
    {

        unsigned int end = start;

        while (end < length && text[end] != ',')
            end = (text[end] == '(' || text[end] == '[') ? skipnested(text, end, length) : end + 1;

        if (end > start && matchselector(js, scope, node, text + start, end - start))
            return 1;

        start = end + 1;

    }

    return 0;

}

static unsigned int matchlist(struct js_engine *js, unsigned int scope, unsigned int node, char *text)
{

    return matchspan(js, scope, node, text, cstring_length(text));

}

static struct js_value newarray(struct js_engine *js)
{

    unsigned int object = newobject(js, KIND_ARRAY, 0, 0);

    if (!object)
        throwerror(js, NATIVE_TYPEERROR, "Out of objects");

    return (object) ? value(JS_OBJECT, object) : undefined();

}

static void pusharray(struct js_engine *js, struct js_value *array, struct js_value *item)
{

    /* a full pool would drop the item, after searching the whole array for it */
    if (js->propertycount >= JS_PROPERTIES)
        throwerror(js, NATIVE_TYPEERROR, "Out of properties");
    else if (array->type == JS_OBJECT)
        putproperty(js, array->number, numberstring(js, js->objects[array->number].data++), item);

}

static struct js_value query(struct js_engine *js, unsigned int root, char *selector, unsigned int all)
{

    struct js_value result = (all) ? newarray(js) : value(JS_NULL, 0);
    unsigned int node;

    for (node = html_next(js->document, root, root); node; node = html_next(js->document, node, root))
    {

        if (!html_isgenerated(js->document, node) && matchlist(js, (root) ? root : js->document->html, node, selector))
        {

            struct js_value element = elementvalue(js, node);

            if (!all)
                return element;

            pusharray(js, &result, &element);

        }

    }

    return result;

}

static struct js_value textvalue(struct js_engine *js, unsigned int root)
{

    struct html_document *document = js->document;
    unsigned int start = js->stringcount;
    unsigned int count = 0;
    unsigned int node;

    /* nothing adds strings while the text is gathered, so it is written straight after the last one, with no size limit */
    for (node = html_next(document, root, root); node; node = html_next(document, node, root))
    {

        struct html_node *text = &document->nodes[node];

        if (text->type != HTML_NODE_TEXT || html_isgenerated(document, node))
            continue;

        if (start + count + text->length + 1 > JS_STRINGSIZE)
        {

            throwerror(js, NATIVE_TYPEERROR, "Out of string memory");

            return value(JS_STRING, internstring(js, ""));

        }

        buffer_copy(js->strings + start + count, html_getstring(document, text->text), text->length);

        count += text->length;

    }

    js->strings[start + count] = '\0';
    js->stringcount += count + 1;

    return value(JS_STRING, start);

}

static unsigned int collecttext(struct js_engine *js, unsigned int root, char *out, unsigned int size)
{

    struct html_document *document = js->document;
    unsigned int count = 0;
    unsigned int node;

    for (node = html_next(document, root, root); node; node = html_next(document, node, root))
    {

        struct html_node *text = &document->nodes[node];

        if (text->type == HTML_NODE_TEXT && !html_isgenerated(document, node) && count + text->length < size)
        {

            buffer_copy(out + count, html_getstring(document, text->text), text->length);

            count += text->length;

        }

    }

    out[count] = '\0';

    return count;

}

static unsigned int stylename(char *name, char *out)
{

    unsigned int count = 0;
    unsigned int i;

    if (cstring_match(name, "cssFloat"))
        name = "float";

    for (i = 0; name[i] && count + 2 < SELECTORSIZE; i++)
    {

        if (name[i] >= 'A' && name[i] <= 'Z')
        {

            out[count++] = '-';
            out[count++] = name[i] + 32;

        }

        else
        {

            out[count++] = name[i];

        }

    }

    out[count] = '\0';

    return count;

}

static struct declaration findstyle(char *style, char *name, unsigned int length)
{

    struct declaration found;
    unsigned int i = 0;

    found.start = 0;
    found.length = 0;

    while (style && style[i])
    {

        unsigned int start;
        unsigned int end;

        while (style[i] && (isspace(style[i]) || style[i] == ';'))
            i++;

        start = i;

        while (style[i] && style[i] != ';')
            i++;

        end = start + buffer_findbyte(style + start, i - start, ':');

        while (end > start && isspace(style[end - 1]))
            end--;

        if (end - start == length && buffer_match(style + start, name, length))
        {

            found.start = start;
            found.length = i - start;

            break;

        }

    }

    return found;

}

static void setstyle(struct js_engine *js, unsigned int node, char *property, char *newvalue)
{

    char *style = html_getattribute(js->document, node, "style");
    char name[SELECTORSIZE];
    char out[STYLESIZE];
    unsigned int length = stylename(property, name);
    unsigned int count = 0;
    unsigned int i = 0;

    while (style && style[i])
    {

        unsigned int start;
        unsigned int end;

        while (style[i] && (isspace(style[i]) || style[i] == ';'))
            i++;

        start = i;

        while (style[i] && style[i] != ';')
            i++;

        end = start + buffer_findbyte(style + start, i - start, ':');

        while (end > start && isspace(style[end - 1]))
            end--;

        if (i > start && !(end - start == length && buffer_match(style + start, name, length)) && count + i - start + 2 < STYLESIZE)
        {

            buffer_copy(out + count, style + start, i - start);

            count += i - start;
            out[count++] = ';';

        }

    }

    if (newvalue[0])
        count += cstring_write_fmt(out, STYLESIZE - 1, count, "%s:%s;", name, newvalue);

    out[count] = '\0';

    html_setattribute(js->document, node, "style", out);

    js->changed = 1;

}

static struct js_value getstyle(struct js_engine *js, unsigned int node, char *property)
{

    char *style = html_getattribute(js->document, node, "style");
    char name[SELECTORSIZE];
    struct declaration found = findstyle(style, name, stylename(property, name));
    unsigned int colon;

    if (!found.length)
        return value(JS_STRING, internstring(js, ""));

    colon = buffer_findbyte(style + found.start, found.length, ':') + 1;

    while (colon < found.length && isspace(style[found.start + colon]))
        colon++;

    return value(JS_STRING, addstring(js, style + found.start + colon, found.length - colon));

}

static void setclass(struct js_engine *js, unsigned int node, char *word, unsigned int add)
{

    char *list = html_getattribute(js->document, node, "class");
    char out[STYLESIZE];
    unsigned int length = cstring_length(word);
    unsigned int count = 0;
    unsigned int i = 0;

    if (!length || hasword(list, word, length) == add)
        return;

    while (list && list[i])
    {

        unsigned int start;

        while (list[i] && isspace(list[i]))
            i++;

        start = i;

        while (list[i] && !isspace(list[i]))
            i++;

        if (i > start && !(i - start == length && buffer_match(list + start, word, length)) && count + i - start + 2 < STYLESIZE)
        {

            if (count)
                out[count++] = ' ';

            buffer_copy(out + count, list + start, i - start);

            count += i - start;

        }

    }

    if (add && count + length + 2 < STYLESIZE)
    {

        if (count)
            out[count++] = ' ';

        buffer_copy(out + count, word, length);

        count += length;

    }

    out[count] = '\0';

    html_setattribute(js->document, node, "class", out);

    js->changed = 1;

}

static char *regexflags(struct js_engine *js, struct js_value *regex)
{

    char *pattern = getstring(js, js->objects[regex->number].data);

    return pattern + cstring_length(pattern) + 1;

}

static unsigned int isregex(struct js_engine *js, struct js_value *candidate)
{

    return candidate->type == JS_OBJECT && js->objects[candidate->number].kind == KIND_REGEX;

}

static unsigned int isglobal(struct js_engine *js, struct js_value *regex)
{

    char *flags = regexflags(js, regex);

    return buffer_findbyte(flags, cstring_length(flags), 'g') < cstring_length(flags);

}

static void addnative(struct js_engine *js, unsigned int object, char *name, unsigned int native)
{

    struct js_value method = value(JS_OBJECT, js->natives[native]);

    putproperty(js, object, internstring(js, name), &method);

}

static struct js_value namedcollection(struct js_engine *js, unsigned int root, char *selector)
{

    struct js_value list = newarray(js);
    unsigned int node;

    /* like an html collection, members are also reachable by id or name */
    for (node = html_next(js->document, root, root); node; node = html_next(js->document, node, root))
    {

        struct js_value element;
        char *id;
        char *named;

        if (html_isgenerated(js->document, node) || !matchlist(js, js->document->html, node, selector))
            continue;

        element = elementvalue(js, node);
        id = html_getattribute(js->document, node, "id");
        named = html_getattribute(js->document, node, "name");

        pusharray(js, &list, &element);

        if (id && !findproperty(js, list.number, internstring(js, id)))
            putproperty(js, list.number, internstring(js, id), &element);

        if (named && !findproperty(js, list.number, internstring(js, named)))
            putproperty(js, list.number, internstring(js, named), &element);

    }

    addnative(js, list.number, "namedItem", NATIVE_NAMEDITEM);

    return list;

}

static struct js_value selectvalue(struct js_engine *js, unsigned int node)
{

    struct html_document *document = js->document;
    unsigned int option = 0;
    unsigned int current;

    /* a select gives the value of its selected option, or of the first one; an option without a value gives its text */
    for (current = (document->nodes[node].tag == HTML_TAG_OPTION) ? node : html_next(document, node, node); current; current = html_next(document, current, node))
    {

        if (document->nodes[current].tag != HTML_TAG_OPTION)
            continue;

        if (!option || html_getattribute(document, current, "selected"))
            option = current;

        if (current == node)
            break;

    }

    if (!option)
        return value(JS_STRING, internstring(js, ""));

    if (html_getattribute(document, option, "value"))
        return stringvalue(js, html_getattribute(document, option, "value"));

    return value(JS_STRING, addstring(js, js->text, collecttext(js, option, js->text, TEXTSIZE)));

}

static struct js_value findmethod(struct js_engine *js, struct method *methods, unsigned int count, char *name)
{

    unsigned int i;

    for (i = 0; i < count; i++)
    {

        if (cstring_match(methods[i].name, name))
            return value(JS_OBJECT, nativefor(js, methods[i].native));

    }

    return undefined();

}

static struct js_value cachedobject(struct js_engine *js, struct js_value *target, unsigned int name, unsigned int kind, unsigned int data)
{

    struct js_property *property = findproperty(js, target->number, name);
    struct js_value created;

    if (property)
        return property->value;

    created = value(JS_OBJECT, newobject(js, kind, 0, data));

    if (!created.number)
        return undefined();

    putproperty(js, target->number, name, &created);

    return created;

}

static unsigned int attributenumber(struct js_engine *js, unsigned int node, char *name, unsigned int fallback)
{

    char *text = html_getattribute(js->document, node, name);

    return (text && cstring_isdigit(text[0])) ? cstring_read_value(text, cstring_length(text), 10) : fallback;

}

static void dropcanvas(struct js_engine *js, unsigned int node)
{

    unsigned int kept = 0;
    unsigned int i;

    /* a cleared canvas forgets what was drawn on it, which keeps an animation from filling the list */
    for (i = 0; i < js->canvasopcount; i++)
    {

        if (js->canvasops[i].node != node)
            js->canvasops[kept++] = js->canvasops[i];

    }

    js->canvasopcount = kept;

}

static unsigned int isfragment(struct js_engine *js, unsigned int node)
{

    return js->document->nodes[node].type == HTML_NODE_ELEMENT && cstring_match(html_getstring(js->document, js->document->nodes[node].name), "#document-fragment");

}

static unsigned int isconnected(struct js_engine *js, unsigned int node)
{

    while (node && node != js->document->html)
        node = js->document->nodes[node].parent;

    return node && node == js->document->html;

}

static unsigned int isjavascript(struct js_engine *js, unsigned int node)
{

    char *type = html_getattribute(js->document, node, "type");
    unsigned int length = (type) ? cstring_length(type) : 0;

    return !length || findword(type, length, "javascript") || findword(type, length, "ecmascript");

}

static unsigned int iswriter(struct js_engine *js, unsigned int script)
{

    unsigned int i;

    /* the parser ran the scripts that were in the page and those document.write put there */
    if (script < js->parsed)
        return 1;

    for (i = 0; i < js->writtencount; i++)
    {

        if (js->written[i] == script)
            return 1;

    }

    return 0;

}

static void runinserted(struct js_engine *js)
{

    unsigned int i;

    /* an inline script made by a script runs as soon as it is in the document, one with src is loaded by the browser later */
    for (i = 0; i < js->scriptcount; i++)
    {

        unsigned int node = js->scripts[i];
        unsigned int outer = js->script;
        struct html_node *text;

        if (!node || html_getattribute(js->document, node, "src") || !js->document->nodes[node].first || !isconnected(js, node) || !isjavascript(js, node))
            continue;

        js->scripts[i] = 0;
        js->script = node;
        text = &js->document->nodes[js->document->nodes[node].first];

        runsource(js, html_getstring(js->document, text->text), text->length);

        js->script = outer;

    }

}

static void insertnode(struct js_engine *js, unsigned int parent, unsigned int child, unsigned int before)
{

    /* a fragment goes in as its children and is left empty */
    if (child && isfragment(js, child))
    {

        while (js->document->nodes[child].first)
            html_insert(js->document, parent, js->document->nodes[child].first, before);

    }

    else
    {

        html_insert(js->document, parent, child, before);

    }

    runinserted(js);

}

static struct js_value templatecontent(struct js_engine *js, struct js_value *template)
{

    struct js_property *cached = findproperty(js, template->number, internstring(js, "@@content"));
    unsigned int fragment;
    unsigned int child;
    struct js_value content;

    /* the content is a fragment holding copies of the template's children, made once and kept */
    if (cached)
        return cached->value;

    fragment = html_createelement(js->document, "#document-fragment");

    for (child = js->document->nodes[js->objects[template->number].data].first; fragment && child; child = js->document->nodes[child].next)
        html_insert(js->document, fragment, html_clone(js->document, child, 1), 0);

    content = elementvalue(js, fragment);

    putproperty(js, template->number, internstring(js, "@@content"), &content);

    return content;

}

static struct js_rect measure(struct js_engine *js, unsigned int node)
{

    struct js_rect empty;

    /* before the page is laid out, or for a node that was not, everything is at zero */
    if (js->measure && node)
        return js->measure(node);

    empty.x = 0;
    empty.y = 0;
    empty.w = 0;
    empty.h = 0;

    return empty;

}

static unsigned int islocationfield(char *text)
{

    unsigned int i;

    for (i = 1; i < LOCATIONFIELDS; i++)
    {

        if (cstring_match(text, locationfields[i]))
            return 1;

    }

    return 0;

}

static struct js_value linkpart(struct js_engine *js, unsigned int node, unsigned int name)
{

    struct js_property *location = findproperty(js, js->global, internstring(js, "location"));
    struct js_value base = (location && location->value.type == JS_OBJECT) ? getproperty(js, &location->value, internstring(js, "href")) : undefined();
    struct js_value address = stringvalue(js, html_getattribute(js->document, node, "href"));
    struct js_value url = newurl(js, &address, &base);

    return (url.type == JS_OBJECT) ? getproperty(js, &url, name) : value(JS_STRING, internstring(js, ""));

}

static unsigned int findattribute(struct js_engine *js, unsigned int node, char *name)
{

    struct html_node *element = &js->document->nodes[node];
    unsigned int i;

    for (i = 0; i < element->attributes; i++)
    {

        if (cstring_match(html_getstring(js->document, js->document->attributes[element->attribute + i].name), name))
            break;

    }

    return i;

}

static struct js_value attributevalue(struct js_engine *js, unsigned int index)
{

    struct html_attribute *attribute = &js->document->attributes[index];
    struct js_value created = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    struct js_value name;
    struct js_value text;

    if (!created.number)
        return undefined();

    name = stringvalue(js, html_getstring(js->document, attribute->name));
    text = stringvalue(js, html_getstring(js->document, attribute->value));

    putproperty(js, created.number, internstring(js, "name"), &name);
    putproperty(js, created.number, internstring(js, "value"), &text);

    return created;

}

static struct js_value createdelement(struct js_engine *js, char *name)
{

    unsigned int node = html_createelement(js->document, name);

    /* a script made here runs once it is in the document, unlike one written with innerHTML */
    if (node && js->document->nodes[node].tag == HTML_TAG_SCRIPT)
    {

        if (js->scriptcount < JS_SCRIPTS)
            js->scripts[js->scriptcount++] = node;
        else
            js->errors++;

    }

    return elementvalue(js, node);

}

static struct js_value prototypeproperty(struct js_engine *js, unsigned int native, unsigned int name)
{

    struct js_property *prototype = findproperty(js, js->natives[native], internstring(js, "prototype"));

    /* what scripts add to String.prototype and the like is found from the plain values too */
    return (prototype && prototype->value.type == JS_OBJECT) ? getproperty(js, &prototype->value, name) : undefined();

}

static struct js_property *elementprototype(struct js_engine *js, unsigned int node)
{

    char *name = html_getstring(js->document, js->document->nodes[node].name);
    unsigned int i;

    for (i = 0; i < ELEMENTTYPES; i++)
    {

        if (cstring_match(elementtypes[i][1], name))
        {

            struct js_property *constructor = findproperty(js, js->global, internstring(js, elementtypes[i][0]));

            if (constructor && constructor->value.type == JS_OBJECT)
                return findproperty(js, constructor->value.number, internstring(js, "prototype"));

        }

    }

    return findproperty(js, js->natives[NATIVE_ELEMENT], internstring(js, "prototype"));

}

static struct js_property *builtinprototype(struct js_engine *js, unsigned int object)
{

    unsigned int kind = js->objects[object].kind;
    unsigned int native = (kind == KIND_DOCUMENT) ? NATIVE_DOCUMENTTYPE : (kind == KIND_MAP) ? NATIVE_NEWMAP : (kind == KIND_SET) ? NATIVE_NEWSET : 0;

    if (kind == KIND_ELEMENT)
        return elementprototype(js, js->objects[object].data);

    return (native) ? findproperty(js, js->natives[native], internstring(js, "prototype")) : 0;

}

static struct js_property *findchained(struct js_engine *js, unsigned int start, unsigned int name)
{

    struct js_object *object;

    /* an array, map or set made by a class extending Array, Map or Set has the class's prototype as parent */
    for (object = &js->objects[start]; object; object = ((object->kind == KIND_PLAIN || object->kind == KIND_PROMISE || object->kind == KIND_ARRAY || object->kind == KIND_MAP || object->kind == KIND_SET) && object->parent) ? &js->objects[object->parent] : 0)
    {

        unsigned int index;

        for (index = object->property; index; index = js->properties[index].next)
        {

            if (js->properties[index].name == name)
                return &js->properties[index];

        }

    }

    return 0;

}

static struct js_value getproperty(struct js_engine *js, struct js_value *target, unsigned int name)
{

    char *text = getstring(js, name);
    struct js_object *object;
    struct js_property *property;
    struct js_value method;

    if (target->type == JS_STRING)
    {

        if (cstring_match(text, "length"))
            return value(JS_NUMBER, cstring_length(getstring(js, target->number)));

        if (cstring_isdigit(text[0]))
        {

            unsigned int index = parseinteger(text);

            return (index < cstring_length(getstring(js, target->number))) ? value(JS_STRING, addstring(js, getstring(js, target->number) + index, 1)) : undefined();

        }

        method = findmethod(js, stringmethods, STRINGMETHODS, text);

        return (method.type == JS_OBJECT) ? method : prototypeproperty(js, NATIVE_STRING, name);

    }

    if (target->type == JS_NUMBER || target->type == JS_BOOLEAN)
    {

        if (cstring_match(text, "toFixed"))
            return value(JS_OBJECT, nativefor(js, NATIVE_TOFIXED));

        if (cstring_match(text, "toPrecision"))
            return value(JS_OBJECT, nativefor(js, NATIVE_TOPRECISION));

        if (cstring_match(text, "toLocaleString"))
            return value(JS_OBJECT, nativefor(js, NATIVE_TOLOCALESTRING));

        if (cstring_match(text, "valueOf"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SELF));

        if (cstring_match(text, "toString"))
            return value(JS_OBJECT, nativefor(js, NATIVE_TOSTRING));

        return prototypeproperty(js, (target->type == JS_NUMBER) ? NATIVE_NUMBER : NATIVE_BOOLEAN, name);

    }

    if (target->type != JS_OBJECT)
    {

        throwerror(js, NATIVE_TYPEERROR, "Cannot read properties of undefined or null");

        return undefined();

    }

    object = &js->objects[target->number];

    switch (object->kind)
    {

    case KIND_ARRAY:
        if (cstring_match(text, "length"))
            return value(JS_NUMBER, object->data);

        if (!cstring_isdigit(text[0]) && findmethod(js, arraymethods, ARRAYMETHODS, text).type == JS_OBJECT)
            return findmethod(js, arraymethods, ARRAYMETHODS, text);

        break;

    case KIND_ELEMENT:
        if (cstring_match(text, "nodeType"))
            return value(JS_NUMBER, (js->document->nodes[object->data].type == HTML_NODE_TEXT) ? 3 : 1);

        if (cstring_match(text, "parentNode") || cstring_match(text, "parentElement"))
            return elementvalue(js, js->document->nodes[object->data].parent);

        if (cstring_match(text, "ownerDocument"))
            return value(JS_OBJECT, js->documentobject);

        if (cstring_match(text, "isConnected"))
            return value(JS_BOOLEAN, topnode(js, object->data) == js->document->html);

        if (cstring_match(text, "getRootNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ROOTNODE));

        if (cstring_match(text, "hasChildNodes"))
            return value(JS_OBJECT, nativefor(js, NATIVE_HASCHILDREN));

        if (cstring_match(text, "nextSibling") || cstring_match(text, "previousSibling"))
            return nodevalue(js, (text[0] == 'n') ? js->document->nodes[object->data].next : js->document->nodes[object->data].prev);

        if (cstring_match(text, "remove"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVE));

        if (js->document->nodes[object->data].type == HTML_NODE_TEXT)
        {

            struct html_node *node = &js->document->nodes[object->data];

            if (cstring_match(text, "textContent") || cstring_match(text, "nodeValue") || cstring_match(text, "data"))
                return value(JS_STRING, addstring(js, html_getstring(js->document, node->text), node->length));

            break;

        }

        if (cstring_match(text, "setAttribute"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SETATTRIBUTE));

        if (cstring_match(text, "getAttribute"))
            return value(JS_OBJECT, nativefor(js, NATIVE_GETATTRIBUTE));

        if (cstring_match(text, "removeAttribute"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEATTRIBUTE));

        if (cstring_match(text, "hasAttribute"))
            return value(JS_OBJECT, nativefor(js, NATIVE_HASATTRIBUTE));

        if (cstring_match(text, "addEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ADDEVENTLISTENER));

        if (cstring_match(text, "removeEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEEVENTLISTENER));

        if (cstring_match(text, "tagName") || cstring_match(text, "nodeName"))
        {

            struct js_value name = stringvalue(js, html_getstring(js->document, js->document->nodes[object->data].name));
            char *upper = getstring(js, name.number);
            unsigned int i;

            for (i = 0; upper[i]; i++)
                upper[i] = (upper[i] >= 'a' && upper[i] <= 'z') ? upper[i] - 32 : upper[i];

            return value(JS_STRING, internstring(js, upper));

        }

        if (cstring_match(text, "appendChild") || cstring_match(text, "append"))
            return value(JS_OBJECT, nativefor(js, NATIVE_APPEND));

        if (cstring_match(text, "prepend"))
            return value(JS_OBJECT, nativefor(js, NATIVE_PREPEND));

        if (cstring_match(text, "before"))
            return value(JS_OBJECT, nativefor(js, NATIVE_BEFORE));

        if (cstring_match(text, "after"))
            return value(JS_OBJECT, nativefor(js, NATIVE_AFTER));

        if (cstring_match(text, "replaceWith"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REPLACEWITH));

        if (cstring_match(text, "cloneNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLONENODE));

        if (cstring_match(text, "getBoundingClientRect"))
            return value(JS_OBJECT, nativefor(js, NATIVE_RECT));

        if (cstring_match(text, "getClientRects"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLIENTRECTS));

        /* the root's client size is the view, which needs no layout */
        if (object->data == js->document->html && cstring_match(text, "clientWidth"))
            return value(JS_NUMBER, js->viewwidth);

        if (object->data == js->document->html && cstring_match(text, "clientHeight"))
            return value(JS_NUMBER, js->viewheight);

        /* sizes come from the last layout, where scrolling is not counted */
        if (cstring_match(text, "offsetWidth") || cstring_match(text, "clientWidth") || cstring_match(text, "scrollWidth"))
            return value(JS_NUMBER, measure(js, object->data).w);

        if (cstring_match(text, "offsetHeight") || cstring_match(text, "clientHeight") || cstring_match(text, "scrollHeight"))
            return value(JS_NUMBER, measure(js, object->data).h);

        if (cstring_match(text, "offsetLeft"))
            return value(JS_NUMBER, measure(js, object->data).x);

        if (cstring_match(text, "offsetTop"))
            return value(JS_NUMBER, measure(js, object->data).y);

        if ((cstring_match(text, "scrollTop") || cstring_match(text, "scrollLeft") || cstring_match(text, "clientTop") || cstring_match(text, "clientLeft")) && !findproperty(js, target->number, name))
            return value(JS_NUMBER, 0);

        if (cstring_match(text, "toggleAttribute"))
            return value(JS_OBJECT, nativefor(js, NATIVE_TOGGLEATTRIBUTE));

        if (cstring_match(text, "getContext"))
            return value(JS_OBJECT, nativefor(js, NATIVE_GETCONTEXT));

        if (js->document->nodes[object->data].tag == HTML_TAG_CANVAS && (cstring_match(text, "width") || cstring_match(text, "height")))
            return value(JS_NUMBER, attributenumber(js, object->data, text, (text[0] == 'w') ? 300 : 150));

        /* a picture is as large as its attribute says, or as it was laid out */
        if (js->document->nodes[object->data].tag == HTML_TAG_IMG && (cstring_match(text, "width") || cstring_match(text, "height")))
            return value(JS_NUMBER, attributenumber(js, object->data, text, (text[0] == 'w') ? measure(js, object->data).w : measure(js, object->data).h));

        /* a link tells the parts of its address, resolved against the page's */
        if (js->document->nodes[object->data].tag == HTML_TAG_A && !findproperty(js, target->number, name) && html_getattribute(js->document, object->data, "href") && islocationfield(text))
            return linkpart(js, object->data, name);

        /* a shadow root is the element itself, so what goes in it is shown in its place */
        if (cstring_match(text, "attachShadow"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SELF));

        if (cstring_match(text, "shadowRoot") && !findproperty(js, target->number, name))
            return (js->document->shadow[object->data] == HTML_SHADOW_HOST) ? value(JS_OBJECT, target->number) : value(JS_NULL, 0);

        if (cstring_match(text, "content") && js->document->nodes[object->data].type == HTML_NODE_ELEMENT && cstring_match(html_getstring(js->document, js->document->nodes[object->data].name), "template"))
            return templatecontent(js, target);

        if (cstring_match(text, "replaceChildren"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REPLACECHILDREN));

        /* a style element is its own sheet, a rule put in it is more text read when the style is parsed */
        if (cstring_match(text, "sheet") && js->document->nodes[object->data].tag == HTML_TAG_STYLE)
            return value(JS_OBJECT, target->number);

        if (cstring_match(text, "insertRule") && js->document->nodes[object->data].tag == HTML_TAG_STYLE)
            return value(JS_OBJECT, nativefor(js, NATIVE_INSERTRULE));

        if (cstring_match(text, "click"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLICK));

        if (cstring_match(text, "dispatchEvent"))
            return value(JS_OBJECT, nativefor(js, NATIVE_DISPATCHEVENT));

        /* nothing scrolls and there is no focus to move */
        if (cstring_match(text, "focus") || cstring_match(text, "blur") || cstring_match(text, "scrollIntoView"))
            return value(JS_OBJECT, nativefor(js, NATIVE_NOOP));

        if (cstring_match(text, "insertBefore"))
            return value(JS_OBJECT, nativefor(js, NATIVE_INSERTBEFORE));

        if (cstring_match(text, "removeChild"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVECHILD));

        if (cstring_match(text, "insertAdjacentHTML"))
            return value(JS_OBJECT, nativefor(js, NATIVE_INSERTADJACENTHTML));

        if (cstring_match(text, "innerHTML") || cstring_match(text, "outerHTML"))
            return innerhtml(js, object->data, text[0] == 'o');

        if (cstring_match(text, "firstChild") || cstring_match(text, "lastChild"))
            return nodevalue(js, (text[0] == 'f') ? js->document->nodes[object->data].first : js->document->nodes[object->data].last);

        if (cstring_match(text, "childNodes"))
        {

            struct js_value children = newarray(js);
            unsigned int node;

            for (node = js->document->nodes[object->data].first; node; node = js->document->nodes[node].next)
            {

                struct js_value child = nodevalue(js, node);

                if (child.type == JS_OBJECT)
                    pusharray(js, &children, &child);

            }

            return children;

        }

        if (cstring_match(text, "classList"))
            return cachedobject(js, target, name, KIND_CLASSLIST, object->data);

        if (cstring_match(text, "style"))
            return cachedobject(js, target, name, KIND_STYLE, object->data);

        if ((cstring_match(text, "submit") || cstring_match(text, "requestSubmit")) && cstring_match(html_getstring(js->document, js->document->nodes[object->data].name), "form"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SUBMIT));

        if (cstring_match(text, "elements") && cstring_match(html_getstring(js->document, js->document->nodes[object->data].name), "form"))
            return namedcollection(js, object->data, "button, fieldset, input, object, output, select, textarea");

        if (cstring_match(text, "dataset"))
            return cachedobject(js, target, name, KIND_DATASET, object->data);

        if (cstring_match(text, "attributes"))
            return cachedobject(js, target, name, KIND_ATTRIBUTES, object->data);

        if (cstring_match(text, "querySelector"))
            return value(JS_OBJECT, nativefor(js, NATIVE_QUERYSELECTOR));

        if (cstring_match(text, "querySelectorAll"))
            return value(JS_OBJECT, nativefor(js, NATIVE_QUERYSELECTORALL));

        if (cstring_match(text, "getElementsByClassName"))
            return value(JS_OBJECT, nativefor(js, NATIVE_BYCLASS));

        if (cstring_match(text, "getElementsByTagName"))
            return value(JS_OBJECT, nativefor(js, NATIVE_BYTAG));

        if (cstring_match(text, "closest"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLOSEST));

        if (cstring_match(text, "matches"))
            return value(JS_OBJECT, nativefor(js, NATIVE_MATCHES));

        if (cstring_match(text, "contains"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CONTAINS));

        if (cstring_match(text, "firstElementChild") || cstring_match(text, "nextElementSibling") || cstring_match(text, "previousElementSibling"))
        {

            unsigned int node = (text[0] == 'f') ? js->document->nodes[object->data].first : (text[0] == 'n') ? js->document->nodes[object->data].next : js->document->nodes[object->data].prev;

            while (node && (js->document->nodes[node].type != HTML_NODE_ELEMENT || html_isgenerated(js->document, node)))
                node = (text[0] == 'p') ? js->document->nodes[node].prev : js->document->nodes[node].next;

            return elementvalue(js, node);

        }

        if (cstring_match(text, "children"))
        {

            struct js_value children = newarray(js);
            unsigned int node;

            for (node = js->document->nodes[object->data].first; node; node = js->document->nodes[node].next)
            {

                struct js_value child = elementvalue(js, node);

                if (child.type == JS_OBJECT)
                    pusharray(js, &children, &child);

            }

            return children;

        }

        if (cstring_match(text, "textContent") || cstring_match(text, "innerText") || (cstring_match(text, "value") && js->document->nodes[object->data].tag == HTML_TAG_TEXTAREA) || (cstring_match(text, "text") && js->document->nodes[object->data].tag == HTML_TAG_SCRIPT))
            return textvalue(js, object->data);

        if (cstring_match(text, "value") && (js->document->nodes[object->data].tag == HTML_TAG_SELECT || (js->document->nodes[object->data].tag == HTML_TAG_OPTION && !html_getattribute(js->document, object->data, "value"))))
            return selectvalue(js, object->data);

        if (attributename(text))
        {

            char *attribute = html_getattribute(js->document, object->data, attributename(text));

            return (attribute) ? stringvalue(js, attribute) : value(JS_STRING, internstring(js, ""));

        }

        break;

    case KIND_DOCUMENT:
        if (cstring_match(text, "documentElement"))
            return elementvalue(js, js->document->html);

        if (cstring_match(text, "nodeType"))
            return value(JS_NUMBER, 9);

        if (cstring_match(text, "nodeName"))
            return value(JS_STRING, internstring(js, "#document"));

        if (cstring_match(text, "ownerDocument") || cstring_match(text, "parentNode") || cstring_match(text, "parentElement"))
            return value(JS_NULL, 0);

        if (cstring_match(text, "currentScript"))
            return elementvalue(js, js->script);

        if (cstring_match(text, "write"))
            return value(JS_OBJECT, nativefor(js, NATIVE_WRITE));

        if (cstring_match(text, "writeln"))
            return value(JS_OBJECT, nativefor(js, NATIVE_WRITELN));

        if (cstring_match(text, "body"))
            return elementvalue(js, js->document->body);

        /* nothing takes focus, so it stays on the body */
        if (cstring_match(text, "activeElement"))
            return elementvalue(js, js->document->body);

        if (cstring_match(text, "defaultView"))
            return value(JS_OBJECT, js->global);

        if (cstring_match(text, "title"))
        {

            struct js_value title = query(js, 0, "title", 0);

            return (title.type == JS_OBJECT) ? textvalue(js, js->objects[title.number].data) : value(JS_STRING, internstring(js, ""));

        }

        if (cstring_match(text, "URL") || cstring_match(text, "baseURI"))
            return (js->locationhref) ? value(JS_STRING, js->locationhref) : value(JS_STRING, internstring(js, "about:blank"));

        if (cstring_match(text, "head"))
            return elementvalue(js, js->document->head);

        if (cstring_match(text, "getElementById"))
            return value(JS_OBJECT, nativefor(js, NATIVE_GETELEMENTBYID));

        if (cstring_match(text, "createElement"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATEELEMENT));

        if (cstring_match(text, "createElementNS"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATEELEMENTNS));

        if (cstring_match(text, "createEvent"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATEEVENT));

        if (cstring_match(text, "createDocumentFragment"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATEFRAGMENT));

        if (cstring_match(text, "importNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_IMPORTNODE));

        /* scripts run once the page is parsed, so it is never still loading */
        if (cstring_match(text, "readyState"))
            return value(JS_STRING, internstring(js, "complete"));

        if (cstring_match(text, "location"))
            return findproperty(js, js->global, name)->value;

        if (cstring_match(text, "forms"))
            return namedcollection(js, 0, "form");

        if (cstring_match(text, "images"))
            return namedcollection(js, 0, "img");

        if (cstring_match(text, "links"))
            return namedcollection(js, 0, "a[href], area[href]");

        if (cstring_match(text, "scripts"))
            return namedcollection(js, 0, "script");

        if (cstring_match(text, "getElementsByName"))
            return value(JS_OBJECT, nativefor(js, NATIVE_BYNAME));

        if (!findproperty(js, target->number, name))
        {

            unsigned int node;

            /* forms and images are reachable by name, as in document.myform */
            for (node = 1; node < js->document->nodecount; node++)
            {

                char *named = (js->document->nodes[node].type == HTML_NODE_ELEMENT && !html_isgenerated(js->document, node)) ? html_getattribute(js->document, node, "name") : 0;

                if (named && cstring_match(named, text) && (cstring_match(html_getstring(js->document, js->document->nodes[node].name), "form") || js->document->nodes[node].tag == HTML_TAG_IMG))
                    return elementvalue(js, node);

            }

        }

        if (cstring_match(text, "createTextNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATETEXTNODE));

        if (cstring_match(text, "querySelector"))
            return value(JS_OBJECT, nativefor(js, NATIVE_QUERYSELECTOR));

        if (cstring_match(text, "querySelectorAll"))
            return value(JS_OBJECT, nativefor(js, NATIVE_QUERYSELECTORALL));

        if (cstring_match(text, "getElementsByClassName"))
            return value(JS_OBJECT, nativefor(js, NATIVE_BYCLASS));

        if (cstring_match(text, "getElementsByTagName"))
            return value(JS_OBJECT, nativefor(js, NATIVE_BYTAG));

        if (cstring_match(text, "addEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ADDEVENTLISTENER));

        if (cstring_match(text, "removeEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEEVENTLISTENER));

        if (cstring_match(text, "dispatchEvent"))
            return value(JS_OBJECT, nativefor(js, NATIVE_DISPATCHEVENT));

        break;

    case KIND_WINDOW:
        if (cstring_match(text, "addEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ADDEVENTLISTENER));

        if (cstring_match(text, "removeEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEEVENTLISTENER));

        if (cstring_match(text, "dispatchEvent"))
            return value(JS_OBJECT, nativefor(js, NATIVE_DISPATCHEVENT));

        if (cstring_match(text, "setTimeout") || cstring_match(text, "requestAnimationFrame"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SETTIMEOUT));

        if (cstring_match(text, "scrollTo") || cstring_match(text, "scroll"))
            return value(JS_OBJECT, nativefor(js, NATIVE_NOOP));

        /* the page is laid out as one picture that is never scrolled */
        if (cstring_match(text, "scrollY") || cstring_match(text, "scrollX") || cstring_match(text, "pageYOffset") || cstring_match(text, "pageXOffset"))
            return value(JS_NUMBER, 0);

        break;

    case KIND_CLASSLIST:
        if (cstring_match(text, "add"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLASSADD));

        if (cstring_match(text, "remove"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLASSREMOVE));

        if (cstring_match(text, "toggle"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLASSTOGGLE));

        if (cstring_match(text, "contains"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLASSCONTAINS));

        break;

    case KIND_ATTRIBUTES:
        {

            struct html_node *node = &js->document->nodes[object->data];
            unsigned int index;

            if (cstring_match(text, "length"))
                return value(JS_NUMBER, node->attributes);

            index = (cstring_isdigit(text[0])) ? parseinteger(text) : findattribute(js, object->data, text);

            if (index < node->attributes)
                return attributevalue(js, node->attribute + index);

            break;

        }

    case KIND_DATASET:
        {

            char attribute[SELECTORSIZE + 5];
            char *found;

            buffer_copy(attribute, "data-", 5);
            stylename(text, attribute + 5);

            found = html_getattribute(js->document, object->data, attribute);

            return (found) ? stringvalue(js, found) : undefined();

        }

    case KIND_STYLE:
        if (cstring_match(text, "cssText"))
        {

            char *style = html_getattribute(js->document, object->data, "style");

            return (style) ? stringvalue(js, style) : value(JS_STRING, internstring(js, ""));

        }

        if (cstring_match(text, "getPropertyValue"))
            return value(JS_OBJECT, nativefor(js, NATIVE_PROPERTYVALUE));

        if (cstring_match(text, "setProperty"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SETSTYLEPROPERTY));

        if (cstring_match(text, "removeProperty"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVESTYLEPROPERTY));

        return getstyle(js, object->data, text);

    case KIND_STORAGE:
        if (cstring_match(text, "getItem"))
            return value(JS_OBJECT, nativefor(js, NATIVE_GETITEM));

        if (cstring_match(text, "setItem"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SETITEM));

        if (cstring_match(text, "removeItem"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEITEM));

        break;

    case KIND_MEDIA:
        if (cstring_match(text, "matches"))
            return value(JS_BOOLEAN, mediamatches(js, getstring(js, object->data)));

        if (cstring_match(text, "media"))
            return value(JS_STRING, object->data);

        if (cstring_match(text, "addEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ADDEVENTLISTENER));

        if (cstring_match(text, "removeEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEEVENTLISTENER));

        if (cstring_match(text, "addListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_NOOP));

        break;

    case KIND_CONSOLE:
        return value(JS_OBJECT, nativefor(js, NATIVE_NOOP));

    case KIND_MAP:
    case KIND_SET:
        if (cstring_match(text, "size"))
            return value(JS_NUMBER, js->objects[object->data].data / 2);

        method = findmethod(js, collectionmethods, COLLECTIONMETHODS, text);

        if (method.type == JS_OBJECT)
            return method;

        break;

    case KIND_REGEX:
        if (cstring_match(text, "test"))
            return value(JS_OBJECT, nativefor(js, NATIVE_TEST));

        if (cstring_match(text, "exec"))
            return value(JS_OBJECT, nativefor(js, NATIVE_EXEC));

        if (cstring_match(text, "source"))
            return value(JS_STRING, object->data);

        if (cstring_match(text, "flags"))
            return stringvalue(js, regexflags(js, target));

        if (cstring_match(text, "global"))
            return value(JS_BOOLEAN, isglobal(js, target));

        break;

    case KIND_FUNCTION:
        if (cstring_match(text, "prototype") && !findproperty(js, target->number, name))
        {

            struct js_value prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

            if (!prototype.number)
                return undefined();

            putproperty(js, prototype.number, internstring(js, "constructor"), target);
            putproperty(js, target->number, name, &prototype);

            return prototype;

        }

        /* a function's name and how many parameters come before the first default or rest */
        if ((cstring_match(text, "name") || cstring_match(text, "length")) && !findproperty(js, target->number, name))
        {

            struct js_node *function = &js->nodes[js->objects[target->number].data];
            unsigned int parameter;
            unsigned int count = 0;

            if (text[0] == 'n')
                return value(JS_STRING, (function->value) ? (unsigned int)function->value : internstring(js, ""));

            for (parameter = function->a; parameter && !js->nodes[parameter].a && !js->nodes[parameter].op; parameter = js->nodes[parameter].next)
                count++;

            return value(JS_NUMBER, count);

        }

    /* fall through */
    case KIND_NATIVE:
    case KIND_BOUND:
        if (cstring_match(text, "call"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CALL));

        if (cstring_match(text, "apply"))
            return value(JS_OBJECT, nativefor(js, NATIVE_APPLY));

        if (cstring_match(text, "bind"))
            return value(JS_OBJECT, nativefor(js, NATIVE_BIND));

        break;

    }

    property = findchained(js, target->number, name);

    /* an object made from an array, as by Object.create([]), has its length and methods */
    if (!property && js->objects[target->number].kind == KIND_PLAIN)
    {

        unsigned int ancestor = js->objects[target->number].parent;

        while (ancestor && js->objects[ancestor].kind == KIND_PLAIN)
            ancestor = js->objects[ancestor].parent;

        if (ancestor && js->objects[ancestor].kind == KIND_ARRAY)
        {

            if (cstring_match(text, "length"))
                return value(JS_NUMBER, js->objects[ancestor].data);

            if (!cstring_isdigit(text[0]) && findmethod(js, arraymethods, ARRAYMETHODS, text).type == JS_OBJECT)
                return findmethod(js, arraymethods, ARRAYMETHODS, text);

        }

    }

    /* what scripts add to Element.prototype, Document.prototype, Set.prototype and the like is found from what they make, with it as this */
    if (!property)
    {

        struct js_property *prototype = builtinprototype(js, target->number);

        if (prototype && prototype->value.type == JS_OBJECT && prototype->value.number)
            property = findchained(js, prototype->value.number, name);

    }

    if (property)
    {

        struct js_value *found = &property->value;

        if (found->type == JS_OBJECT && js->objects[found->number].kind == KIND_GETTER)
        {

            struct js_value getter = value(JS_OBJECT, js->objects[found->number].data);

            /* an accessor with only a setter reads as undefined */
            if (!js->objects[found->number].data)
                return undefined();

            return callwith(js, &getter, target);

        }

        return readbinding(js, property->value);

    }

    if (cstring_match(text, "hasOwnProperty"))
        return value(JS_OBJECT, nativefor(js, NATIVE_HASOWNPROPERTY));

    if (cstring_match(text, "propertyIsEnumerable"))
        return value(JS_OBJECT, nativefor(js, NATIVE_ENUMERABLE));

    if (cstring_match(text, "isPrototypeOf"))
        return value(JS_OBJECT, nativefor(js, NATIVE_ISPROTOTYPEOF));

    /* what every object takes from Object.prototype, and functions from Function */
    if (cstring_match(text, "toString"))
        return value(JS_OBJECT, nativefor(js, NATIVE_OBJECTTOSTRING));

    if (cstring_match(text, "valueOf"))
        return value(JS_OBJECT, nativefor(js, NATIVE_SELF));

    if (cstring_match(text, "constructor") && (js->objects[target->number].kind == KIND_PLAIN || isfunction(js, target)))
        return value(JS_OBJECT, nativefor(js, (isfunction(js, target)) ? NATIVE_FUNCTION : NATIVE_OBJECT));

    return undefined();

}

static void putaccessor(struct js_engine *js, unsigned int object, unsigned int name, unsigned int accessor, struct js_value *function)
{

    struct js_property *property = findproperty(js, object, name);
    struct js_value pair;

    if (function->type != JS_OBJECT)
        return;

    /* an accessor keeps its getter as data and its setter as parent, a get and a set of one name share it */
    if (property && property->value.type == JS_OBJECT && js->objects[property->value.number].kind == KIND_GETTER)
    {

        if (accessor == ACCESSOR_GET)
            js->objects[property->value.number].data = function->number;
        else
            js->objects[property->value.number].parent = function->number;

        return;

    }

    pair = value(JS_OBJECT, newobject(js, KIND_GETTER, (accessor == ACCESSOR_SET) ? (unsigned int)function->number : 0, (accessor == ACCESSOR_GET) ? (unsigned int)function->number : 0));

    if (pair.number)
        putproperty(js, object, name, &pair);

}

static void copyproperties(struct js_engine *js, struct js_value *to, struct js_value *from)
{

    unsigned int count = 0;
    unsigned int property;

    for (property = js->objects[from->number].property; property; property = js->properties[property].next)
        count++;

    /* properties are kept newest first, so they are copied from the end to keep their order, and later ones win */
    while (count--)
    {

        struct js_value item;
        unsigned int i;

        property = js->objects[from->number].property;

        for (i = 0; i < count; i++)
            property = js->properties[property].next;

        /* the engine's own @@ names, like a generator's position, stay behind */
        if (getstring(js, js->properties[property].name)[0] == '@' && getstring(js, js->properties[property].name)[1] == '@')
            continue;

        if (js->properties[property].value.type == JS_OBJECT && js->objects[js->properties[property].value.number].kind == KIND_GETTER)
            item = getproperty(js, from, js->properties[property].name);
        else
            copyvalue(&item, &js->properties[property].value);

        putproperty(js, to->number, js->properties[property].name, &item);

    }

}

static unsigned int callsetter(struct js_engine *js, struct js_value *target, unsigned int name, struct js_value *newvalue)
{

    unsigned int current;

    /* an accessor on the object or its prototypes takes the assignment, one without a setter ignores it */
    for (current = target->number; current; current = (js->objects[current].kind == KIND_PLAIN) ? js->objects[current].parent : 0)
    {

        struct js_property *property = findproperty(js, current, name);
        struct js_value setter;
        struct call call;

        if (!property)
            continue;

        if (property->value.type != JS_OBJECT || js->objects[property->value.number].kind != KIND_GETTER)
            return 0;

        if (!js->objects[property->value.number].parent)
            return 1;

        setter = value(JS_OBJECT, js->objects[property->value.number].parent);
        initcall(&call, &setter, target);
        copyvalue(&call.arguments[0], newvalue);

        call.count = 1;

        callfunction(js, &call);

        return 1;

    }

    return 0;

}

static void selectoption(struct js_engine *js, unsigned int select, char *wanted)
{

    unsigned int node;

    /* the option with that value, or that text when it has none, becomes the selected one */
    for (node = html_next(js->document, select, select); node; node = html_next(js->document, node, select))
    {

        char *option;

        if (js->document->nodes[node].tag != HTML_TAG_OPTION)
            continue;

        option = html_getattribute(js->document, node, "value");

        if (!option)
        {

            collecttext(js, node, js->text, TEXTSIZE);

            option = js->text;

        }

        if (cstring_match(option, wanted))
            html_setattribute(js->document, node, "selected", "");
        else
            html_removeattribute(js->document, node, "selected");

    }

}

static void writecookie(struct js_engine *js, char *line)
{

    struct js_property *jar = findproperty(js, js->documentobject, internstring(js, "cookie"));
    char *old = (jar && jar->value.type == JS_STRING) ? getstring(js, jar->value.number) : "";
    unsigned int length = cstring_length(line);
    unsigned int end = buffer_findbyte(line, length, ';');
    unsigned int equals = buffer_findbyte(line, end, '=');
    unsigned int remove = findword(line + end, length - end, "max-age=0") || findword(line + end, length - end, "max-age=-") || findword(line + end, length - end, "1970");
    unsigned int count = 0;
    unsigned int start = 0;
    struct js_value text;

    while (equals && line[0] == ' ')
    {

        line++;
        length--;
        end--;
        equals--;

    }

    if (!equals || equals >= end)
        return;

    /* the pairs already there stay, except the one with this name, and the new one goes last */
    while (old[start])
    {

        unsigned int stop;
        unsigned int name;

        for (; old[start] == ' ' || old[start] == ';'; start++);

        stop = start + buffer_findbyte(old + start, cstring_length(old + start), ';');
        name = buffer_findbyte(old + start, stop - start, '=');

        if (stop > start && !(name == equals && buffer_match(old + start, line, equals)) && count + stop - start + 2 < JS_TEXTSIZE)
        {

            if (count)
                count += cstring_write(js->text, JS_TEXTSIZE, "; ", count);

            buffer_copy(js->text + count, old + start, stop - start);

            count += stop - start;

        }

        start = stop;

    }

    if (!remove && count + end + 2 < JS_TEXTSIZE)
    {

        if (count)
            count += cstring_write(js->text, JS_TEXTSIZE, "; ", count);

        buffer_copy(js->text + count, line, end);

        count += end;

    }

    text = value(JS_STRING, addstring(js, js->text, count));

    putproperty(js, js->documentobject, internstring(js, "cookie"), &text);

    /* each write is kept whole, attributes too, for the browser to put in its jar */
    js->cookielines = (js->cookielines) ? concat(js, concat(js, js->cookielines, internstring(js, "\n")), addstring(js, line, length)) : addstring(js, line, length);

}

static void setproperty(struct js_engine *js, struct js_value *target, unsigned int name, struct js_value *newvalue)
{

    struct js_object *object;

    if (target->type != JS_OBJECT)
    {

        if (target->type <= JS_NULL)
            throwerror(js, NATIVE_TYPEERROR, "Cannot set properties of undefined or null");

        return;

    }

    object = &js->objects[target->number];

    if (callsetter(js, target, name, newvalue))
        return;

    if (object->kind == KIND_DOCUMENT && cstring_match(getstring(js, name), "cookie"))
    {

        writecookie(js, getstring(js, tostring(js, newvalue)));

        return;

    }

    /* a frozen object keeps what it had */
    if (object->kind == KIND_PLAIN && findproperty(js, target->number, internstring(js, "@@frozen")))
        return;

    if (object->kind == KIND_DATASET)
    {

        char attribute[SELECTORSIZE + 5];

        buffer_copy(attribute, "data-", 5);
        stylename(getstring(js, name), attribute + 5);
        html_setattribute(js->document, object->data, attribute, getstring(js, tostring(js, newvalue)));

        js->changed = 1;

        return;

    }

    if (object->kind == KIND_STYLE)
    {

        if (cstring_match(getstring(js, name), "cssText"))
        {

            html_setattribute(js->document, object->data, "style", getstring(js, tostring(js, newvalue)));

            js->changed = 1;

        }

        else
        {

            setstyle(js, object->data, getstring(js, name), getstring(js, tostring(js, newvalue)));

        }

        return;

    }

    if (object->kind == KIND_DOCUMENT && cstring_match(getstring(js, name), "title"))
    {

        struct js_value title = query(js, 0, "title", 0);

        if (title.type == JS_OBJECT)
            html_settext(js->document, js->objects[title.number].data, getstring(js, tostring(js, newvalue)));

        return;

    }

    if (object->kind == KIND_ELEMENT && cstring_match(getstring(js, name), "innerHTML"))
    {

        char *source = getstring(js, tostring(js, newvalue));

        html_parsefragment(js->document, object->data, source, cstring_length(source));

        js->changed = 1;

        return;

    }

    if (object->kind == KIND_ELEMENT && (cstring_match(getstring(js, name), "textContent") || cstring_match(getstring(js, name), "innerText") || (cstring_match(getstring(js, name), "text") && js->document->nodes[object->data].tag == HTML_TAG_SCRIPT) || (js->document->nodes[object->data].type == HTML_NODE_TEXT && (cstring_match(getstring(js, name), "nodeValue") || cstring_match(getstring(js, name), "data")))))
    {

        html_settext(js->document, object->data, getstring(js, tostring(js, newvalue)));

        js->changed = 1;

        return;

    }

    if (object->kind == KIND_ELEMENT && js->document->nodes[object->data].tag == HTML_TAG_CANVAS && (cstring_match(getstring(js, name), "width") || cstring_match(getstring(js, name), "height")))
    {

        /* giving a canvas a size clears it */
        html_setattribute(js->document, object->data, getstring(js, name), getstring(js, tostring(js, newvalue)));
        dropcanvas(js, object->data);

        js->changed = 1;

        return;

    }

    if (object->kind == KIND_ELEMENT && js->document->nodes[object->data].tag == HTML_TAG_IMG && (cstring_match(getstring(js, name), "width") || cstring_match(getstring(js, name), "height")))
    {

        html_setattribute(js->document, object->data, getstring(js, name), getstring(js, tostring(js, newvalue)));

        js->changed = 1;

        return;

    }

    if (object->kind == KIND_ELEMENT && js->document->nodes[object->data].tag == HTML_TAG_SELECT && cstring_match(getstring(js, name), "value"))
    {

        selectoption(js, object->data, getstring(js, tostring(js, newvalue)));

        js->changed = 1;

        return;

    }

    if (object->kind == KIND_ELEMENT && attributename(getstring(js, name)))
    {

        html_setattribute(js->document, object->data, attributename(getstring(js, name)), getstring(js, tostring(js, newvalue)));

        js->changed = 1;

        return;

    }

    if (object->kind == KIND_ARRAY && cstring_match(getstring(js, name), "length"))
    {

        unsigned int length = tonumber(js, newvalue);

        if (length < object->data)
            object->data = length;

        return;

    }

    if (object->kind == KIND_ARRAY && cstring_isdigit(getstring(js, name)[0]))
    {

        unsigned int index = parseinteger(getstring(js, name));

        if (index >= object->data)
            object->data = index + 1;

    }

    putproperty(js, target->number, name, newvalue);

}

static struct js_value readbinding(struct js_engine *js, struct js_value result)
{

    unsigned int depth;

    /* an imported name reads the variable of the module it came from, through any modules passing it on */
    for (depth = 0; depth < BINDINGDEPTH && result.type == JS_OBJECT && js->objects[result.number].kind == KIND_BINDING; depth++)
    {

        struct js_property *property = findproperty(js, js->objects[result.number].parent, js->objects[result.number].data);

        result = (property) ? property->value : undefined();

    }

    return (result.type == JS_OBJECT && js->objects[result.number].kind == KIND_BINDING) ? undefined() : result;

}

static unsigned int findscope(struct js_engine *js, unsigned int scope, unsigned int name)
{

    while (scope)
    {

        if (findproperty(js, scope, name))
            return scope;

        scope = js->objects[scope].parent;

    }

    return 0;

}

static struct js_value lookup(struct js_engine *js, unsigned int scope, unsigned int name)
{

    char *text = getstring(js, name);
    unsigned int found = findscope(js, scope, name);

    if (found)
        return readbinding(js, findproperty(js, found, name)->value);


    if (cstring_match(text, "undefined"))
        return undefined();

    if (cstring_match(text, "null"))
        return value(JS_NULL, 0);

    if (cstring_match(text, "true") || cstring_match(text, "false"))
        return value(JS_BOOLEAN, cstring_match(text, "true"));

    if (cstring_match(text, "this"))
        return value(JS_OBJECT, js->global);

    /* the global scope is the window, so its own properties, like dispatchEvent or innerWidth, are names too */
    {

        struct js_value global = value(JS_OBJECT, js->global);
        struct js_value property = getproperty(js, &global, name);

        if (property.type != JS_UNDEFINED)
            return property;

    }

    throwerror(js, NATIVE_REFERENCEERROR, "Variable is not defined");

    return undefined();

}

static void assignname(struct js_engine *js, unsigned int scope, unsigned int name, struct js_value *newvalue)
{

    unsigned int found = findscope(js, scope, name);

    putproperty(js, (found) ? found : js->global, name, newvalue);

}

static void declare(struct js_engine *js, unsigned int scope, unsigned int name, struct js_value *newvalue)
{

    putproperty(js, scope, name, newvalue);

}

static struct js_value newfunction(struct js_engine *js, unsigned int node, unsigned int scope)
{

    unsigned int object = newobject(js, KIND_FUNCTION, scope, node);

    if (!object)
    {

        throwerror(js, NATIVE_TYPEERROR, "Out of objects");

        return undefined();

    }

    return value(JS_OBJECT, object);

}

static void hoist(struct js_engine *js, unsigned int first, unsigned int scope)
{

    unsigned int statement;

    for (statement = first; statement; statement = js->nodes[statement].next)
    {

        if (js->nodes[statement].type == NODE_DECLARATION)
        {

            unsigned int function = js->nodes[statement].a;
            struct js_value created = newfunction(js, function, scope);

            declare(js, scope, js->nodes[function].value, &created);

        }

    }

}

static void hoistname(struct js_engine *js, unsigned int scope, unsigned int name)
{

    struct js_value global = value(JS_OBJECT, js->global);
    struct js_value none = undefined();

    /* a name that is already there, like a parameter or a global from an earlier script, keeps its value */
    if (!name || findproperty(js, scope, name))
        return;

    if (scope == js->global && getproperty(js, &global, name).type != JS_UNDEFINED)
        return;

    declare(js, scope, name, &none);

}

static void hoistdeclarator(struct js_engine *js, unsigned int scope, unsigned int declarator)
{

    struct js_node *node = &js->nodes[declarator];
    unsigned int element;

    if (!node->c)
    {

        hoistname(js, scope, node->value);

        return;

    }

    for (element = node->b; element; element = js->nodes[element].next)
    {

        if (js->nodes[element].type == NODE_DECLARATOR)
            hoistdeclarator(js, scope, element);
        else
            hoistname(js, scope, js->nodes[element].value);

    }

}

static void hoistvars(struct js_engine *js, unsigned int scope, unsigned int statement)
{

    struct js_node *node;
    unsigned int child;

    if (!statement)
        return;

    node = &js->nodes[statement];

    /* var belongs to the whole function, wherever it is written, but not to the functions inside it */
    switch (node->type)
    {

    case NODE_VAR:
        for (child = node->a; child && !node->op; child = js->nodes[child].next)
            hoistdeclarator(js, scope, child);

        break;

    case NODE_BLOCK:
        for (child = node->a; child; child = js->nodes[child].next)
            hoistvars(js, scope, child);

        break;

    case NODE_IF:
    case NODE_TRY:
        hoistvars(js, scope, node->a);
        hoistvars(js, scope, node->b);
        hoistvars(js, scope, node->c);

        break;

    case NODE_WHILE:
    case NODE_DO:
        hoistvars(js, scope, node->b);

        break;

    case NODE_FOR:
    case NODE_FOREACH:
        hoistvars(js, scope, node->a);
        hoistvars(js, scope, node->value);

        break;

    case NODE_SWITCH:
        for (child = node->b; child; child = js->nodes[child].next)
        {

            unsigned int inner;

            for (inner = js->nodes[child].b; inner; inner = js->nodes[inner].next)
                hoistvars(js, scope, inner);

        }

        break;

    case NODE_LABEL:
    case NODE_EXPORT:
        hoistvars(js, scope, node->a);

        break;

    }

}

static void hoistlist(struct js_engine *js, unsigned int scope, unsigned int first)
{

    unsigned int statement;

    for (statement = first; statement; statement = js->nodes[statement].next)
        hoistvars(js, scope, statement);

}

static void initcall(struct call *call, struct js_value *function, struct js_value *self)
{

    unsigned int argument;

    call->function = undefined();
    call->self = undefined();
    call->count = 0;

    if (function)
        copyvalue(&call->function, function);

    if (self)
        copyvalue(&call->self, self);

    for (argument = 0; argument < ARGUMENTS; argument++)
        call->arguments[argument] = undefined();

}

static struct js_value callwith(struct js_engine *js, struct js_value *function, struct js_value *self)
{

    struct call call;

    initcall(&call, function, self);

    return callfunction(js, &call);

}

static struct js_value itemat(struct js_engine *js, struct js_value *array, unsigned int index)
{

    return getproperty(js, array, numberstring(js, index));

}

static void setitem(struct js_engine *js, struct js_value *array, unsigned int index, struct js_value *item)
{

    setproperty(js, array, numberstring(js, index), item);

}

static unsigned int lengthof(struct js_engine *js, struct js_value *array)
{

    return (array->type == JS_OBJECT && js->objects[array->number].kind == KIND_ARRAY) ? js->objects[array->number].data : 0;

}

static int findentry(struct js_engine *js, struct js_value *entries, struct js_value *key)
{

    unsigned int i;

    for (i = 0; i < lengthof(js, entries); i += 2)
    {

        struct js_value item = itemat(js, entries, i);

        if (strictequal(js, &item, key))
            return i;

    }

    return -1;

}

static void putentry(struct js_engine *js, struct js_value *entries, struct js_value *key, struct js_value *item)
{

    int found = findentry(js, entries, key);

    if (found >= 0)
    {

        setitem(js, entries, found + 1, item);

        return;

    }

    pusharray(js, entries, key);
    pusharray(js, entries, item);

}

/* a map or set keeps its entries as key, value pairs in one array; a set stores each value twice */
static struct js_value drain(struct js_engine *js, struct js_value *source)
{

    struct js_value maker = getproperty(js, source, internstring(js, "@@iterator"));
    struct js_value iterator;
    struct js_value next;
    struct js_value result;
    unsigned int count;

    /* an iterable makes an iterator, and an iterator is stepped until it is done */
    if (isfunction(js, &maker))
    {

        iterator = callwith(js, &maker, source);

        if (iterator.type != JS_OBJECT || js->objects[iterator.number].kind == KIND_ARRAY)
            return iterator;

    }

    else
    {

        copyvalue(&iterator, source);

    }

    next = getproperty(js, &iterator, internstring(js, "next"));

    if (!isfunction(js, &next))
        return iterator;

    result = newarray(js);

    for (count = 0; count < GENERATORLIMIT * 4 && !js->throwing; count++)
    {

        struct js_value step = callwith(js, &next, &iterator);
        struct js_value done = getproperty(js, &step, internstring(js, "done"));
        struct js_value item = getproperty(js, &step, internstring(js, "value"));

        if (step.type != JS_OBJECT || truthy(js, &done))
            break;

        pusharray(js, &result, &item);

    }

    return result;

}

static struct js_value listof(struct js_engine *js, struct js_value *source)
{

    struct js_value result;
    struct js_value entries;
    unsigned int kind = (source->type == JS_OBJECT) ? js->objects[source->number].kind : 0;
    unsigned int i;

    copyvalue(&result, source);

    if (source->type == JS_STRING)
    {

        unsigned int text = source->number;
        unsigned int start = 0;

        result = newarray(js);

        /* a string spreads into characters, keeping the bytes of one utf-8 character together */
        for (i = 1; start < cstring_length(getstring(js, text)); i++)
        {

            struct js_value piece;
            char c = getstring(js, text)[i];

            if (c && ((unsigned char)c & 0xC0) == 0x80)
                continue;

            piece = value(JS_STRING, addstring(js, getstring(js, text) + start, i - start));

            pusharray(js, &result, &piece);

            start = i;

        }

        return result;

    }

    if (kind == KIND_PLAIN)
        return drain(js, source);

    if (kind != KIND_MAP && kind != KIND_SET)
        return result;

    result = newarray(js);
    entries = value(JS_OBJECT, js->objects[source->number].data);

    for (i = 0; i < lengthof(js, &entries); i += 2)
    {

        struct js_value item = itemat(js, &entries, i + 1);

        if (kind == KIND_MAP)
        {

            struct js_value pair = newarray(js);
            struct js_value key = itemat(js, &entries, i);

            pusharray(js, &pair, &key);
            pusharray(js, &pair, &item);

            item = pair;

        }

        pusharray(js, &result, &item);

    }

    return result;

}

static struct js_value callback(struct js_engine *js, struct js_value *function, struct js_value *array, unsigned int index, struct js_value *extra)
{

    struct js_value item = itemat(js, array, index);
    struct call each;

    initcall(&each, function, 0);

    if (extra)
        copyvalue(&each.arguments[each.count++], extra);

    each.arguments[each.count++] = item;
    each.arguments[each.count++] = value(JS_NUMBER, index);

    copyvalue(&each.arguments[each.count++], array);

    return callfunction(js, &each);

}

static int indexof(char *name)
{

    int index = 0;

    /* a key that is a whole number written plainly counts as an index */
    if (!name[0] || (name[0] == '0' && name[1]) || cstring_length(name) > 9)
        return -1;

    for (; name[0]; name++)
    {

        if (name[0] < '0' || name[0] > '9')
            return -1;

        index = index * 10 + (name[0] - '0');

    }

    return index;

}

static void pushkey(struct js_engine *js, struct js_value *result, unsigned int property, unsigned int values)
{

    struct js_value item;

    if (values)
        item = readbinding(js, js->properties[property].value);
    else
        item = value(JS_STRING, js->properties[property].name);

    pusharray(js, result, &item);

}

static struct js_value keysof(struct js_engine *js, unsigned int object, unsigned int values)
{

    struct js_value result = newarray(js);
    unsigned int count = 0;
    int last = -1;
    unsigned int property;
    unsigned int i;

    for (property = js->objects[object].property; property; property = js->properties[property].next)
        count++;

    /* index keys come first and in order, smallest first */
    while (1)
    {

        int least = -1;
        unsigned int found = 0;

        for (property = js->objects[object].property; property; property = js->properties[property].next)
        {

            int index = indexof(getstring(js, js->properties[property].name));

            if (index > last && (least < 0 || index < least))
            {

                least = index;
                found = property;

            }

        }

        if (!found)
            break;

        pushkey(js, &result, found, values);

        last = least;

    }

    /* the other keys as they were made, which is the reverse of the newest first list, leaving the engine's own @@ names out */
    for (i = count; i > 0; i--)
    {

        unsigned int position;
        char *name;

        property = js->objects[object].property;

        for (position = 1; position < i; position++)
            property = js->properties[property].next;

        name = getstring(js, js->properties[property].name);

        if (indexof(name) >= 0 || (name[0] == '@' && name[1] == '@'))
            continue;

        pushkey(js, &result, property, values);

    }

    return result;

}

static int compare(struct js_engine *js, struct js_value *function, struct js_value *a, struct js_value *b)
{

    if (isfunction(js, function))
    {

        struct call order;
        struct js_value result;
        double difference;

        initcall(&order, function, 0);
        copyvalue(&order.arguments[0], a);
        copyvalue(&order.arguments[1], b);

        order.count = 2;
        result = callfunction(js, &order);
        difference = toreal(js, &result);

        /* only the sign counts, so a fraction still orders */
        return (difference > 0) ? 1 : (difference < 0) ? -1 : 0;

    }

    {

        char *x = getstring(js, tostring(js, a));
        char *y = getstring(js, tostring(js, b));

        while (x[0] && x[0] == y[0])
        {

            x++;
            y++;

        }

        return (unsigned char)x[0] - (unsigned char)y[0];

    }

}

static void putindent(struct output *output, unsigned int depth)
{

    unsigned int i;

    if (!output->gaplength)
        return;

    put(output, "\n", 1);

    for (i = 0; i < depth; i++)
        put(output, output->gap, output->gaplength);

}

static void stringify(struct output *output, struct js_value *item, unsigned int depth)
{

    struct js_engine *js = output->js;
    struct js_value json;
    unsigned int i;

    /* a full output or a cycle ends the whole walk, so shared objects can not multiply the work */
    if (output->full || output->cyclic)
        return;

    if (item->type == JS_OBJECT && js->objects[item->number].kind == KIND_PLAIN)
    {

        struct js_value method = getproperty(js, item, internstring(js, "toJSON"));

        /* an object with toJSON, like a date, is written as what that gives */
        if (isfunction(js, &method))
        {

            json = callwith(js, &method, item);
            item = &json;

        }

    }

    if (isfunction(js, item) || item->type == JS_UNDEFINED || (item->type == JS_NUMBER && !number_isfinite(item->real)))
    {

        put(output, "null", 4);

        return;

    }

    if (item->type == JS_STRING)
    {

        char *text = getstring(js, item->number);

        put(output, "\"", 1);

        for (i = 0; text[i]; i++)
        {

            unsigned char c = text[i];

            if (c == '"' || c == '\\')
                put(output, "\\", 1);

            if (c == '\n')
                put(output, "\\n", 2);
            else if (c == '\r')
                put(output, "\\r", 2);
            else if (c == '\t')
                put(output, "\\t", 2);
            else if (c < 0x20)
            {

                char escape[7] = {'\\', 'u', '0', '0', 0, 0, 0};

                escape[4] = "0123456789abcdef"[c >> 4];
                escape[5] = "0123456789abcdef"[c & 15];

                put(output, escape, 6);

            }
            else
                put(output, text + i, 1);

        }

        put(output, "\"", 1);

        return;

    }

    if (item->type != JS_OBJECT)
    {

        char *text = getstring(js, tostring(js, item));

        put(output, text, cstring_length(text));

        return;

    }

    if (depth >= JSONDEPTH)
    {

        output->full = 1;

        return;

    }

    /* an object that holds itself somewhere below can not be written */
    for (i = 0; i < depth; i++)
    {

        if (output->path[i] == item->number)
        {

            output->cyclic = 1;

            return;

        }

    }

    output->path[depth] = item->number;

    if (js->objects[item->number].kind == KIND_ARRAY)
    {

        put(output, "[", 1);

        for (i = 0; i < js->objects[item->number].data; i++)
        {

            struct js_value element = itemat(js, item, i);

            if (i)
                put(output, ",", 1);

            putindent(output, depth + 1);
            stringify(output, &element, depth + 1);

        }

        if (js->objects[item->number].data)
            putindent(output, depth);

        put(output, "]", 1);

        return;

    }

    {

        struct js_value keys = keysof(js, item->number, 0);
        unsigned int written = 0;

        put(output, "{", 1);

        for (i = 0; i < lengthof(js, &keys); i++)
        {

            struct js_value name = itemat(js, &keys, i);
            struct js_value element = getproperty(js, item, name.number);

            if (isfunction(js, &element) || element.type == JS_UNDEFINED)
                continue;

            if (written++)
                put(output, ",", 1);

            putindent(output, depth + 1);
            stringify(output, &name, depth + 1);
            put(output, (output->gaplength) ? ": " : ":", (output->gaplength) ? 2 : 1);
            stringify(output, &element, depth + 1);

        }

        if (written)
            putindent(output, depth);

        put(output, "}", 1);

    }

}

static struct js_value jsonstringify(struct js_engine *js, struct js_value *item, struct js_value *gap)
{

    struct output output;

    output.js = js;
    output.data = js->text;
    output.count = 0;
    output.size = JS_TEXTSIZE;
    output.full = 0;
    output.gap = "          ";
    output.gaplength = 0;
    output.cyclic = 0;

    if (item->type == JS_UNDEFINED)
        return undefined();

    /* the third argument indents, by that many spaces or by that string, ten at most */
    if (gap->type == JS_NUMBER)
        output.gaplength = (gap->number < 0) ? 0 : (gap->number > 10) ? 10 : gap->number;

    if (gap->type == JS_STRING)
    {

        output.gap = getstring(js, gap->number);
        output.gaplength = cstring_length(output.gap);
        output.gaplength = (output.gaplength > 10) ? 10 : output.gaplength;

    }

    stringify(&output, item, 0);

    if (output.cyclic)
    {

        throwerror(js, NATIVE_TYPEERROR, "Cyclic object value");

        return undefined();

    }

    if (output.full)
    {

        throwerror(js, NATIVE_RANGEERROR, "Value too large to stringify");

        return undefined();

    }

    return value(JS_STRING, addstring(js, js->text, output.count));

}

static void skipjsonspace(struct reader *reader)
{

    while (isspace(reader->text[reader->offset]))
        reader->offset++;

}

static struct js_value readjson(struct js_engine *js, struct reader *reader, unsigned int depth)
{

    char *text = reader->text;
    char c;

    skipjsonspace(reader);

    c = text[reader->offset];

    if (depth > JSONDEPTH || reader->failed)
    {

        reader->failed = 1;

        return undefined();

    }

    if (c == '"')
    {

        unsigned int start = js->stringcount;

        reader->offset++;

        while (text[reader->offset] && text[reader->offset] != '"')
        {

            char next = text[reader->offset++];

            if (next == '\\' && text[reader->offset])
            {

                next = text[reader->offset++];
                next = (next == 'n') ? '\n' : (next == 't') ? '\t' : (next == 'r') ? '\r' : next;

            }

            if (js->stringcount + 2 >= JS_STRINGSIZE)
            {

                reader->failed = 1;

                return undefined();

            }

            js->strings[js->stringcount++] = next;

        }

        if (text[reader->offset] == '"')
            reader->offset++;
        else
            reader->failed = 1;

        js->strings[js->stringcount++] = '\0';

        return value(JS_STRING, start);

    }

    if (c == '[' || c == '{')
    {

        struct js_value result = (c == '[') ? newarray(js) : value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
        char close = (c == '[') ? ']' : '}';

        reader->offset++;

        skipjsonspace(reader);

        if (text[reader->offset] == close)
        {

            reader->offset++;

            return result;

        }

        while (!reader->failed && result.type == JS_OBJECT && result.number)
        {

            struct js_value item;

            if (c == '{')
            {

                struct js_value key = readjson(js, reader, depth + 1);

                skipjsonspace(reader);

                if (key.type != JS_STRING || text[reader->offset] != ':')
                {

                    reader->failed = 1;

                    break;

                }

                reader->offset++;
                item = readjson(js, reader, depth + 1);

                putproperty(js, result.number, internstring(js, getstring(js, key.number)), &item);

            }

            else
            {

                item = readjson(js, reader, depth + 1);

                pusharray(js, &result, &item);

            }

            skipjsonspace(reader);

            if (text[reader->offset] == ',')
            {

                reader->offset++;

                continue;

            }

            if (text[reader->offset] == close)
                reader->offset++;
            else
                reader->failed = 1;

            break;

        }

        return result;

    }

    if (buffer_match(text + reader->offset, "true", 4) || buffer_match(text + reader->offset, "null", 4))
    {

        reader->offset += 4;

        return (c == 't') ? value(JS_BOOLEAN, 1) : value(JS_NULL, 0);

    }

    if (buffer_match(text + reader->offset, "false", 5))
    {

        reader->offset += 5;

        return value(JS_BOOLEAN, 0);

    }

    if (c == '-' || cstring_isdigit(c))
    {

        int number = parseinteger(text + reader->offset);

        reader->offset++;

        while (cstring_isdigit(text[reader->offset]) || text[reader->offset] == '.' || text[reader->offset] == 'e' || text[reader->offset] == 'E' || text[reader->offset] == '+' || text[reader->offset] == '-')
            reader->offset++;

        return value(JS_NUMBER, number);

    }

    reader->failed = 1;

    return undefined();

}

static unsigned int renew(struct js_regex *re, unsigned int type)
{

    struct js_renode *node;

    if (re->nodecount >= JS_REGEXNODES)
    {

        re->failed = 1;

        return 0;

    }

    node = &re->nodes[re->nodecount];

    buffer_clear(node, sizeof (struct js_renode));

    node->type = type;
    node->min = 1;
    node->max = 1;

    return re->nodecount++;

}

static unsigned int recompilegroup(struct js_regex *re, unsigned int capture);
static unsigned int recompilelook(struct js_regex *re);

static void requantifier(struct js_regex *re, unsigned int index)
{

    struct js_renode *node = &re->nodes[index];
    char c = re->pattern[re->offset];

    if (c == '*' || c == '+' || c == '?')
    {

        node->min = (c == '+') ? 1 : 0;
        node->max = (c == '?') ? 1 : REPEATMAX;
        re->offset++;

    }

    else if (c == '{' && cstring_isdigit(re->pattern[re->offset + 1]))
    {

        re->offset++;
        node->min = parseinteger(re->pattern + re->offset);
        node->max = node->min;

        while (cstring_isdigit(re->pattern[re->offset]))
            re->offset++;

        if (re->pattern[re->offset] == ',')
        {

            re->offset++;
            node->max = (cstring_isdigit(re->pattern[re->offset])) ? (unsigned int)parseinteger(re->pattern + re->offset) : REPEATMAX;

            while (cstring_isdigit(re->pattern[re->offset]))
                re->offset++;

        }

        if (re->pattern[re->offset] == '}')
            re->offset++;
        else
            re->failed = 1;

    }

    else
    {

        return;

    }

    if (re->pattern[re->offset] == '?')
    {

        node->lazy = 1;
        re->offset++;

    }

}

static unsigned int reescape(struct js_regex *re, unsigned int index, char c)
{

    struct js_renode *node = &re->nodes[index];

    switch (c)
    {

    case 'd':
    case 'D':
        node->type = RE_DIGIT;

        break;

    case 'w':
    case 'W':
        node->type = RE_WORD;

        break;

    case 's':
    case 'S':
        node->type = RE_SPACE;

        break;

    case 'b':
        node->type = RE_BOUNDARY;

        break;

    case 'B':
        node->type = RE_NOTBOUNDARY;

        break;

    default:
        node->type = RE_CHAR;
        node->value = (c == 'n') ? '\n' : (c == 't') ? '\t' : (c == 'r') ? '\r' : (unsigned char)c;

        return index;

    }

    node->negated = (c >= 'A' && c <= 'Z');

    return index;

}

static unsigned int refindname(struct js_regex *re, char *name, unsigned int length)
{

    unsigned int i;

    for (i = 0; i < re->namecount; i++)
    {

        if (re->names[i].length == length && buffer_match(re->pattern + re->names[i].start, name, length))
            return re->names[i].group;

    }

    return 0;

}

static unsigned int rehex(struct js_regex *re, unsigned int digits)
{

    unsigned int codepoint = 0;
    unsigned int i;

    for (i = 0; i < digits; i++)
    {

        int digit = hexdigit(re->pattern[re->offset]);

        if (digit < 0)
            break;

        codepoint = codepoint * 16 + digit;
        re->offset++;

    }

    return codepoint;

}

static unsigned int recompileescape(struct js_regex *re, unsigned int index)
{

    char c = re->pattern[re->offset++];
    unsigned int codepoint;
    char bytes[4];
    unsigned int count;
    unsigned int last;
    unsigned int i;

    /* \1 to \9 and \k<name> match what a group matched */
    if (c >= '1' && c <= '9')
    {

        re->nodes[index].type = RE_BACKREF;
        re->nodes[index].value = c - '0';

        return index;

    }

    if (c == 'k' && re->pattern[re->offset] == '<')
    {

        unsigned int start = re->offset + 1;
        unsigned int end = start;

        while (re->pattern[end] && re->pattern[end] != '>')
            end++;

        re->nodes[index].type = RE_BACKREF;
        re->nodes[index].value = refindname(re, re->pattern + start, end - start);
        re->offset = (re->pattern[end]) ? end + 1 : end;

        return index;

    }

    if (c != 'x' && c != 'u')
    {

        re->nodes[index].type = RE_CHAR;

        if (c == 'f' || c == 'v' || c == '0')
        {

            re->nodes[index].value = (c == 'f') ? '\f' : (c == 'v') ? '\v' : '\0';

            return index;

        }

        return reescape(re, index, c);

    }

    /* \xHH, \uHHHH and \u{H...} are a code point, which strings keep as utf-8, one node per byte */
    if (c == 'u' && re->pattern[re->offset] == '{')
    {

        re->offset++;
        codepoint = rehex(re, 6);

        if (re->pattern[re->offset] == '}')
            re->offset++;

    }

    else
    {

        codepoint = rehex(re, (c == 'x') ? 2 : 4);

    }

    count = utf8_write(bytes, 4, codepoint);
    re->nodes[index].type = RE_CHAR;
    re->nodes[index].value = (count) ? (unsigned char)bytes[0] : 0;

    for (i = 1, last = index; i < count; i++)
    {

        unsigned int byte = renew(re, RE_CHAR);

        if (!byte)
            break;

        re->nodes[byte].value = (unsigned char)bytes[i];
        re->nodes[last].next = byte;
        last = byte;

    }

    return index;

}

static unsigned int recompilelook(struct js_regex *re)
{

    unsigned int look = renew(re, RE_LOOK);
    unsigned int alternative;

    if (!look)
        return 0;

    /* (?= and (?! look ahead, (?<= and (?<! look behind */
    re->offset++;

    if (re->pattern[re->offset] == '<')
    {

        re->nodes[look].value = LOOK_BEHIND;
        re->offset++;

    }

    re->nodes[look].negated = re->pattern[re->offset++] == '!';
    re->nodes[look].child = recompilegroup(re, 0);

    /* behind, every alternative has to end where the look started */
    for (alternative = (re->nodes[look].value == LOOK_BEHIND && re->nodes[look].child) ? re->nodes[re->nodes[look].child].child : 0; alternative; alternative = re->nodes[alternative].alternative)
    {

        unsigned int at = renew(re, RE_AT);
        unsigned int last = re->nodes[alternative].child;

        if (!at)
            break;

        if (!last)
        {

            re->nodes[alternative].child = at;

            continue;

        }

        while (re->nodes[last].next)
            last = re->nodes[last].next;

        re->nodes[last].next = at;

    }

    return look;

}

static unsigned int recompilesequence(struct js_regex *re)
{

    unsigned int first = 0;
    unsigned int last = 0;

    while (!re->failed && re->pattern[re->offset] && re->pattern[re->offset] != '|' && re->pattern[re->offset] != ')')
    {

        char c = re->pattern[re->offset++];
        unsigned int index;

        if (c == '(')
        {

            unsigned int capture = 0;

            if (re->pattern[re->offset] == '?' && (re->pattern[re->offset + 1] == '=' || re->pattern[re->offset + 1] == '!' || (re->pattern[re->offset + 1] == '<' && (re->pattern[re->offset + 2] == '=' || re->pattern[re->offset + 2] == '!'))))
            {

                index = recompilelook(re);

            }

            else
            {

                if (re->pattern[re->offset] == '?' && re->pattern[re->offset + 1] == ':')
                {

                    re->offset += 2;

                }

                else if (re->pattern[re->offset] == '?' && re->pattern[re->offset + 1] == '<')
                {

                    /* a named group is an ordinary capture whose name is remembered */
                    unsigned int start = re->offset + 2;
                    unsigned int end = start;

                    while (re->pattern[end] && re->pattern[end] != '>')
                        end++;

                    if (re->pattern[end] != '>' || re->groups >= JS_CAPTURES || re->namecount >= JS_CAPTURES)
                    {

                        re->failed = 1;

                        break;

                    }

                    re->names[re->namecount].start = start;
                    re->names[re->namecount].length = end - start;
                    re->names[re->namecount].group = re->groups;
                    re->namecount++;
                    re->offset = end + 1;
                    capture = re->groups++;

                }

                else if (re->pattern[re->offset] == '?')
                {

                    re->failed = 1;

                    break;

                }

                else if (re->groups < JS_CAPTURES)
                {

                    capture = re->groups++;

                }

                index = recompilegroup(re, capture);

            }

            if (re->pattern[re->offset] == ')')
                re->offset++;
            else
                re->failed = 1;

        }

        else
        {

            index = renew(re, RE_CHAR);

            if (!index)
                break;

            if (c == '.')
            {

                re->nodes[index].type = RE_ANY;

            }

            else if (c == '^' || c == '$')
            {

                re->nodes[index].type = (c == '^') ? RE_START : RE_END;

            }

            else if (c == '\\' && re->pattern[re->offset])
            {

                index = recompileescape(re, index);

            }

            else if (c == '[')
            {

                re->nodes[index].type = RE_CLASS;
                re->nodes[index].value = re->offset;

                if (re->pattern[re->offset] == '^')
                {

                    re->nodes[index].negated = 1;
                    re->offset++;

                }

                re->nodes[index].child = re->offset;

                if (re->pattern[re->offset] == ']')
                    re->offset++;

                while (re->pattern[re->offset] && re->pattern[re->offset] != ']')
                    re->offset += (re->pattern[re->offset] == '\\' && re->pattern[re->offset + 1]) ? 2 : 1;

                if (re->pattern[re->offset] == ']')
                    re->offset++;
                else
                    re->failed = 1;

            }

            else
            {

                re->nodes[index].value = (unsigned char)c;

            }

        }

        if (!index)
            break;

        requantifier(re, index);

        if (last)
            re->nodes[last].next = index;
        else
            first = index;

        /* an escape can be several nodes in a row, the next one follows the last of them */
        for (last = index; re->nodes[last].type == RE_CHAR && re->nodes[last].next; last = re->nodes[last].next);

    }

    return first;

}

static unsigned int recompilegroup(struct js_regex *re, unsigned int capture)
{

    unsigned int group = renew(re, RE_GROUP);
    unsigned int last = 0;

    if (!group)
        return 0;

    re->nodes[group].value = capture;

    while (!re->failed)
    {

        unsigned int alternative = renew(re, RE_ALTERNATIVE);

        if (!alternative)
            return 0;

        re->nodes[alternative].child = recompilesequence(re);

        if (last)
            re->nodes[last].alternative = alternative;
        else
            re->nodes[group].child = alternative;

        last = alternative;

        if (re->pattern[re->offset] != '|')
            break;

        re->offset++;

    }

    return group;

}

static char relower(char c)
{

    return (c >= 'A' && c <= 'Z') ? c + 32 : c;

}

static unsigned int iswordchar(char c)
{

    return cstring_isalpha(c) || cstring_isdigit(c) || c == '_';

}

static struct classitem reclassitem(char *pattern, unsigned int i)
{

    struct classitem item;
    char e;

    item.codepoint = (unsigned char)pattern[i];
    item.next = i + 1;
    item.escaped = 0;
    item.shorthand = 0;

    if (pattern[i] != '\\' || !pattern[i + 1])
        return item;

    e = pattern[i + 1];
    item.next = i + 2;
    item.escaped = 1;

    switch (e)
    {

    case 'd':
    case 'w':
    case 's':
    case 'D':
    case 'W':
    case 'S':
        item.shorthand = e;
        item.codepoint = 0;

        break;

    case 'n':
        item.codepoint = '\n';

        break;

    case 't':
        item.codepoint = '\t';

        break;

    case 'r':
        item.codepoint = '\r';

        break;

    case 'f':
        item.codepoint = '\f';

        break;

    case 'v':
        item.codepoint = '\v';

        break;

    case 'b':
        item.codepoint = '\b';

        break;

    case '0':
        item.codepoint = 0;

        break;

    case 'x':
    case 'u':
        {

            unsigned int braced = e == 'u' && pattern[item.next] == '{';
            unsigned int digits = (braced) ? 6 : (e == 'x') ? 2 : 4;
            unsigned int start = item.next + braced;
            unsigned int k;

            /* \xHH, \uHHHH and \u{H...} are a code point, anything shorter is the letter itself */
            for (k = 0, item.codepoint = 0; k < digits && hexdigit(pattern[start + k]) >= 0; k++)
                item.codepoint = item.codepoint * 16 + hexdigit(pattern[start + k]);

            if (!k || (!braced && k < digits))
            {

                item.codepoint = (unsigned char)e;

                break;

            }

            item.next = start + k + (braced && pattern[start + k] == '}');

        }

        break;

    default:
        item.codepoint = (unsigned char)e;
        item.escaped = 0;

        break;

    }

    return item;

}

static unsigned int reclass(struct js_regex *re, struct js_renode *node, char c)
{

    char *pattern = re->pattern;
    unsigned int byte = (unsigned char)c;
    unsigned int i = node->child;
    unsigned int first = 1;

    while (pattern[i] && (pattern[i] != ']' || first))
    {

        struct classitem low = reclassitem(pattern, i);
        struct classitem high;

        first = 0;
        i = low.next;

        if (low.shorthand)
        {

            char e = low.shorthand;

            if ((e == 'd' && cstring_isdigit(c)) || (e == 'w' && iswordchar(c)) || (e == 's' && isspace(c)) || (e == 'D' && !cstring_isdigit(c)) || (e == 'W' && !iswordchar(c)) || (e == 'S' && !isspace(c)))
                return 1;

            continue;

        }

        high = low;

        if (pattern[i] == '-' && pattern[i + 1] && pattern[i + 1] != ']')
        {

            high = reclassitem(pattern, i + 1);

            if (high.shorthand)
                high = low;
            else
                i = high.next;

        }

        /* strings are utf-8, so a code point past ascii from an escape matches any byte past ascii, unless it is only surrogates which utf-8 never holds */
        if ((low.escaped || high.escaped) && high.codepoint >= 0x80)
        {

            if (byte >= 0x80 && !(low.codepoint >= 0xD800 && high.codepoint <= 0xDFFF))
                return 1;

            if (low.codepoint >= 0x80)
                continue;

            high.codepoint = 0x7F;

        }

        if (byte >= low.codepoint && byte <= high.codepoint)
            return 1;

        if (re->ignorecase && high.codepoint < 0x80 && (unsigned char)relower(c) >= (unsigned char)relower(low.codepoint) && (unsigned char)relower(c) <= (unsigned char)relower(high.codepoint))
            return 1;

    }

    return 0;

}

static unsigned int rechar(struct js_regex *re, struct js_renode *node, char c)
{

    switch (node->type)
    {

    case RE_CHAR:
        return (re->ignorecase) ? relower(c) == relower((char)node->value) : c == (char)node->value;

    case RE_ANY:
        return c != '\n' || re->dotall;

    case RE_CLASS:
        return reclass(re, node, (re->ignorecase) ? relower(c) : c) != node->negated;

    case RE_DIGIT:
        return cstring_isdigit(c) != node->negated;

    case RE_WORD:
        return iswordchar(c) != node->negated;

    case RE_SPACE:
        return isspace(c) != node->negated;

    }

    return 0;

}

static int rematch(struct js_regex *re, unsigned int index, int position, struct frame *frame);

static int rerepeat(struct js_regex *re, unsigned int index, int position, unsigned int count, struct frame *frame);

static int reone(struct js_regex *re, unsigned int index, int position, unsigned int count, struct frame *frame)
{

    struct js_renode *node = &re->nodes[index];
    unsigned int alternative;

    for (alternative = node->child; alternative; alternative = re->nodes[alternative].alternative)
    {

        struct js_capture saved[JS_CAPTURES];
        struct frame inner;
        int result;

        buffer_copy(saved, re->captures, sizeof (struct js_capture) * JS_CAPTURES);

        inner.node = index;
        inner.count = count;
        inner.start = position;
        inner.parent = frame;
        result = rematch(re, re->nodes[alternative].child, position, &inner);

        if (result >= 0)
            return result;

        buffer_copy(re->captures, saved, sizeof (struct js_capture) * JS_CAPTURES);

    }

    return -1;

}

static int rerepeat(struct js_regex *re, unsigned int index, int position, unsigned int count, struct frame *frame)
{

    struct js_renode *node = &re->nodes[index];
    int result = -1;

    /* every character matched is a level of recursion, so long subjects give up instead of overflowing the stack */
    if (++re->steps > STEPLIMIT || re->depth >= REGEXDEPTH)
        return -1;

    re->depth++;

    /* a single character repeats in a loop, so only groups recurse per repetition */
    if (node->type != RE_GROUP)
    {

        unsigned int most = count;

        while (most < node->max && position + (int)(most - count) < re->length && rechar(re, node, re->text[position + most - count]))
            most++;

        if (node->lazy)
        {

            for (; count <= most && result < 0; count++)
            {

                if (count >= node->min)
                    result = rematch(re, node->next, position, frame);

                position++;

            }

        }

        else
        {

            for (; most + 1 > count && result < 0; most--)
            {

                if (most >= node->min)
                    result = rematch(re, node->next, position + (int)(most - count), frame);

            }

        }

        re->depth--;

        return result;

    }

    if (!node->lazy && count < node->max)
        result = reone(re, index, position, count, frame);

    if (result < 0 && count >= node->min)
        result = rematch(re, node->next, position, frame);

    if (result < 0 && node->lazy && count < node->max)
        result = reone(re, index, position, count, frame);

    re->depth--;

    return result;

}

static int rematch(struct js_regex *re, unsigned int index, int position, struct frame *frame)
{

    struct js_renode *node;

    if (!index)
    {

        struct js_renode *group;

        if (!frame)
            return position;

        group = &re->nodes[frame->node];

        if (group->value || frame->node == 1)
        {

            re->captures[group->value].start = frame->start;
            re->captures[group->value].end = position;

        }

        /* a repeated group that matched nothing stops repeating */
        if (position == frame->start)
            return (frame->count + 1 >= group->min) ? rematch(re, group->next, position, frame->parent) : -1;

        return rerepeat(re, frame->node, position, frame->count + 1, frame->parent);

    }

    node = &re->nodes[index];

    switch (node->type)
    {

    case RE_START:
        return (position == 0 || (re->multiline && re->text[position - 1] == '\n')) ? rematch(re, node->next, position, frame) : -1;

    case RE_END:
        return (position == re->length || (re->multiline && re->text[position] == '\n')) ? rematch(re, node->next, position, frame) : -1;

    case RE_AT:
        return (position == re->target) ? rematch(re, node->next, position, frame) : -1;

    case RE_BACKREF:
        {

            struct js_capture *capture = &re->captures[(node->value < JS_CAPTURES) ? node->value : 0];
            int length = (capture->start >= 0 && node->value) ? capture->end - capture->start : 0;
            int i;

            /* a group that took part matches its text again, one that did not matches nothing */
            if (position + length > re->length)
                return -1;

            for (i = 0; i < length; i++)
            {

                char a = re->text[capture->start + i];
                char b = re->text[position + i];

                if ((re->ignorecase) ? relower(a) != relower(b) : a != b)
                    return -1;

            }

            return rematch(re, node->next, position + length, frame);

        }

    case RE_LOOK:
        {

            int saved = re->target;
            int found = -1;
            int start;

            /* the look matches on its own from here, ahead from this position or behind ending at it */
            if (node->value == LOOK_BEHIND)
            {

                re->target = position;

                for (start = position; start >= 0 && found < 0 && re->steps <= STEPLIMIT; start--)
                    found = rematch(re, node->child, start, 0);

            }

            else
            {

                found = rematch(re, node->child, position, 0);

            }

            re->target = saved;

            return ((found >= 0) != node->negated) ? rematch(re, node->next, position, frame) : -1;

        }

    case RE_BOUNDARY:
    case RE_NOTBOUNDARY:
        {

            unsigned int before = position > 0 && iswordchar(re->text[position - 1]);
            unsigned int after = position < re->length && iswordchar(re->text[position]);

            return ((before != after) == (node->type == RE_BOUNDARY)) ? rematch(re, node->next, position, frame) : -1;

        }

    }

    return rerepeat(re, index, position, 0, frame);

}

static unsigned int recompile(struct js_regex *re, char *pattern, char *flags)
{

    unsigned int i;

    re->pattern = pattern;
    re->offset = 0;
    re->failed = 0;
    re->groups = 1;
    re->nodecount = 1;
    re->ignorecase = 0;
    re->multiline = 0;
    re->dotall = 0;
    re->namecount = 0;
    re->target = -1;

    for (i = 0; flags[i]; i++)
    {

        if (flags[i] == 'i')
            re->ignorecase = 1;

        if (flags[i] == 'm')
            re->multiline = 1;

        if (flags[i] == 's')
            re->dotall = 1;

    }

    recompilegroup(re, 0);

    if (re->pattern[re->offset])
        re->failed = 1;

    return !re->failed;

}

static int researchfrom(struct js_regex *re, char *text, int start)
{

    int position;

    re->text = text;
    re->length = cstring_length(text);
    re->steps = 0;
    re->depth = 0;

    for (position = start; position <= re->length; position++)
    {

        unsigned int i;

        for (i = 0; i < JS_CAPTURES; i++)
        {

            re->captures[i].start = -1;
            re->captures[i].end = -1;

        }

        if (rematch(re, 1, position, 0) >= 0)
            return position;

        if (re->steps > STEPLIMIT)
            break;

    }

    return -1;

}

static struct js_value matchresult(struct js_engine *js, struct js_regex *re)
{

    struct js_value result = newarray(js);
    struct js_value index = value(JS_NUMBER, re->captures[0].start);
    unsigned int i;

    for (i = 0; i < re->groups; i++)
    {

        struct js_value item = (re->captures[i].start >= 0) ? value(JS_STRING, addstring(js, re->text + re->captures[i].start, re->captures[i].end - re->captures[i].start)) : undefined();

        pusharray(js, &result, &item);

    }

    if (result.type == JS_OBJECT)
        putproperty(js, result.number, internstring(js, "index"), &index);

    /* named groups are also found by name in groups */
    if (result.type == JS_OBJECT && re->namecount)
    {

        struct js_value groups = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        for (i = 0; groups.number && i < re->namecount; i++)
        {

            struct js_value item = itemat(js, &result, re->names[i].group);

            putproperty(js, groups.number, intern(js, re->pattern + re->names[i].start, re->names[i].length), &item);

        }

        putproperty(js, result.number, internstring(js, "groups"), &groups);

    }

    return result;

}

static unsigned int expandreplacement(struct js_engine *js, struct js_regex *re, struct js_value *replacement, unsigned int result)
{

    char *text;
    unsigned int i;
    unsigned int start = 0;

    if (isfunction(js, replacement))
    {

        struct call call;
        struct js_value returned;

        initcall(&call, replacement, 0);

        /* a function gets the match, each group, where it was found and the whole text */
        for (i = 0; i < re->groups && call.count < ARGUMENTS - 2; i++)
            call.arguments[call.count++] = (re->captures[i].start >= 0) ? value(JS_STRING, addstring(js, re->text + re->captures[i].start, re->captures[i].end - re->captures[i].start)) : undefined();

        call.arguments[call.count++] = value(JS_NUMBER, re->captures[0].start);
        call.arguments[call.count++] = value(JS_STRING, addstring(js, re->text, re->length));
        returned = callfunction(js, &call);

        return concat(js, result, tostring(js, &returned));

    }

    text = getstring(js, tostring(js, replacement));

    /* $1 to $9 and $& put in what matched, $<name> a named group, and $$ is a dollar sign */
    for (i = 0; text[i]; i++)
    {

        unsigned int group = JS_CAPTURES;
        unsigned int skip = 2;

        if (text[i] != '$')
            continue;

        if (cstring_isdigit(text[i + 1]) || text[i + 1] == '&')
            group = (text[i + 1] == '&') ? 0 : (unsigned int)(text[i + 1] - '0');
        else if (text[i + 1] == '<' && re->namecount)
        {

            unsigned int end = i + 2;

            while (text[end] && text[end] != '>')
                end++;

            if (!text[end])
                continue;

            group = refindname(re, text + i + 2, end - i - 2);
            skip = end - i + 1;

        }

        else if (text[i + 1] != '$')
            continue;

        result = concat(js, result, addstring(js, getstring(js, tostring(js, replacement)) + start, i - start));

        if (text[i + 1] == '$')
            result = concat(js, result, internstring(js, "$"));
        else if (group < re->groups && re->captures[group].start >= 0)
            result = concat(js, result, addstring(js, re->text + re->captures[group].start, re->captures[group].end - re->captures[group].start));

        text = getstring(js, tostring(js, replacement));
        start = i + skip;
        i += skip - 1;

    }

    return concat(js, result, addstring(js, text + start, cstring_length(text + start)));

}

static struct js_value regexreplacein(struct js_engine *js, struct js_regex *re, struct js_value *subject, struct js_value *regex, struct js_value *replacement)
{

    unsigned int global = isglobal(js, regex);
    unsigned int result = internstring(js, "");
    unsigned int source = tostring(js, subject);
    int position = 0;

    if (!recompile(re, getstring(js, js->objects[regex->number].data), regexflags(js, regex)))
        return value(JS_STRING, source);

    while (position <= (int)cstring_length(getstring(js, source)) && !js->throwing)
    {

        int found = researchfrom(re, getstring(js, source), position);
        int end;

        if (found < 0)
            break;

        end = re->captures[0].end;
        result = concat(js, result, addstring(js, getstring(js, source) + position, found - position));
        re->text = getstring(js, source);
        result = expandreplacement(js, re, replacement, result);
        re->text = getstring(js, source);

        if (end == found)
        {

            if (found < (int)cstring_length(getstring(js, source)))
                result = concat(js, result, addstring(js, getstring(js, source) + found, 1));

            end = found + 1;

        }

        position = end;

        if (!global)
            break;

    }

    if (position < (int)cstring_length(getstring(js, source)))
        result = concat(js, result, addstring(js, getstring(js, source) + position, cstring_length(getstring(js, source) + position)));

    return value(JS_STRING, result);

}

static struct js_value regexreplace(struct js_engine *js, struct js_value *subject, struct js_value *regex, struct js_value *replacement)
{

    struct js_value result;

    /* a replacement callback can run another expression, each running one keeps its compiled form here */
    if (js->regexcount >= JS_REGEXNEST)
    {

        throwerror(js, NATIVE_TYPEERROR, "Regular expressions nested too deep");

        return undefined();

    }

    js->regexcount++;
    result = regexreplacein(js, &js->regexes[js->regexcount - 1], subject, regex, replacement);
    js->regexcount--;

    return result;

}

static struct js_value regexmatchin(struct js_engine *js, struct js_regex *re, struct js_value *subject, struct js_value *regex, unsigned int native)
{

    unsigned int source = tostring(js, subject);
    struct js_value lastindex = getproperty(js, regex, internstring(js, "lastIndex"));
    unsigned int global = isglobal(js, regex);
    int position = (global && native == NATIVE_EXEC) ? tonumber(js, &lastindex) : 0;
    struct js_value all = (global && native == NATIVE_MATCH) ? newarray(js) : value(JS_NULL, 0);
    int found;

    if (!recompile(re, getstring(js, js->objects[regex->number].data), regexflags(js, regex)))
    {

        throwerror(js, NATIVE_SYNTAXERROR, "Unsupported regular expression");

        return undefined();

    }

    while (position <= (int)cstring_length(getstring(js, source)) && (found = researchfrom(re, getstring(js, source), position)) >= 0)
    {

        struct js_value item;

        if (native == NATIVE_TEST)
            return value(JS_BOOLEAN, 1);

        if (native == NATIVE_SEARCH)
            return value(JS_NUMBER, found);

        if (!(global && native == NATIVE_MATCH))
        {

            if (global)
            {

                struct js_value next = value(JS_NUMBER, re->captures[0].end + (re->captures[0].end == found));

                setproperty(js, regex, internstring(js, "lastIndex"), &next);

            }

            return matchresult(js, re);

        }

        item = value(JS_STRING, addstring(js, getstring(js, source) + found, re->captures[0].end - found));

        pusharray(js, &all, &item);

        position = (re->captures[0].end > found) ? re->captures[0].end : found + 1;

    }

    if (native == NATIVE_EXEC && global)
    {

        struct js_value zero = value(JS_NUMBER, 0);

        setproperty(js, regex, internstring(js, "lastIndex"), &zero);

    }

    if (native == NATIVE_TEST)
        return value(JS_BOOLEAN, 0);

    if (native == NATIVE_SEARCH)
        return value(JS_NUMBER, -1);

    return (lengthof(js, &all)) ? all : value(JS_NULL, 0);

}

static struct js_value regexmatch(struct js_engine *js, struct js_value *subject, struct js_value *regex, unsigned int native)
{

    struct js_value result;

    /* a replacement callback can run another expression, each running one keeps its compiled form here */
    if (js->regexcount >= JS_REGEXNEST)
    {

        throwerror(js, NATIVE_TYPEERROR, "Regular expressions nested too deep");

        return undefined();

    }

    js->regexcount++;
    result = regexmatchin(js, &js->regexes[js->regexcount - 1], subject, regex, native);
    js->regexcount--;

    return result;

}

static struct js_value split(struct js_engine *js, struct js_value *self, struct js_value *first)
{

    struct js_value result = newarray(js);
    char *separator = getstring(js, tostring(js, first));
    unsigned int size = cstring_length(separator);
    unsigned int start = 0;
    unsigned int i;

    for (i = 0; getstring(js, self->number)[i]; i++)
    {

        struct js_value piece;

        if (size && !buffer_match(getstring(js, self->number) + i, separator, size))
            continue;

        piece = value(JS_STRING, addstring(js, getstring(js, self->number) + start, (size) ? i - start : 1));

        pusharray(js, &result, &piece);

        start = (size) ? i + size : i + 1;
        i = (size) ? i + size - 1 : i;

    }

    if (size)
    {

        struct js_value piece = value(JS_STRING, addstring(js, getstring(js, self->number) + start, cstring_length(getstring(js, self->number) + start)));

        pusharray(js, &result, &piece);

    }

    return result;

}

static struct js_value regexsplitin(struct js_engine *js, struct js_regex *re, struct js_value *subject, struct js_value *regex)
{

    struct js_value result = newarray(js);
    unsigned int source = tostring(js, subject);
    int position = 0;
    int from = 0;
    struct js_value piece;

    if (!recompile(re, getstring(js, js->objects[regex->number].data), regexflags(js, regex)))
        return result;

    while (position < (int)cstring_length(getstring(js, source)))
    {

        int found = researchfrom(re, getstring(js, source), position);

        if (found < 0)
            break;

        if (re->captures[0].end == found)
        {

            position = found + 1;

            if (found == from)
                continue;

        }

        piece = value(JS_STRING, addstring(js, getstring(js, source) + from, found - from));

        pusharray(js, &result, &piece);

        from = re->captures[0].end;
        position = (re->captures[0].end > found) ? re->captures[0].end : found + 1;

    }

    piece = value(JS_STRING, addstring(js, getstring(js, source) + from, cstring_length(getstring(js, source) + from)));

    pusharray(js, &result, &piece);

    return result;

}

static struct js_value regexsplit(struct js_engine *js, struct js_value *subject, struct js_value *regex)
{

    struct js_value result;

    /* a replacement callback can run another expression, each running one keeps its compiled form here */
    if (js->regexcount >= JS_REGEXNEST)
    {

        throwerror(js, NATIVE_TYPEERROR, "Regular expressions nested too deep");

        return undefined();

    }

    js->regexcount++;
    result = regexsplitin(js, &js->regexes[js->regexcount - 1], subject, regex);
    js->regexcount--;

    return result;

}

static void urlpart(struct js_engine *js, unsigned int object, char *name, char *text, unsigned int length)
{

    struct js_value part = value(JS_STRING, addstring(js, text, length));

    putproperty(js, object, internstring(js, name), &part);

}

static void spliturl(struct js_engine *js, unsigned int object, char *text, unsigned int length)
{

    unsigned int scheme = buffer_findbyte(text, length, ':');
    unsigned int host = (scheme + 2 < length && text[scheme + 1] == '/' && text[scheme + 2] == '/') ? scheme + 3 : scheme + 1;
    unsigned int path;
    unsigned int query;
    unsigned int fragment;
    unsigned int port;

    for (path = host; path < length && text[path] != '/' && text[path] != '?' && text[path] != '#'; path++);
    for (port = host; port < path && text[port] != ':'; port++);
    for (query = path; query < length && text[query] != '?' && text[query] != '#'; query++);
    for (fragment = query; fragment < length && text[fragment] != '#'; fragment++);

    urlpart(js, object, "href", text, length);
    urlpart(js, object, "protocol", text, (scheme < length) ? scheme + 1 : 0);
    urlpart(js, object, "host", text + host, path - host);
    urlpart(js, object, "hostname", text + host, port - host);
    urlpart(js, object, "port", text + port + 1, (port < path) ? path - port - 1 : 0);
    urlpart(js, object, "origin", text, path);
    urlpart(js, object, "pathname", (query > path) ? text + path : "/", (query > path) ? query - path : 1);
    urlpart(js, object, "search", (fragment - query > 1) ? text + query : "", (fragment - query > 1) ? fragment - query : 0);
    urlpart(js, object, "hash", (length - fragment > 1) ? text + fragment : "", (length - fragment > 1) ? length - fragment : 0);

}

static unsigned int removedots(char *text, unsigned int start, unsigned int length)
{

    unsigned int end = start;
    unsigned int out = start;
    unsigned int i = start;

    while (end < length && text[end] != '?' && text[end] != '#')
        end++;

    /* each segment after a slash is kept, dropped when it is a dot or dropped with the one before when it is two */
    while (i < end)
    {

        unsigned int next = i + 1;

        while (next < end && text[next] != '/')
            next++;

        if (next - i == 2 && text[i + 1] == '.')
        {

            if (next == end)
                text[out++] = '/';

        }

        else if (next - i == 3 && text[i + 1] == '.' && text[i + 2] == '.')
        {

            while (out > start && text[out - 1] != '/')
                out--;

            if (out > start)
                out--;

            if (next == end)
                text[out++] = '/';

        }

        else
        {

            unsigned int j;

            for (j = i; j < next; j++)
                text[out++] = text[j];

        }

        i = next;

    }

    for (i = end; i < length; i++)
        text[out++] = text[i];

    return out;

}

static struct js_value newurl(struct js_engine *js, struct js_value *address, struct js_value *base)
{

    char *text = js->text;
    char *href = getstring(js, tostring(js, address));
    char *root = (base->type != JS_UNDEFINED) ? getstring(js, tostring(js, base)) : "http://localhost/";
    unsigned int hreflength = cstring_length(href);
    unsigned int scheme = 0;
    unsigned int length = 0;
    unsigned int path;
    struct js_value url;
    struct js_value params;
    struct js_value search;
    struct js_value entries;

    if (!buffer_findbyte(root, cstring_length(root), ':') || buffer_findbyte(root, cstring_length(root), ':') == cstring_length(root))
        root = "http://localhost/";

    while (scheme < hreflength && href[scheme] != ':' && href[scheme] != '/' && href[scheme] != '?' && href[scheme] != '#')
        scheme++;

    /* an address with a scheme stands alone, anything else takes as much of the base as it does not replace */
    if (scheme && scheme < hreflength && href[scheme] == ':')
    {

        length = (hreflength < JS_TEXTSIZE) ? hreflength : JS_TEXTSIZE - 1;

        buffer_copy(text, href, length);

    }

    else
    {

        unsigned int rootlength = cstring_length(root);
        unsigned int start = buffer_findbyte(root, rootlength, ':') + 3;
        unsigned int end = start;

        while (end < rootlength && root[end] != '/' && root[end] != '?' && root[end] != '#')
            end++;

        if (href[0] == '/' && href[1] == '/')
        {

            end = start - 2;

        }

        else if (href[0] == '?' || href[0] == '#' || href[0] == '\0')
        {

            while (end < rootlength && root[end] != '#' && (href[0] != '?' || root[end] != '?'))
                end++;

        }

        else if (href[0] != '/')
        {

            unsigned int last = end;

            while (end < rootlength && root[end] != '?' && root[end] != '#')
            {

                if (root[end] == '/')
                    last = end + 1;

                end++;

            }

            end = (last > start) ? last : end;

        }

        if (end + hreflength + 2 >= JS_TEXTSIZE)
            return undefined();

        buffer_copy(text, root, end);

        length = end;

        if (href[0] != '/' && href[0] != '?' && href[0] != '#' && href[0] != '\0' && text[length - 1] != '/')
            text[length++] = '/';

        buffer_copy(text + length, href, hreflength);

        length += hreflength;

    }

    path = buffer_findbyte(text, length, ':') + 1;

    if (path + 1 < length && text[path] == '/' && text[path + 1] == '/')
    {

        path += 2;

        while (path < length && text[path] != '/' && text[path] != '?' && text[path] != '#')
            path++;

    }

    length = removedots(text, path, length);
    url = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    params = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

    if (!url.number || !params.number)
        return undefined();

    spliturl(js, url.number, text, length);
    addnative(js, url.number, "toString", NATIVE_URLHREF);
    addnative(js, url.number, "toJSON", NATIVE_URLHREF);

    /* the parameters are read from the address once, changing them does not change href */
    search = getproperty(js, &url, internstring(js, "search"));
    entries = paramsobject(js, &params);

    parseparams(js, &entries, getstring(js, search.number));
    putproperty(js, url.number, internstring(js, "searchParams"), &params);

    return url;

}

static void defineproperty(struct js_engine *js, struct js_value *target, unsigned int name, struct js_value *descriptor)
{

    struct js_value getter = getproperty(js, descriptor, internstring(js, "get"));
    struct js_value setter = getproperty(js, descriptor, internstring(js, "set"));

    if (isfunction(js, &getter) || isfunction(js, &setter))
    {

        if (isfunction(js, &getter))
            putaccessor(js, target->number, name, ACCESSOR_GET, &getter);

        if (isfunction(js, &setter))
            putaccessor(js, target->number, name, ACCESSOR_SET, &setter);

    }

    /* a descriptor without a value, like {writable: false}, keeps what is there */
    else if ((descriptor->type == JS_OBJECT && findproperty(js, descriptor->number, internstring(js, "value"))) || !findproperty(js, target->number, name))
    {

        struct js_value item = getproperty(js, descriptor, internstring(js, "value"));

        setproperty(js, target, name, &item);

    }

}

static unsigned int isthenable(struct js_engine *js, struct js_value *target)
{

    struct js_value then;

    if (target->type != JS_OBJECT)
        return 0;

    then = getproperty(js, target, internstring(js, "then"));

    return isfunction(js, &then);

}

static struct js_promise *promiseof(struct js_engine *js, unsigned int object)
{

    return &js->promises[js->objects[object].data];

}

static unsigned int ispromise(struct js_engine *js, struct js_value *target)
{

    return target->type == JS_OBJECT && js->objects[target->number].kind == KIND_PROMISE;

}

static unsigned int newpromise(struct js_engine *js)
{

    struct js_promise *promise;
    unsigned int object;

    /* a full table is counted so it shows, and the caller gets no promise */
    if (js->promisecount >= JS_PROMISES)
    {

        js->errors++;

        return 0;

    }

    object = newobject(js, KIND_PROMISE, js->promiseprototype, js->promisecount);

    if (!object)
        return 0;

    promise = &js->promises[js->promisecount++];
    promise->state = PROMISE_PENDING;
    promise->result = undefined();
    promise->reactions = 0;
    promise->values = 0;
    promise->remaining = 0;

    return object;

}

static void queuejob(struct js_engine *js, unsigned int kind, unsigned int reaction, unsigned int source, struct js_value *item)
{

    struct js_job *job;

    if (js->jobcount >= JS_JOBS)
    {

        js->errors++;

        return;

    }

    job = &js->jobs[(js->jobfirst + js->jobcount++) % JS_JOBS];
    job->kind = kind;
    job->reaction = reaction;
    job->source = source;

    copyvalue(&job->value, item);

}

static void settlepromise(struct js_engine *js, unsigned int object, unsigned int state, struct js_value *result)
{

    struct js_promise *promise = promiseof(js, object);
    struct js_value none = undefined();
    unsigned int reaction;

    if (promise->state != PROMISE_PENDING)
        return;

    promise->state = state;

    copyvalue(&promise->result, result);

    for (reaction = promise->reactions; reaction; reaction = js->reactions[reaction].next)
        queuejob(js, JOB_REACTION, reaction, object, &none);

    promise->reactions = 0;

}

static void addreaction(struct js_engine *js, unsigned int source, struct js_reaction *given)
{

    struct js_promise *promise = promiseof(js, source);
    struct js_value none = undefined();
    struct js_reaction *reaction;
    unsigned int last = promise->reactions;

    if (js->reactioncount >= JS_REACTIONS)
    {

        js->errors++;

        return;

    }

    reaction = &js->reactions[js->reactioncount];
    reaction->kind = given->kind;
    reaction->fulfilled = given->fulfilled;
    reaction->rejected = given->rejected;
    reaction->derived = given->derived;
    reaction->index = given->index;
    reaction->next = 0;

    if (promise->state != PROMISE_PENDING)
        queuejob(js, JOB_REACTION, js->reactioncount, source, &none);
    else if (!last)
        promise->reactions = js->reactioncount;
    else
    {

        /* reactions run in the order they were added */
        while (js->reactions[last].next)
            last = js->reactions[last].next;

        js->reactions[last].next = js->reactioncount;

    }

    js->reactioncount++;

}

static void resolvepromise(struct js_engine *js, unsigned int object, struct js_value *resolution)
{

    if (promiseof(js, object)->state != PROMISE_PENDING)
        return;

    if (resolution->type == JS_OBJECT && (unsigned int)resolution->number == object)
    {

        struct js_value error = newerror(js, NATIVE_TYPEERROR, "A promise cannot resolve to itself");

        settlepromise(js, object, PROMISE_REJECTED, &error);

    }

    else if (ispromise(js, resolution))
    {

        struct js_reaction adopt;

        adopt.kind = REACTION_ADOPT;
        adopt.fulfilled = 0;
        adopt.rejected = 0;
        adopt.derived = object;
        adopt.index = 0;

        addreaction(js, resolution->number, &adopt);

    }

    else if (isthenable(js, resolution))
    {

        queuejob(js, JOB_THENABLE, 0, object, resolution);

    }

    else
    {

        settlepromise(js, object, PROMISE_FULFILLED, resolution);

    }

}

static struct js_value promisevalue(struct js_engine *js, unsigned int state, struct js_value *result)
{

    unsigned int object = newpromise(js);

    if (!object)
        return undefined();

    if (state == PROMISE_FULFILLED)
        resolvepromise(js, object, result);
    else if (state == PROMISE_REJECTED)
        settlepromise(js, object, state, result);

    return value(JS_OBJECT, object);

}

static unsigned int topromise(struct js_engine *js, struct js_value *item)
{

    struct js_value created;

    if (ispromise(js, item))
        return item->number;

    created = promisevalue(js, PROMISE_FULFILLED, item);

    return (created.type == JS_OBJECT) ? (unsigned int)created.number : 0;

}

static struct js_value resolvingfunction(struct js_engine *js, unsigned int native, unsigned int object)
{

    struct js_value function = value(JS_OBJECT, newobject(js, KIND_NATIVE, 0, native));
    struct js_value promise = value(JS_OBJECT, object);

    if (!function.number)
        return undefined();

    putproperty(js, function.number, internstring(js, "@@promise"), &promise);

    return function;

}

static struct js_value callargument(struct js_engine *js, struct js_value *function, struct js_value *self, struct js_value *argument)
{

    struct call call;

    initcall(&call, function, self);

    if (argument)
    {

        copyvalue(&call.arguments[0], argument);

        call.count = 1;

    }

    return callfunction(js, &call);

}

static void gather(struct js_engine *js, unsigned int aggregate, unsigned int index, struct js_value *item)
{

    struct js_promise *promise = promiseof(js, aggregate);
    struct js_value values = value(JS_OBJECT, promise->values);

    setitem(js, &values, index, item);

    if (--promise->remaining == 0)
        settlepromise(js, aggregate, PROMISE_FULFILLED, &values);

}

static void runreaction(struct js_engine *js, struct js_job *job)
{

    struct js_reaction *reaction = &js->reactions[job->reaction];
    struct js_promise *source = promiseof(js, job->source);
    struct js_promise *derived = promiseof(js, reaction->derived);
    unsigned int fulfilled = source->state == PROMISE_FULFILLED;
    struct js_value result;
    struct js_value handler;

    copyvalue(&result, &source->result);

    switch (reaction->kind)
    {

    case REACTION_THEN:
    case REACTION_FINALLY:
        handler = value(JS_OBJECT, (reaction->kind == REACTION_FINALLY || fulfilled) ? reaction->fulfilled : reaction->rejected);

        if (!handler.number)
        {

            settlepromise(js, reaction->derived, source->state, &result);

            break;

        }

        handler = callargument(js, &handler, 0, (reaction->kind == REACTION_FINALLY) ? 0 : &result);

        if (js->throwing)
        {

            js->throwing = 0;

            settlepromise(js, reaction->derived, PROMISE_REJECTED, &js->thrown);

        }

        else if (reaction->kind == REACTION_FINALLY)
            settlepromise(js, reaction->derived, source->state, &result);
        else
            resolvepromise(js, reaction->derived, &handler);

        break;

    case REACTION_ADOPT:
    case REACTION_RACE:
        settlepromise(js, reaction->derived, source->state, &result);

        break;

    case REACTION_ALL:
        if (!fulfilled)
            settlepromise(js, reaction->derived, PROMISE_REJECTED, &result);
        else if (derived->state == PROMISE_PENDING)
            gather(js, reaction->derived, reaction->index, &result);

        break;

    case REACTION_ALLSETTLED:
        if (derived->state == PROMISE_PENDING)
        {

            struct js_value outcome = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value status = stringvalue(js, (fulfilled) ? "fulfilled" : "rejected");

            if (!outcome.number)
                break;

            putproperty(js, outcome.number, internstring(js, "status"), &status);
            putproperty(js, outcome.number, internstring(js, (fulfilled) ? "value" : "reason"), &result);
            gather(js, reaction->derived, reaction->index, &outcome);

        }

        break;

    case REACTION_ANY:
        if (fulfilled)
            settlepromise(js, reaction->derived, PROMISE_FULFILLED, &result);
        else if (derived->state == PROMISE_PENDING)
        {

            struct js_value values = value(JS_OBJECT, derived->values);

            setitem(js, &values, reaction->index, &result);

            if (--derived->remaining == 0)
            {

                struct js_value error = newerror(js, NATIVE_ERROR, "All promises were rejected");

                if (error.type == JS_OBJECT)
                    putproperty(js, error.number, internstring(js, "errors"), &values);

                settlepromise(js, reaction->derived, PROMISE_REJECTED, &error);

            }

        }

        break;

    }

}

static void runjob(struct js_engine *js, struct js_job *job)
{

    switch (job->kind)
    {

    case JOB_REACTION:
        runreaction(js, job);

        break;

    case JOB_THENABLE:
        {

            struct js_value then = getproperty(js, &job->value, internstring(js, "then"));
            struct js_value resolve = resolvingfunction(js, NATIVE_RESOLVEFUNCTION, job->source);
            struct js_value reject = resolvingfunction(js, NATIVE_REJECTFUNCTION, job->source);
            struct call call;

            initcall(&call, &then, &job->value);
            copyvalue(&call.arguments[0], &resolve);
            copyvalue(&call.arguments[1], &reject);

            call.count = 2;

            callfunction(js, &call);

            if (js->throwing)
            {

                js->throwing = 0;

                settlepromise(js, job->source, PROMISE_REJECTED, &js->thrown);

            }

        }

        break;

    case JOB_CALL:
        callargument(js, &job->value, 0, 0);

        if (js->throwing)
            js->errors++;

        break;

    }

    js->throwing = 0;
    js->suspended = 0;

}

static void runjobs(struct js_engine *js)
{

    unsigned int count;

    /* jobs queued by jobs run too, but a microtask loop that never ends is stopped */
    for (count = 0; js->jobcount && count < JOBCHAIN; count++)
    {

        struct js_job job;
        struct js_job *next = &js->jobs[js->jobfirst];

        job.kind = next->kind;
        job.reaction = next->reaction;
        job.source = next->source;

        copyvalue(&job.value, &next->value);

        js->jobfirst = (js->jobfirst + 1) % JS_JOBS;
        js->jobcount--;

        runjob(js, &job);

    }

}

static unsigned int runtimer(struct js_engine *js)
{

    struct js_value function;
    unsigned int steps = js->steps;

    if (js->timernext >= js->timercount)
        return 0;

    function = value(JS_OBJECT, js->timers[js->timernext++]);

    if (!function.number)
        return 1;

    js->steps = 0;
    js->throwing = 0;

    callargument(js, &function, 0, 0);

    if (js->throwing)
        js->errors++;

    js->throwing = 0;
    js->steps = steps;

    runjobs(js);

    return 1;

}

static struct js_value awaitvalue(struct js_engine *js, struct js_value *operand)
{

    struct js_value result;
    struct js_promise *promise;
    unsigned int object;
    unsigned int rounds;

    copyvalue(&result, operand);

    if (!ispromise(js, operand) && !isthenable(js, operand))
        return result;

    object = topromise(js, operand);

    if (!object)
        return undefined();

    promise = promiseof(js, object);

    /* there is no suspending, so the queued work runs here until the promise settles */
    for (rounds = 0; promise->state == PROMISE_PENDING && rounds < AWAITROUNDS; rounds++)
    {

        runjobs(js);

        if (promise->state == PROMISE_PENDING && !js->jobcount && !runtimer(js))
            break;

    }

    copyvalue(&result, &promise->result);

    if (promise->state == PROMISE_FULFILLED)
        return result;

    js->throwing = 1;

    /* a promise nothing can settle leaves the async function where it is, as a browser would */
    if (promise->state == PROMISE_PENDING)
    {

        js->suspended = 1;
        js->thrown = undefined();

    }

    else
    {

        copyvalue(&js->thrown, &promise->result);

    }

    return undefined();

}

static struct js_value asyncresult(struct js_engine *js, struct js_value *result)
{

    unsigned int object = newpromise(js);

    if (!object)
        return undefined();

    if (js->suspended)
    {

        js->suspended = 0;
        js->throwing = 0;

    }

    else if (js->throwing)
    {

        js->throwing = 0;

        settlepromise(js, object, PROMISE_REJECTED, &js->thrown);

    }

    else
    {

        resolvepromise(js, object, result);

    }

    return value(JS_OBJECT, object);

}

static struct js_value bodystring(struct js_engine *js, struct js_response *response)
{

    /* a body that does not fit is counted and left empty, as if nothing came back */
    if (js->stringcount + response->count + 1 > JS_STRINGSIZE)
    {

        js->errors++;

        return value(JS_STRING, internstring(js, ""));

    }

    return value(JS_STRING, addstring(js, response->data, response->count));

}

static struct js_response loadurl(struct js_engine *js, struct js_value *method, struct js_value *url, struct js_value *body, struct js_value *type)
{

    char *verb = (method->type == JS_STRING) ? getstring(js, method->number) : "GET";
    unsigned int length = cstring_length(verb);
    unsigned int text = (body->type > JS_NULL) ? tostring(js, body) : 0;
    struct js_request request;
    struct js_response response;

    response.data = 0;
    response.count = 0;
    response.status = 0;

    /* reading and posting are supported, other methods are requests that failed */
    if (!js->load || !((length == 3 && findword(verb, length, "get")) || (length == 4 && findword(verb, length, "post"))))
        return response;

    request.url = getstring(js, tostring(js, url));
    request.method = (length == 3) ? "GET" : "POST";
    request.body = (text) ? getstring(js, text) : "";
    request.count = (text) ? cstring_length(request.body) : 0;

    /* without a type of its own a body of form fields is a form, and any other is text */
    if (type->type == JS_STRING)
        request.type = getstring(js, type->number);
    else
        request.type = (body->type == JS_OBJECT) ? "application/x-www-form-urlencoded;charset=UTF-8" : "text/plain;charset=UTF-8";

    return js->load(&request);

}

static struct js_value contenttype(struct js_engine *js, struct js_value *headers)
{

    struct js_value type;

    if (headers->type != JS_OBJECT)
        return undefined();

    type = getproperty(js, headers, internstring(js, "Content-Type"));

    return (type.type == JS_STRING) ? type : getproperty(js, headers, internstring(js, "content-type"));

}

static struct js_value newresponse(struct js_engine *js, struct js_value *url, struct js_response *loaded)
{

    struct js_value response = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    struct js_value headers = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    struct js_value ok = value(JS_BOOLEAN, loaded->status >= 200 && loaded->status < 300);
    struct js_value no = value(JS_BOOLEAN, 0);
    struct js_value status = value(JS_NUMBER, loaded->status);
    struct js_value text = stringvalue(js, (ok.number) ? "OK" : "");
    struct js_value body;

    if (!response.number || !headers.number)
        return undefined();

    body = bodystring(js, loaded);

    addnative(js, headers.number, "get", NATIVE_HEADERSGET);
    addnative(js, headers.number, "has", NATIVE_ZERO);
    addnative(js, response.number, "text", NATIVE_RESPONSETEXT);
    addnative(js, response.number, "json", NATIVE_RESPONSEJSON);
    putproperty(js, response.number, internstring(js, "ok"), &ok);
    putproperty(js, response.number, internstring(js, "status"), &status);
    putproperty(js, response.number, internstring(js, "statusText"), &text);
    putproperty(js, response.number, internstring(js, "url"), url);
    putproperty(js, response.number, internstring(js, "redirected"), &no);
    putproperty(js, response.number, internstring(js, "bodyUsed"), &no);
    putproperty(js, response.number, internstring(js, "headers"), &headers);
    putproperty(js, response.number, internstring(js, "@@body"), &body);

    return response;

}

static struct js_value parsejson(struct js_engine *js, struct js_value *text)
{

    struct js_value parse = value(JS_OBJECT, js->natives[NATIVE_PARSE]);

    return callargument(js, &parse, 0, text);

}

static void firexhr(struct js_engine *js, struct js_value *xhr, char *type)
{

    char name[SELECTORSIZE];
    struct js_value event = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    struct js_value kind = stringvalue(js, type);
    struct js_value handler;
    struct js_value listeners;
    unsigned int i;

    if (!event.number)
        return;

    putproperty(js, event.number, internstring(js, "type"), &kind);
    putproperty(js, event.number, internstring(js, "target"), xhr);
    putproperty(js, event.number, internstring(js, "currentTarget"), xhr);

    name[cstring_write_fmt(name, SELECTORSIZE - 1, 0, "on%s", type)] = '\0';
    handler = getproperty(js, xhr, internstring(js, name));

    if (isfunction(js, &handler))
        callargument(js, &handler, xhr, &event);

    /* a handler that throws is counted, and the other handlers still run */
    if (js->throwing)
        js->errors++;

    js->throwing = 0;
    listeners = getproperty(js, xhr, internstring(js, "@@listeners"));

    for (i = 0; listeners.type == JS_OBJECT && i + 1 < lengthof(js, &listeners); i += 2)
    {

        struct js_value listened = itemat(js, &listeners, i);
        struct js_value function = itemat(js, &listeners, i + 1);

        if (!cstring_match(getstring(js, tostring(js, &listened)), type))
            continue;

        callargument(js, &function, xhr, &event);

        if (js->throwing)
            js->errors++;

        js->throwing = 0;

    }

}

static void finishxhr(struct js_engine *js, struct js_value *xhr)
{

    struct js_value status = getproperty(js, xhr, internstring(js, "@@status"));
    struct js_value body = getproperty(js, xhr, internstring(js, "@@body"));
    struct js_value kind = getproperty(js, xhr, internstring(js, "responseType"));
    struct js_value url = getproperty(js, xhr, internstring(js, "@@url"));
    struct js_value done = value(JS_NUMBER, 4);
    struct js_value text = stringvalue(js, (status.number >= 200 && status.number < 300) ? "OK" : "");
    struct js_value response;

    copyvalue(&response, &body);

    if (kind.type == JS_STRING && cstring_match(getstring(js, kind.number), "json"))
    {

        response = parsejson(js, &body);

        /* a body that is not json gives null, as it does in a browser */
        if (js->throwing)
            response = value(JS_NULL, 0);

        js->throwing = 0;

    }

    putproperty(js, xhr->number, internstring(js, "readyState"), &done);
    putproperty(js, xhr->number, internstring(js, "status"), &status);
    putproperty(js, xhr->number, internstring(js, "statusText"), &text);
    putproperty(js, xhr->number, internstring(js, "responseText"), &body);
    putproperty(js, xhr->number, internstring(js, "response"), &response);
    putproperty(js, xhr->number, internstring(js, "responseURL"), &url);
    firexhr(js, xhr, "readystatechange");
    firexhr(js, xhr, (status.number) ? "load" : "error");
    firexhr(js, xhr, "loadend");

}

static struct js_value combinepromises(struct js_engine *js, unsigned int kind, struct js_value *iterable)
{

    struct js_value list = listof(js, iterable);
    unsigned int count = lengthof(js, &list);
    unsigned int aggregate = newpromise(js);
    struct js_value values = newarray(js);
    struct js_promise *promise;
    unsigned int i;

    if (!aggregate || !values.number)
        return undefined();

    promise = promiseof(js, aggregate);
    promise->values = values.number;
    promise->remaining = count;

    for (i = 0; i < count; i++)
    {

        struct js_value item = itemat(js, &list, i);
        struct js_reaction reaction;
        unsigned int source = topromise(js, &item);

        if (!source)
            break;

        reaction.kind = kind;
        reaction.fulfilled = 0;
        reaction.rejected = 0;
        reaction.derived = aggregate;
        reaction.index = i;

        addreaction(js, source, &reaction);

    }

    if (!count && kind == REACTION_ANY)
    {

        struct js_value error = newerror(js, NATIVE_ERROR, "All promises were rejected");

        settlepromise(js, aggregate, PROMISE_REJECTED, &error);

    }

    else if (!count && kind != REACTION_RACE)
    {

        settlepromise(js, aggregate, PROMISE_FULFILLED, &values);

    }

    return value(JS_OBJECT, aggregate);

}

static unsigned int randomnumber(struct js_engine *js)
{

    /* xorshift, good enough for pages that only want some variety */
    js->seed ^= js->seed << 13;
    js->seed ^= js->seed >> 17;
    js->seed ^= js->seed << 5;

    return js->seed;

}

static struct js_value callmath(struct js_engine *js, unsigned int function, struct call *call)
{

    double x = toreal(js, &call->arguments[0]);
    double y = toreal(js, &call->arguments[1]);
    double result;
    unsigned int i;

    switch (function)
    {

    case MATH_FLOOR:
        return numbervalue(number_floor(x));

    case MATH_CEIL:
        return numbervalue(number_ceil(x));

    case MATH_ROUND:
        return numbervalue(number_round(x));

    case MATH_TRUNC:
        return numbervalue(number_trunc(x));

    case MATH_SIGN:
        return numbervalue((x > 0) ? 1 : (x < 0) ? -1 : x);

    case MATH_ABS:
        return numbervalue((x < 0) ? -x : x);

    case MATH_SQRT:
        return numbervalue(number_sqrt(x));

    case MATH_CBRT:
        if (x == 0 || !number_isfinite(x))
            return numbervalue(x);

        /* a root from logarithms, polished by one step of Newton */
        result = number_exp(number_log((x < 0) ? -x : x) / 3.0);
        result = (2.0 * result + ((x < 0) ? -x : x) / (result * result)) / 3.0;

        return numbervalue((x < 0) ? -result : result);

    case MATH_EXP:
        return numbervalue(number_exp(x));

    case MATH_LOG:
        return numbervalue(number_log(x));

    case MATH_LOG2:
        return numbervalue(number_log(x) / 0.6931471805599453);

    case MATH_LOG10:
        return numbervalue(number_log(x) / 2.302585092994046);

    case MATH_SIN:
        return numbervalue(number_sin(x));

    case MATH_COS:
        return numbervalue(number_cos(x));

    case MATH_TAN:
        return numbervalue(number_tan(x));

    case MATH_ASIN:
        return numbervalue(number_asin(x));

    case MATH_ACOS:
        return numbervalue(number_acos(x));

    case MATH_ATAN:
        return numbervalue(number_atan(x));

    case MATH_ATAN2:
        return numbervalue(number_atan2(x, y));

    case MATH_POW:
        return numbervalue(number_pow(x, y));

    case MATH_HYPOT:
        for (result = 0, i = 0; i < call->count; i++)
        {

            double value = toreal(js, &call->arguments[i]);

            result += value * value;

        }

        return numbervalue(number_sqrt(result));

    case MATH_RANDOM:
        return numbervalue((randomnumber(js) >> 1) / 2147483648.0);

    case MATH_MAX:
    case MATH_MIN:
        result = (function == MATH_MAX) ? -number_infinity() : number_infinity();

        for (i = 0; i < call->count; i++)
        {

            double value = toreal(js, &call->arguments[i]);

            if (number_isnan(value))
                return numbervalue(value);

            if ((function == MATH_MAX) ? value > result : value < result)
                result = value;

        }

        return numbervalue(result);

    }

    return numbervalue(number_nan());

}

static double parseint(char *text, int radix)
{

    double result = 0;
    unsigned int negative = 0;
    unsigned int digits = 0;

    while (isspace(text[0]))
        text++;

    if (text[0] == '-' || text[0] == '+')
    {

        negative = text[0] == '-';
        text++;

    }

    /* a 0x prefix means hexadecimal unless another radix was asked for */
    if ((radix == 0 || radix == 16) && text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
    {

        radix = 16;
        text += 2;

    }

    if (radix == 0)
        radix = 10;

    if (radix < 2 || radix > 36)
        return number_nan();

    for (; text[0]; text++, digits++)
    {

        char c = text[0];
        int digit = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'z') ? c - 'a' + 10 : (c >= 'A' && c <= 'Z') ? c - 'A' + 10 : 99;

        if (digit >= radix)
            break;

        result = result * radix + digit;

    }

    if (!digits)
        return number_nan();

    return (negative) ? -result : result;

}

static unsigned int localestring(struct js_engine *js, double number);

static unsigned int formatnumber(struct js_engine *js, unsigned int kind, double number, struct js_value *argument)
{

    char text[NUMBER_TEXTSIZE * 4];
    int digits = (argument->type == JS_UNDEFINED) ? -1 : number_toint32(toreal(js, argument));

    switch (kind)
    {

    case NATIVE_TOFIXED:
        number_fixed(number, (digits < 0) ? 0 : digits, text);

        break;

    case NATIVE_TOSTRING:
        number_radix(number, digits, text);

        break;

    case NATIVE_TOPRECISION:
        if (digits < 1 || !number_isfinite(number) || number == 0)
        {

            if (number == 0 && digits > 0)
                number_fixed(0, digits - 1, text);
            else
                number_format(number, text);

        }

        else
        {

            int exponent = (int)number_floor(number_log((number < 0) ? -number : number) / 2.302585092994046);

            /* precision decimals in all, written with a point unless the number is too big or small for it */
            if (exponent < -6 || exponent >= digits)
                number_format(number, text);
            else
                number_fixed(number, digits - 1 - exponent, text);

        }

        break;

    default:
        return localestring(js, number);

    }

    return internstring(js, text);

}

static unsigned int localegrouped(struct js_engine *js, double number, unsigned int decimals, unsigned int trim)
{

    char plain[NUMBER_TEXTSIZE * 4];
    char text[NUMBER_TEXTSIZE * 5];
    unsigned int length;
    unsigned int whole;
    unsigned int offset = 0;
    unsigned int start;
    unsigned int i;

    if (!number_isfinite(number))
        return realstring(js, number);

    /* the way en-US writes it: commas between groups of three digits, and decimals either all kept or trailing zeros dropped */
    length = number_fixed(number, decimals, plain);

    while (trim && decimals && length && plain[length - 1] == '0')
        length--;

    if (decimals && length && plain[length - 1] == '.')
        length--;

    plain[length] = '\0';
    start = (plain[0] == '-') ? 1 : 0;

    for (whole = start; whole < length && plain[whole] != '.'; whole++);

    for (i = 0; i < length; i++)
    {

        if (i > start && i < whole && (whole - i) % 3 == 0)
            text[offset++] = ',';

        text[offset++] = plain[i];

    }

    text[offset] = '\0';

    return internstring(js, text);

}

static unsigned int localestring(struct js_engine *js, double number)
{

    return localegrouped(js, number, 3, 1);

}

static int comparestrings(char *a, char *b)
{

    while (a[0] && a[0] == b[0])
    {

        a++;
        b++;

    }

    return (unsigned char)a[0] - (unsigned char)b[0];

}

static struct js_value newsignal(struct js_engine *js, unsigned int aborted)
{

    struct js_value signal = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    struct js_value state = value(JS_BOOLEAN, aborted);

    if (!signal.number)
        return signal;

    putproperty(js, signal.number, internstring(js, "aborted"), &state);
    addnative(js, signal.number, "addEventListener", NATIVE_NOOP);
    addnative(js, signal.number, "removeEventListener", NATIVE_NOOP);
    addnative(js, signal.number, "throwIfAborted", NATIVE_NOOP);

    return signal;

}

static struct js_value newevent(struct js_engine *js, unsigned int name)
{

    struct js_property *prototype = findproperty(js, js->natives[NATIVE_EVENT], internstring(js, "prototype"));
    struct js_value event = value(JS_OBJECT, newobject(js, KIND_PLAIN, (prototype && prototype->value.type == JS_OBJECT) ? (unsigned int)prototype->value.number : 0, 0));
    struct js_value type = value(JS_STRING, name);
    struct js_value yes = value(JS_BOOLEAN, 1);
    struct js_value no = value(JS_BOOLEAN, 0);

    if (!event.number)
        return event;

    putproperty(js, event.number, internstring(js, "type"), &type);
    putproperty(js, event.number, internstring(js, "bubbles"), &yes);
    putproperty(js, event.number, internstring(js, "cancelable"), &yes);
    putproperty(js, event.number, internstring(js, "defaultPrevented"), &no);
    putproperty(js, event.number, internstring(js, "cancelBubble"), &no);
    addnative(js, event.number, "preventDefault", NATIVE_PREVENTDEFAULT);
    addnative(js, event.number, "stopPropagation", NATIVE_STOPPROPAGATION);
    addnative(js, event.number, "stopImmediatePropagation", NATIVE_STOPIMMEDIATE);

    return event;

}

static void flatten(struct js_engine *js, struct js_value *result, struct js_value *array, unsigned int depth, unsigned int level)
{

    unsigned int length = lengthof(js, array);
    unsigned int i;

    for (i = 0; i < length && !js->throwing; i++)
    {

        struct js_value item = itemat(js, array, i);

        /* every item is a step, as arrays that share an array can multiply the work */
        if (++js->steps > STEPLIMIT)
        {

            throwerror(js, NATIVE_RANGEERROR, "Script took too long");

            return;

        }

        if (depth > level && item.type == JS_OBJECT && js->objects[item.number].kind == KIND_ARRAY)
        {

            if (level >= FLATDEPTH)
            {

                throwerror(js, NATIVE_RANGEERROR, "Too much recursion");

                return;

            }

            flatten(js, result, &item, depth, level + 1);

        }

        else
        {

            pusharray(js, result, &item);

        }

    }

}

static struct js_value copyarray(struct js_engine *js, struct js_value *array)
{

    struct js_value result = newarray(js);
    unsigned int length = lengthof(js, array);
    unsigned int i;

    for (i = 0; i < length; i++)
    {

        struct js_value item = itemat(js, array, i);

        pusharray(js, &result, &item);

    }

    return result;

}

static unsigned int codepointat(char *text, unsigned int index, unsigned int *codepoint)
{

    unsigned int length = cstring_length(text);
    unsigned int offset = 0;

    /* strings are kept as utf-8, so an index counts characters rather than bytes */
    while (offset < length)
    {

        unsigned int size = utf8_read(text + offset, length - offset, codepoint);

        if (!size)
            return 0;

        if (!index--)
            return 1;

        offset += size;

    }

    return 0;

}

static unsigned int encodeuri(struct js_engine *js, char *text, unsigned int mode)
{

    unsigned int start = js->stringcount;
    unsigned int length = cstring_length(text);
    unsigned int i;

    /* letters, digits and -_.!~*'() stay, a whole uri keeps the characters that build it, and a form writes space as + */
    if (start + length * 3 + 1 > JS_STRINGSIZE)
        return internstring(js, "");

    for (i = 0; i < length; i++)
    {

        unsigned char c = text[i];

        if (cstring_isalpha(c) || cstring_isdigit(c) || (c && buffer_findbyte("-_.!~*'()", 9, c) < 9) || (mode == ENCODE_URI && c && buffer_findbyte(";,/?:@&=+$#", 11, c) < 11))
        {

            js->strings[js->stringcount++] = c;

        }

        else if (mode == ENCODE_FORM && c == ' ')
        {

            js->strings[js->stringcount++] = '+';

        }

        else
        {

            js->strings[js->stringcount++] = '%';
            js->strings[js->stringcount++] = "0123456789ABCDEF"[c >> 4];
            js->strings[js->stringcount++] = "0123456789ABCDEF"[c & 15];

        }

    }

    js->strings[js->stringcount++] = '\0';

    return start;

}

static unsigned int decodeuri(struct js_engine *js, char *text)
{

    unsigned int start = js->stringcount;
    unsigned int length = cstring_length(text);
    unsigned int i;

    if (start + length + 1 > JS_STRINGSIZE)
        return internstring(js, "");

    for (i = 0; i < length; i++)
    {

        if (text[i] == '%' && i + 2 < length && hexdigit(text[i + 1]) >= 0 && hexdigit(text[i + 2]) >= 0)
        {

            js->strings[js->stringcount++] = (char)(hexdigit(text[i + 1]) * 16 + hexdigit(text[i + 2]));
            i += 2;

        }

        else
        {

            js->strings[js->stringcount++] = text[i];

        }

    }

    js->strings[js->stringcount++] = '\0';

    return start;

}

static unsigned int base64(struct js_engine *js, char *text, unsigned int encode)
{

    char *alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    unsigned int start = js->stringcount;
    unsigned int length = cstring_length(text);
    unsigned int bits = 0;
    unsigned int count = 0;
    unsigned int i;

    if (start + length * 2 + 4 > JS_STRINGSIZE)
        return internstring(js, "");

    /* six bits per character one way, eight bits per byte the other */
    for (i = 0; i < length; i++)
    {

        unsigned int digit = (encode) ? (unsigned char)text[i] : buffer_findbyte(alphabet, 64, text[i]);

        if (!encode && digit >= 64)
            continue;

        bits = (bits << ((encode) ? 8 : 6)) | digit;
        count += (encode) ? 8 : 6;

        while (count >= ((encode) ? 6 : 8))
        {

            count -= (encode) ? 6 : 8;
            js->strings[js->stringcount++] = (encode) ? alphabet[(bits >> count) & 63] : (char)((bits >> count) & 255);

        }

    }

    if (encode && count)
        js->strings[js->stringcount++] = alphabet[(bits << (6 - count)) & 63];

    while (encode && (js->stringcount - start) % 4)
        js->strings[js->stringcount++] = '=';

    js->strings[js->stringcount++] = '\0';

    return start;

}

static struct js_value deepclone(struct js_engine *js, unsigned int base, struct js_value *item)
{

    struct js_value result;
    struct js_value keys;
    unsigned int i;

    copyvalue(&result, item);

    /* plain objects and arrays are copied all the way down, anything else is shared */
    if (item->type != JS_OBJECT || js->throwing || (js->objects[item->number].kind != KIND_PLAIN && js->objects[item->number].kind != KIND_ARRAY))
        return result;

    /* an object met again, through a cycle or a second reference, gets the copy already made */
    for (i = base; i < js->clonecount; i++)
    {

        if (js->cloneoriginals[i] == item->number)
            return value(JS_OBJECT, js->clonecopies[i]);

    }

    if (js->clonecount >= JS_CLONES)
    {

        throwerror(js, NATIVE_RANGEERROR, "Value too large to clone");

        return result;

    }

    result = (js->objects[item->number].kind == KIND_ARRAY) ? newarray(js) : value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

    if (result.type != JS_OBJECT || !result.number)
        return result;

    js->cloneoriginals[js->clonecount] = item->number;
    js->clonecopies[js->clonecount] = result.number;
    js->clonecount++;

    if (js->objects[item->number].kind == KIND_ARRAY)
    {

        for (i = 0; i < lengthof(js, item) && !js->throwing; i++)
        {

            struct js_value element = itemat(js, item, i);
            struct js_value copy = deepclone(js, base, &element);

            pusharray(js, &result, &copy);

        }

        return result;

    }

    keys = keysof(js, item->number, 0);

    for (i = 0; i < lengthof(js, &keys) && !js->throwing; i++)
    {

        struct js_value name = itemat(js, &keys, i);
        struct js_value element = getproperty(js, item, name.number);
        struct js_value copy = deepclone(js, base, &element);

        putproperty(js, result.number, name.number, &copy);

    }

    return result;

}

static struct js_value structuredclone(struct js_engine *js, struct js_value *item)
{

    /* a getter may clone while a clone runs, so each clone only looks at the entries it made */
    unsigned int base = js->clonecount;
    struct js_value result = deepclone(js, base, item);

    js->clonecount = base;

    return result;

}

static double dateargument(struct js_engine *js, struct call *call, unsigned int start)
{

    double parts[7] = {1970, 0, 1, 0, 0, 0, 0};
    unsigned int i;

    /* year, month and on, where a missing day is the first and missing times are zero */
    for (i = 0; i < 7 && start + i < call->count; i++)
        parts[i] = toreal(js, &call->arguments[start + i]);

    if (parts[0] >= 0 && parts[0] <= 99 && parts[0] == number_floor(parts[0]))
        parts[0] += 1900;

    return date_make(parts[0], parts[1], parts[2], parts[3], parts[4], parts[5], parts[6]);

}

static struct js_value makedate(struct js_engine *js, struct call *call)
{

    struct js_value *self = &call->self;
    struct js_value time;
    char text[DATE_TEXTSIZE];

    /* called without new, Date gives the present as a string */
    if (self->type != JS_OBJECT || js->objects[self->number].parent != js->date || findproperty(js, self->number, internstring(js, "@@time")))
    {

        date_format(js->now, DATE_STRING, text);

        return value(JS_STRING, internstring(js, text));

    }

    if (!call->count)
        time = numbervalue(js->now);
    else if (call->count > 1)
        time = numbervalue(dateargument(js, call, 0));
    else if (call->arguments[0].type == JS_STRING)
        time = numbervalue(date_parse(getstring(js, call->arguments[0].number)));
    else if (call->arguments[0].type == JS_OBJECT && findproperty(js, call->arguments[0].number, internstring(js, "@@time")))
        time = numbervalue(timeof(js, &call->arguments[0]));
    else
        time = numbervalue(number_trunc(toreal(js, &call->arguments[0])));

    putproperty(js, self->number, internstring(js, "@@time"), &time);

    return call->self;

}

static struct js_value calldate(struct js_engine *js, unsigned int method, struct call *call)
{

    struct datemethod *entry = &datemethods[method];
    double time = timeof(js, &call->self);
    struct date_parts parts;
    struct js_value result;
    char text[DATE_TEXTSIZE];

    switch (entry->kind)
    {

    case DATE_TIME:
        return numbervalue(time);

    case DATE_ZONE:
        return value(JS_NUMBER, 0);

    case DATE_SHOW:
        if (entry->field == DATE_ISO && number_isnan(time))
        {

            throwerror(js, NATIVE_RANGEERROR, "Invalid time value");

            return undefined();

        }

        date_format(time, entry->field, text);

        return value(JS_STRING, internstring(js, text));

    case DATE_SETTIME:
        result = numbervalue(number_trunc(toreal(js, &call->arguments[0])));

        break;

    case DATE_GET:
        if (number_isnan(time))
            return numbervalue(time);

        parts = date_split(time);

        switch (entry->field)
        {

        case FIELD_YEAR:
            return value(JS_NUMBER, parts.year);

        case FIELD_SHORTYEAR:
            return value(JS_NUMBER, parts.year - 1900);

        case FIELD_MONTH:
            return value(JS_NUMBER, parts.month);

        case FIELD_DAY:
            return value(JS_NUMBER, parts.day);

        case FIELD_WEEKDAY:
            return value(JS_NUMBER, parts.weekday);

        case FIELD_HOURS:
            return value(JS_NUMBER, parts.hours);

        case FIELD_MINUTES:
            return value(JS_NUMBER, parts.minutes);

        case FIELD_SECONDS:
            return value(JS_NUMBER, parts.seconds);

        }

        return value(JS_NUMBER, parts.milliseconds);

    default:
        {

            double fields[7];
            unsigned int i;

            parts = date_split((number_isnan(time)) ? 0 : time);
            fields[0] = parts.year;
            fields[1] = parts.month;
            fields[2] = parts.day;
            fields[3] = parts.hours;
            fields[4] = parts.minutes;
            fields[5] = parts.seconds;
            fields[6] = parts.milliseconds;

            /* a setter takes its field and, when given, the ones after it, like setHours(h, m, s, ms) */
            for (i = 0; i < call->count; i++)
            {

                unsigned int field = ((entry->field >= FIELD_HOURS) ? entry->field - 1 : entry->field) + i;

                if (field < 7)
                    fields[field] = toreal(js, &call->arguments[i]);

            }

            result = numbervalue(date_make(fields[0], fields[1], fields[2], fields[3], fields[4], fields[5], fields[6]));

        }

        break;

    }

    if (call->self.type == JS_OBJECT)
        putproperty(js, call->self.number, internstring(js, "@@time"), &result);

    return result;

}

static struct js_value paramsof(struct js_engine *js, struct js_value *params)
{

    struct js_value entries = getproperty(js, params, internstring(js, "@@entries"));

    if (entries.type != JS_OBJECT)
    {

        entries = newarray(js);

        if (params->type == JS_OBJECT)
            putproperty(js, params->number, internstring(js, "@@entries"), &entries);

    }

    return entries;

}

static void addparam(struct js_engine *js, struct js_value *entries, unsigned int key, unsigned int text)
{

    struct js_value pair = newarray(js);
    struct js_value name = value(JS_STRING, internstring(js, getstring(js, key)));
    struct js_value item = value(JS_STRING, text);

    pusharray(js, &pair, &name);
    pusharray(js, &pair, &item);
    pusharray(js, entries, &pair);

}

static unsigned int decodeparam(struct js_engine *js, char *text, unsigned int length)
{

    char *copy = getstring(js, addstring(js, text, length));
    unsigned int i;

    /* in a query a plus is a space */
    for (i = 0; copy[i]; i++)
    {

        if (copy[i] == '+')
            copy[i] = ' ';

    }

    return decodeuri(js, copy);

}

static void parseparams(struct js_engine *js, struct js_value *entries, char *text)
{

    unsigned int start = (text[0] == '?') ? 1 : 0;
    unsigned int length = cstring_length(text);

    while (start < length)
    {

        unsigned int end = start + buffer_findbyte(text + start, length - start, '&');
        unsigned int equals = start + buffer_findbyte(text + start, end - start, '=');

        if (end > start)
            addparam(js, entries, decodeparam(js, text + start, equals - start), (equals < end) ? decodeparam(js, text + equals + 1, end - equals - 1) : internstring(js, ""));

        start = end + 1;

    }

}

static void collectform(struct js_engine *js, struct js_value *entries, unsigned int form)
{

    unsigned int node;

    /* every named field of the form, with checkboxes and radios only when checked */
    for (node = html_next(js->document, form, form); node; node = html_next(js->document, node, form))
    {

        char *name = html_getattribute(js->document, node, "name");
        char *type = html_getattribute(js->document, node, "type");
        char *text = html_getattribute(js->document, node, "value");
        unsigned int tag = js->document->nodes[node].tag;

        if (!name || (tag != HTML_TAG_INPUT && tag != HTML_TAG_SELECT && tag != HTML_TAG_TEXTAREA))
            continue;

        if (type && (cstring_match(type, "checkbox") || cstring_match(type, "radio")) && !html_getattribute(js->document, node, "checked"))
            continue;

        if (type && (cstring_match(type, "submit") || cstring_match(type, "button") || cstring_match(type, "file")))
            continue;

        addparam(js, entries, internstring(js, name), internstring(js, (text) ? text : ""));

    }

}

static struct js_value paramsobject(struct js_engine *js, struct js_value *params)
{

    unsigned int i;

    for (i = 0; i < PARAMSMETHODS; i++)
        addnative(js, params->number, paramsmethods[i].name, paramsmethods[i].native);

    return paramsof(js, params);

}

static struct js_value newparams(struct js_engine *js, struct call *call, unsigned int form)
{

    struct js_value params = (call->self.type == JS_OBJECT) ? call->self : value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    struct js_value *source = &call->arguments[0];
    struct js_value entries;
    unsigned int i;

    if (params.type != JS_OBJECT || !params.number)
        return undefined();

    entries = paramsobject(js, &params);

    /* made from a query string, an object, a list of pairs or, for FormData, a form */
    if (form && nodeof(js, source))
        collectform(js, &entries, nodeof(js, source));
    else if (source->type == JS_STRING)
        parseparams(js, &entries, getstring(js, source->number));
    else if (source->type == JS_OBJECT && js->objects[source->number].kind == KIND_ARRAY)
    {

        for (i = 0; i < lengthof(js, source); i++)
        {

            struct js_value pair = itemat(js, source, i);
            struct js_value key = itemat(js, &pair, 0);
            struct js_value item = itemat(js, &pair, 1);

            addparam(js, &entries, tostring(js, &key), tostring(js, &item));

        }

    }

    else if (source->type == JS_OBJECT)
    {

        struct js_value keys = keysof(js, source->number, 0);

        for (i = 0; i < lengthof(js, &keys); i++)
        {

            struct js_value key = itemat(js, &keys, i);
            struct js_value item = getproperty(js, source, key.number);

            addparam(js, &entries, key.number, tostring(js, &item));

        }

    }

    return params;

}

static struct js_value callparams(struct js_engine *js, unsigned int native, struct call *call)
{

    struct js_value entries = paramsof(js, &call->self);
    struct js_value result = (native == NATIVE_PARAMSGET) ? value(JS_NULL, 0) : (native == NATIVE_PARAMSHAS) ? value(JS_BOOLEAN, 0) : newarray(js);
    unsigned int key = internstring(js, getstring(js, tostring(js, &call->arguments[0])));
    unsigned int length = lengthof(js, &entries);
    unsigned int found = 0;
    unsigned int i;

    if (native == NATIVE_PARAMSAPPEND)
    {

        addparam(js, &entries, key, tostring(js, &call->arguments[1]));

        return undefined();

    }

    if (native == NATIVE_PARAMSSET || native == NATIVE_PARAMSDELETE)
    {

        /* the pairs are built again without the name, and set puts it back once at its first place */
        struct js_value kept = newarray(js);

        for (i = 0; i < length; i++)
        {

            struct js_value pair = itemat(js, &entries, i);
            struct js_value name = itemat(js, &pair, 0);

            if (name.number != (int)key)
                pusharray(js, &kept, &pair);
            else if (native == NATIVE_PARAMSSET && !found++)
                addparam(js, &kept, key, tostring(js, &call->arguments[1]));

        }

        if (native == NATIVE_PARAMSSET && !found)
            addparam(js, &kept, key, tostring(js, &call->arguments[1]));

        if (call->self.type == JS_OBJECT)
            putproperty(js, call->self.number, internstring(js, "@@entries"), &kept);

        return undefined();

    }

    if (native == NATIVE_PARAMSTOSTRING)
        result = value(JS_STRING, internstring(js, ""));

    for (i = 0; i < length && !js->throwing; i++)
    {

        struct js_value pair = itemat(js, &entries, i);
        struct js_value name = itemat(js, &pair, 0);
        struct js_value item = itemat(js, &pair, 1);

        switch (native)
        {

        case NATIVE_PARAMSGET:
            if (name.number == (int)key)
                return item;

            break;

        case NATIVE_PARAMSHAS:
            if (name.number == (int)key)
                return value(JS_BOOLEAN, 1);

            break;

        case NATIVE_PARAMSGETALL:
            if (name.number == (int)key)
                pusharray(js, &result, &item);

            break;

        case NATIVE_PARAMSENTRIES:
            pusharray(js, &result, &pair);

            break;

        case NATIVE_PARAMSKEYS:
            pusharray(js, &result, &name);

            break;

        case NATIVE_PARAMSVALUES:
            pusharray(js, &result, &item);

            break;

        case NATIVE_PARAMSFOREACH:
            {

                struct call each;

                initcall(&each, &call->arguments[0], 0);
                copyvalue(&each.arguments[0], &item);
                copyvalue(&each.arguments[1], &name);
                copyvalue(&each.arguments[2], &call->self);

                each.count = 3;

                callfunction(js, &each);

            }

            break;

        case NATIVE_PARAMSTOSTRING:
            {

                unsigned int encodedname = encodeuri(js, getstring(js, name.number), ENCODE_FORM);
                unsigned int encodeditem = encodeuri(js, getstring(js, item.number), ENCODE_FORM);

                result.number = concat(js, concat(js, concat(js, (i) ? concat(js, result.number, internstring(js, "&")) : result.number, encodedname), internstring(js, "=")), encodeditem);

            }

            break;

        }

    }

    return result;

}

static unsigned int intlnumber(struct js_engine *js, struct js_value *format, double number)
{

    struct js_value options = getproperty(js, format, internstring(js, "@@options"));
    struct js_value style = (options.type == JS_OBJECT) ? getproperty(js, &options, internstring(js, "style")) : undefined();
    struct js_value fraction = (options.type == JS_OBJECT) ? getproperty(js, &options, internstring(js, "maximumFractionDigits")) : undefined();
    char *kind = (style.type == JS_STRING) ? getstring(js, style.number) : "decimal";

    /* currency is written in dollars with cents, percent as a whole number of percent, and the rest grouped */
    if (cstring_match(kind, "currency"))
        return concat(js, internstring(js, (number < 0) ? "-$" : "$"), localegrouped(js, (number < 0) ? -number : number, 2, 0));

    if (cstring_match(kind, "percent"))
        return concat(js, localegrouped(js, number * 100, (fraction.type == JS_UNDEFINED) ? 0 : tonumber(js, &fraction), 1), internstring(js, "%"));

    return localegrouped(js, number, (fraction.type == JS_UNDEFINED) ? 3 : tonumber(js, &fraction), 1);

}

static unsigned int canvasnode(struct js_engine *js, struct js_value *context)
{

    struct js_value canvas = getproperty(js, context, internstring(js, "canvas"));

    return nodeof(js, &canvas);

}

static double canvasnumber(struct js_engine *js, struct js_value *context, char *name)
{

    struct js_value item = getproperty(js, context, internstring(js, name));

    return toreal(js, &item);

}

static void getmatrix(struct js_engine *js, struct js_value *context, double *matrix)
{

    struct js_value stored = getproperty(js, context, internstring(js, "@@matrix"));
    unsigned int i;

    /* without a transform yet the matrix is the identity */
    for (i = 0; i < 6; i++)
    {

        struct js_value item = (stored.type == JS_OBJECT) ? itemat(js, &stored, i) : numbervalue((i == 0 || i == 3) ? 1 : 0);

        matrix[i] = toreal(js, &item);

    }

}

static void setmatrix(struct js_engine *js, struct js_value *context, double *matrix)
{

    struct js_value stored = newarray(js);
    unsigned int i;

    for (i = 0; i < 6; i++)
    {

        struct js_value item = numbervalue(matrix[i]);

        pusharray(js, &stored, &item);

    }

    putproperty(js, context->number, internstring(js, "@@matrix"), &stored);

}

static unsigned int canvascolor(struct js_engine *js, struct js_value *context, char *name)
{

    struct js_value style = getproperty(js, context, internstring(js, name));
    double alpha = canvasnumber(js, context, "globalAlpha");
    struct css_color color;
    unsigned int value;

    /* a gradient or pattern paints in the first color it was given */
    if (style.type == JS_OBJECT)
        style = getproperty(js, &style, internstring(js, "@@color"));

    color = css_parsecolor(getstring(js, tostring(js, &style)), cstring_length(getstring(js, tostring(js, &style))));
    value = (color.valid) ? color.value : 0xFF000000;

    if (alpha >= 0 && alpha < 1)
        value = (value & 0x00FFFFFF) | ((unsigned int)((value >> 24) * alpha) << 24);

    return value;

}

static void recordcanvas(struct js_engine *js, unsigned int node, unsigned int op, unsigned int color, double *values)
{

    struct js_canvasop *entry;
    unsigned int i;

    if (!node || js->canvasopcount >= JS_CANVASOPS)
        return;

    entry = &js->canvasops[js->canvasopcount++];
    entry->node = node;
    entry->op = op;
    entry->color = color;

    for (i = 0; i < 6; i++)
        entry->a[i] = (values) ? values[i] : 0;

    js->changed = 1;

}

static void recordpoint(struct js_engine *js, struct js_value *context, unsigned int op, double x, double y)
{

    double m[6];
    double point[6];

    getmatrix(js, context, m);

    point[0] = m[0] * x + m[2] * y + m[4];
    point[1] = m[1] * x + m[3] * y + m[5];
    point[2] = point[3] = point[4] = point[5] = 0;

    recordcanvas(js, canvasnode(js, context), op, 0, point);

}

static unsigned int isboldfont(char *text)
{

    unsigned int i;

    /* bold as a word, or a weight of 600 and up */
    for (i = 0; text[i]; i++)
    {

        if (buffer_match(text + i, "bold", 4) && (!i || text[i - 1] == ' '))
            return 1;

        if (cstring_isdigit(text[i]) && cstring_isdigit(text[i + 1]) && cstring_isdigit(text[i + 2]) && text[i + 3] == ' ' && (!i || text[i - 1] == ' '))
            return parseint(text + i, 10) >= 600;

    }

    return 0;

}

static struct js_value callcanvas(struct js_engine *js, unsigned int method, struct call *call)
{

    struct js_value *context = &call->self;
    unsigned int node = canvasnode(js, context);
    double v[6];
    double m[6];
    double scale;
    unsigned int i;

    if (context->type != JS_OBJECT)
        return undefined();

    for (i = 0; i < 6; i++)
        v[i] = toreal(js, &call->arguments[i]);

    getmatrix(js, context, m);

    /* lengths are scaled by how much the transform grows an area, rotation of rectangles is not kept */
    scale = number_sqrt((m[0] * m[3] - m[1] * m[2] < 0) ? m[1] * m[2] - m[0] * m[3] : m[0] * m[3] - m[1] * m[2]);

    switch (method)
    {

    case CANVAS_FILLRECT:
    case CANVAS_STROKERECT:
        /* under rotation or skew a rectangle is drawn as the four corners it turns into */
        if (m[1] != 0 || m[2] != 0)
        {

            double width[6] = {0, 0, 0, 0, 0, 0};

            width[0] = canvasnumber(js, context, "lineWidth") * scale;

            recordcanvas(js, node, JS_CANVAS_BEGINPATH, 0, 0);
            recordpoint(js, context, JS_CANVAS_MOVETO, v[0], v[1]);
            recordpoint(js, context, JS_CANVAS_LINETO, v[0] + v[2], v[1]);
            recordpoint(js, context, JS_CANVAS_LINETO, v[0] + v[2], v[1] + v[3]);
            recordpoint(js, context, JS_CANVAS_LINETO, v[0], v[1] + v[3]);
            recordcanvas(js, node, JS_CANVAS_CLOSEPATH, 0, 0);
            recordcanvas(js, node, (method == CANVAS_FILLRECT) ? JS_CANVAS_FILL : JS_CANVAS_STROKE, canvascolor(js, context, (method == CANVAS_FILLRECT) ? "fillStyle" : "strokeStyle"), width);
            recordcanvas(js, node, JS_CANVAS_BEGINPATH, 0, 0);

            break;

        }

    /* fall through */
    case CANVAS_CLEARRECT:
        {

            double rect[6];

            rect[0] = m[0] * v[0] + m[2] * v[1] + m[4];
            rect[1] = m[1] * v[0] + m[3] * v[1] + m[5];
            rect[2] = v[2] * m[0];
            rect[3] = v[3] * m[3];
            rect[4] = canvasnumber(js, context, "lineWidth") * scale;
            rect[5] = 0;

            if (method == CANVAS_CLEARRECT && rect[0] <= 0 && rect[1] <= 0 && rect[0] + rect[2] >= attributenumber(js, node, "width", 300) && rect[1] + rect[3] >= attributenumber(js, node, "height", 150))
                dropcanvas(js, node);
            else
                recordcanvas(js, node, (method == CANVAS_FILLRECT) ? JS_CANVAS_FILLRECT : (method == CANVAS_STROKERECT) ? JS_CANVAS_STROKERECT : JS_CANVAS_CLEARRECT, canvascolor(js, context, (method == CANVAS_STROKERECT) ? "strokeStyle" : "fillStyle"), rect);

        }

        break;

    case CANVAS_BEGINPATH:
        recordcanvas(js, node, JS_CANVAS_BEGINPATH, 0, 0);

        break;

    case CANVAS_CLOSEPATH:
        recordcanvas(js, node, JS_CANVAS_CLOSEPATH, 0, 0);

        break;

    case CANVAS_MOVETO:
        recordpoint(js, context, JS_CANVAS_MOVETO, v[0], v[1]);

        break;

    case CANVAS_LINETO:
    case CANVAS_ARCTO:
        recordpoint(js, context, JS_CANVAS_LINETO, v[0], v[1]);

        break;

    case CANVAS_QUADRATICCURVETO:
        recordpoint(js, context, JS_CANVAS_LINETO, v[2], v[3]);

        break;

    case CANVAS_BEZIERCURVETO:
        recordpoint(js, context, JS_CANVAS_LINETO, v[4], v[5]);

        break;

    case CANVAS_ARC:
    case CANVAS_ELLIPSE:
        if (m[0] != m[3] || m[1] != -m[2] || method == CANVAS_ELLIPSE)
        {

            /* an arc that the transform stretches, or an ellipse, is drawn as a line through points on it */
            unsigned int ellipse = method == CANVAS_ELLIPSE;
            double rx = v[2];
            double ry = (ellipse) ? v[3] : v[2];
            double start = toreal(js, &call->arguments[(ellipse) ? 5 : 3]);
            double end = toreal(js, &call->arguments[(ellipse) ? 6 : 4]);
            unsigned int backwards = truthy(js, &call->arguments[(ellipse) ? 7 : 5]);
            double sweep = end - start;
            double turn = 2 * NUMBER_PI;

            if (backwards && sweep > 0)
                sweep -= turn * (1 + (int)(sweep / turn));

            if (!backwards && sweep < 0)
                sweep += turn * (1 + (int)(-sweep / turn));

            sweep = (sweep > turn) ? turn : (sweep < -turn) ? -turn : sweep;

            for (i = 0; i <= ARCSEGMENTS; i++)
            {

                double angle = start + sweep * i / ARCSEGMENTS;

                recordpoint(js, context, JS_CANVAS_LINETO, v[0] + rx * number_cos(angle), v[1] + ry * number_sin(angle));

            }

            break;

        }

        {

            double arc[6];
            unsigned int ellipse = 0;

            /* an ellipse is drawn as an arc of its first radius */
            arc[0] = m[0] * v[0] + m[2] * v[1] + m[4];
            arc[1] = m[1] * v[0] + m[3] * v[1] + m[5];
            arc[2] = v[2] * scale;
            arc[3] = v[(ellipse) ? 5 : 3];
            arc[4] = toreal(js, &call->arguments[(ellipse) ? 6 : 4]);
            arc[5] = truthy(js, &call->arguments[(ellipse) ? 7 : 5]);

            recordcanvas(js, node, JS_CANVAS_ARC, 0, arc);

        }

        break;

    case CANVAS_RECT:
    case CANVAS_ROUNDRECT:
        recordpoint(js, context, JS_CANVAS_MOVETO, v[0], v[1]);
        recordpoint(js, context, JS_CANVAS_LINETO, v[0] + v[2], v[1]);
        recordpoint(js, context, JS_CANVAS_LINETO, v[0] + v[2], v[1] + v[3]);
        recordpoint(js, context, JS_CANVAS_LINETO, v[0], v[1] + v[3]);
        recordcanvas(js, node, JS_CANVAS_CLOSEPATH, 0, 0);

        break;

    case CANVAS_FILL:
        recordcanvas(js, node, JS_CANVAS_FILL, canvascolor(js, context, "fillStyle"), 0);

        break;

    case CANVAS_STROKE:
        {

            double width[6] = {0, 0, 0, 0, 0, 0};

            width[0] = canvasnumber(js, context, "lineWidth") * scale;

            recordcanvas(js, node, JS_CANVAS_STROKE, canvascolor(js, context, "strokeStyle"), width);

        }

        break;

    case CANVAS_SAVE:
    case CANVAS_RESTORE:
        {

            struct js_value stack = getproperty(js, context, internstring(js, "@@stack"));

            if (stack.type != JS_OBJECT)
            {

                stack = newarray(js);

                putproperty(js, context->number, internstring(js, "@@stack"), &stack);

            }

            /* the state kept is the transform and the styles */
            if (method == CANVAS_SAVE && lengthof(js, &stack) < CANVASSTACK * 5)
            {

                struct js_value matrix = getproperty(js, context, internstring(js, "@@matrix"));
                struct js_value fill = getproperty(js, context, internstring(js, "fillStyle"));
                struct js_value stroke = getproperty(js, context, internstring(js, "strokeStyle"));
                struct js_value line = getproperty(js, context, internstring(js, "lineWidth"));
                struct js_value alpha = getproperty(js, context, internstring(js, "globalAlpha"));

                pusharray(js, &stack, &matrix);
                pusharray(js, &stack, &fill);
                pusharray(js, &stack, &stroke);
                pusharray(js, &stack, &line);
                pusharray(js, &stack, &alpha);

            }

            else if (method == CANVAS_RESTORE && lengthof(js, &stack) >= 5)
            {

                unsigned int top = lengthof(js, &stack) - 5;
                struct js_value item;

                item = itemat(js, &stack, top);
                putproperty(js, context->number, internstring(js, "@@matrix"), &item);
                item = itemat(js, &stack, top + 1);
                putproperty(js, context->number, internstring(js, "fillStyle"), &item);
                item = itemat(js, &stack, top + 2);
                putproperty(js, context->number, internstring(js, "strokeStyle"), &item);
                item = itemat(js, &stack, top + 3);
                putproperty(js, context->number, internstring(js, "lineWidth"), &item);
                item = itemat(js, &stack, top + 4);
                putproperty(js, context->number, internstring(js, "globalAlpha"), &item);

                js->objects[stack.number].data = top;

            }

        }

        break;

    case CANVAS_TRANSLATE:
        m[4] += m[0] * v[0] + m[2] * v[1];
        m[5] += m[1] * v[0] + m[3] * v[1];

        setmatrix(js, context, m);

        break;

    case CANVAS_SCALE:
        m[0] *= v[0];
        m[1] *= v[0];
        m[2] *= v[1];
        m[3] *= v[1];

        setmatrix(js, context, m);

        break;

    case CANVAS_ROTATE:
        {

            double c = number_cos(v[0]);
            double n = number_sin(v[0]);
            double a = m[0];
            double b = m[1];

            m[0] = a * c + m[2] * n;
            m[1] = b * c + m[3] * n;
            m[2] = m[2] * c - a * n;
            m[3] = m[3] * c - b * n;

            setmatrix(js, context, m);

        }

        break;

    case CANVAS_SETTRANSFORM:
    case CANVAS_RESETTRANSFORM:
        if (method == CANVAS_RESETTRANSFORM || call->count < 6)
        {

            v[0] = v[3] = 1;
            v[1] = v[2] = v[4] = v[5] = 0;

        }

        setmatrix(js, context, v);

        break;

    case CANVAS_TRANSFORM:
        {

            double r[6];

            r[0] = m[0] * v[0] + m[2] * v[1];
            r[1] = m[1] * v[0] + m[3] * v[1];
            r[2] = m[0] * v[2] + m[2] * v[3];
            r[3] = m[1] * v[2] + m[3] * v[3];
            r[4] = m[0] * v[4] + m[2] * v[5] + m[4];
            r[5] = m[1] * v[4] + m[3] * v[5] + m[5];

            setmatrix(js, context, r);

        }

        break;

    case CANVAS_CREATELINEARGRADIENT:
    case CANVAS_CREATERADIALGRADIENT:
    case CANVAS_CREATEPATTERN:
        {

            struct js_value gradient = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

            if (gradient.number)
                addnative(js, gradient.number, "addColorStop", NATIVE_ADDCOLORSTOP);

            return gradient;

        }

    case CANVAS_MEASURETEXT:
        {

            /* text is not drawn on a canvas, but it is measured at about half the font size a character */
            struct js_value metrics = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value font = getproperty(js, context, internstring(js, "font"));
            struct js_value width;
            char *text = getstring(js, tostring(js, &font));
            double size = 10;

            for (i = 0; text[i]; i++)
            {

                if (cstring_isdigit(text[i]))
                {

                    size = stringreal(text + i);

                    if (number_isnan(size))
                        size = parseint(text + i, 10);

                    break;

                }

            }

            width = numbervalue(cstring_length(getstring(js, tostring(js, &call->arguments[0]))) * size * 0.55);

            if (metrics.number)
                putproperty(js, metrics.number, internstring(js, "width"), &width);

            return metrics;

        }

    case CANVAS_FILLTEXT:
    case CANVAS_STROKETEXT:
        {

            /* the size and weight come from the font, the place from textAlign and textBaseline */
            struct js_value font = getproperty(js, context, internstring(js, "font"));
            struct js_value align = getproperty(js, context, internstring(js, "textAlign"));
            struct js_value baseline = getproperty(js, context, internstring(js, "textBaseline"));
            char *text = getstring(js, tostring(js, &font));
            char *alignment = getstring(js, tostring(js, &align));
            char *line = getstring(js, tostring(js, &baseline));
            double place[6];
            double size = 10;

            for (i = 0; text[i]; i++)
            {

                if (cstring_isdigit(text[i]) && (!i || text[i - 1] == ' '))
                {

                    size = parseint(text + i, 10);

                    if (text[i + buffer_findbyte(text + i, cstring_length(text + i), 'p')] == 'p')
                        break;

                }

            }

            place[0] = m[0] * v[1] + m[2] * v[2] + m[4];
            place[1] = m[1] * v[1] + m[3] * v[2] + m[5];
            place[2] = size * scale;
            place[3] = (cstring_match(alignment, "center")) ? 1 : (cstring_match(alignment, "right") || cstring_match(alignment, "end")) ? 2 : 0;
            place[4] = (cstring_match(line, "top") || cstring_match(line, "hanging")) ? 1 : (cstring_match(line, "middle")) ? 2 : (cstring_match(line, "bottom") || cstring_match(line, "ideographic")) ? 3 : 0;
            place[5] = isboldfont(text);

            recordcanvas(js, node, JS_CANVAS_TEXT, canvascolor(js, context, (method == CANVAS_FILLTEXT) ? "fillStyle" : "strokeStyle"), place);

            if (js->canvasopcount && js->canvasops[js->canvasopcount - 1].op == JS_CANVAS_TEXT)
                js->canvasops[js->canvasopcount - 1].text = tostring(js, &call->arguments[0]);

        }

        break;

    case CANVAS_GETIMAGEDATA:
        {

            struct js_value data = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value pixels = newarray(js);

            if (data.number)
                putproperty(js, data.number, internstring(js, "data"), &pixels);

            return data;

        }

    case CANVAS_ISPOINTINPATH:
        return value(JS_BOOLEAN, 0);

    }

    return undefined();

}

static struct js_value getcontext(struct js_engine *js, struct js_value *canvas)
{

    struct js_property *cached = findproperty(js, canvas->number, internstring(js, "@@context"));
    struct js_value context;
    unsigned int i;

    if (cached)
        return cached->value;

    context = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

    if (!context.number)
        return value(JS_NULL, 0);

    for (i = 0; i < CANVASMETHODS; i++)
        addnative(js, context.number, canvasmethods[i], NATIVE_CANVAS + i);

    putproperty(js, context.number, internstring(js, "canvas"), canvas);

    {

        struct js_value black = value(JS_STRING, internstring(js, "#000000"));
        struct js_value one = value(JS_NUMBER, 1);
        struct js_value font = value(JS_STRING, internstring(js, "10px sans-serif"));

        putproperty(js, context.number, internstring(js, "fillStyle"), &black);
        putproperty(js, context.number, internstring(js, "strokeStyle"), &black);
        putproperty(js, context.number, internstring(js, "lineWidth"), &one);
        putproperty(js, context.number, internstring(js, "globalAlpha"), &one);
        putproperty(js, context.number, internstring(js, "font"), &font);

    }

    putproperty(js, canvas->number, internstring(js, "@@context"), &context);

    return context;

}

static unsigned int isarraynative(unsigned int native, unsigned int string)
{

    unsigned int i;

    if (native == NATIVE_TOSTRING || native == NATIVE_KEYS || native == NATIVE_VALUES || native == NATIVE_ARRAYENTRIES)
        return 0;

    for (i = 0; string && i < STRINGMETHODS; i++)
    {

        if (stringmethods[i].native == native)
            return 0;

    }

    for (i = 0; i < ARRAYMETHODS; i++)
    {

        if (arraymethods[i].native == native)
            return 1;

    }

    return 0;

}

static unsigned int ismutator(unsigned int native)
{

    return native == NATIVE_PUSH || native == NATIVE_POP || native == NATIVE_SHIFT || native == NATIVE_UNSHIFT || native == NATIVE_SPLICE || native == NATIVE_SORT || native == NATIVE_REVERSE || native == NATIVE_FILL;

}

static struct js_value callnative(struct js_engine *js, struct call *call);

static struct js_value callarraylike(struct js_engine *js, struct call *call, unsigned int native)
{

    struct js_value original = call->self;
    struct js_value length = getproperty(js, &original, internstring(js, "length"));
    struct js_value copy = newarray(js);
    int count = (int)tonumber(js, &length);
    struct js_value result;
    int i;

    if (count < 0 || count > ARRAYLIKE)
        count = 0;

    /* an array method on something array-like works on a copy, and one that changes it writes the copy back */
    for (i = 0; i < count && !js->throwing; i++)
    {

        struct js_value item = getproperty(js, &original, numberstring(js, i));

        pusharray(js, &copy, &item);

    }

    call->self = copy;
    result = callnative(js, call);
    call->self = original;

    if (original.type == JS_OBJECT && ismutator(native))
    {

        struct js_value total = value(JS_NUMBER, lengthof(js, &copy));

        for (i = 0; i < (int)lengthof(js, &copy); i++)
        {

            struct js_value item = itemat(js, &copy, i);

            setproperty(js, &original, numberstring(js, i), &item);

        }

        setproperty(js, &original, internstring(js, "length"), &total);

    }

    return (result.type == JS_OBJECT && result.number == copy.number) ? original : result;

}

static struct js_value callnative(struct js_engine *js, struct call *call)
{

    struct js_object *native = &js->objects[call->function.number];
    struct js_value *self = &call->self;
    struct js_value *first = &call->arguments[0];
    struct js_value *second = &call->arguments[1];
    unsigned int kind = (self->type == JS_OBJECT) ? js->objects[self->number].kind : 0;
    unsigned int element = (kind == KIND_ELEMENT) ? js->objects[self->number].data : 0;
    unsigned int node;
    unsigned int i;

    if ((kind == KIND_PLAIN || self->type == JS_STRING) && isarraynative(native->data, self->type == JS_STRING))
        return callarraylike(js, call, native->data);

    if (native->data >= NATIVE_MATH && native->data < NATIVE_MATH + MATHFUNCTIONS)
        return callmath(js, native->data - NATIVE_MATH, call);

    if (native->data >= NATIVE_DATEMETHOD && native->data < NATIVE_DATEMETHOD + DATEMETHODS)
        return calldate(js, native->data - NATIVE_DATEMETHOD, call);

    if (native->data >= NATIVE_CANVAS && native->data < NATIVE_CANVAS + CANVASMETHODS)
        return callcanvas(js, native->data - NATIVE_CANVAS, call);

    switch (native->data)
    {

    case NATIVE_GETELEMENTBYID:
        for (node = 1; node < js->document->nodecount; node++)
        {

            char *id = (js->document->nodes[node].type == HTML_NODE_ELEMENT) ? html_getattribute(js->document, node, "id") : 0;

            if (id && cstring_match(id, getstring(js, tostring(js, first))))
                return elementvalue(js, node);

        }

        return value(JS_NULL, 0);

    case NATIVE_BYNAME:
        {

            struct js_value list = newarray(js);

            for (node = 1; node < js->document->nodecount; node++)
            {

                char *named = (js->document->nodes[node].type == HTML_NODE_ELEMENT && !html_isgenerated(js->document, node)) ? html_getattribute(js->document, node, "name") : 0;

                if (named && cstring_match(named, getstring(js, tostring(js, first))))
                {

                    struct js_value item = elementvalue(js, node);

                    pusharray(js, &list, &item);

                }

            }

            return list;

        }

    case NATIVE_INSERTRULE:
        if (element)
        {

            unsigned int rules = concat(js, concat(js, textvalue(js, element).number, tostring(js, first)), internstring(js, "\n"));

            html_settext(js->document, element, getstring(js, rules));

            js->changed = 1;

        }

        return value(JS_NUMBER, (call->count >= 2) ? (int)tonumber(js, second) : 0);

    case NATIVE_ROOTNODE:
        node = topnode(js, element);

        return (node == js->document->html) ? value(JS_OBJECT, js->documentobject) : nodevalue(js, node);

    case NATIVE_HASCHILDREN:
        for (node = (element) ? js->document->nodes[element].first : 0; node && html_isgenerated(js->document, node); node = js->document->nodes[node].next);

        return value(JS_BOOLEAN, node != 0);

    case NATIVE_NAMEDITEM:
        {

            struct js_value item = (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, getstring(js, tostring(js, first)))) : undefined();

            return (item.type == JS_OBJECT && js->objects[item.number].kind == KIND_ELEMENT) ? item : value(JS_NULL, 0);

        }

    case NATIVE_QUERYSELECTOR:
    case NATIVE_QUERYSELECTORALL:
        return query(js, element, getstring(js, tostring(js, first)), native->data == NATIVE_QUERYSELECTORALL);

    case NATIVE_BYCLASS:
    case NATIVE_BYTAG:
        {

            /* class names become a selector of classes, built in a copy so no buffer sits on the stack */
            unsigned int selector = (native->data == NATIVE_BYCLASS) ? concat(js, internstring(js, "."), tostring(js, first)) : tostring(js, first);
            char *text = getstring(js, selector);

            if (native->data == NATIVE_BYCLASS)
            {

                for (i = 0; text[i]; i++)
                {

                    if (text[i] == ' ')
                        text[i] = '.';

                }

            }

            return query(js, element, text, 1);

        }

    case NATIVE_CLOSEST:
        for (node = element; node && js->document->nodes[node].type == HTML_NODE_ELEMENT; node = js->document->nodes[node].parent)
        {

            if (matchlist(js, element, node, getstring(js, tostring(js, first))))
                return elementvalue(js, node);

        }

        return value(JS_NULL, 0);

    case NATIVE_MATCHES:
        return value(JS_BOOLEAN, element && matchlist(js, element, element, getstring(js, tostring(js, first))));

    case NATIVE_CONTAINS:
        for (node = nodeof(js, first); element && node; node = js->document->nodes[node].parent)
        {

            if (node == element)
                return value(JS_BOOLEAN, 1);

        }

        return value(JS_BOOLEAN, 0);

    case NATIVE_CLASSADD:
    case NATIVE_CLASSREMOVE:
        for (i = 0; kind == KIND_CLASSLIST && i < call->count; i++)
            setclass(js, js->objects[self->number].data, getstring(js, tostring(js, &call->arguments[i])), native->data == NATIVE_CLASSADD);

        return undefined();

    case NATIVE_CLASSTOGGLE:
    case NATIVE_CLASSCONTAINS:
        if (kind == KIND_CLASSLIST)
        {

            unsigned int owner = js->objects[self->number].data;
            char *word = getstring(js, tostring(js, first));
            unsigned int has = hasword(html_getattribute(js->document, owner, "class"), word, cstring_length(word));

            if (native->data == NATIVE_CLASSCONTAINS)
                return value(JS_BOOLEAN, has);

            has = (call->count >= 2) ? truthy(js, second) : !has;

            setclass(js, owner, word, has);

            return value(JS_BOOLEAN, has);

        }

        return value(JS_BOOLEAN, 0);

    case NATIVE_FOREACH:
        if (self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY && isfunction(js, first))
        {

            for (i = 0; i < js->objects[self->number].data && !js->throwing; i++)
            {

                struct js_value item = getproperty(js, self, numberstring(js, i));
                struct call each;

                initcall(&each, first, &item);
                copyvalue(&each.arguments[0], &item);
                copyvalue(&each.arguments[2], self);

                each.arguments[1] = value(JS_NUMBER, i);
                each.count = 3;

                callfunction(js, &each);

            }

        }

        return undefined();

    case NATIVE_ARRAY:
        {

            struct js_value result = newarray(js);

            if (call->count == 1 && first->type == JS_NUMBER)
            {

                if (result.type == JS_OBJECT && first->number > 0)
                    js->objects[result.number].data = first->number;

                return result;

            }

            for (i = 0; i < call->count; i++)
                pusharray(js, &result, &call->arguments[i]);

            return result;

        }

    case NATIVE_ISARRAY:
        return value(JS_BOOLEAN, first->type == JS_OBJECT && js->objects[first->number].kind == KIND_ARRAY);

    case NATIVE_ARRAYFROM:
        {

            struct js_value result = newarray(js);
            unsigned int length = 0;

            /* strings, maps and sets become arrays first, so only array-likes are left */
            call->arguments[0] = listof(js, first);

            if (first->type == JS_OBJECT)
            {

                struct js_value count = getproperty(js, first, internstring(js, "length"));

                length = tonumber(js, &count);

            }

            for (i = 0; i < length && !js->throwing; i++)
            {

                struct js_value item = itemat(js, first, i);

                pusharray(js, &result, &item);

            }

            for (i = 0; i < length && isfunction(js, second) && !js->throwing; i++)
            {

                struct js_value item = callback(js, second, &result, i, 0);

                setitem(js, &result, i, &item);

            }

            return result;

        }

    case NATIVE_OBJECT:
        return (first->type == JS_OBJECT) ? call->arguments[0] : value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

    case NATIVE_KEYS:
    case NATIVE_VALUES:
        if (self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY)
        {

            struct js_value result = newarray(js);

            for (i = 0; i < js->objects[self->number].data; i++)
            {

                struct js_value index = value(JS_NUMBER, i);

                pusharray(js, &result, &index);

            }

            return result;

        }

        if (first->type != JS_OBJECT)
            return newarray(js);

        if (js->objects[first->number].kind == KIND_ARRAY)
        {

            struct js_value result = newarray(js);

            for (i = 0; i < js->objects[first->number].data; i++)
            {

                struct js_value item = (native->data == NATIVE_VALUES) ? itemat(js, first, i) : value(JS_STRING, numberstring(js, i));

                pusharray(js, &result, &item);

            }

            return result;

        }

        return keysof(js, first->number, native->data == NATIVE_VALUES);

    case NATIVE_ENTRIES:
        {

            struct js_value result = newarray(js);
            struct js_value keys = (first->type == JS_OBJECT) ? keysof(js, first->number, 0) : newarray(js);

            for (i = 0; i < lengthof(js, &keys); i++)
            {

                struct js_value pair = newarray(js);
                struct js_value key = itemat(js, &keys, i);
                struct js_value item = getproperty(js, first, key.number);

                pusharray(js, &pair, &key);
                pusharray(js, &pair, &item);
                pusharray(js, &result, &pair);

            }

            return result;

        }

    case NATIVE_OBJECTTOSTRING:
        {

            char *name = (self->type == JS_UNDEFINED) ? "Undefined" : (self->type == JS_NULL) ? "Null" : (self->type == JS_STRING) ? "String" : (self->type == JS_NUMBER) ? "Number" : (self->type == JS_BOOLEAN) ? "Boolean" : (kind == KIND_ARRAY) ? "Array" : (isfunction(js, self)) ? "Function" : (kind == KIND_ELEMENT) ? "HTMLElement" : (kind == KIND_REGEX) ? "RegExp" : "Object";

            return value(JS_STRING, concat(js, concat(js, internstring(js, "[object "), internstring(js, name)), internstring(js, "]")));

        }

    case NATIVE_EVENT:
        {

            struct js_value event = newevent(js, internstring(js, getstring(js, tostring(js, first))));

            /* new events only bubble when asked to, and a custom one carries its detail */
            if (event.number)
            {

                struct js_value bubbles = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "bubbles")) : value(JS_BOOLEAN, 0);
                struct js_value detail = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "detail")) : value(JS_NULL, 0);

                bubbles = value(JS_BOOLEAN, truthy(js, &bubbles));

                putproperty(js, event.number, internstring(js, "bubbles"), &bubbles);
                putproperty(js, event.number, internstring(js, "detail"), &detail);

            }

            return event;

        }

    case NATIVE_CREATEEVENT:
        {

            struct js_value event = newevent(js, internstring(js, ""));

            if (event.number)
            {

                addnative(js, event.number, "initEvent", NATIVE_INITEVENT);
                addnative(js, event.number, "initCustomEvent", NATIVE_INITEVENT);

            }

            return event;

        }

    case NATIVE_INITEVENT:
        if (self->type == JS_OBJECT)
        {

            struct js_value type = value(JS_STRING, internstring(js, getstring(js, tostring(js, first))));
            struct js_value bubbles = value(JS_BOOLEAN, call->count > 1 && truthy(js, &call->arguments[1]));
            struct js_value cancelable = value(JS_BOOLEAN, call->count > 2 && truthy(js, &call->arguments[2]));

            putproperty(js, self->number, internstring(js, "type"), &type);
            putproperty(js, self->number, internstring(js, "bubbles"), &bubbles);
            putproperty(js, self->number, internstring(js, "cancelable"), &cancelable);

            if (call->count > 3)
                putproperty(js, self->number, internstring(js, "detail"), &call->arguments[3]);

        }

        return undefined();

    case NATIVE_PREVENTDEFAULT:
    case NATIVE_STOPPROPAGATION:
    case NATIVE_STOPIMMEDIATE:
        if (self->type == JS_OBJECT)
        {

            struct js_value yes = value(JS_BOOLEAN, 1);

            putproperty(js, self->number, internstring(js, (native->data == NATIVE_PREVENTDEFAULT) ? "defaultPrevented" : "cancelBubble"), &yes);

            if (native->data == NATIVE_STOPIMMEDIATE)
                putproperty(js, self->number, internstring(js, "@@immediate"), &yes);

        }

        return undefined();

    case NATIVE_DISPATCHEVENT:
        /* window and document keep their listeners at node 0, where load goes too */
        if ((element || kind == KIND_WINDOW || kind == KIND_DOCUMENT) && first->type == JS_OBJECT)
        {

            struct js_value type = getproperty(js, first, internstring(js, "type"));
            struct js_value prevented;

            bubble(js, element, internstring(js, getstring(js, tostring(js, &type))), first);

            prevented = getproperty(js, first, internstring(js, "defaultPrevented"));

            return value(JS_BOOLEAN, !truthy(js, &prevented));

        }

        return value(JS_BOOLEAN, 1);

    case NATIVE_COMPUTEDSTYLE:
        /* scripts cannot see the cascade, so the computed style is the inline one */
        return (nodeof(js, first)) ? getproperty(js, first, internstring(js, "style")) : undefined();

    case NATIVE_SETSTYLEPROPERTY:
    case NATIVE_REMOVESTYLEPROPERTY:
        if (kind == KIND_STYLE)
        {

            setstyle(js, js->objects[self->number].data, getstring(js, tostring(js, first)), (native->data == NATIVE_SETSTYLEPROPERTY) ? getstring(js, tostring(js, second)) : "");

            js->changed = 1;

        }

        return undefined();

    case NATIVE_PROPERTYVALUE:
        if (kind == KIND_STYLE)
        {

            char *text = getstring(js, tostring(js, first));
            char *name = getstring(js, addstring(js, text, cstring_length(text)));
            unsigned int count = 0;

            /* the property comes as css-name and is looked up as cssName, written over a copy as it only gets shorter */
            for (i = 0; text[i]; i++)
            {

                if (text[i] == '-' && text[i + 1] && count)
                {

                    i++;
                    name[count++] = (text[i] >= 'a' && text[i] <= 'z') ? text[i] - 32 : text[i];

                }

                else
                {

                    name[count++] = text[i];

                }

            }

            name[count] = '\0';

            return getstyle(js, js->objects[self->number].data, name);

        }

        return value(JS_STRING, internstring(js, ""));

    case NATIVE_FALSE:
        return value(JS_BOOLEAN, 0);

    case NATIVE_GETPROTOTYPE:
        return (first->type == JS_OBJECT && js->objects[first->number].kind == KIND_PLAIN && js->objects[first->number].parent) ? value(JS_OBJECT, js->objects[first->number].parent) : value(JS_NULL, 0);

    case NATIVE_SETPROTOTYPE:
        if (first->type == JS_OBJECT && js->objects[first->number].kind == KIND_PLAIN)
            js->objects[first->number].parent = (second->type == JS_OBJECT) ? (unsigned int)second->number : 0;

        return call->arguments[0];

    case NATIVE_SYMBOL:
        /* symbols are strings that no ordinary key is likely to collide with */
        return value(JS_STRING, concat(js, concat(js, internstring(js, "@@symbol("), tostring(js, first)), internstring(js, ")")));

    case NATIVE_ASSIGN:
        for (i = 1; i < call->count && first->type == JS_OBJECT; i++)
        {

            if (call->arguments[i].type != JS_OBJECT)
                continue;

            copyproperties(js, first, &call->arguments[i]);

        }

        return call->arguments[0];

    case NATIVE_CREATE:
        return value(JS_OBJECT, newobject(js, KIND_PLAIN, (first->type == JS_OBJECT) ? (unsigned int)first->number : 0, 0));

    case NATIVE_IDENTITY:
        return call->arguments[0];

    case NATIVE_FETCH:
        {

            /* the request is made here and now, and only the promise settles later */
            struct js_value url = (first->type == JS_OBJECT) ? getproperty(js, first, internstring(js, "url")) : value(JS_STRING, tostring(js, first));
            struct js_value method = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "method")) : undefined();
            struct js_value body = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "body")) : undefined();
            struct js_value headers = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "headers")) : undefined();
            struct js_value type = contenttype(js, &headers);
            struct js_response loaded = loadurl(js, &method, &url, &body, &type);
            struct js_value response;

            if (!loaded.status)
            {

                struct js_value error = newerror(js, NATIVE_TYPEERROR, "Failed to fetch");

                return promisevalue(js, PROMISE_REJECTED, &error);

            }

            response = newresponse(js, &url, &loaded);

            return promisevalue(js, PROMISE_FULFILLED, &response);

        }

    case NATIVE_RESPONSETEXT:
        {

            struct js_value body = getproperty(js, self, internstring(js, "@@body"));

            return promisevalue(js, PROMISE_FULFILLED, &body);

        }

    case NATIVE_RESPONSEJSON:
        {

            struct js_value body = getproperty(js, self, internstring(js, "@@body"));
            struct js_value parsed = parsejson(js, &body);

            if (!js->throwing)
                return promisevalue(js, PROMISE_FULFILLED, &parsed);

            js->throwing = 0;

            return promisevalue(js, PROMISE_REJECTED, &js->thrown);

        }

    case NATIVE_HEADERSGET:
        return value(JS_NULL, 0);

    case NATIVE_GENERATORNEXT:
    case NATIVE_GENERATORRETURN:
        {

            struct js_value step = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value position = getproperty(js, self, internstring(js, "@@index"));
            int at = (native->data == NATIVE_GENERATORRETURN) ? (int)lengthof(js, self) : tonumber(js, &position);
            struct js_value item = (at < (int)lengthof(js, self)) ? itemat(js, self, at) : undefined();
            struct js_value done = value(JS_BOOLEAN, at >= (int)lengthof(js, self));
            struct js_value after = value(JS_NUMBER, at + 1);

            if (!step.number || self->type != JS_OBJECT)
                return undefined();

            putproperty(js, self->number, internstring(js, "@@index"), &after);
            putproperty(js, step.number, internstring(js, "value"), &item);
            putproperty(js, step.number, internstring(js, "done"), &done);

            return step;

        }

    case NATIVE_OBSERVER:
        {

            /* the document is never watched, so observers report nothing */
            struct js_value observer = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value nothing = value(JS_OBJECT, js->natives[NATIVE_ZERO]);
            struct js_value norecords = value(JS_OBJECT, js->natives[NATIVE_NORECORDS]);

            if (!observer.number)
                return undefined();

            putproperty(js, observer.number, internstring(js, "observe"), &nothing);
            putproperty(js, observer.number, internstring(js, "unobserve"), &nothing);
            putproperty(js, observer.number, internstring(js, "disconnect"), &nothing);
            putproperty(js, observer.number, internstring(js, "takeRecords"), &norecords);

            return observer;

        }

    case NATIVE_NORECORDS:
        return newarray(js);

    case NATIVE_PROMISE:
        {

            unsigned int object = newpromise(js);
            struct js_value resolve;
            struct js_value reject;

            if (!object)
                return undefined();

            resolve = resolvingfunction(js, NATIVE_RESOLVEFUNCTION, object);
            reject = resolvingfunction(js, NATIVE_REJECTFUNCTION, object);

            if (isfunction(js, first))
            {

                struct call executor;

                initcall(&executor, first, 0);
                copyvalue(&executor.arguments[0], &resolve);
                copyvalue(&executor.arguments[1], &reject);

                executor.count = 2;

                callfunction(js, &executor);

                /* an executor that throws rejects its promise */
                if (js->throwing && !js->suspended)
                {

                    js->throwing = 0;

                    settlepromise(js, object, PROMISE_REJECTED, &js->thrown);

                }

            }

            return value(JS_OBJECT, object);

        }

    case NATIVE_RESOLVEFUNCTION:
    case NATIVE_REJECTFUNCTION:
        {

            struct js_property *promise = findproperty(js, call->function.number, internstring(js, "@@promise"));

            if (!promise)
                return undefined();

            if (native->data == NATIVE_RESOLVEFUNCTION)
                resolvepromise(js, promise->value.number, first);
            else
                settlepromise(js, promise->value.number, PROMISE_REJECTED, first);

            return undefined();

        }

    case NATIVE_THEN:
    case NATIVE_CATCH:
    case NATIVE_FINALLY:
        {

            struct js_reaction reaction;

            if (!ispromise(js, self))
                return undefined();

            reaction.kind = (native->data == NATIVE_FINALLY) ? REACTION_FINALLY : REACTION_THEN;
            reaction.fulfilled = (native->data != NATIVE_CATCH && isfunction(js, first)) ? (unsigned int)first->number : 0;
            reaction.rejected = (native->data == NATIVE_CATCH && isfunction(js, first)) ? (unsigned int)first->number : (native->data == NATIVE_THEN && isfunction(js, second)) ? (unsigned int)second->number : 0;
            reaction.derived = newpromise(js);
            reaction.index = 0;

            if (!reaction.derived)
                return undefined();

            addreaction(js, self->number, &reaction);

            return value(JS_OBJECT, reaction.derived);

        }

    case NATIVE_PROMISERESOLVE:
        if (ispromise(js, first))
            return call->arguments[0];

        return promisevalue(js, PROMISE_FULFILLED, first);

    case NATIVE_PROMISEREJECT:
        return promisevalue(js, PROMISE_REJECTED, first);

    case NATIVE_PROMISEALL:
        return combinepromises(js, REACTION_ALL, first);

    case NATIVE_PROMISEALLSETTLED:
        return combinepromises(js, REACTION_ALLSETTLED, first);

    case NATIVE_PROMISERACE:
        return combinepromises(js, REACTION_RACE, first);

    case NATIVE_PROMISEANY:
        return combinepromises(js, REACTION_ANY, first);

    case NATIVE_IMPORT:
        {

            struct js_value location = (js->locationhref) ? value(JS_STRING, js->locationhref) : stringvalue(js, "http://localhost/");
            unsigned int url = resolvespecifier(js, tostring(js, first), getstring(js, (self->type == JS_STRING) ? self->number : location.number));
            struct js_value promise = value(JS_OBJECT, newpromise(js));
            struct js_value load = value(JS_OBJECT, newobject(js, KIND_BOUND, 0, js->natives[NATIVE_IMPORTLOAD]));
            struct js_value arguments = newarray(js);
            struct js_value address = value(JS_STRING, url);

            if (!url)
            {

                struct js_value reason;

                throwerror(js, NATIVE_TYPEERROR, "Module name does not resolve");

                reason = js->thrown;
                js->throwing = 0;

                return promisevalue(js, PROMISE_REJECTED, &reason);

            }

            if (!promise.number || !load.number || js->timercount >= JS_TIMERS)
            {

                js->errors++;

                return promise;

            }

            /* the module is loaded and run in a task of its own, never in the middle of the script asking */
            pusharray(js, &arguments, &address);
            putproperty(js, load.number, internstring(js, "this"), &promise);
            putproperty(js, load.number, internstring(js, "arguments"), &arguments);

            js->timers[js->timercount++] = load.number;

            return promise;

        }

    case NATIVE_IMPORTLOAD:
        if (self->type == JS_OBJECT && first->type == JS_STRING)
        {

            unsigned int module = fetchmodule(js, first->number);
            struct js_value result = (module) ? value(JS_OBJECT, js->modules[module - 1].namespace) : js->thrown;

            js->throwing = 0;

            settlepromise(js, self->number, (module) ? PROMISE_FULFILLED : PROMISE_REJECTED, &result);

        }

        return undefined();

    case NATIVE_QUEUEMICROTASK:
        if (isfunction(js, first))
            queuejob(js, JOB_CALL, 0, 0, first);

        return undefined();

    case NATIVE_NEWURL:
        return newurl(js, first, second);

    case NATIVE_URLHREF:
        return getproperty(js, self, internstring(js, "href"));

    case NATIVE_GETOWNDESCRIPTOR:
        {

            struct js_property *property = (first->type == JS_OBJECT) ? findproperty(js, first->number, internstring(js, getstring(js, tostring(js, second)))) : 0;
            struct js_value descriptor;
            struct js_value yes = value(JS_BOOLEAN, 1);

            if (!property)
                return undefined();

            descriptor = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

            if (!descriptor.number)
                return undefined();

            if (property->value.type == JS_OBJECT && js->objects[property->value.number].kind == KIND_GETTER)
            {

                struct js_value getter = (js->objects[property->value.number].data) ? value(JS_OBJECT, js->objects[property->value.number].data) : undefined();
                struct js_value setter = (js->objects[property->value.number].parent) ? value(JS_OBJECT, js->objects[property->value.number].parent) : undefined();

                putproperty(js, descriptor.number, internstring(js, "get"), &getter);
                putproperty(js, descriptor.number, internstring(js, "set"), &setter);

            }

            else
            {

                putproperty(js, descriptor.number, internstring(js, "value"), &property->value);

            }

            putproperty(js, descriptor.number, internstring(js, "writable"), &yes);
            putproperty(js, descriptor.number, internstring(js, "enumerable"), &yes);
            putproperty(js, descriptor.number, internstring(js, "configurable"), &yes);

            return descriptor;

        }

    case NATIVE_DEFINEPROPERTIES:
        if (first->type == JS_OBJECT && second->type == JS_OBJECT)
        {

            unsigned int index;

            for (index = js->objects[second->number].property; index; index = js->properties[index].next)
            {

                if (js->properties[index].value.type == JS_OBJECT)
                    defineproperty(js, first, js->properties[index].name, &js->properties[index].value);

            }

        }

        return call->arguments[0];

    case NATIVE_DEFINEPROPERTY:
        if (first->type == JS_OBJECT && call->arguments[2].type == JS_OBJECT)
            defineproperty(js, first, internstring(js, getstring(js, tostring(js, second))), &call->arguments[2]);

        return call->arguments[0];

    case NATIVE_STRINGIFY:
        return jsonstringify(js, first, &call->arguments[2]);

    case NATIVE_PARSE:
        {

            struct reader reader;
            struct js_value result;

            reader.text = getstring(js, tostring(js, first));
            reader.offset = 0;
            reader.failed = 0;
            result = readjson(js, &reader, 0);

            if (reader.failed)
                throwerror(js, NATIVE_SYNTAXERROR, "Invalid JSON");

            return result;

        }


    case NATIVE_CLEARTIMER:
        if (first->type == JS_NUMBER && first->number > 0 && (unsigned int)first->number <= js->timercount)
            js->timers[first->number - 1] = 0;

        return undefined();

    case NATIVE_NUMBER:
        return numbervalue((call->count) ? toreal(js, first) : 0);

    case NATIVE_PARSEINT:
        return numbervalue(parseint(getstring(js, tostring(js, first)), (call->count > 1) ? number_toint32(toreal(js, second)) : 0));

    case NATIVE_PARSEFLOAT:
        {

            char *text = getstring(js, tostring(js, first));
            struct number_parsed result;

            while (isspace(text[0]))
                text++;

            result = number_parse(text, cstring_length(text));

            return numbervalue((result.used) ? result.value : number_nan());

        }

    case NATIVE_ISNAN:
        return value(JS_BOOLEAN, number_isnan(toreal(js, first)));

    case NATIVE_ISFINITE:
        return value(JS_BOOLEAN, number_isfinite(toreal(js, first)));

    case NATIVE_NUMBERISNAN:
        return value(JS_BOOLEAN, first->type == JS_NUMBER && number_isnan(first->real));

    case NATIVE_NUMBERISFINITE:
        return value(JS_BOOLEAN, first->type == JS_NUMBER && number_isfinite(first->real));

    case NATIVE_ISINTEGER:
        return value(JS_BOOLEAN, first->type == JS_NUMBER && number_isfinite(first->real) && number_floor(first->real) == first->real);

    case NATIVE_STRING:
        return value(JS_STRING, (call->count) ? tostring(js, first) : internstring(js, ""));

    case NATIVE_BOOLEAN:
        return value(JS_BOOLEAN, truthy(js, first));

    case NATIVE_ERROR:
    case NATIVE_TYPEERROR:
    case NATIVE_RANGEERROR:
    case NATIVE_REFERENCEERROR:
    case NATIVE_SYNTAXERROR:
        return newerror(js, native->data, (first->type == JS_UNDEFINED) ? "" : getstring(js, tostring(js, first)));

    case NATIVE_ERRORTOSTRING:
        {

            struct js_value name = getproperty(js, self, internstring(js, "name"));
            struct js_value message = getproperty(js, self, internstring(js, "message"));
            unsigned int text = tostring(js, &name);

            if (message.type != JS_UNDEFINED && getstring(js, tostring(js, &message))[0])
                text = concat(js, concat(js, text, internstring(js, ": ")), tostring(js, &message));

            return value(JS_STRING, text);

        }

    case NATIVE_DOMPARSER:
        {

            struct js_value parser = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

            if (parser.number)
                addnative(js, parser.number, "parseFromString", NATIVE_PARSEFROMSTRING);

            return parser;

        }

    case NATIVE_PARSEFROMSTRING:
        {

            /* the parsed document is an html element of its own, so it can be searched like one */
            struct js_value parsed = elementvalue(js, html_createelement(js->document, "html"));
            struct js_value head = elementvalue(js, html_createelement(js->document, "head"));
            struct js_value body = elementvalue(js, html_createelement(js->document, "body"));
            char *source = getstring(js, tostring(js, first));

            if (parsed.type != JS_OBJECT || head.type != JS_OBJECT || body.type != JS_OBJECT)
                return undefined();

            html_insert(js->document, nodeof(js, &parsed), nodeof(js, &head), 0);
            html_insert(js->document, nodeof(js, &parsed), nodeof(js, &body), 0);
            html_parsefragment(js->document, nodeof(js, &body), source, cstring_length(source));
            putproperty(js, parsed.number, internstring(js, "head"), &head);
            putproperty(js, parsed.number, internstring(js, "body"), &body);
            putproperty(js, parsed.number, internstring(js, "documentElement"), &parsed);

            return parsed;

        }

    case NATIVE_REPLACECHILDREN:
        if (element)
        {

            while (js->document->nodes[element].first)
                html_remove(js->document, js->document->nodes[element].first);

            for (i = 0; i < call->count; i++)
                html_insert(js->document, element, argumentnode(js, &call->arguments[i]), 0);

            js->changed = 1;

        }

        return undefined();

    case NATIVE_CLICK:
        if (element)
            bubble(js, element, internstring(js, "click"), 0);

        return undefined();

    case NATIVE_DATE:
        return makedate(js, call);

    case NATIVE_DATENOW:
        return numbervalue(js->now);

    case NATIVE_DATEPARSE:
        return numbervalue(date_parse(getstring(js, tostring(js, first))));

    case NATIVE_DATEUTC:
        return numbervalue(dateargument(js, call, 0));

    case NATIVE_ZERO:
        return value(JS_NUMBER, 0);

    case NATIVE_TOFIXED:
    case NATIVE_TOPRECISION:
    case NATIVE_TOLOCALESTRING:
        return value(JS_STRING, formatnumber(js, native->data, toreal(js, self), first));

    case NATIVE_TOSTRING:
        if (self->type == JS_NUMBER && call->count && first->type != JS_UNDEFINED)
            return value(JS_STRING, formatnumber(js, NATIVE_TOSTRING, self->real, first));

        return value(JS_STRING, tostring(js, self));

    case NATIVE_REPEAT:
        {

            unsigned int text = tostring(js, self);
            unsigned int length = cstring_length(getstring(js, text));
            unsigned int start = js->stringcount;
            int count = tonumber(js, first);

            if (count < 0 || start + length * count + 1 > JS_STRINGSIZE)
            {

                throwerror(js, NATIVE_TYPEERROR, "Out of string memory");

                return undefined();

            }

            for (i = 0; i < (unsigned int)count; i++)
                buffer_copy(js->strings + start + i * length, getstring(js, text), length);

            js->strings[start + length * count] = '\0';
            js->stringcount += length * count + 1;

            return value(JS_STRING, start);

        }

    case NATIVE_PADSTART:
    case NATIVE_PADEND:
        {

            unsigned int result = tostring(js, self);
            unsigned int pad = (call->count >= 2) ? tostring(js, second) : internstring(js, " ");
            unsigned int size = cstring_length(getstring(js, pad));
            unsigned int length = tonumber(js, first);
            unsigned int filler = internstring(js, "");

            if (!size)
                return value(JS_STRING, result);

            for (i = cstring_length(getstring(js, result)); i < length && !js->throwing; i++)
                filler = concat(js, filler, addstring(js, getstring(js, pad) + (cstring_length(getstring(js, filler)) % size), 1));

            return value(JS_STRING, (native->data == NATIVE_PADSTART) ? concat(js, filler, result) : concat(js, result, filler));

        }

    case NATIVE_CHARCODEAT:
        if (self->type == JS_STRING)
        {

            unsigned int codepoint;

            return (codepointat(getstring(js, self->number), tonumber(js, first), &codepoint)) ? value(JS_NUMBER, codepoint) : numbervalue(number_nan());

        }

        return undefined();

    case NATIVE_FROMCHARCODE:
        {

            unsigned int result = internstring(js, "");

            for (i = 0; i < call->count; i++)
            {

                char text[4];
                unsigned int length = utf8_write(text, 4, tonumber(js, &call->arguments[i]));

                result = concat(js, result, addstring(js, text, length));

            }

            return value(JS_STRING, result);

        }

    case NATIVE_SUBSTR:
        if (self->type == JS_STRING)
        {

            int length = cstring_length(getstring(js, self->number));
            int start = tonumber(js, first);
            int count = (call->count >= 2) ? tonumber(js, second) : length;

            start = (start < 0) ? ((start + length < 0) ? 0 : start + length) : ((start > length) ? length : start);
            count = (count < 0) ? 0 : (start + count > length) ? length - start : count;

            return value(JS_STRING, addstring(js, getstring(js, self->number) + start, count));

        }

        return undefined();

    case NATIVE_LASTINDEXOF:
        if (self->type == JS_STRING)
        {

            char *haystack = getstring(js, self->number);
            char *needle = getstring(js, tostring(js, first));
            int length = cstring_length(needle);
            int position;

            for (position = (int)cstring_length(haystack) - length; position >= 0; position--)
            {

                if (buffer_match(haystack + position, needle, length))
                    return value(JS_NUMBER, position);

            }

            return value(JS_NUMBER, -1);

        }

        for (i = lengthof(js, self); i > 0; i--)
        {

            struct js_value item = itemat(js, self, i - 1);

            if (strictequal(js, &item, first))
                return value(JS_NUMBER, i - 1);

        }

        return value(JS_NUMBER, -1);

    case NATIVE_ARRAYITEM:
        return itemat(js, self, tonumber(js, first));

    case NATIVE_MAP:
    case NATIVE_FILTER:
    case NATIVE_FIND:
    case NATIVE_FINDINDEX:
    case NATIVE_SOME:
    case NATIVE_EVERY:
        {

            struct js_value result = (native->data == NATIVE_MAP || native->data == NATIVE_FILTER) ? newarray(js) : undefined();
            unsigned int length = lengthof(js, self);

            if (!isfunction(js, first))
            {

                throwerror(js, NATIVE_TYPEERROR, "Value is not a function");

                return undefined();

            }

            for (i = 0; i < length && !js->throwing; i++)
            {

                struct js_value item = itemat(js, self, i);
                struct js_value answer = callback(js, first, self, i, 0);

                if (native->data == NATIVE_MAP)
                    pusharray(js, &result, &answer);
                else if (native->data == NATIVE_FILTER && truthy(js, &answer))
                    pusharray(js, &result, &item);
                else if (native->data == NATIVE_FIND && truthy(js, &answer))
                    return item;
                else if (native->data == NATIVE_FINDINDEX && truthy(js, &answer))
                    return value(JS_NUMBER, i);
                else if (native->data == NATIVE_SOME && truthy(js, &answer))
                    return value(JS_BOOLEAN, 1);
                else if (native->data == NATIVE_EVERY && !truthy(js, &answer))
                    return value(JS_BOOLEAN, 0);

            }

            if (native->data == NATIVE_FINDINDEX)
                return value(JS_NUMBER, -1);

            if (native->data == NATIVE_SOME || native->data == NATIVE_EVERY)
                return value(JS_BOOLEAN, native->data == NATIVE_EVERY);

            return result;

        }

    case NATIVE_REDUCE:
        {

            unsigned int length = lengthof(js, self);
            struct js_value total = (call->count >= 2) ? call->arguments[1] : itemat(js, self, 0);

            if (!isfunction(js, first))
            {

                throwerror(js, NATIVE_TYPEERROR, "Value is not a function");

                return undefined();

            }

            for (i = (call->count >= 2) ? 0 : 1; i < length && !js->throwing; i++)
                total = callback(js, first, self, i, &total);

            return total;

        }

    case NATIVE_REDUCERIGHT:
        {

            unsigned int length = lengthof(js, self);
            struct js_value total = (call->count >= 2) ? call->arguments[1] : itemat(js, self, length - 1);

            if (!isfunction(js, first))
            {

                throwerror(js, NATIVE_TYPEERROR, "Value is not a function");

                return undefined();

            }

            for (i = (call->count >= 2) ? length : length - 1; i > 0 && !js->throwing; i--)
                total = callback(js, first, self, i - 1, &total);

            return total;

        }

    case NATIVE_FINDLAST:
    case NATIVE_FINDLASTINDEX:
        if (!isfunction(js, first))
        {

            throwerror(js, NATIVE_TYPEERROR, "Value is not a function");

            return undefined();

        }

        for (i = lengthof(js, self); i > 0 && !js->throwing; i--)
        {

            struct js_value item = itemat(js, self, i - 1);
            struct js_value answer = callback(js, first, self, i - 1, 0);

            if (truthy(js, &answer))
                return (native->data == NATIVE_FINDLAST) ? item : value(JS_NUMBER, i - 1);

        }

        return (native->data == NATIVE_FINDLAST) ? undefined() : value(JS_NUMBER, -1);

    case NATIVE_AT:
        {

            int length = (self->type == JS_STRING) ? (int)cstring_length(getstring(js, self->number)) : (int)lengthof(js, self);
            int index = number_toint32(toreal(js, first));

            /* a negative index counts from the end */
            if (index < 0)
                index += length;

            if (index < 0 || index >= length)
                return undefined();

            if (self->type == JS_STRING)
                return value(JS_STRING, addstring(js, getstring(js, self->number) + index, 1));

            return itemat(js, self, index);

        }

    case NATIVE_FLAT:
    case NATIVE_FLATMAP:
        {

            struct js_value result = newarray(js);
            struct js_value source;
            double depth = (native->data == NATIVE_FLATMAP || first->type == JS_UNDEFINED) ? 1 : toreal(js, first);

            if (native->data == NATIVE_FLATMAP)
            {

                source = newarray(js);

                for (i = 0; i < lengthof(js, self) && !js->throwing; i++)
                {

                    struct js_value answer = callback(js, first, self, i, 0);

                    pusharray(js, &source, &answer);

                }

            }

            else
            {

                copyvalue(&source, self);

            }

            /* infinity, or any depth past the limit, goes one level past it, so only a cycle or a deeper array is refused */
            flatten(js, &result, &source, (depth > FLATDEPTH) ? FLATDEPTH + 1 : (depth >= 1) ? (unsigned int)depth : 0, 0);

            return result;

        }

    case NATIVE_ARRAYENTRIES:
        {

            struct js_value result = newarray(js);

            for (i = 0; i < lengthof(js, self); i++)
            {

                struct js_value pair = newarray(js);
                struct js_value index = value(JS_NUMBER, i);
                struct js_value item = itemat(js, self, i);

                pusharray(js, &pair, &index);
                pusharray(js, &pair, &item);
                pusharray(js, &result, &pair);

            }

            return result;

        }

    case NATIVE_TOSORTED:
    case NATIVE_TOREVERSED:
        {

            struct js_value copy = copyarray(js, self);
            struct js_value method = value(JS_OBJECT, js->natives[(native->data == NATIVE_TOSORTED) ? NATIVE_SORT : NATIVE_REVERSE]);
            struct call inner;

            initcall(&inner, &method, &copy);
            copyvalue(&inner.arguments[0], first);

            inner.count = call->count;

            callfunction(js, &inner);

            return copy;

        }

    case NATIVE_ARRAYOF:
        {

            struct js_value result = newarray(js);

            for (i = 0; i < call->count; i++)
                pusharray(js, &result, &call->arguments[i]);

            return result;

        }

    case NATIVE_FROMENTRIES:
        {

            struct js_value result = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value list = listof(js, first);

            for (i = 0; result.number && i < lengthof(js, &list); i++)
            {

                struct js_value pair = itemat(js, &list, i);
                struct js_value key = itemat(js, &pair, 0);
                struct js_value item = itemat(js, &pair, 1);

                putproperty(js, result.number, internstring(js, getstring(js, tostring(js, &key))), &item);

            }

            return result;

        }

    case NATIVE_MATCHALL:
        {

            struct js_value result = newarray(js);
            struct js_value zero = value(JS_NUMBER, 0);

            if (!isregex(js, first))
                return result;

            setproperty(js, first, internstring(js, "lastIndex"), &zero);

            /* exec again and again, stepping past empty matches so it cannot stand still */
            for (i = 0; i < GENERATORLIMIT && !js->throwing; i++)
            {

                struct js_value position = getproperty(js, first, internstring(js, "lastIndex"));
                struct js_value match = regexmatch(js, self, first, NATIVE_EXEC);
                struct js_value after;

                if (match.type != JS_OBJECT)
                    break;

                pusharray(js, &result, &match);

                after = getproperty(js, first, internstring(js, "lastIndex"));

                if (tonumber(js, &after) <= tonumber(js, &position))
                {

                    after = value(JS_NUMBER, tonumber(js, &position) + 1);

                    setproperty(js, first, internstring(js, "lastIndex"), &after);

                }

            }

            return result;

        }

    case NATIVE_LOCALECOMPARE:
        {

            int order = comparestrings(getstring(js, tostring(js, self)), getstring(js, tostring(js, first)));

            return value(JS_NUMBER, (order > 0) ? 1 : (order < 0) ? -1 : 0);

        }

    case NATIVE_CODEPOINTAT:
        {

            unsigned int codepoint;

            if (self->type == JS_STRING && codepointat(getstring(js, self->number), tonumber(js, first), &codepoint))
                return value(JS_NUMBER, codepoint);

            return undefined();

        }

    case NATIVE_SELF:
        return call->self;

    case NATIVE_GETCONTEXT:
        /* only the 2d context is drawn */
        if (element && js->document->nodes[element].tag == HTML_TAG_CANVAS && cstring_match(getstring(js, tostring(js, first)), "2d"))
            return getcontext(js, self);

        return value(JS_NULL, 0);

    case NATIVE_ADDCOLORSTOP:
        if (self->type == JS_OBJECT && !findproperty(js, self->number, internstring(js, "@@color")))
            putproperty(js, self->number, internstring(js, "@@color"), second);

        return undefined();

    case NATIVE_FREEZE:
        if (first->type == JS_OBJECT)
        {

            struct js_value yes = value(JS_BOOLEAN, 1);

            putproperty(js, first->number, internstring(js, "@@frozen"), &yes);

        }

        return call->arguments[0];

    case NATIVE_ISFROZEN:
        return value(JS_BOOLEAN, first->type != JS_OBJECT || findproperty(js, first->number, internstring(js, "@@frozen")) != 0);

    case NATIVE_NUMBERFORMAT:
    case NATIVE_DATETIMEFORMAT:
    case NATIVE_PLURALRULES:
    case NATIVE_RELATIVETIME:
    case NATIVE_COLLATOR:
        if (self->type == JS_OBJECT)
        {

            /* every format is en-US, the options that matter most are kept to read when formatting */
            if (second->type == JS_OBJECT)
                putproperty(js, self->number, internstring(js, "@@options"), second);

            addnative(js, self->number, "format", (native->data == NATIVE_NUMBERFORMAT) ? NATIVE_FORMATNUMBER : (native->data == NATIVE_DATETIMEFORMAT) ? NATIVE_FORMATDATE : NATIVE_FORMATRELATIVE);
            addnative(js, self->number, "select", NATIVE_PLURALSELECT);
            addnative(js, self->number, "compare", NATIVE_LOCALECOMPARE);
            addnative(js, self->number, "resolvedOptions", NATIVE_RESOLVEDOPTIONS);

        }

        return call->self;

    case NATIVE_FORMATNUMBER:
        return value(JS_STRING, intlnumber(js, self, toreal(js, first)));

    case NATIVE_FORMATDATE:
        {

            struct js_value options = getproperty(js, self, internstring(js, "@@options"));
            struct js_value timestyle = (options.type == JS_OBJECT) ? getproperty(js, &options, internstring(js, "timeStyle")) : undefined();
            struct js_value hour = (options.type == JS_OBJECT) ? getproperty(js, &options, internstring(js, "hour")) : undefined();
            char text[DATE_TEXTSIZE];

            date_format((first->type == JS_UNDEFINED) ? js->now : toreal(js, first), (timestyle.type != JS_UNDEFINED || hour.type != JS_UNDEFINED) ? DATE_LOCALE : DATE_LOCALEDATE, text);

            return value(JS_STRING, internstring(js, text));

        }

    case NATIVE_PLURALSELECT:
        return value(JS_STRING, internstring(js, (toreal(js, first) == 1) ? "one" : "other"));

    case NATIVE_FORMATRELATIVE:
        {

            /* "in 3 days" and "3 days ago", the unit without its plural s when there is one */
            double amount = toreal(js, first);
            double size = (amount < 0) ? -amount : amount;
            char *unit = getstring(js, tostring(js, second));
            unsigned int length = cstring_length(unit);
            unsigned int text = realstring(js, size);

            if (length && unit[length - 1] == 's')
                length--;

            text = concat(js, concat(js, text, internstring(js, " ")), addstring(js, unit, length));

            if (size != 1)
                text = concat(js, text, internstring(js, "s"));

            return value(JS_STRING, (amount < 0) ? concat(js, text, internstring(js, " ago")) : concat(js, internstring(js, "in "), text));

        }

    case NATIVE_ENCODEURI:
    case NATIVE_ENCODEURICOMPONENT:
        return value(JS_STRING, encodeuri(js, getstring(js, tostring(js, first)), (native->data == NATIVE_ENCODEURICOMPONENT) ? ENCODE_COMPONENT : ENCODE_URI));

    case NATIVE_DECODEURI:
        return value(JS_STRING, decodeuri(js, getstring(js, tostring(js, first))));

    case NATIVE_BTOA:
    case NATIVE_ATOB:
        return value(JS_STRING, base64(js, getstring(js, tostring(js, first)), native->data == NATIVE_BTOA));

    case NATIVE_STRUCTUREDCLONE:
        return structuredclone(js, first);

    case NATIVE_SORT:
    case NATIVE_REVERSE:
        {

            unsigned int length = lengthof(js, self);
            unsigned int width;

            /* a comparator that sorts again would overwrite the scratch, so that is refused */
            if (length * 2 > JS_SCRATCH || js->scratchbusy)
            {

                throwerror(js, NATIVE_RANGEERROR, "Array too long to sort");

                return call->self;

            }

            js->scratchbusy = 1;

            for (i = 0; i < length; i++)
                js->scratch[i] = itemat(js, self, (native->data == NATIVE_REVERSE) ? length - 1 - i : i);

            /* a bottom-up merge sort: stable like the real one, and n log n calls to the comparator */
            for (width = 1; width < length && native->data == NATIVE_SORT && !js->throwing; width *= 2)
            {

                unsigned int start;

                for (start = 0; start < length; start += width * 2)
                {

                    unsigned int left = start;
                    unsigned int middle = (start + width < length) ? start + width : length;
                    unsigned int right = middle;
                    unsigned int end = (start + width * 2 < length) ? start + width * 2 : length;
                    unsigned int out = start;

                    while (left < middle || right < end)
                    {

                        if (right >= end || (left < middle && !js->throwing && compare(js, first, &js->scratch[left], &js->scratch[right]) <= 0))
                            js->scratch[length + out++] = js->scratch[left++];
                        else
                            js->scratch[length + out++] = js->scratch[right++];

                    }

                }

                for (i = 0; i < length; i++)
                    js->scratch[i] = js->scratch[length + i];

            }

            for (i = 0; i < length; i++)
                setitem(js, self, i, &js->scratch[i]);

            js->scratchbusy = 0;

            return call->self;

        }

    case NATIVE_CONCAT:
        if (self->type == JS_STRING)
        {

            unsigned int result = self->number;

            for (i = 0; i < call->count; i++)
                result = concat(js, result, tostring(js, &call->arguments[i]));

            return value(JS_STRING, result);

        }

        {

            struct js_value result = newarray(js);
            unsigned int argument;

            for (i = 0; i < lengthof(js, self); i++)
            {

                struct js_value item = itemat(js, self, i);

                pusharray(js, &result, &item);

            }

            for (argument = 0; argument < call->count; argument++)
            {

                if (lengthof(js, &call->arguments[argument]) || (call->arguments[argument].type == JS_OBJECT && js->objects[call->arguments[argument].number].kind == KIND_ARRAY))
                {

                    for (i = 0; i < lengthof(js, &call->arguments[argument]); i++)
                    {

                        struct js_value item = itemat(js, &call->arguments[argument], i);

                        pusharray(js, &result, &item);

                    }

                }

                else
                {

                    pusharray(js, &result, &call->arguments[argument]);

                }

            }

            return result;

        }

    case NATIVE_POP:
    case NATIVE_SHIFT:
        {

            unsigned int length = lengthof(js, self);
            struct js_value item;

            if (!length)
                return undefined();

            item = itemat(js, self, (native->data == NATIVE_POP) ? length - 1 : 0);

            for (i = 1; i < length && native->data == NATIVE_SHIFT; i++)
            {

                struct js_value next = itemat(js, self, i);

                setitem(js, self, i - 1, &next);

            }

            js->objects[self->number].data--;

            return item;

        }

    case NATIVE_UNSHIFT:
    case NATIVE_SPLICE:
        {

            unsigned int length = lengthof(js, self);
            int start = (native->data == NATIVE_UNSHIFT) ? 0 : tonumber(js, first);
            int removed = (native->data == NATIVE_UNSHIFT) ? 0 : (call->count >= 2) ? tonumber(js, second) : (int)length;
            unsigned int skip = (native->data == NATIVE_UNSHIFT) ? 0 : 2;
            unsigned int added = (call->count > skip) ? call->count - skip : 0;
            struct js_value result = newarray(js);
            unsigned int count = 0;

            if (self->type != JS_OBJECT || js->objects[self->number].kind != KIND_ARRAY)
                return undefined();

            if (length + added > JS_SCRATCH || js->scratchbusy)
            {

                throwerror(js, NATIVE_RANGEERROR, "Array too long to splice");

                return result;

            }

            start = (start < 0) ? ((start + (int)length < 0) ? 0 : start + (int)length) : ((start > (int)length) ? (int)length : start);
            removed = (removed < 0) ? 0 : (start + removed > (int)length) ? (int)length - start : removed;

            for (i = 0; i < (unsigned int)start; i++)
                js->scratch[count++] = itemat(js, self, i);

            for (i = 0; i < added; i++)
                js->scratch[count++] = call->arguments[skip + i];

            for (i = start; i < (unsigned int)(start + removed); i++)
            {

                struct js_value item = itemat(js, self, i);

                pusharray(js, &result, &item);

            }

            for (i = start + removed; i < length; i++)
                js->scratch[count++] = itemat(js, self, i);

            for (i = 0; i < count; i++)
                setitem(js, self, i, &js->scratch[i]);

            js->objects[self->number].data = count;

            return (native->data == NATIVE_UNSHIFT) ? value(JS_NUMBER, count) : result;

        }

    case NATIVE_FILL:
        for (i = 0; i < lengthof(js, self); i++)
            setitem(js, self, i, first);

        return call->self;

    case NATIVE_TEST:
    case NATIVE_EXEC:
        if (isregex(js, self))
            return regexmatch(js, first, self, native->data);

        return undefined();

    case NATIVE_MATCH:
    case NATIVE_SEARCH:
        if (isregex(js, first))
            return regexmatch(js, self, first, native->data);

        return value(JS_NULL, 0);

    case NATIVE_REGEXP:
        {

            unsigned int pattern = (isregex(js, first)) ? js->objects[first->number].data : addstring(js, getstring(js, tostring(js, first)), cstring_length(getstring(js, tostring(js, first))));
            char *flags = (call->count >= 2) ? getstring(js, tostring(js, second)) : "";

            /* the flags must follow the pattern directly */
            if (isregex(js, first) || js->stringcount != pattern + cstring_length(getstring(js, pattern)) + 1)
                pattern = addstring(js, getstring(js, pattern), cstring_length(getstring(js, pattern)));

            addstring(js, flags, cstring_length(flags));

            return value(JS_OBJECT, newobject(js, KIND_REGEX, 0, pattern));

        }

    case NATIVE_REPLACEALL:
        if (self->type == JS_STRING && first->type == JS_STRING)
            return value(JS_STRING, joinarray(js, split(js, self, first).number, getstring(js, tostring(js, second))));

        return (isregex(js, first)) ? regexreplace(js, self, first, second) : call->self;

    case NATIVE_NEWMAP:
    case NATIVE_NEWSET:
        {

            struct js_value collection = value(JS_OBJECT, newobject(js, (native->data == NATIVE_NEWMAP) ? KIND_MAP : KIND_SET, 0, 0));
            struct js_value entries = newarray(js);
            struct js_value items = listof(js, first);

            if (!collection.number || entries.type != JS_OBJECT)
                return undefined();

            js->objects[collection.number].data = entries.number;

            if (first->type == JS_STRING)
            {

                struct js_value empty = value(JS_STRING, internstring(js, ""));

                items = split(js, first, &empty);

            }

            for (i = 0; i < lengthof(js, &items); i++)
            {

                struct js_value item = itemat(js, &items, i);

                if (native->data == NATIVE_NEWMAP)
                {

                    struct js_value key = itemat(js, &item, 0);
                    struct js_value entry = itemat(js, &item, 1);

                    putentry(js, &entries, &key, &entry);

                }

                else
                {

                    putentry(js, &entries, &item, &item);

                }

            }

            return collection;

        }

    case NATIVE_COLLECTIONSET:
    case NATIVE_COLLECTIONGET:
    case NATIVE_COLLECTIONHAS:
    case NATIVE_COLLECTIONDELETE:
    case NATIVE_COLLECTIONCLEAR:
    case NATIVE_COLLECTIONFOREACH:
    case NATIVE_COLLECTIONKEYS:
    case NATIVE_COLLECTIONVALUES:
    case NATIVE_COLLECTIONENTRIES:
        {

            struct js_value entries;
            int found;

            if (kind != KIND_MAP && kind != KIND_SET)
                return undefined();

            entries = value(JS_OBJECT, js->objects[self->number].data);
            found = findentry(js, &entries, first);

            switch (native->data)
            {

            case NATIVE_COLLECTIONSET:
                putentry(js, &entries, first, (kind == KIND_MAP) ? second : first);

                return call->self;

            case NATIVE_COLLECTIONGET:
                return (found >= 0) ? itemat(js, &entries, found + 1) : undefined();

            case NATIVE_COLLECTIONHAS:
                return value(JS_BOOLEAN, found >= 0);

            case NATIVE_COLLECTIONDELETE:
                if (found < 0)
                    return value(JS_BOOLEAN, 0);

                for (i = found; i + 2 < lengthof(js, &entries); i++)
                {

                    struct js_value next = itemat(js, &entries, i + 2);

                    setitem(js, &entries, i, &next);

                }

                js->objects[entries.number].data -= 2;

                return value(JS_BOOLEAN, 1);

            case NATIVE_COLLECTIONCLEAR:
                js->objects[entries.number].data = 0;

                return undefined();

            case NATIVE_COLLECTIONFOREACH:
                for (i = 0; i < lengthof(js, &entries) && isfunction(js, first) && !js->throwing; i += 2)
                {

                    struct js_value item = itemat(js, &entries, i + 1);
                    struct js_value key = itemat(js, &entries, i);
                    struct call each;

                    initcall(&each, first, 0);

                    each.arguments[0] = item;
                    each.arguments[1] = key;
                    each.arguments[2] = call->self;
                    each.count = 3;

                    callfunction(js, &each);

                }

                return undefined();

            case NATIVE_COLLECTIONENTRIES:
                if (kind == KIND_MAP)
                    return listof(js, self);

            /* fall through */
            default:
                {

                    struct js_value result = newarray(js);

                    for (i = (native->data == NATIVE_COLLECTIONKEYS) ? 0 : 1; i < lengthof(js, &entries); i += 2)
                    {

                        struct js_value item = itemat(js, &entries, i);

                        if (native->data == NATIVE_COLLECTIONENTRIES)
                        {

                            struct js_value pair = newarray(js);

                            pusharray(js, &pair, &item);
                            pusharray(js, &pair, &item);

                            item = pair;

                        }

                        pusharray(js, &result, &item);

                    }

                    return result;

                }

            }

        }

    case NATIVE_CALL:
    case NATIVE_APPLY:
        {

            struct call inner;

            initcall(&inner, &call->self, &call->arguments[0]);

            if (native->data == NATIVE_CALL)
            {

                for (i = 1; i < call->count; i++)
                    inner.arguments[inner.count++] = call->arguments[i];

            }

            else if (second->type == JS_OBJECT)
            {

                unsigned int count = (js->objects[second->number].kind == KIND_ARRAY) ? js->objects[second->number].data : 0;

                for (i = 0; i < count && inner.count < ARGUMENTS; i++)
                    inner.arguments[inner.count++] = getproperty(js, second, numberstring(js, i));

            }

            return callfunction(js, &inner);

        }

    case NATIVE_BIND:
        if (isfunction(js, self))
        {

            struct js_value bound = value(JS_OBJECT, newobject(js, KIND_BOUND, 0, self->number));
            struct js_value arguments = newarray(js);

            if (!bound.number)
                return undefined();

            for (i = 1; i < call->count; i++)
                pusharray(js, &arguments, &call->arguments[i]);

            putproperty(js, bound.number, internstring(js, "this"), first);
            putproperty(js, bound.number, internstring(js, "arguments"), &arguments);

            return bound;

        }

        return undefined();

    case NATIVE_HASOWNPROPERTY:
        return value(JS_BOOLEAN, self->type == JS_OBJECT && findproperty(js, self->number, internstring(js, getstring(js, tostring(js, first)))) != 0);

    case NATIVE_OWNSYMBOLS:
        /* symbols are names starting with @@ and never listed as properties */
        return newarray(js);

    case NATIVE_ISPROTOTYPEOF:
        {

            struct js_value root = value(JS_OBJECT, nativefor(js, NATIVE_OBJECT));
            unsigned int current;

            root = getproperty(js, &root, internstring(js, "prototype"));

            if (self->type != JS_OBJECT || first->type != JS_OBJECT)
                return value(JS_BOOLEAN, 0);

            /* every object comes from Object.prototype, other chains are followed through plain objects as instanceof does */
            if (root.type == JS_OBJECT && root.number == self->number)
                return value(JS_BOOLEAN, first->number != self->number);

            for (current = js->objects[first->number].parent; current && js->objects[first->number].kind == KIND_PLAIN; current = js->objects[current].parent)
            {

                if (current == (unsigned int)self->number)
                    return value(JS_BOOLEAN, 1);

                if (js->objects[current].kind != KIND_PLAIN)
                    break;

            }

            return value(JS_BOOLEAN, 0);

        }

    case NATIVE_ENUMERABLE:
        {

            char *name = getstring(js, tostring(js, first));

            /* an own property is enumerable unless it is one of the engine's own @@ names */
            return value(JS_BOOLEAN, self->type == JS_OBJECT && !(name[0] == '@' && name[1] == '@') && findproperty(js, self->number, internstring(js, name)) != 0);

        }

    case NATIVE_HASOWN:
        return value(JS_BOOLEAN, first->type == JS_OBJECT && findproperty(js, first->number, internstring(js, getstring(js, tostring(js, second)))) != 0);

    case NATIVE_CREATEELEMENT:
        return createdelement(js, getstring(js, tostring(js, first)));

    case NATIVE_IMAGE:
        {

            struct js_value image = createdelement(js, "img");

            if (image.type == JS_OBJECT && call->count > 0)
                html_setattribute(js->document, js->objects[image.number].data, "width", getstring(js, tostring(js, first)));

            if (image.type == JS_OBJECT && call->count > 1)
                html_setattribute(js->document, js->objects[image.number].data, "height", getstring(js, tostring(js, second)));

            return image;

        }

    case NATIVE_CREATETEXTNODE:
        return nodevalue(js, html_createtext(js->document, getstring(js, tostring(js, first))));

    case NATIVE_APPEND:
    case NATIVE_PREPEND:
        if (element)
        {

            unsigned int before = (native->data == NATIVE_PREPEND) ? js->document->nodes[element].first : 0;

            for (i = 0; i < call->count; i++)
                insertnode(js, element, argumentnode(js, &call->arguments[i]), before);

            js->changed = 1;

        }

        return (call->count) ? call->arguments[0] : undefined();

    case NATIVE_INSERTBEFORE:
        if (element)
        {

            insertnode(js, element, argumentnode(js, first), nodeof(js, second));

            js->changed = 1;

        }

        return call->arguments[0];

    case NATIVE_REMOVECHILD:
        if (element && nodeof(js, first) && js->document->nodes[nodeof(js, first)].parent == element)
        {

            html_remove(js->document, nodeof(js, first));

            js->changed = 1;

        }

        return call->arguments[0];

    case NATIVE_BEFORE:
    case NATIVE_AFTER:
    case NATIVE_REPLACEWITH:
        node = (element) ? js->document->nodes[element].parent : 0;

        if (node)
        {

            unsigned int before = (native->data == NATIVE_AFTER) ? js->document->nodes[element].next : element;

            for (i = 0; i < call->count; i++)
                insertnode(js, node, argumentnode(js, &call->arguments[i]), before);

            if (native->data == NATIVE_REPLACEWITH)
                html_remove(js->document, element);

            js->changed = 1;

        }

        return undefined();

    case NATIVE_CLONENODE:
    case NATIVE_IMPORTNODE:
        return elementvalue(js, html_clone(js->document, (native->data == NATIVE_IMPORTNODE) ? nodeof(js, first) : element, truthy(js, (native->data == NATIVE_IMPORTNODE) ? second : first)));

    case NATIVE_TOGGLEATTRIBUTE:
        if (element)
        {

            char *attribute = getstring(js, tostring(js, first));
            unsigned int present = html_getattribute(js->document, element, attribute) != 0;
            unsigned int want = (call->count > 1) ? truthy(js, second) : !present;

            if (want && !present)
                html_setattribute(js->document, element, attribute, "");
            else if (!want && present)
                html_removeattribute(js->document, element, attribute);

            js->changed = 1;

            return value(JS_BOOLEAN, want);

        }

        return value(JS_BOOLEAN, 0);

    case NATIVE_CREATEFRAGMENT:
        return elementvalue(js, html_createelement(js->document, "#document-fragment"));

    case NATIVE_CREATEELEMENTNS:
        return createdelement(js, getstring(js, tostring(js, second)));

    case NATIVE_RECT:
    case NATIVE_CLIENTRECTS:
        {

            struct js_rect box = measure(js, element);
            struct js_value rect = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value list;
            unsigned int f;

            if (!rect.number)
                return undefined();

            for (f = 0; f < RECTFIELDS; f++)
            {

                int number = (f == 0 || f == 4) ? box.x : (f == 1 || f == 5) ? box.y : (f == 2) ? box.w : (f == 3) ? box.h : (f == 6) ? box.x + box.w : box.y + box.h;
                struct js_value field = value(JS_NUMBER, number);

                putproperty(js, rect.number, internstring(js, rectfields[f]), &field);

            }

            if (native->data == NATIVE_RECT)
                return rect;

            list = newarray(js);

            pusharray(js, &list, &rect);

            return list;

        }

    case NATIVE_SEARCHPARAMS:
    case NATIVE_FORMDATA:
        return newparams(js, call, native->data == NATIVE_FORMDATA);

    case NATIVE_PARAMSGET:
    case NATIVE_PARAMSGETALL:
    case NATIVE_PARAMSHAS:
    case NATIVE_PARAMSSET:
    case NATIVE_PARAMSAPPEND:
    case NATIVE_PARAMSDELETE:
    case NATIVE_PARAMSTOSTRING:
    case NATIVE_PARAMSFOREACH:
    case NATIVE_PARAMSENTRIES:
    case NATIVE_PARAMSKEYS:
    case NATIVE_PARAMSVALUES:
        return callparams(js, native->data, call);

    case NATIVE_PERFORMANCENOW:
        /* there is no fine clock, so time moves on a little with every look at it */
        js->ticks += 0.1;

        return numbervalue(js->ticks);

    case NATIVE_RANDOMVALUES:
        for (i = 0; first->type == JS_OBJECT && i < lengthof(js, first); i++)
        {

            struct js_value byte = value(JS_NUMBER, randomnumber(js) & 255);

            setproperty(js, first, numberstring(js, i), &byte);

        }

        return call->arguments[0];

    case NATIVE_RESOLVEDOPTIONS:
        {

            struct js_value options = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value locale = stringvalue(js, "en-US");
            struct js_value zone = stringvalue(js, "UTC");
            struct js_value calendar = stringvalue(js, "gregory");
            struct js_value digits = stringvalue(js, "latn");

            if (!options.number)
                return undefined();

            /* every format is en-US, and the clock is read as UTC */
            putproperty(js, options.number, internstring(js, "locale"), &locale);
            putproperty(js, options.number, internstring(js, "timeZone"), &zone);
            putproperty(js, options.number, internstring(js, "calendar"), &calendar);
            putproperty(js, options.number, internstring(js, "numberingSystem"), &digits);

            return options;

        }

    case NATIVE_SUBMIT:
        if (element)
        {

            char *method = html_getattribute(js->document, element, "method");
            char *action = html_getattribute(js->document, element, "action");
            struct js_value params = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value serialize = value(JS_OBJECT, js->natives[NATIVE_PARAMSTOSTRING]);
            struct js_property *location = findproperty(js, js->global, internstring(js, "location"));
            struct js_value entries;
            struct js_value query;
            struct js_value href;

            unsigned int posting = method && cstring_length(method) == 4 && findword(method, 4, "post");

            if (!params.number)
                return undefined();

            entries = paramsof(js, &params);

            collectform(js, &entries, element);

            query = callargument(js, &serialize, &params, 0);
            action = (action) ? action : "";

            /* a post sends the fields as its body, a get puts them in the address */
            if (posting && action[0])
                href = value(JS_STRING, internstring(js, action));
            else if (posting && location && location->value.type == JS_OBJECT)
                href = getproperty(js, &location->value, internstring(js, "href"));
            else
                href = value(JS_STRING, concat(js, internstring(js, action), concat(js, internstring(js, (buffer_findbyte(action, cstring_length(action), '?') < cstring_length(action)) ? "&" : "?"), tostring(js, &query))));

            js->posturl = (posting) ? (unsigned int)href.number : 0;
            js->postbody = (posting) ? tostring(js, &query) : 0;

            /* the browser opens it once the scripts are done, like location.href */
            if (location && location->value.type == JS_OBJECT)
                putproperty(js, location->value.number, internstring(js, "href"), &href);

        }

        return undefined();

    case NATIVE_IDLECALLBACK:
    case NATIVE_POSTMESSAGE:
        {

            /* both run later like a timer, one with a deadline and the other as a message event */
            struct js_value later = value(JS_OBJECT, newobject(js, KIND_NATIVE, 0, (native->data == NATIVE_IDLECALLBACK) ? NATIVE_IDLERUN : NATIVE_MESSAGERUN));

            if (!later.number || js->timercount >= JS_TIMERS || (native->data == NATIVE_IDLECALLBACK && !isfunction(js, first)))
                return value(JS_NUMBER, 0);

            putproperty(js, later.number, internstring(js, "@@argument"), first);

            js->timers[js->timercount++] = later.number;

            return (native->data == NATIVE_IDLECALLBACK) ? value(JS_NUMBER, js->timercount) : undefined();

        }

    case NATIVE_IDLERUN:
        {

            struct js_value callback = getproperty(js, &call->function, internstring(js, "@@argument"));
            struct js_value deadline = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value no = value(JS_BOOLEAN, 0);

            if (!deadline.number)
                return undefined();

            putproperty(js, deadline.number, internstring(js, "didTimeout"), &no);
            addnative(js, deadline.number, "timeRemaining", NATIVE_IDLELEFT);

            return callargument(js, &callback, 0, &deadline);

        }

    case NATIVE_WRITE:
    case NATIVE_WRITELN:
        {

            unsigned int script = js->script;
            unsigned int holder;
            unsigned int parent;
            unsigned int child;
            unsigned int text = internstring(js, "");

            /* like a browser, only a script the parser ran may write, and what it writes goes in right after it */
            if (!script || !iswriter(js, script) || !isconnected(js, script))
                return undefined();

            for (i = 0; i < call->count; i++)
                text = concat(js, text, tostring(js, &call->arguments[i]));

            if (native->data == NATIVE_WRITELN)
                text = concat(js, text, internstring(js, "\n"));

            holder = html_createelement(js->document, "div");

            if (!holder)
                return undefined();

            if (js->writer != script)
            {

                js->writer = script;
                js->writeafter = script;

            }

            html_parsefragment(js->document, holder, getstring(js, text), cstring_length(getstring(js, text)));

            parent = js->document->nodes[script].parent;

            while ((child = js->document->nodes[holder].first))
            {

                unsigned int node;

                html_insert(js->document, parent, child, js->document->nodes[js->writeafter].next);

                js->writeafter = child;

                /* its scripts run right after the one that wrote them, as the parser would run them */
                for (node = child; node; node = html_next(js->document, node, child))
                {

                    if (js->document->nodes[node].tag != HTML_TAG_SCRIPT)
                        continue;

                    if (js->writtencount < JS_SCRIPTS)
                        js->written[js->writtencount++] = node;
                    else
                        js->errors++;

                }

            }

            js->changed = 1;

        }

        return undefined();

    case NATIVE_IDLELEFT:
        return value(JS_NUMBER, 50);

    case NATIVE_MESSAGERUN:
        {

            struct js_value data = getproperty(js, &call->function, internstring(js, "@@argument"));
            struct js_value event = newevent(js, internstring(js, "message"));
            struct js_value window = value(JS_OBJECT, js->global);
            struct js_value location = lookup(js, js->global, internstring(js, "location"));
            struct js_value origin;

            if (!event.number)
                return undefined();

            origin = (location.type == JS_OBJECT) ? getproperty(js, &location, internstring(js, "origin")) : value(JS_STRING, internstring(js, ""));

            putproperty(js, event.number, internstring(js, "data"), &data);
            putproperty(js, event.number, internstring(js, "origin"), &origin);
            putproperty(js, event.number, internstring(js, "source"), &window);
            bubble(js, 0, internstring(js, "message"), &event);

            return undefined();

        }

    case NATIVE_NAVIGATE:
        {

            struct js_property *location = findproperty(js, js->global, internstring(js, "location"));
            struct js_value href = value(JS_STRING, tostring(js, first));

            /* the browser opens what href says once the scripts are done */
            if (location && location->value.type == JS_OBJECT)
                putproperty(js, location->value.number, internstring(js, "href"), &href);

            return undefined();

        }

    case NATIVE_RELOAD:
        js->reload = 1;

        return undefined();

    case NATIVE_RANDOMUUID:
        {

            char text[37];

            for (i = 0; i < 36; i++)
                text[i] = (i == 8 || i == 13 || i == 18 || i == 23) ? '-' : (i == 14) ? '4' : "0123456789abcdef"[(i == 19) ? 8 + (randomnumber(js) & 3) : randomnumber(js) & 15];

            text[36] = '\0';

            return value(JS_STRING, internstring(js, text));

        }

    case NATIVE_HISTORYSTATE:
        /* nothing is navigated, the state is just kept */
        if (self->type == JS_OBJECT)
            putproperty(js, self->number, internstring(js, "state"), first);

        return undefined();

    case NATIVE_XHR:
        if (self->type == JS_OBJECT)
        {

            struct js_value zero = value(JS_NUMBER, 0);
            struct js_value empty = value(JS_STRING, internstring(js, ""));
            struct js_value listeners = newarray(js);

            putproperty(js, self->number, internstring(js, "readyState"), &zero);
            putproperty(js, self->number, internstring(js, "status"), &zero);
            putproperty(js, self->number, internstring(js, "responseText"), &empty);
            putproperty(js, self->number, internstring(js, "responseType"), &empty);
            putproperty(js, self->number, internstring(js, "@@listeners"), &listeners);
            addnative(js, self->number, "open", NATIVE_XHROPEN);
            addnative(js, self->number, "send", NATIVE_XHRSEND);
            addnative(js, self->number, "abort", NATIVE_NOOP);
            addnative(js, self->number, "setRequestHeader", NATIVE_XHRHEADER);
            addnative(js, self->number, "getResponseHeader", NATIVE_HEADERSGET);
            addnative(js, self->number, "getAllResponseHeaders", NATIVE_NOOP);
            addnative(js, self->number, "addEventListener", NATIVE_XHRLISTEN);
            addnative(js, self->number, "removeEventListener", NATIVE_NOOP);

        }

        return call->self;

    case NATIVE_XHROPEN:
        if (self->type == JS_OBJECT)
        {

            struct js_value opened = value(JS_NUMBER, 1);
            struct js_value async = value(JS_BOOLEAN, call->count < 3 || truthy(js, &call->arguments[2]));
            struct js_value url = value(JS_STRING, tostring(js, second));

            putproperty(js, self->number, internstring(js, "@@method"), first);
            putproperty(js, self->number, internstring(js, "@@url"), &url);
            putproperty(js, self->number, internstring(js, "@@async"), &async);
            putproperty(js, self->number, internstring(js, "readyState"), &opened);

        }

        return undefined();

    case NATIVE_XHRSEND:
        if (self->type == JS_OBJECT)
        {

            struct js_value method = getproperty(js, self, internstring(js, "@@method"));
            struct js_value url = getproperty(js, self, internstring(js, "@@url"));
            struct js_value async = getproperty(js, self, internstring(js, "@@async"));
            struct js_value type = getproperty(js, self, internstring(js, "@@type"));
            struct js_response loaded = loadurl(js, &method, &url, first, &type);
            struct js_value status = value(JS_NUMBER, loaded.status);
            struct js_value body = bodystring(js, &loaded);
            struct js_value finish;

            putproperty(js, self->number, internstring(js, "@@status"), &status);
            putproperty(js, self->number, internstring(js, "@@body"), &body);

            /* a synchronous request is done when send returns, otherwise it finishes like a timer */
            if (!truthy(js, &async))
            {

                finishxhr(js, self);

                return undefined();

            }

            finish = value(JS_OBJECT, newobject(js, KIND_NATIVE, 0, NATIVE_XHRFINISH));

            if (!finish.number || js->timercount >= JS_TIMERS)
            {

                js->errors++;

                return undefined();

            }

            putproperty(js, finish.number, internstring(js, "@@xhr"), self);

            js->timers[js->timercount++] = finish.number;

        }

        return undefined();

    case NATIVE_XHRFINISH:
        {

            struct js_value xhr = getproperty(js, &call->function, internstring(js, "@@xhr"));

            if (xhr.type == JS_OBJECT)
                finishxhr(js, &xhr);

        }

        return undefined();

    case NATIVE_XHRHEADER:
        {

            char *name = getstring(js, tostring(js, first));

            /* only the type matters, it goes with a body */
            if (self->type == JS_OBJECT && cstring_length(name) == 12 && findword(name, 12, "content-type"))
            {

                struct js_value type = value(JS_STRING, tostring(js, second));

                putproperty(js, self->number, internstring(js, "@@type"), &type);

            }

        }

        return undefined();

    case NATIVE_XHRLISTEN:
        if (self->type == JS_OBJECT && isfunction(js, second))
        {

            struct js_value listeners = getproperty(js, self, internstring(js, "@@listeners"));

            pusharray(js, &listeners, first);
            pusharray(js, &listeners, second);

        }

        return undefined();

    case NATIVE_ABORTCONTROLLER:
        if (self->type == JS_OBJECT)
        {

            struct js_value signal = newsignal(js, 0);

            if (!signal.number)
                return undefined();

            putproperty(js, self->number, internstring(js, "signal"), &signal);
            addnative(js, self->number, "abort", NATIVE_ABORT);

        }

        return call->self;

    /* timers run as soon as they can here, so a signal for a timeout or for any of some signals stays open */
    case NATIVE_SIGNALABORT:
    case NATIVE_SIGNALOPEN:
        return newsignal(js, native->data == NATIVE_SIGNALABORT);

    case NATIVE_ABORT:
        {

            struct js_value signal = getproperty(js, self, internstring(js, "signal"));
            struct js_value yes = value(JS_BOOLEAN, 1);

            if (signal.type == JS_OBJECT)
                putproperty(js, signal.number, internstring(js, "aborted"), &yes);

            return undefined();

        }

    case NATIVE_TEXTENCODER:
        if (self->type == JS_OBJECT)
        {

            struct js_value encoding = value(JS_STRING, internstring(js, "utf-8"));

            putproperty(js, self->number, internstring(js, "encoding"), &encoding);
            addnative(js, self->number, "encode", NATIVE_ENCODE);
            addnative(js, self->number, "decode", NATIVE_DECODE);

        }

        return call->self;

    case NATIVE_ENCODE:
        {

            /* without typed arrays the bytes come as a plain array */
            struct js_value result = newarray(js);
            char *text = getstring(js, tostring(js, first));

            for (i = 0; text[i]; i++)
            {

                struct js_value byte = value(JS_NUMBER, (unsigned char)text[i]);

                pusharray(js, &result, &byte);

            }

            return result;

        }

    case NATIVE_DECODE:
        {

            unsigned int start = js->stringcount;
            unsigned int length = lengthof(js, first);

            if (start + length + 1 > JS_STRINGSIZE)
                return value(JS_STRING, internstring(js, ""));

            for (i = 0; i < length; i++)
            {

                struct js_value byte = itemat(js, first, i);

                js->strings[js->stringcount++] = (char)tonumber(js, &byte);

            }

            js->strings[js->stringcount++] = '\0';

            return value(JS_STRING, start);

        }

    case NATIVE_DEFINEELEMENT:
        /* elements are not upgraded, the class is only remembered */
        if (self->type == JS_OBJECT)
            putproperty(js, self->number, internstring(js, getstring(js, tostring(js, first))), second);

        return undefined();

    case NATIVE_GETELEMENT:
        return getproperty(js, self, internstring(js, getstring(js, tostring(js, first))));

    case NATIVE_WHENDEFINED:
        {

            struct js_value none = undefined();

            return promisevalue(js, PROMISE_FULFILLED, &none);

        }

    case NATIVE_REMOVE:
        if (element)
        {

            html_remove(js->document, element);

            js->changed = 1;

        }

        return undefined();

    case NATIVE_INSERTADJACENTHTML:
        if (element)
        {

            char *where = getstring(js, tostring(js, first));
            char *source = getstring(js, tostring(js, second));
            unsigned int parent = js->document->nodes[element].parent;
            unsigned int holder = html_createelement(js->document, "div");

            if (!holder)
                return undefined();

            html_parsefragment(js->document, holder, source, cstring_length(source));

            if (cstring_match(where, "beforebegin"))
                moveall(js, holder, parent, element);
            else if (cstring_match(where, "afterbegin"))
                moveall(js, holder, element, js->document->nodes[element].first);
            else if (cstring_match(where, "afterend"))
                moveall(js, holder, parent, js->document->nodes[element].next);
            else
                moveall(js, holder, element, 0);

            js->changed = 1;

        }

        return undefined();

    case NATIVE_SETTIMEOUT:
        if (!isfunction(js, first))
            return value(JS_NUMBER, 0);

        /* a full table drops the timer, which is counted so it shows */
        if (js->timercount >= JS_TIMERS)
        {

            js->errors++;

            return value(JS_NUMBER, 0);

        }

        js->timers[js->timercount++] = first->number;

        return value(JS_NUMBER, js->timercount);


    case NATIVE_STARTSWITH:
    case NATIVE_ENDSWITH:
    case NATIVE_INCLUDES:
        if (self->type == JS_STRING)
        {

            char *haystack = getstring(js, self->number);
            char *needle = getstring(js, tostring(js, first));
            unsigned int length = cstring_length(haystack);
            unsigned int size = cstring_length(needle);

            if (size > length)
                return value(JS_BOOLEAN, 0);

            if (native->data == NATIVE_STARTSWITH)
                return value(JS_BOOLEAN, buffer_match(haystack, needle, size));

            if (native->data == NATIVE_ENDSWITH)
                return value(JS_BOOLEAN, buffer_match(haystack + length - size, needle, size));

            for (i = 0; i + size <= length; i++)
            {

                if (buffer_match(haystack + i, needle, size))
                    return value(JS_BOOLEAN, 1);

            }

            return value(JS_BOOLEAN, 0);

        }

        if (native->data == NATIVE_INCLUDES && self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY)
        {

            for (i = 0; i < js->objects[self->number].data; i++)
            {

                struct js_value item = getproperty(js, self, numberstring(js, i));

                /* includes finds NaN, which is never equal to itself */
                if (strictequal(js, &item, first) || (item.type == JS_NUMBER && first->type == JS_NUMBER && number_isnan(item.real) && number_isnan(first->real)))
                    return value(JS_BOOLEAN, 1);

            }

        }

        return value(JS_BOOLEAN, 0);

    case NATIVE_TRIM:
    case NATIVE_TRIMSTART:
    case NATIVE_TRIMEND:
        if (self->type == JS_STRING)
        {

            char *text = getstring(js, self->number);
            unsigned int end = cstring_length(text);
            unsigned int start = 0;

            while (native->data != NATIVE_TRIMEND && start < end && isspace(text[start]))
                start++;

            while (native->data != NATIVE_TRIMSTART && end > start && isspace(text[end - 1]))
                end--;

            return value(JS_STRING, addstring(js, text + start, end - start));

        }

        return undefined();

    case NATIVE_CHARAT:
        if (self->type == JS_STRING)
        {

            unsigned int index = tonumber(js, first);

            return (index < cstring_length(getstring(js, self->number))) ? value(JS_STRING, addstring(js, getstring(js, self->number) + index, 1)) : value(JS_STRING, internstring(js, ""));

        }

        return undefined();

    case NATIVE_SUBSTRING:
        if (self->type == JS_STRING)
        {

            int length = cstring_length(getstring(js, self->number));
            int start = (call->count) ? tonumber(js, first) : 0;
            int end = (call->count >= 2 && second->type != JS_UNDEFINED) ? tonumber(js, second) : length;
            int low;
            int high;

            /* unlike slice, both ends are clamped to the string and taken in either order */
            start = (start < 0) ? 0 : (start > length) ? length : start;
            end = (end < 0) ? 0 : (end > length) ? length : end;
            low = (start < end) ? start : end;
            high = (start < end) ? end : start;

            return value(JS_STRING, addstring(js, getstring(js, self->number) + low, high - low));

        }

        return undefined();

    case NATIVE_SLICE:
        {

            unsigned int array = self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY;
            int length = (array) ? (int)js->objects[self->number].data : (self->type == JS_STRING) ? (int)cstring_length(getstring(js, self->number)) : 0;
            int start = (call->count) ? tonumber(js, first) : 0;
            int end = (call->count >= 2 && second->type != JS_UNDEFINED) ? tonumber(js, second) : length;
            struct js_value result;

            start = (start < 0) ? ((start + length < 0) ? 0 : start + length) : ((start > length) ? length : start);
            end = (end < 0) ? ((end + length < 0) ? 0 : end + length) : ((end > length) ? length : end);
            end = (end < start) ? start : end;

            if (self->type == JS_STRING)
                return value(JS_STRING, addstring(js, getstring(js, self->number) + start, end - start));

            if (!array)
                return undefined();

            result = newarray(js);

            for (; start < end; start++)
            {

                struct js_value item = getproperty(js, self, numberstring(js, start));

                pusharray(js, &result, &item);

            }

            return result;

        }

    case NATIVE_SPLIT:
        if (self->type == JS_STRING && isregex(js, first))
            return regexsplit(js, self, first);

        return (self->type == JS_STRING) ? split(js, self, first) : undefined();

    case NATIVE_REPLACE:
        if (self->type == JS_STRING && isregex(js, first))
            return regexreplace(js, self, first, second);

        if (self->type == JS_STRING && first->type == JS_STRING)
        {

            char *text = getstring(js, self->number);
            char *pattern = getstring(js, first->number);
            unsigned int size = cstring_length(pattern);

            for (i = 0; i + size <= cstring_length(text); i++)
            {

                if (buffer_match(text + i, pattern, size))
                {

                    unsigned int head = addstring(js, text, i);
                    unsigned int tail = concat(js, tostring(js, second), addstring(js, getstring(js, self->number) + i + size, cstring_length(getstring(js, self->number) + i + size)));

                    return value(JS_STRING, concat(js, head, tail));

                }

            }

        }

        return (self->type == JS_STRING) ? value(JS_STRING, self->number) : undefined();

    case NATIVE_ADDEVENTLISTENER:
        if (call->count < 2 || !isfunction(js, second))
            return undefined();

        /* a full table drops the listener, which is counted so it shows */
        if (js->listenercount >= JS_LISTENERS)
        {

            js->errors++;

            return undefined();

        }

        {

            struct js_listener *listener = &js->listeners[js->listenercount++];

            listener->node = (kind == KIND_MEDIA) ? JS_MEDIA : element;
            listener->type = internstring(js, getstring(js, tostring(js, first)));
            listener->function = second->number;

        }

        return undefined();

    case NATIVE_REMOVEEVENTLISTENER:
        {

            unsigned int node = (kind == KIND_MEDIA) ? JS_MEDIA : element;
            unsigned int type = internstring(js, getstring(js, tostring(js, first)));

            for (i = 0; i < js->listenercount; i++)
            {

                struct js_listener *listener = &js->listeners[i];

                if (listener->node == node && listener->type == type && second->type == JS_OBJECT && listener->function == (unsigned int)second->number)
                {

                    buffer_copy(listener, &js->listeners[js->listenercount - 1], sizeof (struct js_listener));

                    js->listenercount--;

                    break;

                }

            }

        }

        return undefined();

    case NATIVE_SETATTRIBUTE:
        if (element)
        {

            html_setattribute(js->document, element, getstring(js, tostring(js, first)), getstring(js, tostring(js, second)));

            js->changed = 1;

        }

        return undefined();

    case NATIVE_GETATTRIBUTE:
        {

            char *attribute = (element) ? html_getattribute(js->document, element, getstring(js, tostring(js, first))) : 0;

            return (attribute) ? stringvalue(js, attribute) : value(JS_NULL, 0);

        }

    case NATIVE_HASATTRIBUTE:
        return value(JS_BOOLEAN, element && html_getattribute(js->document, element, getstring(js, tostring(js, first))) != 0);

    case NATIVE_REMOVEATTRIBUTE:
        if (element)
        {

            html_removeattribute(js->document, element, getstring(js, tostring(js, first)));

            js->changed = 1;

        }

        return undefined();

    case NATIVE_MATCHMEDIA:
        return value(JS_OBJECT, newobject(js, KIND_MEDIA, 0, tostring(js, first)));

    case NATIVE_GETITEM:
        {

            struct js_property *property = findproperty(js, js->storage, internstring(js, getstring(js, tostring(js, first))));

            return (property) ? property->value : value(JS_NULL, 0);

        }

    case NATIVE_SETITEM:
        {

            struct js_value text = value(JS_STRING, tostring(js, second));

            putproperty(js, js->storage, internstring(js, getstring(js, tostring(js, first))), &text);

        }

        return undefined();

    case NATIVE_REMOVEITEM:
        {

            struct js_property *property = findproperty(js, js->storage, internstring(js, getstring(js, tostring(js, first))));

            if (property)
                property->value = value(JS_NULL, 0);

        }

        return undefined();

    case NATIVE_INDEXOF:
        if (self->type == JS_STRING)
        {

            char *haystack = getstring(js, self->number);
            char *needle = getstring(js, tostring(js, first));
            unsigned int length = cstring_length(needle);

            for (i = 0; i + length <= cstring_length(haystack); i++)
            {

                if (buffer_match(haystack + i, needle, length))
                    return value(JS_NUMBER, i);

            }

            return value(JS_NUMBER, -1);

        }

        if (self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY)
        {

            for (i = 0; i < js->objects[self->number].data; i++)
            {

                struct js_property *property = findproperty(js, self->number, numberstring(js, i));

                if (property && strictequal(js, &property->value, first))
                    return value(JS_NUMBER, i);

            }

        }

        return value(JS_NUMBER, -1);

    case NATIVE_PUSH:
        if (self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY)
        {

            for (i = 0; i < call->count; i++)
                setproperty(js, self, numberstring(js, js->objects[self->number].data), &call->arguments[i]);

            return value(JS_NUMBER, js->objects[self->number].data);

        }

        return undefined();

    case NATIVE_JOIN:
        if (self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY)
            return value(JS_STRING, joinarray(js, self->number, (call->count) ? getstring(js, tostring(js, first)) : ","));

        return undefined();

    case NATIVE_TOUPPERCASE:
    case NATIVE_TOLOWERCASE:
        if (self->type == JS_STRING)
        {

            struct js_value result = stringvalue(js, getstring(js, self->number));
            char *text = getstring(js, result.number);

            for (i = 0; text[i]; i++)
            {

                if (native->data == NATIVE_TOUPPERCASE && text[i] >= 'a' && text[i] <= 'z')
                    text[i] -= 32;

                if (native->data == NATIVE_TOLOWERCASE && text[i] >= 'A' && text[i] <= 'Z')
                    text[i] += 32;

            }

            return result;

        }

        return undefined();

    }

    return undefined();

}

static struct js_value rungenerator(struct js_engine *js, unsigned int body, unsigned int scope)
{

    struct js_value values = newarray(js);
    struct js_value next = value(JS_OBJECT, js->natives[NATIVE_GENERATORNEXT]);
    struct js_value stop = value(JS_OBJECT, js->natives[NATIVE_GENERATORRETURN]);
    struct js_value index = value(JS_NUMBER, 0);
    struct completion completion;
    unsigned int outer = js->generator;

    /* there is no suspending, so the body runs to its end and its values are handed out afterwards */
    if (!values.number)
        return undefined();

    js->generator = values.number;
    completion.type = COMPLETION_NORMAL;

    execlist(js, body, scope, &completion);

    js->generator = outer;

    if (js->generatorstop)
    {

        js->generatorstop = 0;
        js->throwing = 0;

    }

    putproperty(js, values.number, internstring(js, "next"), &next);
    putproperty(js, values.number, internstring(js, "return"), &stop);
    putproperty(js, values.number, internstring(js, "@@index"), &index);

    return values;

}

static struct js_value callfunction(struct js_engine *js, struct call *call)
{

    struct js_object *function;
    struct js_node *node;
    struct completion completion;
    struct js_value result;
    struct js_value target = (js->constructing) ? call->function : undefined();
    unsigned int scope;
    unsigned int parameter;
    unsigned int i = 0;

    js->constructing = 0;

    if (!isfunction(js, &call->function))
    {

        throwerror(js, NATIVE_TYPEERROR, "Value is not a function");

        return undefined();

    }

    function = &js->objects[call->function.number];

    if (function->kind == KIND_NATIVE)
        return callnative(js, call);

    if (function->kind == KIND_BOUND)
    {

        struct js_value target = value(JS_OBJECT, function->data);
        struct js_value boundthis = getproperty(js, &call->function, internstring(js, "this"));
        struct js_value boundarguments = getproperty(js, &call->function, internstring(js, "arguments"));
        unsigned int count = (boundarguments.type == JS_OBJECT) ? js->objects[boundarguments.number].data : 0;
        struct call bound;

        initcall(&bound, &target, &boundthis);

        for (i = 0; i < count && bound.count < ARGUMENTS; i++)
            bound.arguments[bound.count++] = getproperty(js, &boundarguments, numberstring(js, i));

        for (i = 0; i < call->count && bound.count < ARGUMENTS; i++)
            bound.arguments[bound.count++] = call->arguments[i];

        return callfunction(js, &bound);

    }

    if (js->depth >= DEPTHLIMIT)
    {

        throwerror(js, NATIVE_RANGEERROR, "Too much recursion");

        return undefined();

    }

    node = &js->nodes[function->data];
    scope = newobject(js, KIND_SCOPE, function->parent, 0);

    if (!scope)
    {

        throwerror(js, NATIVE_TYPEERROR, "Out of objects");

        return undefined();

    }

    if (!(node->c & FUNCTION_ARROW))
    {

        declare(js, scope, internstring(js, "this"), &call->self);

        if (node->c & FUNCTION_NEWTARGET)
            declare(js, scope, internstring(js, "new.target"), &target);

    }

    if (node->c & FUNCTION_ARGUMENTS)
    {

        struct js_value arguments = newarray(js);

        for (i = 0; i < call->count; i++)
            pusharray(js, &arguments, &call->arguments[i]);

        declare(js, scope, internstring(js, "arguments"), &arguments);

        i = 0;

    }

    if (node->c & FUNCTION_CLASS)
    {

        struct js_value fields = getproperty(js, &call->function, internstring(js, "@@fields"));
        unsigned int field;

        for (field = 0; field + 1 < lengthof(js, &fields) && !js->throwing; field += 2)
        {

            struct js_value name = itemat(js, &fields, field);
            struct js_value initializer = itemat(js, &fields, field + 1);
            struct js_value initial = callwith(js, &initializer, &call->self);

            setproperty(js, &call->self, name.number, &initial);

        }

    }

    if (node->c & FUNCTION_DERIVED)
    {

        struct js_value constructor = lookup(js, function->parent, internstring(js, "super"));

        if (!js->throwing)
        {

            struct call parent;
            struct js_value made;

            initcall(&parent, &constructor, &call->self);

            for (i = 0; i < call->count; i++)
                parent.arguments[i] = call->arguments[i];

            parent.count = call->count;

            made = callfunction(js, &parent);

            if (constructor.type == JS_OBJECT && js->objects[constructor.number].kind == KIND_NATIVE)
                adoptnative(js, &call->self, &made);

        }

    }

    for (parameter = node->a; parameter; parameter = js->nodes[parameter].next)
    {

        struct js_value argument = undefined();

        if (i < call->count)
            copyvalue(&argument, &call->arguments[i]);

        if (js->nodes[parameter].op)
        {

            unsigned int rest;

            argument = newarray(js);

            for (rest = i; rest < call->count; rest++)
                pusharray(js, &argument, &call->arguments[rest]);

        }

        if (argument.type == JS_UNDEFINED && js->nodes[parameter].a)
            argument = evaluate(js, js->nodes[parameter].a, scope);

        if (js->nodes[parameter].type == NODE_DECLARATOR)
            bindpattern(js, scope, parameter, &argument);
        else
            declare(js, scope, js->nodes[parameter].value, &argument);

        i++;

    }

    if (!node->op)
        hoistlist(js, scope, js->nodes[node->b].a);

    js->depth++;

    if (node->c & FUNCTION_GENERATOR)
    {

        result = rungenerator(js, js->nodes[node->b].a, scope);

    }

    else if (node->op)
    {

        result = evaluate(js, node->b, scope);

    }

    else
    {

        completion.type = COMPLETION_NORMAL;

        execlist(js, js->nodes[node->b].a, scope, &completion);

        result = (completion.type == COMPLETION_RETURN) ? completion.value : undefined();

    }

    js->depth--;

    /* an async function hands back a promise of what it returned or threw */
    if (node->c & FUNCTION_ASYNC && !(node->c & FUNCTION_GENERATOR))
        result = asyncresult(js, &result);

    return result;

}

static void collectarguments(struct js_engine *js, struct call *call, unsigned int first, unsigned int scope)
{

    unsigned int argument;

    call->count = 0;

    for (argument = first; argument && !js->throwing; argument = js->nodes[argument].next)
    {

        struct js_value evaluated = evaluate(js, (js->nodes[argument].type == NODE_SPREAD) ? js->nodes[argument].a : argument, scope);
        unsigned int i;

        if (js->nodes[argument].type != NODE_SPREAD)
        {

            if (call->count < ARGUMENTS)
                copyvalue(&call->arguments[call->count++], &evaluated);

            continue;

        }

        evaluated = listof(js, &evaluated);

        for (i = 0; i < lengthof(js, &evaluated) && call->count < ARGUMENTS; i++)
            call->arguments[call->count++] = itemat(js, &evaluated, i);

    }

    for (argument = call->count; argument < ARGUMENTS; argument++)
        call->arguments[argument] = undefined();

}

static unsigned int propertyname(struct js_engine *js, unsigned int node, unsigned int scope)
{

    struct js_node *member = &js->nodes[node];
    struct js_value key;

    if (member->type == NODE_MEMBER)
        return member->value;

    key = evaluate(js, member->b, scope);

    return internstring(js, getstring(js, tostring(js, &key)));

}

static int bitwise(unsigned int op, int a, int b)
{

    switch (op)
    {

    case OP_BITAND:
        return a & b;

    case OP_BITOR:
        return a | b;

    case OP_BITXOR:
        return a ^ b;

    case OP_SHIFTLEFT:
        return (int)((unsigned int)a << (b & 31));

    case OP_SHIFTRIGHT:
        return a >> (b & 31);

    }

    return 0;

}

static unsigned int hasproperty(struct js_engine *js, struct js_value *target, unsigned int name)
{

    /* an own property counts even when it holds undefined */
    return findproperty(js, target->number, name) || getproperty(js, target, name).type != JS_UNDEFINED;

}

static unsigned int instanceof(struct js_engine *js, struct js_value *object, struct js_value *constructor)
{

    struct js_value prototype;
    unsigned int current;

    if (object->type != JS_OBJECT || !isfunction(js, constructor))
        return 0;

    if (constructor->number == (int)nativefor(js, NATIVE_ARRAY))
        return js->objects[object->number].kind == KIND_ARRAY;

    if (constructor->number == (int)nativefor(js, NATIVE_ELEMENT))
        return js->objects[object->number].kind == KIND_ELEMENT;

    if (constructor->number == (int)nativefor(js, NATIVE_DOCUMENTTYPE))
        return js->objects[object->number].kind == KIND_DOCUMENT;

    if (constructor->number == (int)nativefor(js, NATIVE_NEWMAP))
        return js->objects[object->number].kind == KIND_MAP;

    if (constructor->number == (int)nativefor(js, NATIVE_NEWSET))
        return js->objects[object->number].kind == KIND_SET;

    /* HTMLVideoElement and the like are elements with one tag */
    if (js->objects[constructor->number].kind == KIND_NATIVE && js->objects[constructor->number].data == NATIVE_ELEMENT)
    {

        struct js_value tag = getproperty(js, constructor, internstring(js, "@@tag"));
        struct js_object *element = &js->objects[object->number];

        return element->kind == KIND_ELEMENT && tag.type == JS_STRING && cstring_match(html_getstring(js->document, js->document->nodes[element->data].name), getstring(js, tag.number));

    }

    if (constructor->number == (int)nativefor(js, NATIVE_PROMISE))
        return js->objects[object->number].kind == KIND_PROMISE;

    prototype = getproperty(js, constructor, internstring(js, "prototype"));

    if (prototype.type != JS_OBJECT)
        return 0;

    for (current = js->objects[object->number].parent; current && (js->objects[object->number].kind == KIND_PLAIN || js->objects[object->number].kind == KIND_ARRAY || js->objects[object->number].kind == KIND_MAP || js->objects[object->number].kind == KIND_SET); current = js->objects[current].parent)
    {

        if (current == (unsigned int)prototype.number)
            return 1;

        if (js->objects[current].kind != KIND_PLAIN)
            break;

    }

    return 0;

}

static struct js_value combine(struct js_engine *js, unsigned int op, struct js_value *a, struct js_value *b)
{

    switch (op)
    {

    case OP_ADD:
        if (a->type == JS_STRING || b->type == JS_STRING || a->type == JS_OBJECT || b->type == JS_OBJECT)
            return value(JS_STRING, concat(js, tostring(js, a), tostring(js, b)));

        return numbervalue(toreal(js, a) + toreal(js, b));

    case OP_INSTANCEOF:
        return value(JS_BOOLEAN, instanceof(js, a, b));

    case OP_IN:
        if (b->type != JS_OBJECT)
        {

            throwerror(js, NATIVE_TYPEERROR, "Cannot use in on a non-object");

            return undefined();

        }

        return value(JS_BOOLEAN, hasproperty(js, b, internstring(js, getstring(js, tostring(js, a)))));

    case OP_EQUAL:
        return value(JS_BOOLEAN, looseequal(js, a, b));

    case OP_NOTEQUAL:
        return value(JS_BOOLEAN, !looseequal(js, a, b));

    case OP_STRICTEQUAL:
        return value(JS_BOOLEAN, strictequal(js, a, b));

    case OP_STRICTNOTEQUAL:
        return value(JS_BOOLEAN, !strictequal(js, a, b));

    case OP_LESS:
    case OP_GREATER:
    case OP_LESSEQUAL:
    case OP_GREATEREQUAL:
        {

            double x;
            double y;

            /* two strings compare by their characters, anything else as numbers, where NaN is never in order */
            if (a->type == JS_STRING && b->type == JS_STRING)
            {

                x = comparestrings(getstring(js, a->number), getstring(js, b->number));
                y = 0;

            }

            else
            {

                x = toreal(js, a);
                y = toreal(js, b);

            }

            if (op == OP_LESS)
                return value(JS_BOOLEAN, x < y);

            if (op == OP_GREATER)
                return value(JS_BOOLEAN, x > y);

            if (op == OP_LESSEQUAL)
                return value(JS_BOOLEAN, x <= y);

            return value(JS_BOOLEAN, x >= y);

        }

    case OP_SUBTRACT:
        return numbervalue(toreal(js, a) - toreal(js, b));

    case OP_MULTIPLY:
        return numbervalue(toreal(js, a) * toreal(js, b));

    case OP_DIVIDE:
        return numbervalue(toreal(js, a) / toreal(js, b));

    case OP_MODULO:
        return numbervalue(number_mod(toreal(js, a), toreal(js, b)));

    case OP_POWER:
        return numbervalue(number_pow(toreal(js, a), toreal(js, b)));

    case OP_USHIFTRIGHT:
        return numbervalue((double)((unsigned int)number_toint32(toreal(js, a)) >> (number_toint32(toreal(js, b)) & 31)));

    }

    return value(JS_NUMBER, bitwise(op, number_toint32(toreal(js, a)), number_toint32(toreal(js, b))));

}

static void store(struct js_engine *js, unsigned int target, unsigned int scope, struct js_value *newvalue)
{

    struct js_node *node = &js->nodes[target];

    if (node->type == NODE_NAME)
    {

        assignname(js, scope, node->value, newvalue);

    }

    else if (node->type == NODE_MEMBER || node->type == NODE_INDEX)
    {

        struct js_value object = evaluate(js, node->a, scope);
        unsigned int name = propertyname(js, target, scope);

        if (!js->throwing)
            setproperty(js, &object, name, newvalue);

    }

    else
    {

        throwerror(js, NATIVE_SYNTAXERROR, "Invalid assignment target");

    }

}

static struct js_value typeofvalue(struct js_engine *js, struct js_value *operand)
{

    char *name = "undefined";

    switch (operand->type)
    {

    case JS_NULL:
    case JS_OBJECT:
        name = (isfunction(js, operand)) ? "function" : "object";

        break;

    case JS_BOOLEAN:
        name = "boolean";

        break;

    case JS_NUMBER:
        name = "number";

        break;

    case JS_STRING:
        /* symbols are kept as strings with a prefix no ordinary string has */
        name = (cstring_length(getstring(js, operand->number)) > 9 && buffer_match(getstring(js, operand->number), "@@symbol(", 9)) ? "symbol" : "string";

        break;

    }

    return value(JS_STRING, internstring(js, name));

}

static void adoptnative(struct js_engine *js, struct js_value *self, struct js_value *made)
{

    unsigned int kind = (made->type == JS_OBJECT) ? js->objects[made->number].kind : 0;
    unsigned int index;

    if (self->type != JS_OBJECT || made->type != JS_OBJECT || self->number == made->number || js->objects[self->number].kind != KIND_PLAIN || !(kind == KIND_PLAIN || kind == KIND_ARRAY || kind == KIND_MAP || kind == KIND_SET))
        return;

    /* super( to Array, Map, Set or Error makes this what the built-in made, keeping the prototype of the class */
    js->objects[self->number].kind = kind;
    js->objects[self->number].data = js->objects[made->number].data;

    for (index = js->objects[made->number].property; index; index = js->properties[index].next)
        putproperty(js, self->number, js->properties[index].name, &js->properties[index].value);

}

static struct js_value construct(struct js_engine *js, struct call *call)
{

    struct js_value prototype = getproperty(js, &call->function, internstring(js, "prototype"));
    struct js_value result;

    if (!isfunction(js, &call->function))
    {

        throwerror(js, NATIVE_TYPEERROR, "Value is not a constructor");

        return undefined();

    }

    call->self = value(JS_OBJECT, newobject(js, KIND_PLAIN, (prototype.type == JS_OBJECT) ? (unsigned int)prototype.number : 0, 0));

    if (!call->self.number)
    {

        throwerror(js, NATIVE_TYPEERROR, "Out of objects");

        return undefined();

    }

    js->constructing = 1;
    result = callfunction(js, call);

    return (result.type == JS_OBJECT) ? result : call->self;

}

static unsigned int preparecall(struct js_engine *js, struct js_node *node, unsigned int scope, struct call *call)
{

    struct js_node *callee = &js->nodes[node->a];

    if (node->op)
    {

        call->function = evaluate(js, node->a, scope);

    }

    else if (callee->type == NODE_MEMBER && js->nodes[callee->a].type == NODE_NAME && cstring_match(getstring(js, js->nodes[callee->a].value), "super"))
    {

        struct js_value parent = lookup(js, scope, js->nodes[callee->a].value);
        struct js_value prototype = getproperty(js, &parent, internstring(js, "prototype"));

        call->self = lookup(js, scope, internstring(js, "this"));
        call->function = getproperty(js, &prototype, callee->value);

    }

    else if (callee->type == NODE_MEMBER || callee->type == NODE_INDEX)
    {

        unsigned int name;

        call->self = evaluate(js, callee->a, scope);

        if (callee->op && call->self.type <= JS_NULL)
            return 0;

        name = propertyname(js, node->a, scope);

        if (js->throwing)
            return 0;

        call->function = getproperty(js, &call->self, name);

    }

    else
    {

        call->function = evaluate(js, node->a, scope);

        if (callee->type == NODE_NAME && cstring_match(getstring(js, callee->value), "super"))
            call->self = lookup(js, scope, internstring(js, "this"));

    }

    if (js->throwing)
        return 0;

    if (node->c && call->function.type <= JS_NULL)
        return 0;

    collectarguments(js, call, node->b, scope);

    return !js->throwing;

}


static struct js_value evaluatecall(struct js_engine *js, struct js_node *node, unsigned int scope)
{

    struct call call;
    struct js_value result = undefined();

    initcall(&call, 0, 0);

    call.self = value(JS_OBJECT, js->global);

    if (preparecall(js, node, scope, &call))
        result = (node->op) ? construct(js, &call) : callfunction(js, &call);

    if (!node->op && js->nodes[node->a].type == NODE_NAME && cstring_match(getstring(js, js->nodes[node->a].value), "super") && call.function.type == JS_OBJECT && js->objects[call.function.number].kind == KIND_NATIVE)
        adoptnative(js, &call.self, &result);

    return result;

}

static unsigned int membername(struct js_engine *js, struct js_node *member, unsigned int scope)
{

    struct js_value key;

    if (!(member->c & MEMBER_COMPUTED))
        return member->value;

    key = evaluate(js, member->value, scope);

    return internstring(js, getstring(js, tostring(js, &key)));

}

static struct js_value evaluateclass(struct js_engine *js, struct js_node *node, unsigned int scope)
{

    struct js_value parent = (node->c) ? evaluate(js, node->c, scope) : undefined();
    struct js_value parentprototype = undefined();
    struct js_value constructor;
    struct js_value prototype;
    struct js_value fields;
    unsigned int classscope;
    unsigned int member;

    if (js->throwing)
        return undefined();

    if (parent.type == JS_OBJECT)
        parentprototype = getproperty(js, &parent, internstring(js, "prototype"));

    classscope = newobject(js, KIND_SCOPE, scope, 0);
    prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, (parentprototype.type == JS_OBJECT) ? (unsigned int)parentprototype.number : 0, 0));

    if (!classscope || !prototype.number)
    {

        throwerror(js, NATIVE_TYPEERROR, "Out of objects");

        return undefined();

    }

    if (node->c)
        declare(js, classscope, internstring(js, "super"), &parent);

    constructor = newfunction(js, node->a, classscope);

    if (js->throwing)
        return undefined();

    /* inside its body a class is known by its own name, which static parts run before the declaration needs */
    if (node->value)
        declare(js, classscope, node->value, &constructor);

    fields = newarray(js);

    putproperty(js, prototype.number, internstring(js, "constructor"), &constructor);
    putproperty(js, constructor.number, internstring(js, "prototype"), &prototype);
    putproperty(js, constructor.number, internstring(js, "@@fields"), &fields);

    /* statics are inherited by copying them when the class is made */
    if (parent.type == JS_OBJECT)
    {

        unsigned int property;

        for (property = js->objects[parent.number].property; property; property = js->properties[property].next)
        {

            struct js_value item;

            if (findproperty(js, constructor.number, js->properties[property].name))
                continue;

            copyvalue(&item, &js->properties[property].value);

            /* an accessor gets a pair of its own, so the class's own get or set does not change its parent's */
            if (item.type == JS_OBJECT && js->objects[item.number].kind == KIND_GETTER)
                item = value(JS_OBJECT, newobject(js, KIND_GETTER, js->objects[item.number].parent, js->objects[item.number].data));

            putproperty(js, constructor.number, js->properties[property].name, &item);

        }

    }

    for (member = node->b; member && !js->throwing; member = js->nodes[member].next)
    {

        struct js_value method = newfunction(js, js->nodes[member].a, classscope);
        unsigned int flags = js->nodes[member].c;
        unsigned int key = membername(js, &js->nodes[member], classscope);

        if (js->nodes[member].b)
        {

            struct js_value name = value(JS_STRING, key);

            if (flags & MEMBER_STATIC)
            {

                struct js_value initial = callwith(js, &method, &constructor);

                if (!(flags & MEMBER_BLOCK))
                    putproperty(js, constructor.number, key, &initial);

            }

            else
            {

                pusharray(js, &fields, &name);
                pusharray(js, &fields, &method);

            }

            continue;

        }

        if (js->nodes[member].op)
            putaccessor(js, (flags & MEMBER_STATIC) ? (unsigned int)constructor.number : (unsigned int)prototype.number, key, js->nodes[member].op, &method);
        else
            putproperty(js, (flags & MEMBER_STATIC) ? (unsigned int)constructor.number : (unsigned int)prototype.number, key, &method);

    }

    return constructor;

}

static struct js_value evaluate(struct js_engine *js, unsigned int index, unsigned int scope)
{

    struct js_node *node = &js->nodes[index];
    struct js_value a;
    struct js_value b;
    unsigned int child;
    unsigned int object;
    unsigned int count;

    if (!index || js->throwing)
        return undefined();

    if (++js->steps > STEPLIMIT)
    {

        throwerror(js, NATIVE_RANGEERROR, "Script took too long");

        return undefined();

    }

    switch (node->type)
    {

    case NODE_NUMBER:
        return (node->op) ? numbervalue(js->reals[node->value]) : value(JS_NUMBER, node->value);

    case NODE_STRING:
        return value(JS_STRING, node->value);

    case NODE_NAME:
        return lookup(js, scope, node->value);

    case NODE_FUNCTION:
        return newfunction(js, index, scope);

    case NODE_ARRAY:
        object = newobject(js, KIND_ARRAY, 0, 0);
        count = 0;

        /* the strings given to a template tag also come as raw, here the same strings */
        if (node->op && object)
        {

            b = value(JS_OBJECT, object);

            putproperty(js, object, internstring(js, "raw"), &b);

        }

        for (child = node->a; child && object; child = js->nodes[child].next)
        {

            unsigned int i;

            a = evaluate(js, (js->nodes[child].type == NODE_SPREAD) ? js->nodes[child].a : child, scope);
            b = value(JS_OBJECT, object);

            if (js->nodes[child].type != NODE_SPREAD)
            {

                setproperty(js, &b, numberstring(js, count++), &a);

                continue;

            }

            a = listof(js, &a);

            for (i = 0; i < lengthof(js, &a); i++)
            {

                struct js_value item = itemat(js, &a, i);

                setproperty(js, &b, numberstring(js, count++), &item);

            }

        }

        return (object) ? value(JS_OBJECT, object) : undefined();

    case NODE_OBJECT:
        object = newobject(js, KIND_PLAIN, 0, 0);

        for (child = node->a; child && object && !js->throwing; child = js->nodes[child].next)
        {

            unsigned int name = js->nodes[child].value;

            a = evaluate(js, js->nodes[child].a, scope);

            if (js->nodes[child].c == 1)
            {

                b = value(JS_OBJECT, object);

                if (a.type == JS_OBJECT)
                    copyproperties(js, &b, &a);

                continue;

            }

            if (js->nodes[child].c == 2)
            {

                b = evaluate(js, js->nodes[child].b, scope);
                name = internstring(js, getstring(js, tostring(js, &b)));

            }

            /* __proto__ in a literal sets the prototype instead of making a property */
            if (js->nodes[child].c == 0 && cstring_match(getstring(js, name), "__proto__"))
            {

                js->objects[object].parent = (a.type == JS_OBJECT) ? (unsigned int)a.number : 0;

                continue;

            }

            if (js->nodes[child].op)
                putaccessor(js, object, name, js->nodes[child].op, &a);
            else
                putproperty(js, object, name, &a);

        }

        return (object) ? value(JS_OBJECT, object) : undefined();

    case NODE_MEMBER:
    case NODE_INDEX:
        a = evaluate(js, node->a, scope);

        if (node->op && a.type <= JS_NULL)
            return undefined();

        child = propertyname(js, index, scope);

        return (js->throwing) ? undefined() : getproperty(js, &a, child);

    case NODE_CALL:
        return evaluatecall(js, node, scope);

    case NODE_CLASS:
        return evaluateclass(js, node, scope);

    case NODE_REGEX:
        object = newobject(js, KIND_REGEX, 0, node->value);

        return (object) ? value(JS_OBJECT, object) : undefined();

    case NODE_ASSIGN:
        if (node->op == OP_ASSIGN)
        {

            b = evaluate(js, node->b, scope);

        }

        else if (node->op == OP_AND || node->op == OP_OR || node->op == OP_NULLISH)
        {

            /* a logical assignment only evaluates and stores when the left side asks for it */
            a = evaluate(js, node->a, scope);

            if ((node->op == OP_AND) ? !truthy(js, &a) : (node->op == OP_OR) ? truthy(js, &a) : a.type > JS_NULL)
                return a;

            b = evaluate(js, node->b, scope);

        }

        else
        {

            a = evaluate(js, node->a, scope);
            b = evaluate(js, node->b, scope);
            b = combine(js, node->op, &a, &b);

        }

        if (!js->throwing)
            store(js, node->a, scope, &b);

        return b;

    case NODE_BINARY:
        a = evaluate(js, node->a, scope);
        b = evaluate(js, node->b, scope);

        return combine(js, node->op, &a, &b);

    case NODE_AWAIT:
        a = evaluate(js, node->a, scope);

        if (js->throwing)
            return undefined();

        return awaitvalue(js, &a);

    case NODE_YIELD:
        a = (node->a) ? evaluate(js, node->a, scope) : undefined();

        if (js->generator && !js->throwing)
        {

            struct js_value values = value(JS_OBJECT, js->generator);
            unsigned int i;

            /* yield* hands over every value of what it is given, a plain yield just the one */
            if (node->op)
            {

                b = listof(js, &a);

                for (i = 0; i < lengthof(js, &b) && lengthof(js, &values) < GENERATORLIMIT; i++)
                {

                    struct js_value item = itemat(js, &b, i);

                    pusharray(js, &values, &item);

                }

            }

            else
            {

                pusharray(js, &values, &a);

            }

            /* a generator that never ends stops once it has given enough */
            if (lengthof(js, &values) >= GENERATORLIMIT)
            {

                js->generatorstop = 1;
                js->throwing = 1;
                js->thrown = undefined();

            }

        }

        return undefined();

    case NODE_LOGICAL:
        a = evaluate(js, node->a, scope);

        if (node->op == OP_AND)
            return (truthy(js, &a)) ? evaluate(js, node->b, scope) : a;

        if (node->op == OP_OR)
            return (truthy(js, &a)) ? a : evaluate(js, node->b, scope);

        return (a.type > JS_NULL) ? a : evaluate(js, node->b, scope);

    case NODE_UNARY:
        if (node->op == OP_DELETE)
        {

            /* only properties can be deleted, and asking for anything else just says yes */
            if (js->nodes[node->a].type == NODE_MEMBER || js->nodes[node->a].type == NODE_INDEX)
            {

                unsigned int name;

                a = evaluate(js, js->nodes[node->a].a, scope);
                name = propertyname(js, node->a, scope);

                if (a.type == JS_OBJECT && !js->throwing)
                    removeproperty(js, a.number, name);

            }

            return value(JS_BOOLEAN, 1);

        }

        if (node->op == OP_TYPEOF && js->nodes[node->a].type == NODE_NAME && !findscope(js, scope, js->nodes[node->a].value))
        {

            char *name = getstring(js, js->nodes[node->a].value);

            if (!cstring_match(name, "true") && !cstring_match(name, "false") && !cstring_match(name, "null") && !cstring_match(name, "this"))
                return value(JS_STRING, internstring(js, "undefined"));

        }

        a = evaluate(js, node->a, scope);

        switch (node->op)
        {

        case OP_NOT:
            return value(JS_BOOLEAN, !truthy(js, &a));

        case OP_NEGATE:
            return numbervalue(-toreal(js, &a));

        case OP_PLUS:
            return numbervalue(toreal(js, &a));

        case OP_BITNOT:
            return value(JS_NUMBER, ~number_toint32(toreal(js, &a)));

        case OP_TYPEOF:
            return typeofvalue(js, &a);

        }

        return undefined();

    case NODE_UPDATE:
        a = evaluate(js, node->a, scope);
        b = numbervalue(toreal(js, &a) + ((node->op == OP_INCREMENT) ? 1 : -1));

        if (!js->throwing)
            store(js, node->a, scope, &b);

        return (node->value) ? b : numbervalue(toreal(js, &a));

    case NODE_CONDITIONAL:
        a = evaluate(js, node->a, scope);

        return evaluate(js, (truthy(js, &a)) ? node->b : node->c, scope);

    case NODE_SEQUENCE:
        evaluate(js, node->a, scope);

        return (js->throwing) ? undefined() : evaluate(js, node->b, scope);

    }

    return undefined();

}

static struct js_value restof(struct js_engine *js, struct js_node *pattern, struct js_value *source, unsigned int index)
{

    struct js_value result;
    struct js_value keys;
    unsigned int i;

    if (pattern->c == PATTERN_ARRAY)
    {

        result = newarray(js);

        for (; index < lengthof(js, source); index++)
        {

            struct js_value item = itemat(js, source, index);

            pusharray(js, &result, &item);

        }

        return result;

    }

    result = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

    if (!result.number || source->type != JS_OBJECT)
        return result;

    keys = keysof(js, source->number, 0);

    for (i = 0; i < lengthof(js, &keys); i++)
    {

        struct js_value key = itemat(js, &keys, i);
        struct js_property *property = findproperty(js, source->number, key.number);
        unsigned int name;
        unsigned int listed = 0;

        for (name = pattern->b; name; name = js->nodes[name].next)
        {

            struct js_node *element = &js->nodes[name];
            unsigned int key = (element->type == NODE_DECLARATOR) ? (unsigned int)element->value : (element->b) ? element->b : (unsigned int)element->value;

            if (!element->op && key == property->name)
                listed = 1;

        }

        if (!listed)
            putproperty(js, result.number, property->name, &property->value);

    }

    return result;

}

static void bindpattern(struct js_engine *js, unsigned int scope, unsigned int declarator, struct js_value *source)
{

    struct js_node *node = &js->nodes[declarator];
    unsigned int name;
    unsigned int index = 0;

    if (!node->c)
    {

        declare(js, scope, node->value, source);

        return;

    }

    if (source->type <= JS_NULL)
    {

        throwerror(js, NATIVE_TYPEERROR, "Cannot destructure undefined or null");

        return;

    }

    for (name = node->b; name && !js->throwing; name = js->nodes[name].next, index++)
    {

        struct js_node *element = &js->nodes[name];
        unsigned int nested = element->type == NODE_DECLARATOR;
        unsigned int key = (nested) ? (unsigned int)element->value : (element->b) ? element->b : (unsigned int)element->value;
        struct js_value item;

        if (!nested && !element->value)
            continue;

        if (!nested && element->c)
        {

            struct js_value computed = evaluate(js, element->c, scope);

            key = internstring(js, getstring(js, tostring(js, &computed)));

        }

        if (element->op)
            item = restof(js, node, source, index);
        else
            item = getproperty(js, source, (node->c == PATTERN_ARRAY) ? numberstring(js, index) : key);

        if (item.type == JS_UNDEFINED && element->a)
            item = evaluate(js, element->a, scope);

        if (nested)
            bindpattern(js, scope, name, &item);
        else
            declare(js, scope, element->value, &item);

    }

}

static unsigned int keeplooping(struct completion *completion, unsigned int label)
{

    unsigned int mine = !completion->label || completion->label == label;

    /* a labelled break or continue for an outer loop leaves this one and goes on outwards */
    if (completion->type == COMPLETION_BREAK)
    {

        if (mine)
        {

            completion->type = COMPLETION_NORMAL;
            completion->label = 0;

        }

        return 0;

    }

    if (completion->type == COMPLETION_CONTINUE)
    {

        if (!mine)
            return 0;

        completion->type = COMPLETION_NORMAL;
        completion->label = 0;

        return 1;

    }

    return completion->type == COMPLETION_NORMAL;

}

static unsigned int loopstep(struct js_engine *js, unsigned int body, unsigned int scope, struct completion *completion, unsigned int label)
{

    completion->type = COMPLETION_NORMAL;

    execute(js, body, scope, completion);

    return keeplooping(completion, label) && !js->throwing;

}

static unsigned int blockscope(struct js_engine *js, unsigned int scope)
{

    unsigned int block = newobject(js, KIND_SCOPE, scope, 1);

    if (!block)
        throwerror(js, NATIVE_TYPEERROR, "Out of objects");

    return (block) ? block : scope;

}

static unsigned int functionscope(struct js_engine *js, unsigned int scope)
{

    /* var skips the scopes of blocks and loops */
    while (js->objects[scope].kind == KIND_SCOPE && js->objects[scope].data == 1 && js->objects[scope].parent)
        scope = js->objects[scope].parent;

    return scope;

}

static unsigned int copyscope(struct js_engine *js, unsigned int scope)
{

    unsigned int next = blockscope(js, js->objects[scope].parent);
    unsigned int property;

    if (next == js->objects[scope].parent)
        return scope;

    for (property = js->objects[scope].property; property; property = js->properties[property].next)
        putproperty(js, next, js->properties[property].name, &js->properties[property].value);

    return next;

}

static unsigned int islexical(struct js_engine *js, unsigned int node)
{

    return node && js->nodes[node].type == NODE_VAR && js->nodes[node].op;

}

static void bindloop(struct js_engine *js, struct js_node *node, unsigned int scope, struct js_value *item)
{

    if (js->nodes[node->a].type == NODE_VAR)
        bindpattern(js, (js->nodes[node->a].op) ? scope : functionscope(js, scope), js->nodes[node->a].a, item);
    else
        store(js, node->a, scope, item);

}

static void executeforeach(struct js_engine *js, struct js_node *node, unsigned int scope, struct completion *completion)
{

    unsigned int label = js->label;
    struct js_value source;
    struct js_value keys;
    struct js_value item;
    unsigned int inner;
    unsigned int i;

    js->label = 0;
    source = evaluate(js, node->b, scope);

    if (js->throwing)
        return;

    if (node->c == LOOP_OF && source.type == JS_STRING)
    {

        for (i = 0; i < cstring_length(getstring(js, source.number)); i++)
        {

            item = value(JS_STRING, addstring(js, getstring(js, source.number) + i, 1));

            inner = (islexical(js, node->a)) ? blockscope(js, scope) : scope;

            bindloop(js, node, inner, &item);

            if (!loopstep(js, (unsigned int)node->value, inner, completion, label))
                break;

        }

        return;

    }

    if (source.type != JS_OBJECT)
        return;

    if (node->c == LOOP_OF)
        source = listof(js, &source);

    /* for-in takes an array's keys like any object's, so holes are skipped and named keys are kept */
    if (node->c == LOOP_OF)
    {

        for (i = 0; js->objects[source.number].kind == KIND_ARRAY && i < js->objects[source.number].data; i++)
        {

            item = (node->c == LOOP_OF) ? getproperty(js, &source, numberstring(js, i)) : value(JS_STRING, numberstring(js, i));

            inner = (islexical(js, node->a)) ? blockscope(js, scope) : scope;

            bindloop(js, node, inner, &item);

            if (!loopstep(js, (unsigned int)node->value, inner, completion, label))
                break;

        }

        return;

    }

    keys = keysof(js, source.number, 0);

    /* the keys are taken first, and one deleted along the way is skipped */
    for (i = 0; i < lengthof(js, &keys); i++)
    {

        item = itemat(js, &keys, i);

        if (!findproperty(js, source.number, item.number))
            continue;

        inner = (islexical(js, node->a)) ? blockscope(js, scope) : scope;

        bindloop(js, node, inner, &item);

        if (!loopstep(js, (unsigned int)node->value, inner, completion, label))
            break;

    }

}

static void executeswitch(struct js_engine *js, struct js_node *node, unsigned int scope, struct completion *completion)
{

    struct js_value subject = evaluate(js, node->a, scope);
    unsigned int start = 0;
    unsigned int fallback = 0;
    unsigned int clause;

    for (clause = node->b; clause && !start && !js->throwing; clause = js->nodes[clause].next)
    {

        struct js_value test;

        if (js->nodes[clause].c)
        {

            fallback = clause;

            continue;

        }

        test = evaluate(js, js->nodes[clause].a, scope);

        if (strictequal(js, &subject, &test))
            start = clause;

    }

    if (js->throwing)
        return;

    for (clause = (start) ? start : fallback; clause && !js->throwing && completion->type == COMPLETION_NORMAL; clause = js->nodes[clause].next)
    {

        unsigned int statement;

        for (statement = js->nodes[clause].b; statement && !js->throwing && completion->type == COMPLETION_NORMAL; statement = js->nodes[statement].next)
            execute(js, statement, scope, completion);

    }

    /* a labelled break is for whatever carries that label */
    if (completion->type == COMPLETION_BREAK && !completion->label)
        completion->type = COMPLETION_NORMAL;

}

static void executeloop(struct js_engine *js, struct js_node *node, unsigned int scope, struct completion *completion)
{

    unsigned int label = js->label;
    unsigned int first = 1;
    struct js_value result;

    js->label = 0;

    /* let in the head belongs to the loop, and with closures in it each turn gets a copy */
    if (node->type == NODE_FOR && islexical(js, node->a))
        scope = blockscope(js, scope);

    if (node->type == NODE_FOR)
        execute(js, (js->nodes[node->a].type == NODE_VAR) ? node->a : 0, scope, completion);

    if (node->type == NODE_FOR && js->nodes[node->a].type != NODE_VAR)
        evaluate(js, node->a, scope);

    while (!js->throwing)
    {

        if (node->type != NODE_DO || !first)
        {

            result = (node->type == NODE_FOR) ? ((node->b) ? evaluate(js, node->b, scope) : value(JS_BOOLEAN, 1)) : evaluate(js, node->a, scope);

            if (!truthy(js, &result) || js->throwing)
                break;

        }

        first = 0;
        completion->type = COMPLETION_NORMAL;

        execute(js, (node->type == NODE_FOR) ? (unsigned int)node->value : node->b, scope, completion);

        if (!keeplooping(completion, label))
            break;

        if (node->type == NODE_FOR && node->op && islexical(js, node->a))
            scope = copyscope(js, scope);

        if (node->type == NODE_FOR)
            evaluate(js, node->c, scope);

    }

}

static void execute(struct js_engine *js, unsigned int index, unsigned int scope, struct completion *completion)
{

    struct js_node *node = &js->nodes[index];
    struct js_value result;
    unsigned int child;

    if (!index || js->throwing)
        return;

    /* a for loop declaring with let or const keeps its names in a scope of its own */
    if (node->type == NODE_FOR && islexical(js, node->a))
        scope = blockscope(js, scope);

    switch (node->type)
    {

    case NODE_EXPRESSION:
        evaluate(js, node->a, scope);

        break;

    case NODE_VAR:
        for (child = node->a; child && !js->throwing; child = js->nodes[child].next)
        {

            /* var x; has already been made by hoisting, and must not undo an earlier value */
            if (!node->op && !js->nodes[child].a && !js->nodes[child].c)
                continue;

            result = evaluate(js, js->nodes[child].a, scope);

            bindpattern(js, (node->op) ? scope : functionscope(js, scope), child, &result);

        }

        break;

    case NODE_RETURN:
        completion->value = evaluate(js, node->a, scope);
        completion->type = COMPLETION_RETURN;

        break;

    case NODE_IF:
        result = evaluate(js, node->a, scope);

        if (!js->throwing)
            execute(js, (truthy(js, &result)) ? node->b : node->c, scope, completion);

        break;

    case NODE_BLOCK:
        execlist(js, node->a, (node->c) ? blockscope(js, scope) : scope, completion);

        break;

    case NODE_WHILE:
    case NODE_DO:
    case NODE_FOR:
        executeloop(js, node, scope, completion);

        break;

    case NODE_TRY:
        execute(js, node->a, scope, completion);

        /* a suspended await is not an error, so catch and finally wait like the rest of the function */
        if (js->suspended)
            break;

        if (js->throwing && node->b && !js->generatorstop)
        {

            struct js_value thrown;

            copyvalue(&thrown, &js->thrown);

            js->throwing = 0;

            if (node->value)
                declare(js, scope, node->value, &thrown);

            execute(js, node->b, scope, completion);

        }

        if (node->c)
        {

            unsigned int throwing = js->throwing;

            js->throwing = 0;

            execute(js, node->c, scope, completion);

            js->throwing = js->throwing || throwing;

        }

        break;

    case NODE_THROW:
        result = evaluate(js, node->a, scope);

        if (!js->throwing)
        {

            js->throwing = 1;

            copyvalue(&js->thrown, &result);

        }

        break;

    case NODE_FOREACH:
        executeforeach(js, node, scope, completion);

        break;

    case NODE_SWITCH:
        executeswitch(js, node, scope, completion);

        break;

    case NODE_BREAK:
    case NODE_CONTINUE:
        completion->type = (node->type == NODE_BREAK) ? COMPLETION_BREAK : COMPLETION_CONTINUE;
        completion->label = (node->op) ? (unsigned int)node->value + 1 : 0;

        break;

    case NODE_LABEL:
        /* a loop takes its label as it starts, anything else just ends when broken out of */
        js->label = (unsigned int)node->value + 1;

        execute(js, node->a, scope, completion);

        js->label = 0;

        if (completion->type == COMPLETION_BREAK && completion->label == (unsigned int)node->value + 1)
        {

            completion->type = COMPLETION_NORMAL;
            completion->label = 0;

        }

        break;

    }

}

static struct js_value execlist(struct js_engine *js, unsigned int first, unsigned int scope, struct completion *completion)
{

    unsigned int statement;

    hoist(js, first, scope);

    for (statement = first; statement && !js->throwing; statement = js->nodes[statement].next)
    {

        if (js->nodes[statement].type == NODE_DECLARATION)
            continue;

        execute(js, statement, scope, completion);

        if (completion->type != COMPLETION_NORMAL)
            break;

    }

    return undefined();

}

static void addglobal(struct js_engine *js, char *name, unsigned int object)
{

    struct js_value entry = value(JS_OBJECT, object);

    putproperty(js, js->global, internstring(js, name), &entry);

}

static void addmethod(struct js_engine *js, char *owner, char *name, unsigned int native)
{

    struct js_value method = value(JS_OBJECT, js->natives[native]);
    struct js_property *property = findproperty(js, js->global, internstring(js, owner));

    if (property && property->value.type == JS_OBJECT && property->value.number)
        putproperty(js, property->value.number, internstring(js, name), &method);

}

static void addconstant(struct js_engine *js, char *owner, char *name, double number)
{

    struct js_value constant = numbervalue(number);
    struct js_property *property = findproperty(js, js->global, internstring(js, owner));

    if (property && property->value.type == JS_OBJECT && property->value.number)
        putproperty(js, property->value.number, internstring(js, name), &constant);

}

static void addtiming(struct js_engine *js)
{

    struct js_property *performance = findproperty(js, js->global, internstring(js, "performance"));
    struct js_value timing = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    struct js_value start = numbervalue(js->now);
    unsigned int i;

    if (!performance || performance->value.type != JS_OBJECT)
        return;

    putproperty(js, performance->value.number, internstring(js, "timing"), &timing);

    /* the page is taken to have loaded all at once when the engine was reset */
    for (i = 0; i < TIMINGS; i++)
        putproperty(js, timing.number, internstring(js, timings[i]), &start);

}

static void adderrors(struct js_engine *js)
{

    unsigned int base = 0;
    unsigned int i;

    /* every error kind has a prototype with its name, inheriting toString from the one of Error */
    for (i = 0; i < ERRORS; i++)
    {

        struct js_value prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, base, 0));
        struct js_value name = value(JS_STRING, internstring(js, errornames[i].name));
        struct js_value empty = value(JS_STRING, internstring(js, ""));

        if (!prototype.number)
            return;

        putproperty(js, prototype.number, internstring(js, "name"), &name);
        putproperty(js, prototype.number, internstring(js, "message"), &empty);
        putproperty(js, js->natives[errornames[i].native], internstring(js, "prototype"), &prototype);
        addglobal(js, errornames[i].name, js->natives[errornames[i].native]);

        if (!base)
        {

            addnative(js, prototype.number, "toString", NATIVE_ERRORTOSTRING);

            base = prototype.number;

        }

    }

}

void js_reset(struct js_engine *js, struct html_document *document, unsigned int dark, unsigned int unixtime)
{

    unsigned int i;

    js->document = document;
    js->nodecount = 1;
    js->objectcount = 1;
    js->propertycount = 1;
    js->stringcount = 0;
    js->interncount = 0;
    js->listenercount = 0;
    js->now = unixtime * 1000.0;
    js->canvasopcount = 0;
    js->realcount = 0;
    js->measure = 0;
    js->viewwidth = 0;
    js->viewheight = 0;

    buffer_clear(js->interns, sizeof (js->interns));

    js->dark = dark;
    js->steps = 0;
    js->depth = 0;
    js->constructing = 0;
    js->regexcount = 0;
    js->clonecount = 0;
    js->throwing = 0;
    js->changed = 0;
    js->script = 0;
    js->cookielines = 0;
    js->posturl = 0;
    js->postbody = 0;
    js->parsed = document->nodecount;
    js->writtencount = 0;
    js->writer = 0;
    js->writeafter = 0;
    js->errors = 0;
    js->timercount = 0;
    js->timernext = 0;
    js->scriptcount = 0;
    js->modulecount = 0;
    js->importmap = 0;
    js->load = 0;
    js->promisecount = 0;
    js->reactioncount = 1;
    js->jobfirst = 0;
    js->jobcount = 0;
    js->suspended = 0;
    js->generatorstop = 0;
    js->scratchbusy = 0;

    buffer_clear(js->elements, sizeof (unsigned short) * HTML_NODES);
    internstring(js, "");

    for (i = 0; i < JS_NATIVES; i++)
        js->natives[i] = newobject(js, KIND_NATIVE, 0, i);

    js->global = newobject(js, KIND_WINDOW, 0, 0);
    js->documentobject = newobject(js, KIND_DOCUMENT, 0, 0);
    js->storage = newobject(js, KIND_STORAGE, 0, 0);

    addglobal(js, "window", js->global);
    addglobal(js, "self", js->global);
    addglobal(js, "globalThis", js->global);
    addglobal(js, "document", js->documentobject);
    addglobal(js, "localStorage", js->storage);

    {

        struct js_value empty = value(JS_STRING, internstring(js, ""));

        /* the browser gives the cookies, and pages are not opened from a referrer */
        putproperty(js, js->documentobject, internstring(js, "cookie"), &empty);
        putproperty(js, js->documentobject, internstring(js, "referrer"), &empty);

    }

    addglobal(js, "sessionStorage", js->storage);

    {

        struct js_value none = value(JS_NULL, 0);
        struct js_value visible = stringvalue(js, "visible");
        struct js_value no = value(JS_BOOLEAN, 0);

        /* a page is never in a frame here, so the window is its own top and parent, and it is always shown */
        addglobal(js, "top", js->global);
        addglobal(js, "parent", js->global);
        addglobal(js, "frames", js->global);
        putproperty(js, js->global, internstring(js, "opener"), &none);
        putproperty(js, js->global, internstring(js, "frameElement"), &none);
        putproperty(js, js->documentobject, internstring(js, "visibilityState"), &visible);
        putproperty(js, js->documentobject, internstring(js, "hidden"), &no);
        addglobal(js, "requestIdleCallback", js->natives[NATIVE_IDLECALLBACK]);
        addglobal(js, "cancelIdleCallback", js->natives[NATIVE_CLEARTIMER]);
        addglobal(js, "postMessage", js->natives[NATIVE_POSTMESSAGE]);

    }

    addglobal(js, "console", newobject(js, KIND_CONSOLE, 0, 0));
    addglobal(js, "matchMedia", js->natives[NATIVE_MATCHMEDIA]);
    addglobal(js, "setTimeout", js->natives[NATIVE_SETTIMEOUT]);
    addglobal(js, "requestAnimationFrame", js->natives[NATIVE_SETTIMEOUT]);
    addglobal(js, "Math", newobject(js, KIND_PLAIN, 0, 0));

    for (i = 0; i < MATHFUNCTIONS; i++)
        addmethod(js, "Math", mathfunctions[i], NATIVE_MATH + i);

    for (i = 0; i < MATHCONSTANTS; i++)
        addconstant(js, "Math", mathconstants[i].name, mathconstants[i].value);

    addglobal(js, "setInterval", js->natives[NATIVE_SETTIMEOUT]);
    addglobal(js, "clearTimeout", js->natives[NATIVE_CLEARTIMER]);
    addglobal(js, "clearInterval", js->natives[NATIVE_CLEARTIMER]);
    addglobal(js, "cancelAnimationFrame", js->natives[NATIVE_CLEARTIMER]);
    addglobal(js, "parseInt", js->natives[NATIVE_PARSEINT]);
    addglobal(js, "parseFloat", js->natives[NATIVE_PARSEFLOAT]);
    addglobal(js, "isNaN", js->natives[NATIVE_ISNAN]);
    addglobal(js, "isFinite", js->natives[NATIVE_ISFINITE]);
    addglobal(js, "Number", js->natives[NATIVE_NUMBER]);
    addmethod(js, "Number", "parseInt", NATIVE_PARSEINT);
    addmethod(js, "Number", "parseFloat", NATIVE_PARSEFLOAT);
    addmethod(js, "Number", "isNaN", NATIVE_NUMBERISNAN);
    addmethod(js, "Number", "isFinite", NATIVE_NUMBERISFINITE);
    addmethod(js, "Number", "isInteger", NATIVE_ISINTEGER);
    addmethod(js, "Number", "isSafeInteger", NATIVE_ISINTEGER);

    for (i = 0; i < NUMBERCONSTANTS; i++)
        addconstant(js, "Number", numberconstants[i].name, numberconstants[i].value);

    /* the constants a double cannot be written down as */
    addconstant(js, "Number", "POSITIVE_INFINITY", number_infinity());
    addconstant(js, "Number", "NEGATIVE_INFINITY", -number_infinity());
    addconstant(js, "Number", "NaN", number_nan());

    {

        struct js_value nan = numbervalue(number_nan());
        struct js_value infinity = numbervalue(number_infinity());

        putproperty(js, js->global, internstring(js, "NaN"), &nan);
        putproperty(js, js->global, internstring(js, "Infinity"), &infinity);

    }

    js->seed = 0x2545F491;
    addglobal(js, "String", js->natives[NATIVE_STRING]);
    addglobal(js, "Boolean", js->natives[NATIVE_BOOLEAN]);
    adderrors(js);
    addglobal(js, "Array", js->natives[NATIVE_ARRAY]);
    addglobal(js, "Object", js->natives[NATIVE_OBJECT]);
    addglobal(js, "Date", js->natives[NATIVE_DATE]);
    addglobal(js, "RegExp", js->natives[NATIVE_REGEXP]);
    addglobal(js, "DOMParser", js->natives[NATIVE_DOMPARSER]);
    addglobal(js, "Map", js->natives[NATIVE_NEWMAP]);
    addglobal(js, "URL", js->natives[NATIVE_NEWURL]);
    addglobal(js, "fetch", js->natives[NATIVE_FETCH]);
    addglobal(js, "encodeURI", js->natives[NATIVE_ENCODEURI]);
    addglobal(js, "encodeURIComponent", js->natives[NATIVE_ENCODEURICOMPONENT]);
    addglobal(js, "decodeURI", js->natives[NATIVE_DECODEURI]);
    addglobal(js, "decodeURIComponent", js->natives[NATIVE_DECODEURI]);
    addglobal(js, "btoa", js->natives[NATIVE_BTOA]);
    addglobal(js, "atob", js->natives[NATIVE_ATOB]);
    addglobal(js, "structuredClone", js->natives[NATIVE_STRUCTUREDCLONE]);
    addglobal(js, "URLSearchParams", js->natives[NATIVE_SEARCHPARAMS]);
    addglobal(js, "FormData", js->natives[NATIVE_FORMDATA]);
    addglobal(js, "Image", js->natives[NATIVE_IMAGE]);
    addglobal(js, "@@import", js->natives[NATIVE_IMPORT]);
    addglobal(js, "reportError", js->natives[NATIVE_NOOP]);
    addglobal(js, "XMLHttpRequest", js->natives[NATIVE_XHR]);
    addglobal(js, "AbortController", js->natives[NATIVE_ABORTCONTROLLER]);
    addglobal(js, "AbortSignal", js->natives[NATIVE_SIGNALOPEN]);
    addmethod(js, "AbortSignal", "abort", NATIVE_SIGNALABORT);
    addmethod(js, "AbortSignal", "timeout", NATIVE_SIGNALOPEN);
    addmethod(js, "AbortSignal", "any", NATIVE_SIGNALOPEN);
    addglobal(js, "TextEncoder", js->natives[NATIVE_TEXTENCODER]);
    addglobal(js, "TextDecoder", js->natives[NATIVE_TEXTENCODER]);
    addglobal(js, "queueMicrotask", js->natives[NATIVE_QUEUEMICROTASK]);
    addglobal(js, "performance", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "performance", "now", NATIVE_PERFORMANCENOW);
    addmethod(js, "performance", "mark", NATIVE_NOOP);
    addmethod(js, "performance", "measure", NATIVE_NOOP);
    addtiming(js);
    addglobal(js, "crypto", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "crypto", "getRandomValues", NATIVE_RANDOMVALUES);
    addmethod(js, "crypto", "randomUUID", NATIVE_RANDOMUUID);
    addglobal(js, "history", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "history", "pushState", NATIVE_HISTORYSTATE);
    addmethod(js, "history", "replaceState", NATIVE_HISTORYSTATE);
    addmethod(js, "history", "back", NATIVE_NOOP);
    addmethod(js, "history", "forward", NATIVE_NOOP);
    addmethod(js, "history", "go", NATIVE_NOOP);
    addconstant(js, "history", "length", 1);
    addglobal(js, "Intl", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "Intl", "NumberFormat", NATIVE_NUMBERFORMAT);
    addmethod(js, "Intl", "DateTimeFormat", NATIVE_DATETIMEFORMAT);
    addmethod(js, "Intl", "PluralRules", NATIVE_PLURALRULES);
    addmethod(js, "Intl", "RelativeTimeFormat", NATIVE_RELATIVETIME);
    addmethod(js, "Intl", "Collator", NATIVE_COLLATOR);
    addglobal(js, "customElements", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "customElements", "define", NATIVE_DEFINEELEMENT);
    addmethod(js, "customElements", "get", NATIVE_GETELEMENT);
    addmethod(js, "customElements", "whenDefined", NATIVE_WHENDEFINED);
    addglobal(js, "Promise", js->natives[NATIVE_PROMISE]);

    {

        struct js_value prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        js->promiseprototype = prototype.number;

        addnative(js, js->promiseprototype, "then", NATIVE_THEN);
        addnative(js, js->promiseprototype, "catch", NATIVE_CATCH);
        addnative(js, js->promiseprototype, "finally", NATIVE_FINALLY);
        putproperty(js, js->natives[NATIVE_PROMISE], internstring(js, "prototype"), &prototype);

    }

    addglobal(js, "MutationObserver", js->natives[NATIVE_OBSERVER]);
    addglobal(js, "ResizeObserver", js->natives[NATIVE_OBSERVER]);
    addglobal(js, "IntersectionObserver", js->natives[NATIVE_OBSERVER]);
    addmethod(js, "Promise", "resolve", NATIVE_PROMISERESOLVE);
    addmethod(js, "Promise", "reject", NATIVE_PROMISEREJECT);
    addmethod(js, "Promise", "all", NATIVE_PROMISEALL);
    addmethod(js, "Promise", "allSettled", NATIVE_PROMISEALLSETTLED);
    addmethod(js, "Promise", "race", NATIVE_PROMISERACE);
    addmethod(js, "Promise", "any", NATIVE_PROMISEANY);

    {

        struct js_value zero = value(JS_NUMBER, 0);

        /* scripts run before anything scrolls */
        putproperty(js, js->global, internstring(js, "scrollX"), &zero);
        putproperty(js, js->global, internstring(js, "scrollY"), &zero);
        putproperty(js, js->global, internstring(js, "pageXOffset"), &zero);
        putproperty(js, js->global, internstring(js, "pageYOffset"), &zero);

    }

    addglobal(js, "Symbol", js->natives[NATIVE_SYMBOL]);
    addglobal(js, "Element", js->natives[NATIVE_ELEMENT]);
    addglobal(js, "Event", js->natives[NATIVE_EVENT]);
    addglobal(js, "CustomEvent", js->natives[NATIVE_EVENT]);
    addglobal(js, "UIEvent", js->natives[NATIVE_EVENT]);
    addglobal(js, "MouseEvent", js->natives[NATIVE_EVENT]);
    addglobal(js, "PointerEvent", js->natives[NATIVE_EVENT]);
    addglobal(js, "KeyboardEvent", js->natives[NATIVE_EVENT]);
    addglobal(js, "FocusEvent", js->natives[NATIVE_EVENT]);
    addglobal(js, "InputEvent", js->natives[NATIVE_EVENT]);
    addglobal(js, "SubmitEvent", js->natives[NATIVE_EVENT]);
    addglobal(js, "getComputedStyle", js->natives[NATIVE_COMPUTEDSTYLE]);
    addglobal(js, "HTMLElement", js->natives[NATIVE_ELEMENT]);

    for (i = 0; i < ELEMENTTYPES; i++)
    {

        struct js_value constructor = value(JS_OBJECT, newobject(js, KIND_NATIVE, 0, NATIVE_ELEMENT));
        struct js_value tag = stringvalue(js, elementtypes[i][1]);

        if (!constructor.number)
            break;

        putproperty(js, constructor.number, internstring(js, "@@tag"), &tag);
        addglobal(js, elementtypes[i][0], constructor.number);

    }

    addglobal(js, "Node", js->natives[NATIVE_ELEMENT]);
    addglobal(js, "Document", js->natives[NATIVE_DOCUMENTTYPE]);
    addglobal(js, "HTMLDocument", js->natives[NATIVE_DOCUMENTTYPE]);
    addglobal(js, "DocumentFragment", js->natives[NATIVE_ELEMENT]);
    addglobal(js, "ShadowRoot", js->natives[NATIVE_ELEMENT]);
    addglobal(js, "EventTarget", js->natives[NATIVE_ELEMENT]);
    addglobal(js, "CharacterData", js->natives[NATIVE_ELEMENT]);
    addglobal(js, "Text", js->natives[NATIVE_ELEMENT]);
    addglobal(js, "Comment", js->natives[NATIVE_ELEMENT]);

    for (i = 0; i < NODETYPES; i++)
    {

        struct js_value type = value(JS_NUMBER, parseinteger(nodetypes[i][1]));

        putproperty(js, js->natives[NATIVE_ELEMENT], internstring(js, nodetypes[i][0]), &type);

    }

    addglobal(js, "Set", js->natives[NATIVE_NEWSET]);
    addglobal(js, "WeakMap", js->natives[NATIVE_NEWMAP]);
    addglobal(js, "WeakSet", js->natives[NATIVE_NEWSET]);
    addglobal(js, "navigator", newobject(js, KIND_PLAIN, 0, 0));
    addglobal(js, "location", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "location", "assign", NATIVE_NAVIGATE);
    addmethod(js, "location", "replace", NATIVE_NAVIGATE);
    addmethod(js, "location", "reload", NATIVE_RELOAD);
    addmethod(js, "location", "toString", NATIVE_URLHREF);
    addglobal(js, "Function", js->natives[NATIVE_FUNCTION]);
    addglobal(js, "NodeList", js->natives[NATIVE_ARRAY]);
    addglobal(js, "HTMLCollection", js->natives[NATIVE_ARRAY]);
    addglobal(js, "JSON", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "String", "fromCharCode", NATIVE_FROMCHARCODE);
    addmethod(js, "Array", "isArray", NATIVE_ISARRAY);
    addmethod(js, "Array", "from", NATIVE_ARRAYFROM);
    addmethod(js, "Object", "keys", NATIVE_KEYS);
    addmethod(js, "Object", "values", NATIVE_VALUES);
    addmethod(js, "Object", "entries", NATIVE_ENTRIES);
    addmethod(js, "Object", "getOwnPropertyNames", NATIVE_KEYS);
    addmethod(js, "Object", "getOwnPropertySymbols", NATIVE_OWNSYMBOLS);
    addmethod(js, "Object", "isFrozen", NATIVE_ISFROZEN);
    addmethod(js, "Object", "isSealed", NATIVE_FALSE);
    addmethod(js, "Object", "seal", NATIVE_IDENTITY);
    addmethod(js, "Object", "preventExtensions", NATIVE_IDENTITY);
    addmethod(js, "Object", "getPrototypeOf", NATIVE_GETPROTOTYPE);
    addmethod(js, "Object", "setPrototypeOf", NATIVE_SETPROTOTYPE);
    addmethod(js, "Number", "parseInt", NATIVE_PARSEINT);
    addmethod(js, "Number", "parseFloat", NATIVE_PARSEINT);
    addmethod(js, "Number", "isNaN", NATIVE_ISNAN);
    addmethod(js, "Object", "assign", NATIVE_ASSIGN);
    addmethod(js, "Object", "create", NATIVE_CREATE);
    addmethod(js, "Object", "freeze", NATIVE_FREEZE);
    addmethod(js, "Object", "defineProperty", NATIVE_DEFINEPROPERTY);
    addmethod(js, "Object", "getOwnPropertyDescriptor", NATIVE_GETOWNDESCRIPTOR);
    addmethod(js, "Object", "hasOwn", NATIVE_HASOWN);
    addmethod(js, "Object", "fromEntries", NATIVE_FROMENTRIES);
    addmethod(js, "Array", "of", NATIVE_ARRAYOF);
    addmethod(js, "String", "fromCodePoint", NATIVE_FROMCHARCODE);
    addmethod(js, "Object", "defineProperties", NATIVE_DEFINEPROPERTIES);
    addmethod(js, "Symbol", "for", NATIVE_SYMBOL);
    addmethod(js, "Date", "now", NATIVE_DATENOW);
    addmethod(js, "Date", "parse", NATIVE_DATEPARSE);
    addmethod(js, "Date", "UTC", NATIVE_DATEUTC);
    addmethod(js, "JSON", "stringify", NATIVE_STRINGIFY);
    addmethod(js, "JSON", "parse", NATIVE_PARSE);

    {

        struct js_value prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_ARRAY], internstring(js, "prototype"), &prototype);

        for (i = 0; i < ARRAYMETHODS; i++)
            addnative(js, prototype.number, arraymethods[i].name, arraymethods[i].native);

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_STRING], internstring(js, "prototype"), &prototype);

        for (i = 0; i < STRINGMETHODS; i++)
            addnative(js, prototype.number, stringmethods[i].name, stringmethods[i].native);

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_NUMBER], internstring(js, "prototype"), &prototype);
        addnative(js, prototype.number, "toFixed", NATIVE_TOFIXED);
        addnative(js, prototype.number, "toPrecision", NATIVE_TOPRECISION);
        addnative(js, prototype.number, "toLocaleString", NATIVE_TOLOCALESTRING);
        addnative(js, prototype.number, "toString", NATIVE_TOSTRING);
        addnative(js, prototype.number, "valueOf", NATIVE_SELF);

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_BOOLEAN], internstring(js, "prototype"), &prototype);
        addnative(js, prototype.number, "toString", NATIVE_TOSTRING);
        addnative(js, prototype.number, "valueOf", NATIVE_SELF);

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_SYMBOL], internstring(js, "prototype"), &prototype);
        addnative(js, prototype.number, "toString", NATIVE_TOSTRING);
        addnative(js, prototype.number, "valueOf", NATIVE_SELF);

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_REGEXP], internstring(js, "prototype"), &prototype);
        addnative(js, prototype.number, "test", NATIVE_TEST);
        addnative(js, prototype.number, "exec", NATIVE_EXEC);

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_FUNCTION], internstring(js, "prototype"), &prototype);
        addnative(js, prototype.number, "toString", NATIVE_OBJECTTOSTRING);
        addnative(js, prototype.number, "call", NATIVE_CALL);
        addnative(js, prototype.number, "apply", NATIVE_APPLY);
        addnative(js, prototype.number, "bind", NATIVE_BIND);

        for (i = 0; i < SYMBOLS; i++)
        {

            struct js_value symbol = value(JS_STRING, concat(js, internstring(js, "@@"), internstring(js, symbols[i])));

            putproperty(js, js->natives[NATIVE_SYMBOL], internstring(js, symbols[i]), &symbol);

        }

        for (i = 0; i < LOCATIONFIELDS; i++)
        {

            struct js_value empty = value(JS_STRING, internstring(js, ""));
            struct js_property *location = findproperty(js, js->global, internstring(js, "location"));

            putproperty(js, location->value.number, internstring(js, locationfields[i]), &empty);

        }

        for (i = 0; i < NAVIGATORFIELDS; i++)
        {

            struct js_value field = value(JS_STRING, internstring(js, navigatorfields[i][1]));
            struct js_property *navigator = findproperty(js, js->global, internstring(js, "navigator"));

            putproperty(js, navigator->value.number, internstring(js, navigatorfields[i][0]), &field);

        }

        {

            struct js_property *navigator = findproperty(js, js->global, internstring(js, "navigator"));
            struct js_value no = value(JS_BOOLEAN, 0);
            struct js_value languages = newarray(js);
            struct js_value english = stringvalue(js, "en-US");

            putproperty(js, navigator->value.number, internstring(js, "webdriver"), &no);
            pusharray(js, &languages, &english);
            putproperty(js, navigator->value.number, internstring(js, "languages"), &languages);

        }

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_EVENT], internstring(js, "prototype"), &prototype);

        for (i = 0; i < 2; i++)
        {

            unsigned int j;

            prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

            putproperty(js, js->natives[(i) ? NATIVE_NEWSET : NATIVE_NEWMAP], internstring(js, "prototype"), &prototype);

            for (j = 0; j < COLLECTIONMETHODS; j++)
                addnative(js, prototype.number, collectionmethods[j].name, collectionmethods[j].native);

        }

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_DOCUMENTTYPE], internstring(js, "prototype"), &prototype);
        addnative(js, prototype.number, "querySelector", NATIVE_QUERYSELECTOR);
        addnative(js, prototype.number, "querySelectorAll", NATIVE_QUERYSELECTORALL);

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_ELEMENT], internstring(js, "prototype"), &prototype);

        /* HTMLButtonElement and the like have a prototype of their own on top of the one of Element */
        for (i = 0; i < ELEMENTTYPES; i++)
        {

            struct js_property *constructor = findproperty(js, js->global, internstring(js, elementtypes[i][0]));
            struct js_value own = value(JS_OBJECT, newobject(js, KIND_PLAIN, prototype.number, 0));

            if (constructor && constructor->value.type == JS_OBJECT && own.number)
                putproperty(js, constructor->value.number, internstring(js, "prototype"), &own);

        }

        addnative(js, prototype.number, "querySelector", NATIVE_QUERYSELECTOR);
        addnative(js, prototype.number, "querySelectorAll", NATIVE_QUERYSELECTORALL);
        addnative(js, prototype.number, "matches", NATIVE_MATCHES);
        addnative(js, prototype.number, "closest", NATIVE_CLOSEST);
        addnative(js, prototype.number, "contains", NATIVE_CONTAINS);

        prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        putproperty(js, js->natives[NATIVE_OBJECT], internstring(js, "prototype"), &prototype);
        addnative(js, prototype.number, "toString", NATIVE_OBJECTTOSTRING);
        addnative(js, prototype.number, "hasOwnProperty", NATIVE_HASOWNPROPERTY);
        addnative(js, prototype.number, "propertyIsEnumerable", NATIVE_ENUMERABLE);
        addnative(js, prototype.number, "isPrototypeOf", NATIVE_ISPROTOTYPEOF);

        js->date = newobject(js, KIND_PLAIN, 0, 0);

        for (i = 0; i < DATEMETHODS; i++)
            addnative(js, js->date, datemethods[i].name, NATIVE_DATEMETHOD + i);

        {

            struct js_value prototype = value(JS_OBJECT, js->date);

            putproperty(js, js->natives[NATIVE_DATE], internstring(js, "prototype"), &prototype);

        }

    }

}

void js_setloader(struct js_engine *js, struct js_response (*load)(struct js_request *request))
{

    js->load = load;

}

void js_setview(struct js_engine *js, unsigned int width, unsigned int height, struct js_rect (*measure)(unsigned int node))
{

    unsigned int i;

    js->measure = measure;
    js->viewwidth = width;
    js->viewheight = height;

    /* the window and screen are the size of the view, which never scrolls as far as scripts know */
    for (i = 0; i < VIEWFIELDS; i++)
    {

        struct js_value size = value(JS_NUMBER, (viewfields[i].native == VIEW_WIDTH) ? width : (viewfields[i].native == VIEW_HEIGHT) ? height : (viewfields[i].native == VIEW_ONE) ? 1 : 0);

        putproperty(js, js->global, internstring(js, viewfields[i].name), &size);

    }

    {

        struct js_value screen = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
        struct js_value w = value(JS_NUMBER, width);
        struct js_value h = value(JS_NUMBER, height);

        if (!screen.number)
            return;

        putproperty(js, screen.number, internstring(js, "width"), &w);
        putproperty(js, screen.number, internstring(js, "height"), &h);
        putproperty(js, screen.number, internstring(js, "availWidth"), &w);
        putproperty(js, screen.number, internstring(js, "availHeight"), &h);
        putproperty(js, js->global, internstring(js, "screen"), &screen);

    }

}

static void dropstrings(struct js_engine *js, unsigned int strings)
{

    unsigned int slot;

    /* names interned after the mark are cleared, which leaves the table as it was, as nothing else is ever removed from it */
    for (slot = 0; slot < JS_INTERNS; slot++)
    {

        if (js->interns[slot] > strings)
        {

            js->interns[slot] = 0;
            js->interncount--;

        }

    }

    js->stringcount = strings;

}

static void runsource(struct js_engine *js, char *source, unsigned int count)
{

    struct parser parser;
    struct completion completion;
    unsigned int nodes = js->nodecount;
    unsigned int reals = js->realcount;
    unsigned int strings = js->stringcount;
    unsigned int objects = js->objectcount;
    unsigned int properties = js->propertycount;
    unsigned int program;

    parser.js = js;
    parser.source = source;
    parser.count = count;
    parser.offset = 0;
    parser.failed = 0;
    parser.token.type = TOKEN_END;
    parser.more = 0;
    parser.noin = 0;
    parser.uses = 0;
    parser.star = 0;
    parser.async = 0;
    parser.functions = 0;
    parser.module = 0;

    nexttoken(&parser);

    program = parselist(&parser, 0);

    /* nothing has run from a script that did not parse, so its nodes and strings go back for the next one */
    if (parser.failed)
    {

        js->nodecount = nodes;
        js->realcount = reals;
        js->errors++;

        if (js->objectcount == objects && js->propertycount == properties)
            dropstrings(js, strings);

        return;

    }

    js->throwing = 0;
    completion.type = COMPLETION_NORMAL;

    hoistlist(js, js->global, program);
    execlist(js, program, js->global, &completion);

    /* an await at the top of a script that nothing settles just stops the script */
    if (js->throwing && !js->suspended)
        js->errors++;

    js->throwing = 0;
    js->suspended = 0;

}

static struct js_value newbinding(struct js_engine *js, unsigned int owner, unsigned int name)
{

    return value(JS_OBJECT, newobject(js, KIND_BINDING, owner, name));

}

static unsigned int hasscheme(char *text)
{

    unsigned int i;

    for (i = 0; cstring_isalpha(text[i]) || (i && (cstring_isdigit(text[i]) || text[i] == '+' || text[i] == '-' || text[i] == '.')); i++);

    return i > 1 && text[i] == ':';

}

static unsigned int mapimport(struct js_engine *js, char *text)
{

    unsigned int length = cstring_length(text);
    unsigned int best = 0;
    unsigned int bestlength = 0;
    struct js_property *exact;
    unsigned int index;

    if (!js->importmap)
        return 0;

    exact = findproperty(js, js->importmap, internstring(js, text));

    if (exact && exact->value.type == JS_STRING)
        return exact->value.number;

    /* a key ending in / maps everything under it, and the longest such key wins */
    for (index = js->objects[js->importmap].property; index; index = js->properties[index].next)
    {

        char *key = getstring(js, js->properties[index].name);
        unsigned int keylength = cstring_length(key);

        if (keylength > bestlength && keylength <= length && key[keylength - 1] == '/' && js->properties[index].value.type == JS_STRING && buffer_match(text, key, keylength))
        {

            best = index;
            bestlength = keylength;

        }

    }

    return (best) ? concat(js, js->properties[best].value.number, addstring(js, text + bestlength, length - bestlength)) : 0;

}

static unsigned int resolvespecifier(struct js_engine *js, unsigned int specifier, char *base)
{

    char *text = getstring(js, specifier);
    unsigned int mapped = mapimport(js, text);
    struct js_value address = value(JS_STRING, (mapped) ? mapped : specifier);
    struct js_value root = (mapped && js->locationhref) ? value(JS_STRING, js->locationhref) : stringvalue(js, base);
    struct js_value url;

    /* a bare name like react means nothing without an import map */
    if (!mapped && !(text[0] == '/' || (text[0] == '.' && (text[1] == '/' || (text[1] == '.' && text[2] == '/'))) || hasscheme(text)))
        return 0;

    url = newurl(js, &address, &root);

    return (url.type == JS_OBJECT) ? getproperty(js, &url, internstring(js, "href")).number : 0;

}

static unsigned int findmodule(struct js_engine *js, char *url)
{

    unsigned int i;

    for (i = 0; i < js->modulecount; i++)
    {

        if (cstring_match(getstring(js, js->modules[i].url), url))
            return i + 1;

    }

    return 0;

}

static struct js_value moduleimporter(struct js_engine *js, unsigned int url)
{

    struct js_value bound = value(JS_OBJECT, newobject(js, KIND_BOUND, 0, js->natives[NATIVE_IMPORT]));
    struct js_value self = value(JS_STRING, url);
    struct js_value arguments = newarray(js);

    /* import( in a module resolves against the module, so its import function carries the address */
    if (bound.number)
    {

        putproperty(js, bound.number, internstring(js, "this"), &self);
        putproperty(js, bound.number, internstring(js, "arguments"), &arguments);

    }

    return bound;

}

static void hoistexports(struct js_engine *js, unsigned int scope, unsigned int program)
{

    unsigned int statement;

    hoist(js, program, scope);

    for (statement = program; statement; statement = js->nodes[statement].next)
    {

        unsigned int inner = js->nodes[statement].a;

        if (js->nodes[statement].type == NODE_EXPORT && inner && js->nodes[inner].type == NODE_DECLARATION)
        {

            struct js_value created = newfunction(js, js->nodes[inner].a, scope);

            declare(js, scope, js->nodes[js->nodes[inner].a].value, &created);

        }

    }

    hoistlist(js, scope, program);

}

static void reexport(struct js_engine *js, struct js_module *module, struct js_module *dependency, struct js_node *statement)
{

    unsigned int fallback = internstring(js, "default");
    unsigned int specifier;
    unsigned int index;

    if (statement->op == EXPORT_FROM)
    {

        for (specifier = statement->b; specifier; specifier = js->nodes[specifier].next)
        {

            struct js_value bound = (js->nodes[specifier].op) ? value(JS_OBJECT, dependency->namespace) : newbinding(js, dependency->namespace, js->nodes[specifier].value);

            putproperty(js, module->namespace, js->nodes[specifier].b, &bound);

        }

        return;

    }

    /* export * passes on every name but default, and not over a name of the module's own */
    for (index = js->objects[dependency->namespace].property; index; index = js->properties[index].next)
    {

        unsigned int name = js->properties[index].name;
        struct js_value bound;

        if (name == fallback || findproperty(js, module->namespace, name))
            continue;

        bound = newbinding(js, dependency->namespace, name);

        putproperty(js, module->namespace, name, &bound);

    }

}

static void sortnamespace(struct js_engine *js, unsigned int object)
{

    unsigned int property = js->objects[object].property;
    unsigned int sorted = 0;

    /* lists are newest first, so names kept last to first come out in order */
    while (property)
    {

        unsigned int next = js->properties[property].next;
        unsigned int previous = 0;
        unsigned int current = sorted;

        while (current && comparestrings(getstring(js, js->properties[current].name), getstring(js, js->properties[property].name)) > 0)
        {

            previous = current;
            current = js->properties[current].next;

        }

        js->properties[property].next = current;

        if (previous)
            js->properties[previous].next = property;
        else
            sorted = property;

        property = next;

    }

    js->objects[object].property = sorted;

}

static unsigned int linkmodule(struct js_engine *js, struct js_module *module, unsigned int program)
{

    char *url = getstring(js, module->url);
    unsigned int statement;
    unsigned int specifier;

    /* the names a module exports are there before the modules it imports run, so a cycle finds them */
    for (statement = program; statement; statement = js->nodes[statement].next)
    {

        struct js_node *node = &js->nodes[statement];

        if (node->type != NODE_EXPORT || node->op == EXPORT_FROM || node->op == EXPORT_ALL)
            continue;

        for (specifier = node->b; specifier; specifier = js->nodes[specifier].next)
        {

            struct js_value bound = newbinding(js, module->scope, js->nodes[specifier].value);

            putproperty(js, module->namespace, js->nodes[specifier].b, &bound);

        }

    }

    hoistexports(js, module->scope, program);

    for (statement = program; statement && !js->throwing; statement = js->nodes[statement].next)
    {

        struct js_node *node = &js->nodes[statement];
        unsigned int dependency;

        if (node->type != NODE_IMPORT && !(node->type == NODE_EXPORT && (node->op == EXPORT_FROM || node->op == EXPORT_ALL)))
            continue;

        dependency = loadmodule(js, node->value, url);

        if (!dependency)
            return 0;

        if (node->type == NODE_EXPORT)
        {

            reexport(js, module, &js->modules[dependency - 1], node);

            continue;

        }

        for (specifier = node->a; specifier; specifier = js->nodes[specifier].next)
        {

            struct js_value bound = (js->nodes[specifier].op) ? value(JS_OBJECT, js->modules[dependency - 1].namespace) : newbinding(js, js->modules[dependency - 1].namespace, js->nodes[specifier].value);

            declare(js, module->scope, js->nodes[specifier].b, &bound);

        }

    }

    /* a namespace lists its names in order, as they are known by now */
    sortnamespace(js, module->namespace);

    return !js->throwing;

}

static void runmodulebody(struct js_engine *js, struct js_module *module, unsigned int program)
{

    struct completion completion;
    unsigned int statement;

    completion.type = COMPLETION_NORMAL;

    for (statement = program; statement && !js->throwing; statement = js->nodes[statement].next)
    {

        struct js_node *node = &js->nodes[statement];

        if (node->type == NODE_DECLARATION || node->type == NODE_IMPORT)
            continue;

        if (node->type == NODE_EXPORT)
        {

            if (node->op == EXPORT_DEFAULT)
            {

                struct js_value result = evaluate(js, node->c, module->scope);

                if (!js->throwing)
                    declare(js, module->scope, internstring(js, "*default*"), &result);

            }

            else if (node->op == EXPORT_LOCAL && node->a && js->nodes[node->a].type != NODE_DECLARATION)
            {

                execute(js, node->a, module->scope, &completion);

            }

            continue;

        }

        execute(js, statement, module->scope, &completion);

        if (completion.type != COMPLETION_NORMAL)
            break;

    }

}

static unsigned int evaluatemodule(struct js_engine *js, unsigned int url, char *source, unsigned int count)
{

    struct parser parser;
    unsigned int nodes = js->nodecount;
    unsigned int reals = js->realcount;
    unsigned int strings = js->stringcount;
    unsigned int objects = js->objectcount;
    unsigned int properties = js->propertycount;
    struct js_value address = value(JS_STRING, url);
    struct js_module *module;
    struct js_value meta;
    struct js_value importer;
    struct js_value none = undefined();
    unsigned int program;

    if (js->modulecount >= JS_MODULES)
    {

        throwerror(js, NATIVE_TYPEERROR, "Out of modules");

        return 0;

    }

    parser.js = js;
    parser.source = source;
    parser.count = count;
    parser.offset = 0;
    parser.failed = 0;
    parser.token.type = TOKEN_END;
    parser.more = 0;
    parser.noin = 0;
    parser.uses = 0;
    parser.star = 0;
    parser.async = 0;
    parser.functions = 0;
    parser.module = 1;

    nexttoken(&parser);

    program = parselist(&parser, 0);

    if (parser.failed)
    {

        js->nodecount = nodes;
        js->realcount = reals;

        if (js->objectcount == objects && js->propertycount == properties)
            dropstrings(js, strings);

        /* the failure is kept, so the next module importing this one does not load and parse it again */
        module = &js->modules[js->modulecount++];
        module->url = url;
        module->scope = 0;
        module->namespace = 0;
        module->state = MODULE_FAILED;

        throwerror(js, NATIVE_SYNTAXERROR, "Module did not parse");

        return 0;

    }

    module = &js->modules[js->modulecount++];
    module->url = url;
    module->scope = newobject(js, KIND_SCOPE, js->global, 0);
    module->namespace = newobject(js, KIND_PLAIN, 0, 0);
    module->state = MODULE_LOADING;
    meta = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    importer = moduleimporter(js, url);

    if (!module->scope || !module->namespace || !meta.number || !importer.number)
    {

        module->state = MODULE_FAILED;

        throwerror(js, NATIVE_TYPEERROR, "Out of objects");

        return 0;

    }

    putproperty(js, meta.number, internstring(js, "url"), &address);
    declare(js, module->scope, internstring(js, "@@importmeta"), &meta);
    declare(js, module->scope, internstring(js, "this"), &none);
    declare(js, module->scope, internstring(js, "@@import"), &importer);

    if (linkmodule(js, module, program))
        runmodulebody(js, module, program);

    /* an await at the top of a module leaves the rest of it to the promise it waits on */
    if (js->throwing && js->suspended)
    {

        js->throwing = 0;
        js->suspended = 0;

    }

    module->state = (js->throwing) ? MODULE_FAILED : MODULE_DONE;

    return (js->throwing) ? 0 : (unsigned int)(module - js->modules) + 1;

}

static unsigned int fetchmodule(struct js_engine *js, unsigned int url)
{

    unsigned int found = findmodule(js, getstring(js, url));
    struct js_request request;
    struct js_response response;

    /* a module runs once, and one still running is part of a cycle and given as it is */
    if (found)
    {

        if (js->modules[found - 1].state == MODULE_FAILED)
            throwerror(js, NATIVE_TYPEERROR, "Module failed before");

        return (js->modules[found - 1].state == MODULE_FAILED) ? 0 : found;

    }

    if (!js->load)
    {

        throwerror(js, NATIVE_TYPEERROR, "Module could not be loaded");

        return 0;

    }

    request.url = getstring(js, url);
    request.method = "GET";
    request.body = "";
    request.count = 0;
    request.type = "text/plain;charset=UTF-8";
    response = js->load(&request);

    if (!response.count || response.status < 200 || response.status > 299)
    {

        throwerror(js, NATIVE_TYPEERROR, "Module could not be loaded");

        return 0;

    }

    /* the loader's buffer is read again by the next load, but parsing is done before any import loads */
    return evaluatemodule(js, url, response.data, response.count);

}

static unsigned int loadmodule(struct js_engine *js, unsigned int specifier, char *base)
{

    unsigned int url = resolvespecifier(js, specifier, base);

    if (!url)
    {

        throwerror(js, NATIVE_TYPEERROR, "Module name does not resolve");

        return 0;

    }

    return fetchmodule(js, url);

}

void js_runmodule(struct js_engine *js, char *url, char *source, unsigned int count)
{

    unsigned int address = internstring(js, url);

    js->steps = 0;
    js->throwing = 0;

    if (source)
        evaluatemodule(js, address, source, count);
    else
        loadmodule(js, address, url);

    if (js->throwing)
        js->errors++;

    js->throwing = 0;
    js->suspended = 0;

    runjobs(js);

}

void js_setimportmap(struct js_engine *js, char *text, unsigned int count)
{

    struct js_value json = value(JS_STRING, addstring(js, text, count));
    struct js_value map = parsejson(js, &json);
    struct js_value imports = (map.type == JS_OBJECT) ? getproperty(js, &map, internstring(js, "imports")) : undefined();
    unsigned int index;

    js->throwing = 0;

    if (imports.type != JS_OBJECT)
        return;

    if (!js->importmap)
    {

        js->importmap = imports.number;

        return;

    }

    /* a later map adds what an earlier one does not have */
    for (index = js->objects[imports.number].property; index; index = js->properties[index].next)
    {

        if (!findproperty(js, js->importmap, js->properties[index].name))
            putproperty(js, js->importmap, js->properties[index].name, &js->properties[index].value);

    }

}

void js_run(struct js_engine *js, char *source, unsigned int count)
{

    js->steps = 0;

    runsource(js, source, count);
    runjobs(js);

}

static struct js_value compilehandler(struct js_engine *js, char *text)
{

    struct parser parser;
    unsigned int nodes = js->nodecount;
    unsigned int reals = js->realcount;
    unsigned int count = cstring_write_fmt(js->text, JS_TEXTSIZE, 0, "(function(event){%s\n})", text);
    unsigned int expression;

    parser.js = js;
    parser.source = js->text;
    parser.count = count;
    parser.offset = 0;
    parser.failed = 0;
    parser.token.type = TOKEN_END;
    parser.more = 0;
    parser.noin = 0;
    parser.uses = 0;
    parser.star = 0;
    parser.async = 0;
    parser.functions = 0;
    parser.module = 0;

    nexttoken(&parser);

    expression = parseexpression(&parser);

    /* a handler longer than the text buffer is cut off, and then it does not parse */
    if (parser.failed || parser.token.type != TOKEN_END)
    {

        js->nodecount = nodes;
        js->realcount = reals;
        js->errors++;

        return undefined();

    }

    return evaluate(js, expression, js->global);

}

static struct js_value findhandler(struct js_engine *js, unsigned int node, unsigned int name, unsigned int window)
{

    char text[SELECTORSIZE];
    unsigned int element = (node) ? node : (window) ? js->document->body : 0;
    struct js_property *property = 0;
    unsigned int handler;
    char *source;

    text[cstring_write_fmt(text, SELECTORSIZE - 1, 0, "on%s", getstring(js, name))] = '\0';
    handler = internstring(js, text);

    if (node && node < HTML_NODES && js->elements[node])
        property = findproperty(js, js->elements[node], handler);

    if (!node)
        property = findproperty(js, js->global, handler);

    if (!node && !(property && isfunction(js, &property->value)))
        property = findproperty(js, js->documentobject, handler);

    if (property && isfunction(js, &property->value))
        return property->value;

    if (!element || element >= HTML_NODES || js->document->nodes[element].type != HTML_NODE_ELEMENT)
        return undefined();

    source = html_getattribute(js->document, element, text);

    return (source) ? compilehandler(js, source) : undefined();

}

static unsigned int callhandler(struct js_engine *js, struct js_value *function, struct js_value *current, struct js_value *event)
{

    struct call call;
    struct js_value result;

    initcall(&call, function, current);
    copyvalue(&call.arguments[0], event);

    call.count = 1;
    js->throwing = 0;
    result = callfunction(js, &call);

    /* a listener that throws is counted, as a browser would report it, and the rest still run */
    if (js->throwing)
        js->errors++;

    js->throwing = 0;

    /* an on-handler that returns false cancels the event */
    if (result.type == JS_BOOLEAN && !result.number)
    {

        struct js_value yes = value(JS_BOOLEAN, 1);

        putproperty(js, event->number, internstring(js, "defaultPrevented"), &yes);

    }

    return 1;

}

static unsigned int dispatch(struct js_engine *js, unsigned int node, struct js_value *event, unsigned int name)
{

    unsigned int count = js->listenercount;
    unsigned int handled = 0;
    struct js_value current = (node && node != JS_MEDIA) ? nodevalue(js, node) : value(JS_OBJECT, js->documentobject);
    struct js_value target = getproperty(js, event, internstring(js, "target"));
    struct js_value handler;
    struct js_value stopped;
    unsigned int i;

    putproperty(js, event->number, internstring(js, "currentTarget"), &current);

    for (i = 0; i < count; i++)
    {

        struct js_listener *listener = &js->listeners[i];
        struct js_value function = value(JS_OBJECT, listener->function);

        if (listener->node != node || listener->type != name)
            continue;

        if (!callhandler(js, &function, &current, event))
            return handled;

        handled++;
        stopped = getproperty(js, event, internstring(js, "@@immediate"));

        if (truthy(js, &stopped))
            return handled;

    }

    if (node == JS_MEDIA)
        return handled;

    /* onclick and the like, set as a property or written in the markup; body's onload belongs to the window */
    handler = findhandler(js, node, name, target.type == JS_OBJECT && (unsigned int)target.number == js->documentobject);

    if (isfunction(js, &handler) && callhandler(js, &handler, &current, event))
        handled++;

    return handled;

}

static unsigned int bubble(struct js_engine *js, unsigned int target, unsigned int name, struct js_value *given)
{

    struct js_value event;
    struct js_value targetvalue = (target && target != JS_MEDIA) ? nodevalue(js, target) : value(JS_OBJECT, js->documentobject);
    struct js_value bubbles;
    struct js_value stopped;
    unsigned int handled = 0;
    unsigned int node;

    /* one event goes from the target up through its parents to the document, unless a listener stops it */
    if (given)
        copyvalue(&event, given);
    else
        event = newevent(js, name);

    if (event.type != JS_OBJECT || !event.number)
        return 0;

    putproperty(js, event.number, internstring(js, "target"), &targetvalue);

    bubbles = getproperty(js, &event, internstring(js, "bubbles"));

    for (node = target; node; node = js->document->nodes[node].parent)
    {

        handled += dispatch(js, node, &event, name);
        stopped = getproperty(js, &event, internstring(js, "cancelBubble"));

        if (!truthy(js, &bubbles) || truthy(js, &stopped) || node == JS_MEDIA)
            return handled;

    }

    return handled + dispatch(js, 0, &event, name);

}

void js_dispatch(struct js_engine *js, unsigned int node, char *type)
{

    struct js_value event = newevent(js, internstring(js, type));
    struct js_value no = value(JS_BOOLEAN, 0);

    js->steps = 0;

    /* events the page itself raises, like load, stay on their target */
    if (event.number)
        putproperty(js, event.number, internstring(js, "bubbles"), &no);

    bubble(js, node, internstring(js, type), (event.number) ? &event : 0);
    runjobs(js);

}

unsigned int js_click(struct js_engine *js, unsigned int node)
{

    unsigned int handled;

    js->steps = 0;
    handled = bubble(js, node, internstring(js, "click"), 0);

    runjobs(js);

    return handled;

}

void js_runtimers(struct js_engine *js)
{

    unsigned int limit = js->timercount + TIMERCHAIN;

    runjobs(js);

    /* timers set by timers run too, but only so many, since an animation loop sets one every frame */
    while (js->timernext < js->timercount && js->timernext < limit)
        runtimer(js);

    js->timercount = 0;
    js->timernext = 0;

}

void js_setlocation(struct js_engine *js, char *url)
{

    struct js_property *location = findproperty(js, js->global, internstring(js, "location"));

    js->reload = 0;
    js->locationhref = 0;

    if (location && location->value.type == JS_OBJECT)
    {

        spliturl(js, location->value.number, url, cstring_length(url));

        js->locationhref = getproperty(js, &location->value, internstring(js, "href")).number;

    }

}

struct js_request js_navigation(struct js_engine *js)
{

    struct js_property *location = findproperty(js, js->global, internstring(js, "location"));
    struct js_request request;
    struct js_value href;

    request.url = 0;
    request.method = "GET";
    request.body = "";
    request.count = 0;
    request.type = "";

    if (!location)
        return request;

    /* location = "..." puts a string where the object was */
    if (location->value.type == JS_STRING)
    {

        request.url = getstring(js, location->value.number);

        return request;

    }

    if (location->value.type != JS_OBJECT)
        return request;

    href = getproperty(js, &location->value, internstring(js, "href"));

    if (!(href.type == JS_STRING && (href.number != js->locationhref || js->reload || (js->posturl && (unsigned int)href.number == js->posturl))))
        return request;

    request.url = getstring(js, href.number);

    /* a form that posted opens with its fields as the body, unless a script went somewhere else after */
    if (js->posturl && (unsigned int)href.number == js->posturl)
    {

        request.method = "POST";
        request.body = getstring(js, js->postbody);
        request.count = cstring_length(request.body);
        request.type = "application/x-www-form-urlencoded";

    }

    return request;

}

void js_setcookie(struct js_engine *js, char *cookie)
{

    struct js_value text = value(JS_STRING, addstring(js, cookie, cstring_length(cookie)));

    putproperty(js, js->documentobject, internstring(js, "cookie"), &text);

}

void js_setnavigator(struct js_engine *js, char *agent, unsigned int cookies)
{

    struct js_property *navigator = findproperty(js, js->global, internstring(js, "navigator"));
    struct js_value text = value(JS_STRING, addstring(js, agent, cstring_length(agent)));
    struct js_value enabled = value(JS_BOOLEAN, cookies);

    /* consent banners give up when cookies are off, as they do in other browsers */
    putproperty(js, navigator->value.number, internstring(js, "userAgent"), &text);
    putproperty(js, navigator->value.number, internstring(js, "cookieEnabled"), &enabled);

}

char *js_getcookie(struct js_engine *js)
{

    return (js->cookielines) ? getstring(js, js->cookielines) : 0;

}
