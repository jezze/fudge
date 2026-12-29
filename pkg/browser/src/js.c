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
#define NODE_WITH                       48
#define NODE_HOLE                       49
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
#define OP_CONCAT                       36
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
#define KIND_COMPUTED                   23
#define KIND_PROXY                      24
#define KIND_WITH                       25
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
#define NATIVE_SCROLLTO                 403
#define NATIVE_SCROLLBY                 404
#define NATIVE_GENERATORTHROW           405
#define NATIVE_DOMEXCEPTION             406
#define NATIVE_EVALERROR                407
#define NATIVE_URIERROR                 408
#define NATIVE_CSSSUPPORTS              409
#define NATIVE_CSSESCAPE                410
#define NATIVE_MATHEXTRA                411
#define NATIVE_ISEXTENSIBLE             422
#define NATIVE_OBJECTIS                 423
#define NATIVE_OWNDESCRIPTORS           424
#define NATIVE_WITHRESOLVERS            425
#define NATIVE_PROXY                    426
#define NATIVE_REFLECTGET               427
#define NATIVE_REFLECTSET               428
#define NATIVE_REFLECTHAS               429
#define NATIVE_REFLECTDELETE            430
#define NATIVE_REFLECTOWNKEYS           431
#define NATIVE_REFLECTAPPLY             432
#define NATIVE_REFLECTCONSTRUCT         433
#define NATIVE_STRINGRAW                435
#define NATIVE_REVOCABLE                436
#define NATIVE_CAPTURESTACK             437
#define NATIVE_BIGINT                   438
#define NATIVE_XPATHEVALUATOR           439
#define NATIVE_XPATHEVALUATE            440
#define NATIVE_NEWWEAKMAP               441
#define NATIVE_NEWWEAKSET               442
#define NATIVE_TYPEDSET                 443
#define NATIVE_SUBARRAY                 444
#define NATIVE_ARRAYBUFFER              445
#define NATIVE_ISVIEW                   446
#define NATIVE_BIGINTN                  447
#define NATIVE_TYPED                    448
#define NATIVE_BIGINTSIGNED             457
#define NATIVE_ANIMATIONFRAME           458
#define NATIVE_CREATEWALKER             459
#define NATIVE_CREATEITERATOR           460
#define NATIVE_WALKERNEXT               461
#define NATIVE_COMPAREPOSITION          462
#define NATIVE_CREATEHTMLDOCUMENT       463
#define NATIVE_XHRALLHEADERS            464
#define NATIVE_EVAL                     465
#define NATIVE_CREATECOMMENT            466
#define NATIVE_SYMBOLFOR                467
#define NATIVE_SYMBOLKEYFOR             468
#define NATIVE_INTERSECTIONOBSERVER     469
#define NATIVE_RESIZEOBSERVER           470
#define NATIVE_OBSERVETARGET            471
#define NATIVE_OBSERVERSTOP             472
#define NATIVE_OBSERVERFIRE             473
#define NATIVE_ASYNCDRAIN               474
#define NATIVE_MESSAGECHANNEL           475
#define NATIVE_PORTPOST                 476
#define NATIVE_PORTRUN                  477
#define NATIVE_MUTATIONOBSERVE          478
#define NATIVE_MUTATIONSTOP             479
#define NATIVE_MUTATIONTAKE             480
#define NATIVE_MUTATIONDELIVER          481
#define NATIVE_ISEQUALNODE              482
#define NATIVE_ISSAMENODE               483
#define NATIVE_SPLITTEXT                484
#define NATIVE_APPENDDATA               485
#define NATIVE_INSERTDATA               486
#define NATIVE_DELETEDATA               487
#define NATIVE_REPLACEDATA              488
#define NATIVE_SUBSTRINGDATA            489
#define NATIVE_ATTRIBUTENAMES           490
#define NATIVE_NORMALIZE                491
#define NATIVE_CLASSITEM                492
#define NATIVE_CLASSREPLACE             493
#define NATIVE_CLASSFOREACH             494
#define NATIVE_RECTJSON                 495
#define NATIVE_STYLEPRIORITY            496
#define NATIVE_STORAGEKEY               497
#define NATIVE_STORAGECLEAR             498
#define NATIVE_SETATTRIBUTENS           499
#define NATIVE_GETATTRIBUTENS           500
#define NATIVE_REMOVEATTRIBUTENS        501
#define NATIVE_HASATTRIBUTENS           502
#define NATIVE_SETINTERVAL              503
#define NATIVE_URLSETHREF               504
#define NATIVE_URLSEARCH                505
#define NATIVE_URLSETSEARCH             506
#define NATIVE_URLCANPARSE              507
#define NATIVE_URLPARSE                 508
#define NATIVE_PARAMSSORT               509
#define NATIVE_PARAMSSIZE               510
#define NATIVE_HISTORYPUSH              511
#define NATIVE_GETNAMEDITEM             512
#define NATIVE_DOMGETTER                513
#define NATIVE_GETATTRIBUTENODE         514
#define NATIVE_REMOVEATTRIBUTENODE      515
#define NATIVE_SETATTRIBUTENODE         516
#define NATIVE_ASYNCFUNCTION            517
#define NATIVE_ATTACHSHADOW             518
#define NATIVE_HASATTRIBUTES            519
#define NATIVE_HEADERS                  520
#define NATIVE_HEADERCALL               521
#define NATIVE_RESPONSE                 522
#define NATIVE_REQUEST                  523
#define NATIVE_RESPONSESTATIC           524
#define NATIVE_RESPONSECLONE            525
#define NATIVE_REQUESTCLONE             526
#define NATIVE_TOEXPONENTIAL            527
#define NATIVE_UTTERANCE                528
#define NATIVE_OWNNAMES                 529
#define NATIVE_ISSAFEINTEGER            530
#define NATIVE_WITH                     531
#define NATIVE_TOSPLICED                532
#define NATIVE_COPYWITHIN               533
#define NATIVE_GROUPBY                  534
#define NATIVE_MAPGROUPBY               535
#define NATIVE_SETUNION                 536
#define NATIVE_SETINTERSECTION          537
#define NATIVE_SETDIFFERENCE            538
#define NATIVE_SETSYMMETRIC             539
#define NATIVE_SETSUBSET                540
#define NATIVE_SETSUPERSET              541
#define NATIVE_SETDISJOINT              542
#define NATIVE_AGGREGATEERROR           543
#define NATIVE_WELLFORMED               544
#define NATIVE_WEAKREF                  545
#define NATIVE_DEREF                    546
#define NATIVE_FINALIZATION             547
#define NATIVE_DELETERULE               548
#define NATIVE_SELECTADD                549
#define NATIVE_CHECKVALIDITY            550
#define NATIVE_SETCUSTOMVALIDITY        551
#define NATIVE_SETSELECTION             552
#define NATIVE_INSERTROW                553
#define NATIVE_DELETEROW                554
#define NATIVE_INSERTCELL               555
#define NATIVE_DELETECELL               556
#define NATIVE_OPTION                   557
#define NATIVE_SELECTTEXT               558
#define NATIVE_PROMPT                   559
#define NATIVE_YES                      560
#define NATIVE_RESOLVED                 561
#define NATIVE_DIALOGSHOW               562
#define NATIVE_DIALOGCLOSE              563
#define NATIVE_GETSELECTION             564
#define NATIVE_CREATERANGE              565
#define NATIVE_RANGESELECT              566
#define NATIVE_RANGETEXT                567
#define NATIVE_RANGEFRAGMENT            568
#define NATIVE_RANGERECT                569
#define NATIVE_FOCUS                    570
#define NATIVE_BLUR                     571
#define NATIVE_FORMATPARTS              572
#define NATIVE_LISTFORMAT               573
#define NATIVE_FORMATLIST               574
#define NATIVE_SEGMENTER                575
#define NATIVE_SEGMENT                  576
#define NATIVE_DISPLAYNAMES             577
#define NATIVE_CANONICALLOCALES         578
#define NATIVE_DATAVIEW                 579
#define NATIVE_BLOB                     596
#define NATIVE_FILE                     597
#define NATIVE_BLOBTEXT                 598
#define NATIVE_BLOBBUFFER               599
#define NATIVE_BLOBSLICE                600
#define NATIVE_CREATEOBJECTURL          601
#define NATIVE_REVOKEOBJECTURL          602
#define NATIVE_FILEREADER               603
#define NATIVE_READAS                   604
#define NATIVE_READASURL                605
#define NATIVE_READASBUFFER             606
#define NATIVE_READERDELIVER            607
#define NATIVE_SYMBOLTOSTRING           608
#define NATIVE_SEAL                     609
#define NATIVE_PREVENTEXTENSIONS        610
#define NATIVE_ISSEALED                 611
#define NATIVE_FROMCODEPOINT            612
#define NATIVE_DATAGETINT8              580
#define NATIVE_DATAGETUINT8             581
#define NATIVE_DATAGETINT16             582
#define NATIVE_DATAGETUINT16            583
#define NATIVE_DATAGETINT32             584
#define NATIVE_DATAGETUINT32            585
#define NATIVE_DATAGETFLOAT32           586
#define NATIVE_DATAGETFLOAT64           587
#define NATIVE_DATASETINT8              588
#define NATIVE_DATASETUINT8             589
#define NATIVE_DATASETINT16             590
#define NATIVE_DATASETUINT16            591
#define NATIVE_DATASETINT32             592
#define NATIVE_DATASETUINT32            593
#define NATIVE_DATASETFLOAT32           594
#define NATIVE_DATASETFLOAT64           595
#define LISTEN_CAPTURE                  1
#define LISTEN_ONCE                     2
#define PHASE_CAPTURE                   1
#define PHASE_TARGET                    2
#define PHASE_BUBBLE                    3
#define BUBBLEDEPTH                     256
#define OBSERVE_CHILDLIST               1
#define OBSERVE_ATTRIBUTES              2
#define OBSERVE_CHARACTERDATA           4
#define OBSERVE_SUBTREE                 8
#define OBSERVE_ATTRIBUTEOLD            16
#define OBSERVE_CHARACTEROLD            32
#define NATIVE_REFLECTTRUE              434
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
#define MATH_ACOSH                      24
#define MATH_ASINH                      25
#define MATH_ATANH                      26
#define MATH_COSH                       27
#define MATH_SINH                       28
#define MATH_TANH                       29
#define MATH_EXPM1                      30
#define MATH_LOG1P                      31
#define MATH_FROUND                     32
#define MATH_IMUL                       33
#define MATH_CLZ32                      34
#define MATHEXTRAS                      11
#define NUMBERCONSTANTS                 8
#define ERRORS                          9
#define ELEMENTTYPES                    58
#define NATIVE_FILL                     99
#define SELECTORSIZE                    128
#define STYLESIZE                       512
#define TEXTSIZE                        1024
#define VOIDS                           13
#define STRINGMETHODS                   37
#define ARRAYMETHODS                    38
#define LOCATIONFIELDS                  8
#define NAVIGATORFIELDS                 4
#define NODETYPES                       5
#define TIMERCHAIN                      32
#define INTERVALSPAN                    1000
#define CHAINDELAY                      2000
#define JOBCHAIN                        16384
#define AWAITROUNDS                     256
#define COLLECTIONMETHODS               18
#define SYMBOLS                         13
#define FUNCTION_INFERRED               128
#define BUILTINS                        10
#define NODEINTERFACES                  7
#define PSEUDOCLASSES                   70
#define PSEUDOELEMENTS                  14
#define PROTOTYPED                      21
#define EVENTNAMES                      16
#define DOMACCESSORS                    27
#define REFLECTIONS                     97
#define REFLECT_STRING                  0
#define REFLECT_BOOLEAN                 1
#define REFLECT_NUMBER                  2
#define REFLECT_NULLABLE                3
#define JSONDEPTH                       1000
#define KEYS_VALUES                     1
#define KEYS_ALL                        2
#define CHAINDEPTH                      32
#define COMPACTUNITS                    4
#define VIEWDEFAULT                     1024
#define KEYFIELDS                       3
#define SELECTIONMETHODS                9
#define RAWTEXTS                        7
#define LOCALESTYLES                    4
#define DATELANGS                       6
#define DATEMONTHS                      12
#define DATEWEEKDAYS                    7
#define DATEPARTS                       24
#define DATEFIELDS                      3
#define DATE_US                         0
#define DATE_GB                         1
#define DATE_DE                         2
#define DATE_SV                         3
#define DATE_FR                         4
#define DATE_ES                         5
#define UNITNAMES                       22
#define TYPEDBYTES                      8
#define DATAVIEWTYPES                   8
#define RANGEMETHODS                    11
#define RULESALL                        0xFFFFFFFE
#define RULESCOUNT                      0xFFFFFFFF
#define VALIDITY_VALID                  0
#define VALIDITY_MISSING                1
#define VALIDITY_TYPE                   2
#define VALIDITY_PATTERN                3
#define VALIDITY_UNDERFLOW              4
#define VALIDITY_OVERFLOW               5
#define VALIDITY_CUSTOM                 6
#define VALIDITYFLAGS                   7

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

struct reflection
{

    char *property;
    char *attribute;
    unsigned int kind;
    int fallback;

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

struct mutation
{

    unsigned int type;
    unsigned int target;
    char *attribute;
    struct js_value old;
    struct js_value added;
    struct js_value removed;
    unsigned int previous;
    unsigned int next;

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
    unsigned int *path;
    struct js_value *replacer;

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
    {"match", NATIVE_MATCH}, {"search", NATIVE_SEARCH}, {"replaceAll", NATIVE_REPLACEALL}, {"trimStart", NATIVE_TRIMSTART}, {"trimEnd", NATIVE_TRIMEND}, {"trimLeft", NATIVE_TRIMSTART}, {"trimRight", NATIVE_TRIMEND}, {"toLocaleLowerCase", NATIVE_TOLOWERCASE}, {"toLocaleUpperCase", NATIVE_TOUPPERCASE},
    {"isWellFormed", NATIVE_WELLFORMED}, {"toWellFormed", NATIVE_SELF}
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
    {"toSorted", NATIVE_TOSORTED}, {"toReversed", NATIVE_TOREVERSED}, {"with", NATIVE_WITH}, {"toSpliced", NATIVE_TOSPLICED}, {"copyWithin", NATIVE_COPYWITHIN}
};
static char *validityflags[VALIDITYFLAGS] = {"valid", "valueMissing", "typeMismatch", "patternMismatch", "rangeUnderflow", "rangeOverflow", "customError"};
static char *validitymessages[VALIDITYFLAGS] = {"", "Please fill out this field.", "Please enter a valid value.", "Please match the requested format.", "Value is too low.", "Value is too high.", ""};
static char *keyfields[KEYFIELDS] = {"keyCode", "which", "charCode"};
static char *localegroups[LOCALESTYLES] = {",", ".", "\xe2\x80\xaf", "\xc2\xa0"};
static char *localepoints[LOCALESTYLES] = {".", ",", ",", ","};
static char *monthlong[DATELANGS][DATEMONTHS] = {
    {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"},
    {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"},
    {"Januar", "Februar", "M\xc3\xa4rz", "April", "Mai", "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"},
    {"januari", "februari", "mars", "april", "maj", "juni", "juli", "augusti", "september", "oktober", "november", "december"},
    {"janvier", "f\xc3\xa9vrier", "mars", "avril", "mai", "juin", "juillet", "ao\xc3\xbbt", "septembre", "octobre", "novembre", "d\xc3\xa9" "cembre"},
    {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"}
};
static char *monthshort[DATELANGS][DATEMONTHS] = {
    {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"},
    {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"},
    {"Jan.", "Feb.", "M\xc3\xa4rz", "Apr.", "Mai", "Juni", "Juli", "Aug.", "Sept.", "Okt.", "Nov.", "Dez."},
    {"jan.", "feb.", "mars", "apr.", "maj", "juni", "juli", "aug.", "sep.", "okt.", "nov.", "dec."},
    {"janv.", "f\xc3\xa9vr.", "mars", "avr.", "mai", "juin", "juil.", "ao\xc3\xbbt", "sept.", "oct.", "nov.", "d\xc3\xa9" "c."},
    {"ene", "feb", "mar", "abr", "may", "jun", "jul", "ago", "sept", "oct", "nov", "dic"}
};
static char *daylong[DATELANGS][DATEWEEKDAYS] = {
    {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
    {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
    {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"},
    {"s\xc3\xb6ndag", "m\xc3\xa5ndag", "tisdag", "onsdag", "torsdag", "fredag", "l\xc3\xb6rdag"},
    {"dimanche", "lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi"},
    {"domingo", "lunes", "martes", "mi\xc3\xa9rcoles", "jueves", "viernes", "s\xc3\xa1" "bado"}
};
static char *dayshort[DATELANGS][DATEWEEKDAYS] = {
    {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
    {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
    {"So.", "Mo.", "Di.", "Mi.", "Do.", "Fr.", "Sa."},
    {"s\xc3\xb6n", "m\xc3\xa5n", "tis", "ons", "tors", "fre", "l\xc3\xb6r"},
    {"dim.", "lun.", "mar.", "mer.", "jeu.", "ven.", "sam."},
    {"dom", "lun", "mar", "mi\xc3\xa9", "jue", "vie", "s\xc3\xa1" "b"}
};

static char *unitnames[UNITNAMES][2] = {
    {"kilometer-per-hour", "km/h"}, {"mile-per-hour", "mph"}, {"meter-per-second", "m/s"}, {"kilometer", "km"}, {"meter", "m"}, {"centimeter", "cm"}, {"millimeter", "mm"}, {"mile", "mi"},
    {"foot", "ft"}, {"inch", "in"}, {"kilogram", "kg"}, {"gram", "g"}, {"pound", "lb"}, {"liter", "L"}, {"percent", "%"}, {"celsius", "\xc2\xb0" "C"},
    {"fahrenheit", "\xc2\xb0" "F"}, {"kilobyte", "kB"}, {"megabyte", "MB"}, {"gigabyte", "GB"}, {"second", "sec"}, {"minute", "min"}
};
static char *listand[DATELANGS] = {"and ", "and ", "und ", "och ", "et ", "y "};
static char *listor[DATELANGS] = {"or ", "or ", "oder ", "eller ", "ou ", "o "};
static char *rawtexts[RAWTEXTS] = {"script", "style", "noscript", "xmp", "noembed", "noframes", "plaintext"};
static char *selectionmethods[SELECTIONMETHODS] = {"removeAllRanges", "addRange", "removeRange", "collapse", "collapseToStart", "collapseToEnd", "selectAllChildren", "extend", "setBaseAndExtent"};
static char *rangemethods[RANGEMETHODS] = {"setStart", "setEnd", "setStartBefore", "setStartAfter", "setEndBefore", "setEndAfter", "collapse", "detach", "deleteContents", "insertNode", "surroundContents"};
static char *locationfields[LOCATIONFIELDS] = {"href", "hash", "search", "pathname", "host", "hostname", "origin", "protocol"};
static char *mathfunctions[MATHFUNCTIONS] = {
    "floor", "ceil", "round", "trunc", "sign", "abs", "sqrt", "cbrt", "exp", "log", "log2", "log10",
    "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "pow", "hypot", "random", "max", "min"
};
static char *mathextras[MATHEXTRAS] = {"acosh", "asinh", "atanh", "cosh", "sinh", "tanh", "expm1", "log1p", "fround", "imul", "clz32"};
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
static char *elementtypes[ELEMENTTYPES][2] = {{"HTMLAnchorElement", "a"}, {"HTMLAudioElement", "audio"}, {"HTMLButtonElement", "button"}, {"HTMLCanvasElement", "canvas"}, {"HTMLDivElement", "div"}, {"HTMLFormElement", "form"}, {"HTMLIFrameElement", "iframe"}, {"HTMLImageElement", "img"}, {"HTMLInputElement", "input"}, {"HTMLLinkElement", "link"}, {"HTMLScriptElement", "script"}, {"HTMLSelectElement", "select"}, {"HTMLSpanElement", "span"}, {"HTMLTemplateElement", "template"}, {"HTMLTextAreaElement", "textarea"}, {"HTMLVideoElement", "video"}, {"SVGElement", "@svg"}, {"SVGSVGElement", "svg"}, {"HTMLStyleElement", "style"}, {"HTMLMetaElement", "meta"}, {"HTMLParagraphElement", "p"}, {"HTMLUListElement", "ul"}, {"HTMLOListElement", "ol"}, {"HTMLLIElement", "li"}, {"HTMLTableElement", "table"}, {"HTMLLabelElement", "label"}, {"HTMLOptionElement", "option"}, {"HTMLBodyElement", "body"}, {"HTMLHtmlElement", "html"}, {"HTMLHeadElement", "head"}, {"HTMLDialogElement", "dialog"}, {"HTMLDetailsElement", "details"}, {"HTMLSlotElement", "slot"}, {"HTMLPreElement", "pre"}, {"HTMLTableRowElement", "tr"}, {"HTMLTableCellElement", "td"}, {"HTMLTableSectionElement", "tbody"}, {"HTMLSourceElement", "source"}, {"HTMLPictureElement", "picture"}, {"HTMLFieldSetElement", "fieldset"}, {"HTMLLegendElement", "legend"}, {"HTMLHRElement", "hr"}, {"HTMLBRElement", "br"}, {"HTMLProgressElement", "progress"}, {"HTMLObjectElement", "object"}, {"HTMLEmbedElement", "embed"}, {"HTMLAreaElement", "area"}, {"HTMLTitleElement", "title"}, {"HTMLBaseElement", "base"}, {"HTMLOptGroupElement", "optgroup"}, {"HTMLOutputElement", "output"}, {"HTMLMeterElement", "meter"}, {"HTMLTimeElement", "time"}, {"HTMLQuoteElement", "blockquote"}, {"HTMLDListElement", "dl"}, {"HTMLNavElement", "nav"}, {"HTMLMediaElement", "video"}, {"HTMLTrackElement", "track"}};
static struct method errornames[ERRORS] = {{"Error", NATIVE_ERROR}, {"TypeError", NATIVE_TYPEERROR}, {"RangeError", NATIVE_RANGEERROR}, {"ReferenceError", NATIVE_REFERENCEERROR}, {"SyntaxError", NATIVE_SYNTAXERROR}, {"EvalError", NATIVE_EVALERROR}, {"URIError", NATIVE_URIERROR}, {"DOMException", NATIVE_DOMEXCEPTION}, {"AggregateError", NATIVE_AGGREGATEERROR}};
static char *pseudoclasses[PSEUDOCLASSES] = {
    "active", "any-link", "autofill", "blank", "checked", "current", "default", "defined", "dir", "disabled", "empty", "enabled",
    "first-child", "first-of-type", "focus", "focus-visible", "focus-within", "fullscreen", "future", "has", "host", "host-context",
    "hover", "in-range", "indeterminate", "invalid", "is", "lang", "last-child", "last-of-type", "link", "local-link", "modal", "muted",
    "not", "nth-child", "nth-last-child", "nth-last-of-type", "nth-of-type", "only-child", "only-of-type", "open", "optional", "out-of-range",
    "past", "paused", "picture-in-picture", "placeholder-shown", "playing", "popover-open", "read-only", "read-write", "required", "root",
    "scope", "seeking", "state", "target", "target-within", "user-invalid", "user-valid", "valid", "visited", "volume-locked", "where", "closed",
    "before", "after", "first-line", "first-letter"
};
static char *pseudoelements[PSEUDOELEMENTS] = {"after", "backdrop", "before", "cue", "file-selector-button", "first-letter", "first-line", "grammar-error", "marker", "part", "placeholder", "selection", "slotted", "spelling-error"};
static struct reflection reflections[REFLECTIONS] = {
    {"dir", "dir", REFLECT_STRING, 0}, {"lang", "lang", REFLECT_STRING, 0}, {"rel", "rel", REFLECT_STRING, 0}, {"target", "target", REFLECT_STRING, 0},
    {"placeholder", "placeholder", REFLECT_STRING, 0}, {"htmlFor", "for", REFLECT_STRING, 0}, {"action", "action", REFLECT_STRING, 0}, {"content", "content", REFLECT_STRING, 0},
    {"charset", "charset", REFLECT_STRING, 0}, {"media", "media", REFLECT_STRING, 0}, {"accept", "accept", REFLECT_STRING, 0}, {"autocomplete", "autocomplete", REFLECT_STRING, 0},
    {"download", "download", REFLECT_STRING, 0}, {"srcset", "srcset", REFLECT_STRING, 0}, {"sizes", "sizes", REFLECT_STRING, 0}, {"loading", "loading", REFLECT_STRING, 0},
    {"decoding", "decoding", REFLECT_STRING, 0}, {"enctype", "enctype", REFLECT_STRING, 0}, {"pattern", "pattern", REFLECT_STRING, 0},
    {"integrity", "integrity", REFLECT_STRING, 0}, {"slot", "slot", REFLECT_STRING, 0}, {"inputMode", "inputmode", REFLECT_STRING, 0},
    {"enterKeyHint", "enterkeyhint", REFLECT_STRING, 0}, {"poster", "poster", REFLECT_STRING, 0}, {"preload", "preload", REFLECT_STRING, 0}, {"wrap", "wrap", REFLECT_STRING, 0},
    {"accessKey", "accesskey", REFLECT_STRING, 0}, {"referrerPolicy", "referrerpolicy", REFLECT_STRING, 0}, {"min", "min", REFLECT_STRING, 0}, {"max", "max", REFLECT_STRING, 0},
    {"step", "step", REFLECT_STRING, 0}, {"scope", "scope", REFLECT_STRING, 0}, {"dateTime", "datetime", REFLECT_STRING, 0}, {"cite", "cite", REFLECT_STRING, 0},
    {"hreflang", "hreflang", REFLECT_STRING, 0}, {"formAction", "formaction", REFLECT_STRING, 0}, {"defaultValue", "value", REFLECT_STRING, 0},
    {"crossOrigin", "crossorigin", REFLECT_NULLABLE, 0}, {"role", "role", REFLECT_NULLABLE, 0}, {"ariaLabel", "aria-label", REFLECT_NULLABLE, 0},
    {"ariaHidden", "aria-hidden", REFLECT_NULLABLE, 0}, {"ariaExpanded", "aria-expanded", REFLECT_NULLABLE, 0}, {"ariaCurrent", "aria-current", REFLECT_NULLABLE, 0},
    {"ariaControls", "aria-controls", REFLECT_NULLABLE, 0}, {"ariaSelected", "aria-selected", REFLECT_NULLABLE, 0}, {"ariaChecked", "aria-checked", REFLECT_NULLABLE, 0},
    {"ariaDisabled", "aria-disabled", REFLECT_NULLABLE, 0}, {"ariaPressed", "aria-pressed", REFLECT_NULLABLE, 0}, {"ariaLive", "aria-live", REFLECT_NULLABLE, 0},
    {"ariaModal", "aria-modal", REFLECT_NULLABLE, 0}, {"ariaHasPopup", "aria-haspopup", REFLECT_NULLABLE, 0}, {"ariaValueNow", "aria-valuenow", REFLECT_NULLABLE, 0},
    {"ariaValueMin", "aria-valuemin", REFLECT_NULLABLE, 0}, {"ariaValueMax", "aria-valuemax", REFLECT_NULLABLE, 0}, {"ariaValueText", "aria-valuetext", REFLECT_NULLABLE, 0},
    {"ariaBusy", "aria-busy", REFLECT_NULLABLE, 0}, {"ariaLevel", "aria-level", REFLECT_NULLABLE, 0}, {"ariaInvalid", "aria-invalid", REFLECT_NULLABLE, 0},
    {"ariaRequired", "aria-required", REFLECT_NULLABLE, 0}, {"ariaSort", "aria-sort", REFLECT_NULLABLE, 0}, {"ariaOrientation", "aria-orientation", REFLECT_NULLABLE, 0},
    {"ariaRoleDescription", "aria-roledescription", REFLECT_NULLABLE, 0}, {"ariaAtomic", "aria-atomic", REFLECT_NULLABLE, 0}, {"hidden", "hidden", REFLECT_BOOLEAN, 0},
    {"disabled", "disabled", REFLECT_BOOLEAN, 0}, {"checked", "checked", REFLECT_BOOLEAN, 0}, {"defaultChecked", "checked", REFLECT_BOOLEAN, 0},
    {"required", "required", REFLECT_BOOLEAN, 0}, {"readOnly", "readonly", REFLECT_BOOLEAN, 0}, {"multiple", "multiple", REFLECT_BOOLEAN, 0},
    {"selected", "selected", REFLECT_BOOLEAN, 0}, {"defaultSelected", "selected", REFLECT_BOOLEAN, 0}, {"autofocus", "autofocus", REFLECT_BOOLEAN, 0},
    {"defer", "defer", REFLECT_BOOLEAN, 0}, {"noValidate", "novalidate", REFLECT_BOOLEAN, 0}, {"open", "open", REFLECT_BOOLEAN, 0}, {"controls", "controls", REFLECT_BOOLEAN, 0},
    {"autoplay", "autoplay", REFLECT_BOOLEAN, 0}, {"loop", "loop", REFLECT_BOOLEAN, 0}, {"muted", "muted", REFLECT_BOOLEAN, 0}, {"playsInline", "playsinline", REFLECT_BOOLEAN, 0},
    {"default", "default", REFLECT_BOOLEAN, 0}, {"reversed", "reversed", REFLECT_BOOLEAN, 0}, {"inert", "inert", REFLECT_BOOLEAN, 0},
    {"allowFullscreen", "allowfullscreen", REFLECT_BOOLEAN, 0}, {"formNoValidate", "formnovalidate", REFLECT_BOOLEAN, 0}, {"noModule", "nomodule", REFLECT_BOOLEAN, 0},
    {"isMap", "ismap", REFLECT_BOOLEAN, 0}, {"tabIndex", "tabindex", REFLECT_NUMBER, -1}, {"maxLength", "maxlength", REFLECT_NUMBER, -1},
    {"minLength", "minlength", REFLECT_NUMBER, -1}, {"colSpan", "colspan", REFLECT_NUMBER, 1}, {"rowSpan", "rowspan", REFLECT_NUMBER, 1}, {"rows", "rows", REFLECT_NUMBER, 2},
    {"cols", "cols", REFLECT_NUMBER, 20}, {"start", "start", REFLECT_NUMBER, 1}, {"span", "span", REFLECT_NUMBER, 1}
};
static char *domaccessors[DOMACCESSORS] = {"parentNode", "parentElement", "nextSibling", "previousSibling", "firstChild", "lastChild", "childNodes", "children", "nodeName", "nodeType", "nodeValue", "textContent", "innerHTML", "outerHTML", "ownerDocument", "attributes", "namespaceURI", "localName", "tagName", "isConnected", "firstElementChild", "lastElementChild", "nextElementSibling", "previousElementSibling", "classList", "style", "shadowRoot"};
static char *eventnames[EVENTNAMES] = {"WheelEvent", "TouchEvent", "AnimationEvent", "TransitionEvent", "ErrorEvent", "MessageEvent", "StorageEvent", "PopStateEvent", "HashChangeEvent", "ProgressEvent", "PageTransitionEvent", "ClipboardEvent", "DragEvent", "CompositionEvent", "BeforeUnloadEvent", "PromiseRejectionEvent"};
static char *nodeinterfaces[NODEINTERFACES][2] = {{"Node", "@node"}, {"DocumentFragment", "@fragment"}, {"ShadowRoot", "@shadow"}, {"EventTarget", "@node"}, {"CharacterData", "@data"}, {"Text", "@text"}, {"Comment", "@comment"}};
static char *nodetypes[NODETYPES][2] = {{"ELEMENT_NODE", "1"}, {"TEXT_NODE", "3"}, {"COMMENT_NODE", "8"}, {"DOCUMENT_NODE", "9"}, {"DOCUMENT_FRAGMENT_NODE", "11"}};
static char *navigatorfields[NAVIGATORFIELDS][2] = {{"appVersion", "5.0 (fudge)"}, {"platform", "fudge"}, {"vendor", ""}, {"language", "en-US"}};
static struct method collectionmethods[COLLECTIONMETHODS] = {
    {"set", NATIVE_COLLECTIONSET}, {"add", NATIVE_COLLECTIONSET}, {"get", NATIVE_COLLECTIONGET}, {"has", NATIVE_COLLECTIONHAS},
    {"delete", NATIVE_COLLECTIONDELETE}, {"clear", NATIVE_COLLECTIONCLEAR}, {"forEach", NATIVE_COLLECTIONFOREACH}, {"keys", NATIVE_COLLECTIONKEYS},
    {"values", NATIVE_COLLECTIONVALUES}, {"entries", NATIVE_COLLECTIONENTRIES}, {"toString", NATIVE_TOSTRING},
    {"union", NATIVE_SETUNION}, {"intersection", NATIVE_SETINTERSECTION}, {"difference", NATIVE_SETDIFFERENCE}, {"symmetricDifference", NATIVE_SETSYMMETRIC},
    {"isSubsetOf", NATIVE_SETSUBSET}, {"isSupersetOf", NATIVE_SETSUPERSET}, {"isDisjointFrom", NATIVE_SETDISJOINT}
};
static char *symbols[SYMBOLS] = {"iterator", "toStringTag", "asyncIterator", "hasInstance", "toPrimitive", "species", "isConcatSpreadable", "unscopables", "match", "matchAll", "replace", "search", "split"};
static char *typednames[JS_TYPEDS] = {"Int8Array", "Uint8Array", "Uint8ClampedArray", "Int16Array", "Uint16Array", "Int32Array", "Uint32Array", "Float32Array", "Float64Array"};
static unsigned int typedsizes[JS_TYPEDS] = {1, 1, 1, 2, 2, 4, 4, 4, 8};
static unsigned int dataviewtypes[DATAVIEWTYPES] = {1, 2, 4, 5, 6, 7, 8, 9};
static char *dataviewnames[DATAVIEWTYPES] = {"Int8", "Uint8", "Int16", "Uint16", "Int32", "Uint32", "Float32", "Float64"};
static unsigned int builtins[BUILTINS] = {NATIVE_ARRAY, NATIVE_STRING, NATIVE_NUMBER, NATIVE_BOOLEAN, NATIVE_REGEXP, NATIVE_PROMISE, NATIVE_NEWMAP, NATIVE_NEWSET, NATIVE_SYMBOL, NATIVE_DATE};
static unsigned int prototyped[PROTOTYPED] = {NATIVE_DOMPARSER, NATIVE_NEWWEAKMAP, NATIVE_NEWWEAKSET, NATIVE_XPATHEVALUATOR, NATIVE_OBSERVER, NATIVE_INTERSECTIONOBSERVER, NATIVE_RESIZEOBSERVER, NATIVE_MESSAGECHANNEL, NATIVE_ABORTCONTROLLER, NATIVE_XHR, NATIVE_BIGINT, NATIVE_HEADERS, NATIVE_RESPONSE, NATIVE_REQUEST, NATIVE_UTTERANCE, NATIVE_WEAKREF, NATIVE_FINALIZATION, NATIVE_DATAVIEW, NATIVE_BLOB, NATIVE_FILE, NATIVE_FILEREADER};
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
static struct js_value construct(struct js_engine *js, struct call *call);
static void setproperty(struct js_engine *js, struct js_value *target, unsigned int name, struct js_value *newvalue);
static struct js_value keysof(struct js_engine *js, unsigned int object, unsigned int values);
static struct js_value itemat(struct js_engine *js, struct js_value *array, unsigned int index);
static unsigned int lengthof(struct js_engine *js, struct js_value *array);
static unsigned int hasproperty(struct js_engine *js, struct js_value *target, unsigned int name);
static unsigned int typedof(struct js_engine *js, unsigned int object);
static unsigned int cssrules(struct js_engine *js, unsigned int element);
static unsigned int absoluteurl(struct js_engine *js, unsigned int text);
static unsigned int compilefunction(struct js_engine *js, struct call *call, char *prefix);
static void queuejob(struct js_engine *js, unsigned int kind, unsigned int reaction, unsigned int source, struct js_value *item);
static unsigned int callhandler(struct js_engine *js, struct js_value *function, struct js_value *current, struct js_value *event);
static struct js_value newarray(struct js_engine *js);
static int comparestrings(char *a, char *b);
static int indexof(char *name);
static void addparam(struct js_engine *js, struct js_value *entries, unsigned int key, unsigned int text);
static unsigned int isconnected(struct js_engine *js, unsigned int node);
static struct js_property *findchained(struct js_engine *js, unsigned int start, unsigned int name);
static struct js_value callparams(struct js_engine *js, unsigned int native, struct call *call);
static unsigned int hasscheme(char *text);
static unsigned int unitsize(char c);
static unsigned int unitcount(char *text, unsigned int bytes);
static unsigned int unitbyte(char *text, unsigned int length, unsigned int units);
static unsigned int unitslice(struct js_engine *js, unsigned int string, unsigned int start, unsigned int end);
static struct js_value paramsof(struct js_engine *js, struct js_value *params);
static void pusharray(struct js_engine *js, struct js_value *array, struct js_value *item);
static unsigned int parsesource(struct js_engine *js, unsigned int text, unsigned int expression);
static void addconstant(struct js_engine *js, char *owner, char *name, double number);
static double typedcoerce(unsigned int type, double number);
static unsigned int typedbuffer(struct js_engine *js, struct js_value *view);
static unsigned int functiontext(struct js_engine *js, struct js_value *function);
static char *regexflags(struct js_engine *js, struct js_value *regex);
static unsigned int prototypeof(struct js_engine *js, struct js_value *target);
static unsigned int functionscope(struct js_engine *js, unsigned int scope);
static struct js_value promisevalue(struct js_engine *js, unsigned int state, struct js_value *result);
static unsigned int isregex(struct js_engine *js, struct js_value *candidate);
static unsigned int instanceof(struct js_engine *js, struct js_value *object, struct js_value *constructor);
static unsigned int proxylength(struct js_engine *js, struct js_value *proxy);
static void proxypush(struct js_engine *js, struct js_value *proxy, struct js_value *item);
static void initcall(struct call *call, struct js_value *function, struct js_value *self);
static void bindpattern(struct js_engine *js, unsigned int scope, unsigned int declarator, struct js_value *source);
static void runsource(struct js_engine *js, char *source, unsigned int count);
static struct js_value readbinding(struct js_engine *js, struct js_value *value);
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

static unsigned int substringof(struct js_engine *js, unsigned int offset, unsigned int length, unsigned int start, unsigned int count)
{

    if (start + count == length)
        return offset + start;

    return addstring(js, getstring(js, offset) + start, count);

}

static unsigned int intern(struct js_engine *js, char *text, unsigned int length)
{

    unsigned int slot = djb_hash(length, text) & (JS_INTERNS - 1);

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

static struct js_value objectvalue(unsigned int object)
{

    return value((object) ? JS_OBJECT : JS_UNDEFINED, object);

}

static void movevalue(struct js_value *target, struct js_value *source)
{

    target->type = source->type;
    target->number = source->number;
    target->real = source->real;

}

static struct js_value copyvalue(struct js_value *value)
{

    struct js_value result;

    result.type = value->type;
    result.number = value->number;
    result.real = value->real;

    return result;

}

static struct js_value numbervalue(double real)
{

    struct js_value result;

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

    property->value = copyvalue(value);

}

static unsigned int isenumerable(struct js_engine *js, unsigned int property)
{

    return property >= js->builtinproperties && !(js->hidden[property / 8] & (1 << (property % 8)));

}

static void setenumerable(struct js_engine *js, unsigned int property, unsigned int enumerable)
{

    if (enumerable)
        js->hidden[property / 8] &= ~(1 << (property % 8));
    else
        js->hidden[property / 8] |= 1 << (property % 8);

}

static void hideproperty(struct js_engine *js, unsigned int object, unsigned int name)
{

    struct js_property *property = findproperty(js, object, name);

    if (property)
        setenumerable(js, property - js->properties, 0);

}

static struct js_value newerror(struct js_engine *js, unsigned int kind, char *text)
{

    struct js_property *prototype = findproperty(js, js->natives[kind], internstring(js, "prototype"));
    struct js_value error = value(JS_OBJECT, newobject(js, KIND_PLAIN, (prototype) ? (unsigned int)prototype->value.number : 0, 0));
    struct js_value message = stringvalue(js, text);
    struct js_value stack = value(JS_STRING, internstring(js, "Error\n    at <anonymous>"));

    if (error.number)
    {

        putproperty(js, error.number, internstring(js, "message"), &message);
        putproperty(js, error.number, internstring(js, "stack"), &stack);

    }

    return error;

}

static void throwerror(struct js_engine *js, unsigned int kind, char *message)
{

    if (!js->throwing)
    {

        struct js_value error = newerror(js, kind, message);

        js->throwing = 1;
        js->thrown = (error.number) ? copyvalue(&error) : stringvalue(js, message);

    }

}

static unsigned int isproxy(struct js_engine *js, struct js_value *target)
{

    return target->type == JS_OBJECT && js->objects[target->number].kind == KIND_PROXY;

}

static struct js_value proxytarget(struct js_engine *js, struct js_value *proxy)
{

    return value(JS_OBJECT, js->objects[proxy->number].data);

}

static unsigned int unwrapproxy(struct js_engine *js, struct js_value *target)
{

    unsigned int object = target->number;

    while (js->objects[object].kind == KIND_PROXY)
        object = js->objects[object].data;

    return object;

}

static unsigned int isarray(struct js_engine *js, struct js_value *target)
{

    return target->type == JS_OBJECT && js->objects[unwrapproxy(js, target)].kind == KIND_ARRAY;

}

static unsigned int isfunction(struct js_engine *js, struct js_value *value)
{

    unsigned int kind;

    if (value->type != JS_OBJECT)
        return 0;

    kind = js->objects[unwrapproxy(js, value)].kind;

    return kind == KIND_FUNCTION || kind == KIND_NATIVE || kind == KIND_BOUND;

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

static struct js_value getproperty(struct js_engine *js, struct js_value *target, unsigned int name);
static struct js_value callwith(struct js_engine *js, struct js_value *function, struct js_value *self);
static struct js_value callargument(struct js_engine *js, struct js_value *function, struct js_value *self, struct js_value *argument);

static unsigned int primitiveof(struct js_engine *js, struct js_value *object, char *hint, struct js_value *out)
{

    struct js_value method;
    struct js_value result;

    if (object->type != JS_OBJECT || js->objects[object->number].kind != KIND_PLAIN || js->depth >= DEPTHLIMIT)
        return 0;

    method = getproperty(js, object, internstring(js, "@@toPrimitive"));

    if (isfunction(js, &method))
    {

        struct js_value argument = value(JS_STRING, internstring(js, hint));

        result = callargument(js, &method, object, &argument);

    }

    else
    {

        if (findproperty(js, object->number, internstring(js, "@@time")))
            return 0;

        method = getproperty(js, object, internstring(js, "valueOf"));

        if (!isfunction(js, &method) || js->objects[method.number].kind != KIND_FUNCTION)
            return 0;

        result = callwith(js, &method, object);

    }

    if (js->throwing || result.type == JS_OBJECT)
        return 0;

    out->type = result.type;
    out->number = result.number;
    out->real = result.real;

    return 1;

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
        if (findproperty(js, value->number, internstring(js, "@@time")))
            return timeof(js, value);

        {

            struct js_value primitive;

            if (primitiveof(js, value, "number", &primitive))
                return toreal(js, &primitive);

        }

        return stringreal(getstring(js, tostring(js, value)));

    }

    return number_nan();

}

static int relativeindex(struct js_engine *js, struct js_value *argument, int length, int fallback)
{

    double position;

    if (argument->type == JS_UNDEFINED)
        return fallback;

    position = toreal(js, argument);

    if (number_isnan(position))
        return 0;

    if (position < 0)
        position += length;

    return (position < 0) ? 0 : (position > length) ? length : (int)position;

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

        if (js->objects[value->number].kind == KIND_PLAIN)
        {

            struct js_value method = getproperty(js, value, internstring(js, "@@toPrimitive"));
            struct js_value primitive;

            if (isfunction(js, &method) && primitiveof(js, value, "string", &primitive))
                return tostring(js, &primitive);

            method = getproperty(js, value, internstring(js, "toString"));

            if (isfunction(js, &method) && method.number != (int)nativefor(js, NATIVE_TOSTRING) && method.number != (int)nativefor(js, NATIVE_OBJECTTOSTRING))
            {

                struct js_value result = callwith(js, &method, value);

                if (result.type == JS_STRING)
                    return result.number;

            }

        }

        if (isregex(js, value))
            return concat(js, concat(js, concat(js, internstring(js, "/"), js->objects[value->number].data), internstring(js, "/")), internstring(js, regexflags(js, value)));

        return (isfunction(js, value)) ? functiontext(js, value) : internstring(js, "[object Object]");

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

static double currenttime(struct js_engine *js)
{

    return number_floor(js->now + js->ticks);

}

static unsigned int wellknown(char *text)
{

    unsigned int i;

    if (text[0] != '@' || text[1] != '@')
        return 0;

    for (i = 0; i < SYMBOLS; i++)
    {

        if (cstring_match(text + 2, symbols[i]))
            return 1;

    }

    return 0;

}

static unsigned int issymboltext(char *text)
{

    return (cstring_length(text) > 9 && buffer_match(text, "@@symbol(", 9)) || wellknown(text);

}

static unsigned int symboldescription(struct js_engine *js, unsigned int symbol)
{

    char *text = getstring(js, symbol);
    unsigned int end = cstring_length(text);

    if (wellknown(text))
        return concat(js, internstring(js, "Symbol."), internstring(js, text + 2));

    while (end > 9 && text[end - 1] != ')')
        end--;

    return addstring(js, text + 9, (end > 9) ? end - 10 : 0);

}

static unsigned int symboltext(struct js_engine *js, unsigned int symbol)
{

    return concat(js, concat(js, internstring(js, "Symbol("), symboldescription(js, symbol)), internstring(js, ")"));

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

    if (a->type != b->type)
    {

        struct js_value left;
        struct js_value right;

        left = copyvalue(a);
        right = copyvalue(b);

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

            if (length == 2 && source[parser->offset] == '?' && source[parser->offset + 1] == '.' && parser->offset + 2 < parser->count && source[parser->offset + 2] >= '0' && source[parser->offset + 2] <= '9')
                continue;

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

static void infername(struct parser *parser, unsigned int node, unsigned int name)
{

    struct js_node *function = &parser->js->nodes[node];

    if (!node || !name || function->type != NODE_FUNCTION || function->value)
        return;

    function->value = name;
    function->c |= FUNCTION_INFERRED;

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

        parser->js->nodes[node].op = OP_CONCAT;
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

    if (js->nodes[node].value && !js->nodes[js->nodes[node].a].value)
    {

        js->nodes[js->nodes[node].a].value = js->nodes[node].value;
        js->nodes[js->nodes[node].a].c |= FUNCTION_INFERRED;

    }

    return node;

}

static unsigned int parseprimary(struct parser *parser)
{

    struct js_engine *js = parser->js;
    unsigned int node;

    if (parser->noin && (ispunctuator(parser, "(") || ispunctuator(parser, "[") || ispunctuator(parser, "{")))
    {

        parser->noin = 0;
        node = parseprimary(parser);
        parser->noin = 1;

        return node;

    }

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

            if (ispunctuator(parser, ","))
            {

                item = newnode(parser, NODE_HOLE);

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

                infername(parser, js->nodes[property].a, (js->nodes[property].c) ? 0 : js->nodes[property].value);

            }

            else if (ispunctuator(parser, "("))
            {

                js->nodes[property].a = parsebody(parser, newnode(parser, NODE_FUNCTION));

                infername(parser, js->nodes[property].a, (js->nodes[property].c || js->nodes[property].op) ? 0 : js->nodes[property].value);

            }

            else
            {

                unsigned int name = newnode(parser, NODE_NAME);

                if (name)
                    js->nodes[name].value = js->nodes[property].value;

                js->nodes[property].a = name;

                if (accept(parser, "="))
                {

                    unsigned int assign = newnode(parser, NODE_ASSIGN);

                    if (!assign)
                        break;

                    js->nodes[assign].op = OP_ASSIGN;
                    js->nodes[assign].a = name;
                    js->nodes[assign].b = parseassignment(parser);
                    js->nodes[property].a = assign;

                }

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

static unsigned int parseconditional(struct parser *parser)
{

    unsigned int noin = parser->noin;
    unsigned int node;

    parser->noin = 0;
    node = parseassignment(parser);
    parser->noin = noin;

    return node;

}

static unsigned int parseinner(struct parser *parser)
{

    unsigned int noin = parser->noin;
    unsigned int node;

    parser->noin = 0;
    node = parseexpression(parser);
    parser->noin = noin;

    return node;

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

    unsigned int noin = parser->noin;
    unsigned int first = 0;
    unsigned int last = 0;

    parser->noin = 0;

    while (!parser->failed && !ispunctuator(parser, ")"))
    {

        last = appendnode(parser, last, parseitem(parser));
        first = (first) ? first : last;

        if (!accept(parser, ","))
            break;

    }

    expect(parser, ")");

    parser->noin = noin;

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

        if (accept(parser, "."))
        {

            node = newnode(parser, NODE_NAME);

            if (node)
                js->nodes[node].value = internstring(js, "new.target");

            parser->uses |= FUNCTION_NEWTARGET;

            if (parser->token.type != TOKEN_NAME || !cstring_match(getstring(js, parsename(parser)), "target"))
                parser->failed = 1;

        }

        else
        {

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

    }

    else
    {

        node = parseprimary(parser);

    }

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
            js->nodes[next].b = parseinner(parser);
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
        js->nodes[conditional].b = parseconditional(parser);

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

        if (computed && parser->js->nodes[name].type == NODE_DECLARATOR)
            parser->failed = 1;
        else if (computed)
            parser->js->nodes[name].c = computed;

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
        {

            parser->js->nodes[declarator].a = parseassignment(parser);

            infername(parser, parser->js->nodes[declarator].a, (parser->js->nodes[declarator].c) ? 0 : parser->js->nodes[declarator].value);

        }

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

static void addexported(struct parser *parser, struct chain *chain, unsigned int name)
{

    unsigned int node = newspecifier(parser, name, name, 0);

    if (!node)
        return;

    if (chain->last)
        parser->js->nodes[chain->last].next = node;
    else
        chain->first = node;

    chain->last = node;

}

static void exportpattern(struct parser *parser, unsigned int declarator, struct chain *chain)
{

    struct js_engine *js = parser->js;
    unsigned int element;

    if (!js->nodes[declarator].c)
    {

        addexported(parser, chain, js->nodes[declarator].value);

        return;

    }

    for (element = js->nodes[declarator].b; element; element = js->nodes[element].next)
    {

        if (js->nodes[element].type == NODE_DECLARATOR)
            exportpattern(parser, element, chain);
        else if (js->nodes[element].value)
            addexported(parser, chain, js->nodes[element].value);

    }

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
    {

        addexported(parser, &chain, js->nodes[js->nodes[statement].a].value);

        return chain.first;

    }

    if (js->nodes[statement].type != NODE_VAR)
        return 0;

    for (declarator = js->nodes[statement].a; declarator; declarator = js->nodes[declarator].next)
        exportpattern(parser, declarator, &chain);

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

    if (isword(parser, "with"))
    {

        nexttoken(parser);
        expect(parser, "(");

        node = newnode(parser, NODE_WITH);

        if (!node)
            return 0;

        js->nodes[node].a = parseexpression(parser);

        expect(parser, ")");

        js->nodes[node].b = parsestatement(parser);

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

        unsigned int awaiting;

        nexttoken(parser);

        awaiting = isword(parser, "await");

        if (awaiting)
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

            js->nodes[node].b = (js->nodes[node].c == LOOP_OF) ? parseassignment(parser) : parseexpression(parser);

            if (awaiting)
            {

                unsigned int call = newnode(parser, NODE_CALL);
                unsigned int callee = newnode(parser, NODE_NAME);

                if (!call || !callee)
                    return 0;

                js->nodes[callee].value = internstring(js, "@@awaitlist");
                js->nodes[call].a = callee;
                js->nodes[call].b = js->nodes[node].b;
                js->nodes[node].b = call;

            }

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

static struct js_value customclass(struct js_engine *js, unsigned int node)
{

    struct js_property *found;

    if (!js->customcount || js->document->nodes[node].type != HTML_NODE_ELEMENT)
        return undefined();

    found = findproperty(js, js->customs, internstring(js, html_getstring(js->document, js->document->nodes[node].name)));

    return (found && isfunction(js, &found->value)) ? copyvalue(&found->value) : undefined();

}

static void customcallback(struct js_engine *js, struct js_value *element, char *name, unsigned int count, struct js_value *arguments)
{

    struct js_value callback = getproperty(js, element, internstring(js, name));
    struct call call;
    unsigned int i;

    if (!isfunction(js, &callback))
        return;

    initcall(&call, &callback, element);

    for (i = 0; i < count; i++)
        call.arguments[i] = copyvalue(&arguments[i]);

    call.count = count;
    js->throwing = 0;

    callfunction(js, &call);

    if (js->throwing)
        js->errors++;

    js->throwing = 0;

}

static void upgradeelement(struct js_engine *js, unsigned int node, struct js_value *constructor)
{

    struct js_value element = nodevalue(js, node);
    struct js_value prototype = getproperty(js, constructor, internstring(js, "prototype"));
    struct js_value observed = getproperty(js, constructor, internstring(js, "observedAttributes"));
    struct js_value yes = value(JS_BOOLEAN, 1);
    struct call call;
    unsigned int count;
    unsigned int i;

    if (element.type != JS_OBJECT || prototype.type != JS_OBJECT || findproperty(js, element.number, internstring(js, "@@upgraded")))
        return;

    js->objects[element.number].parent = prototype.number;

    putproperty(js, element.number, internstring(js, "@@upgraded"), &yes);
    initcall(&call, constructor, &element);

    js->throwing = 0;
    js->constructing = 1;

    callfunction(js, &call);

    if (js->throwing)
        js->errors++;

    js->throwing = 0;
    count = (observed.type == JS_OBJECT) ? lengthof(js, &observed) : 0;

    for (i = 0; i < count; i++)
    {

        struct js_value name = itemat(js, &observed, i);
        char *text = html_getattribute(js->document, node, getstring(js, tostring(js, &name)));
        struct js_value arguments[3];

        if (!text)
            continue;

        arguments[0] = copyvalue(&name);
        arguments[1] = value(JS_NULL, 0);
        arguments[2] = stringvalue(js, text);

        customcallback(js, &element, "attributeChangedCallback", 3, arguments);

    }

}

static void connectcustoms(struct js_engine *js, unsigned int root, unsigned int connected)
{

    unsigned int node;

    if (!js->customcount || (connected && !isconnected(js, root)))
        return;

    for (node = root; node; node = html_next(js->document, node, root))
    {

        struct js_value constructor = customclass(js, node);
        struct js_value element;

        if (constructor.type != JS_OBJECT)
            continue;

        element = nodevalue(js, node);

        if (element.type != JS_OBJECT)
            continue;

        if (connected && !findproperty(js, element.number, internstring(js, "@@upgraded")))
            upgradeelement(js, node, &constructor);

        customcallback(js, &element, (connected) ? "connectedCallback" : "disconnectedCallback", 0, 0);

    }

}

static void customattribute(struct js_engine *js, unsigned int node, char *name, struct js_value *old)
{

    struct js_value constructor = customclass(js, node);
    struct js_value observed;
    struct js_value element;
    unsigned int count;
    unsigned int i;

    if (constructor.type != JS_OBJECT)
        return;

    element = nodevalue(js, node);
    observed = getproperty(js, &constructor, internstring(js, "observedAttributes"));
    count = (observed.type == JS_OBJECT) ? lengthof(js, &observed) : 0;

    if (element.type != JS_OBJECT || !findproperty(js, element.number, internstring(js, "@@upgraded")))
        return;

    for (i = 0; i < count; i++)
    {

        struct js_value item = itemat(js, &observed, i);
        struct js_value arguments[3];
        char *text;

        if (!cstring_match(getstring(js, tostring(js, &item)), name))
            continue;

        text = html_getattribute(js->document, node, name);
        arguments[0] = stringvalue(js, name);
        arguments[1] = copyvalue(old);
        arguments[2] = (text) ? stringvalue(js, text) : value(JS_NULL, 0);

        customcallback(js, &element, "attributeChangedCallback", 3, arguments);

        return;

    }

}

static unsigned int optionflag(struct js_engine *js, struct js_value *options, char *name, unsigned int flag)
{

    struct js_value option = getproperty(js, options, internstring(js, name));

    return truthy(js, &option) ? flag : 0;

}

static unsigned int observes(struct js_engine *js, struct js_observation *observation, struct mutation *mutation)
{

    unsigned int node;

    if (!(observation->flags & mutation->type))
        return 0;

    if (mutation->type == OBSERVE_ATTRIBUTES && observation->filter)
    {

        struct js_value filter = objectvalue(observation->filter);
        unsigned int count = lengthof(js, &filter);
        unsigned int i;

        for (i = 0; i < count; i++)
        {

            struct js_value name = itemat(js, &filter, i);

            if (cstring_match(getstring(js, tostring(js, &name)), mutation->attribute))
                break;

        }

        if (i == count)
            return 0;

    }

    for (node = mutation->target; node; node = js->document->nodes[node].parent)
    {

        if (node == observation->node)
            return 1;

        if (!(observation->flags & OBSERVE_SUBTREE))
            return 0;

    }

    return 0;

}

static void addrecord(struct js_engine *js, struct js_observation *observation, struct mutation *mutation)
{

    struct js_value observer = objectvalue(observation->observer);
    struct js_value record = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
    struct js_value records = getproperty(js, &observer, internstring(js, "@@records"));
    struct js_value queued = getproperty(js, &observer, internstring(js, "@@queued"));
    struct js_value type = stringvalue(js, (mutation->type == OBSERVE_CHILDLIST) ? "childList" : (mutation->type == OBSERVE_ATTRIBUTES) ? "attributes" : "characterData");
    struct js_value target = nodevalue(js, mutation->target);
    struct js_value added = (mutation->added.type == JS_OBJECT) ? copyvalue(&mutation->added) : newarray(js);
    struct js_value removed = (mutation->removed.type == JS_OBJECT) ? copyvalue(&mutation->removed) : newarray(js);
    struct js_value previous = (mutation->previous) ? nodevalue(js, mutation->previous) : value(JS_NULL, 0);
    struct js_value next = (mutation->next) ? nodevalue(js, mutation->next) : value(JS_NULL, 0);
    struct js_value name = (mutation->attribute) ? stringvalue(js, mutation->attribute) : value(JS_NULL, 0);
    struct js_value nothing = value(JS_NULL, 0);
    unsigned int keep = (mutation->type == OBSERVE_ATTRIBUTES) ? OBSERVE_ATTRIBUTEOLD : OBSERVE_CHARACTEROLD;

    if (!record.number || records.type != JS_OBJECT)
        return;

    putproperty(js, record.number, internstring(js, "type"), &type);
    putproperty(js, record.number, internstring(js, "target"), &target);
    putproperty(js, record.number, internstring(js, "addedNodes"), &added);
    putproperty(js, record.number, internstring(js, "removedNodes"), &removed);
    putproperty(js, record.number, internstring(js, "previousSibling"), &previous);
    putproperty(js, record.number, internstring(js, "nextSibling"), &next);
    putproperty(js, record.number, internstring(js, "attributeName"), &name);
    putproperty(js, record.number, internstring(js, "attributeNamespace"), &nothing);
    putproperty(js, record.number, internstring(js, "oldValue"), (observation->flags & keep) ? &mutation->old : &nothing);
    pusharray(js, &records, &record);

    if (!truthy(js, &queued))
    {

        struct js_value deliver = objectvalue(newobject(js, KIND_NATIVE, 0, NATIVE_MUTATIONDELIVER));
        struct js_value yes = value(JS_BOOLEAN, 1);

        if (!deliver.number)
            return;

        putproperty(js, deliver.number, internstring(js, "@@observer"), &observer);
        putproperty(js, observer.number, internstring(js, "@@queued"), &yes);
        queuejob(js, JOB_CALL, 0, 0, &deliver);

    }

}

static void notemutation(struct js_engine *js, struct mutation *mutation)
{

    unsigned int i;

    for (i = 0; i < js->observationcount; i++)
    {

        struct js_observation *observation = &js->observations[i];
        unsigned int j;

        if (!observes(js, observation, mutation))
            continue;

        for (j = 0; j < i; j++)
        {

            if (js->observations[j].observer == observation->observer && observes(js, &js->observations[j], mutation))
                break;

        }

        if (j == i)
            addrecord(js, observation, mutation);

    }

}

static void initmutation(struct mutation *mutation, unsigned int type, unsigned int target)
{

    mutation->type = type;
    mutation->target = target;
    mutation->attribute = 0;
    mutation->old = value(JS_NULL, 0);
    mutation->added = undefined();
    mutation->removed = undefined();
    mutation->previous = 0;
    mutation->next = 0;

}

static void pushchildren(struct js_engine *js, struct js_value *children, unsigned int parent)
{

    unsigned int child;

    for (child = js->document->nodes[parent].first; child; child = js->document->nodes[child].next)
    {

        struct js_value item = nodevalue(js, child);

        pusharray(js, children, &item);

    }

}

static void dropnode(struct js_engine *js, unsigned int node)
{

    unsigned int parent = js->document->nodes[node].parent;
    unsigned int connected = js->customcount && isconnected(js, node);
    struct mutation mutation;
    struct js_value item;

    if (!js->observationcount || !parent)
    {

        html_remove(js->document, node);

        if (connected && !js->document->nodes[node].parent)
            connectcustoms(js, node, 0);

        return;

    }

    initmutation(&mutation, OBSERVE_CHILDLIST, parent);

    mutation.removed = newarray(js);
    mutation.previous = js->document->nodes[node].prev;
    mutation.next = js->document->nodes[node].next;
    item = nodevalue(js, node);

    pusharray(js, &mutation.removed, &item);
    html_remove(js->document, node);

    if (!js->document->nodes[node].parent)
        notemutation(js, &mutation);

    if (connected && !js->document->nodes[node].parent)
        connectcustoms(js, node, 0);

}

static unsigned int placenode(struct js_engine *js, unsigned int parent, unsigned int child, unsigned int before)
{

    struct mutation mutation;
    struct js_value item;

    if (!js->observationcount)
    {

        if (!html_insert(js->document, parent, child, before))
            return 0;

        connectcustoms(js, child, 1);

        return 1;

    }

    if (child && js->document->nodes[child].parent && js->document->nodes[child].parent != parent)
        dropnode(js, child);

    if (!html_insert(js->document, parent, child, before))
        return 0;

    initmutation(&mutation, OBSERVE_CHILDLIST, parent);

    mutation.added = newarray(js);
    mutation.previous = js->document->nodes[child].prev;
    mutation.next = js->document->nodes[child].next;
    item = nodevalue(js, child);

    pusharray(js, &mutation.added, &item);
    notemutation(js, &mutation);
    connectcustoms(js, child, 1);

    return 1;

}

static void setattribute(struct js_engine *js, unsigned int node, char *name, char *text)
{

    struct mutation mutation;
    char *old;

    if (!js->observationcount && !js->customcount)
    {

        html_setattribute(js->document, node, name, text);

        return;

    }

    old = html_getattribute(js->document, node, name);

    initmutation(&mutation, OBSERVE_ATTRIBUTES, node);

    mutation.attribute = name;

    if (old)
        mutation.old = stringvalue(js, old);

    html_setattribute(js->document, node, name, text);

    if (js->observationcount)
        notemutation(js, &mutation);

    customattribute(js, node, name, &mutation.old);

}

static void removeattribute(struct js_engine *js, unsigned int node, char *name)
{

    struct mutation mutation;
    char *old = html_getattribute(js->document, node, name);

    if ((!js->observationcount && !js->customcount) || !old)
    {

        html_removeattribute(js->document, node, name);

        return;

    }

    initmutation(&mutation, OBSERVE_ATTRIBUTES, node);

    mutation.attribute = name;
    mutation.old = stringvalue(js, old);

    html_removeattribute(js->document, node, name);

    if (js->observationcount)
        notemutation(js, &mutation);

    customattribute(js, node, name, &mutation.old);

}

static void setvalue(struct js_value *target, struct js_value *value)
{

    target->type = value->type;
    target->number = value->number;
    target->real = value->real;

}

static void beginchildren(struct js_engine *js, struct mutation *mutation, unsigned int node)
{

    struct js_value removed;

    initmutation(mutation, OBSERVE_CHILDLIST, node);

    if (!js->observationcount)
        return;

    removed = newarray(js);

    setvalue(&mutation->removed, &removed);
    pushchildren(js, &mutation->removed, node);

}

static void endchildren(struct js_engine *js, struct mutation *mutation)
{

    struct js_value added;

    if (mutation->removed.type != JS_OBJECT)
        return;

    added = newarray(js);

    setvalue(&mutation->added, &added);
    pushchildren(js, &mutation->added, mutation->target);

    if (lengthof(js, &mutation->added) || lengthof(js, &mutation->removed))
        notemutation(js, mutation);

}

static void swapchildren(struct js_engine *js, unsigned int node, char *text, unsigned int markup)
{

    struct mutation mutation;

    if (!js->observationcount)
    {

        if (markup)
            html_parsefragment(js->document, node, text, cstring_length(text));
        else
            html_settext(js->document, node, text);

        return;

    }

    if (js->document->nodes[node].type == HTML_NODE_TEXT || js->document->nodes[node].type == HTML_NODE_COMMENT)
    {

        initmutation(&mutation, OBSERVE_CHARACTERDATA, node);

        mutation.old = value(JS_STRING, addstring(js, html_getstring(js->document, js->document->nodes[node].text), js->document->nodes[node].length));

        html_settext(js->document, node, text);
        notemutation(js, &mutation);

        return;

    }

    beginchildren(js, &mutation, node);

    if (markup)
        html_parsefragment(js->document, node, text, cstring_length(text));
    else
        html_settext(js->document, node, text);

    endchildren(js, &mutation);

}

static void replacechildren(struct js_engine *js, unsigned int node, char *text, unsigned int markup)
{

    unsigned int connected = js->customcount && js->document->nodes[node].type == HTML_NODE_ELEMENT && isconnected(js, node);
    unsigned int child;

    for (child = (connected) ? js->document->nodes[node].first : 0; child; child = js->document->nodes[child].next)
        connectcustoms(js, child, 0);

    swapchildren(js, node, text, markup);

    for (child = (connected) ? js->document->nodes[node].first : 0; child; child = js->document->nodes[child].next)
        connectcustoms(js, child, 1);

}

static void moveall(struct js_engine *js, unsigned int from, unsigned int parent, unsigned int before)
{

    while (js->document->nodes[from].first)
    {

        if (!placenode(js, parent, js->document->nodes[from].first, before))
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

        unsigned int space = (unsigned char)text[i] == 0xC2 && i + 1 < length && (unsigned char)text[i + 1] == 0xA0;
        char *entity = (text[i] == '&') ? "&amp;" : (space) ? "&nbsp;" : (text[i] == '<' && !attribute) ? "&lt;" : (text[i] == '>' && !attribute) ? "&gt;" : (text[i] == '"' && attribute) ? "&quot;" : 0;

        if (!entity)
            continue;

        put(output, text + start, i - start);
        put(output, entity, cstring_length(entity));

        i += space;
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

    if (child->type == HTML_NODE_COMMENT)
    {

        put(output, "<!--", 4);
        put(output, html_getstring(document, child->text), child->length);
        put(output, "-->", 3);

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
    unsigned int raw = 0;
    unsigned int node;
    unsigned int i;

    for (i = 0; document->nodes[root].type == HTML_NODE_ELEMENT && i < RAWTEXTS; i++)
    {

        if (cstring_match(html_getstring(document, document->nodes[root].name), rawtexts[i]))
            raw = 1;

    }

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

    output.js = js;
    output.data = js->strings + start;
    output.count = 0;
    output.size = JS_STRINGSIZE - start;
    output.full = 0;
    output.path = 0;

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

static struct reflection *findreflection(struct js_engine *js, struct js_value *target, char *name)
{

    unsigned int node = js->objects[target->number].data;
    unsigned int key = internstring(js, name);
    unsigned int i;

    if (js->document->nodes[node].type != HTML_NODE_ELEMENT || findproperty(js, target->number, key) || (js->objects[target->number].parent && findchained(js, js->objects[target->number].parent, key)))
        return 0;

    for (i = 0; i < REFLECTIONS; i++)
    {

        if (cstring_match(reflections[i].property, name))
            return &reflections[i];

    }

    return 0;

}

static int focusindex(struct js_engine *js, unsigned int node)
{

    unsigned int tag = js->document->nodes[node].tag;

    if ((tag == HTML_TAG_A && html_getattribute(js->document, node, "href")) || tag == HTML_TAG_BUTTON || tag == HTML_TAG_INPUT || tag == HTML_TAG_SELECT || tag == HTML_TAG_TEXTAREA || tag == HTML_TAG_IFRAME)
        return 0;

    return -1;

}

static struct js_value reflectedvalue(struct js_engine *js, unsigned int node, struct reflection *reflection)
{

    char *attribute = html_getattribute(js->document, node, reflection->attribute);

    switch (reflection->kind)
    {

    case REFLECT_BOOLEAN:
        return value(JS_BOOLEAN, attribute != 0);

    case REFLECT_NUMBER:
        if (attribute && (cstring_isdigit(attribute[0]) || (attribute[0] == '-' && cstring_isdigit(attribute[1]))))
            return value(JS_NUMBER, (attribute[0] == '-') ? -(int)parseinteger(attribute + 1) : (int)parseinteger(attribute));

        return value(JS_NUMBER, (reflection->fallback == -1 && cstring_match(reflection->attribute, "tabindex")) ? focusindex(js, node) : reflection->fallback);

    case REFLECT_NULLABLE:
        return (attribute) ? stringvalue(js, attribute) : value(JS_NULL, 0);

    }

    return (attribute) ? stringvalue(js, attribute) : value(JS_STRING, internstring(js, ""));

}

static void setreflected(struct js_engine *js, unsigned int node, struct reflection *reflection, struct js_value *newvalue)
{

    if (reflection->kind == REFLECT_BOOLEAN)
    {

        if (truthy(js, newvalue))
            setattribute(js, node, reflection->attribute, "");
        else
            removeattribute(js, node, reflection->attribute);

    }

    else if (reflection->kind == REFLECT_NULLABLE && newvalue->type == JS_NULL)
    {

        removeattribute(js, node, reflection->attribute);

    }

    else if (reflection->kind == REFLECT_NUMBER)
    {

        struct js_value number = value(JS_NUMBER, (int)toreal(js, newvalue));

        setattribute(js, node, reflection->attribute, getstring(js, tostring(js, &number)));

    }

    else
    {

        setattribute(js, node, reflection->attribute, getstring(js, tostring(js, newvalue)));

    }

    js->changed++;

}

static unsigned int mediamatches(struct js_engine *js, char *query)
{

    return css_matchviewport(query, (js->viewwidth) ? (int)js->viewwidth : VIEWDEFAULT, js->dark);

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

static unsigned int selectorvalid(char *text)
{

    unsigned int depth = 0;
    unsigned int content = 0;
    unsigned int i;

    for (i = 0; text[i]; i++)
    {

        char c = text[i];

        if (c == '"' || c == '\'')
        {

            for (i++; text[i] && text[i] != c; i++)
            {

                if (text[i] == '\\' && text[i + 1])
                    i++;

            }

            if (!text[i])
                return 0;

            continue;

        }

        if (c == '\\' && text[i + 1])
        {

            i++;
            content = 1;

            continue;

        }

        if (c == '[')
            depth++;
        else if (c == ']' && depth)
            depth--;
        else if (c == ':' && !depth)
        {

            unsigned int element = (text[i + 1] == ':');
            unsigned int start = i + 1 + element;
            unsigned int end = start;
            unsigned int j;
            unsigned int known = 0;

            while ((text[end] >= 'a' && text[end] <= 'z') || (text[end] >= 'A' && text[end] <= 'Z') || (text[end] >= '0' && text[end] <= '9') || text[end] == '-' || text[end] == '_')
                end++;

            for (j = 0; j < ((element) ? PSEUDOELEMENTS : PSEUDOCLASSES) && !known; j++)
            {

                char *name = (element) ? pseudoelements[j] : pseudoclasses[j];

                known = (cstring_length(name) == end - start && buffer_match(text + start, name, end - start)) || (end - start > 1 && text[start] == '-');

            }

            if (!known)
                return 0;

            i = end - 1;

        }

        if (!isspace(c))
            content = 1;

    }

    return content && !depth;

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

            if (!html_isgenerated(document, child) && document->nodes[child].type != HTML_NODE_COMMENT)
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

    if (equalspan("defined", name, length))
        return 1;

    if (equalspan("placeholder-shown", name, length))
        return (tag == HTML_TAG_INPUT || tag == HTML_TAG_TEXTAREA) && html_getattribute(document, node, "placeholder") && html_isfieldempty(document, node);

    if (equalspan("valid", name, length))
        return html_getvalidity(document, node) == HTML_VALID;

    if (equalspan("invalid", name, length))
        return html_getvalidity(document, node) == HTML_INVALID;

    if (equalspan("required", name, length))
        return html_isrequired(document, node);

    if (equalspan("optional", name, length))
        return html_isfield(document, node) && !html_isrequired(document, node);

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

    if (js->propertycount >= JS_PROPERTIES)
        throwerror(js, NATIVE_TYPEERROR, "Out of properties");
    else if (isproxy(js, array))
        proxypush(js, array, item);
    else if (array->type == JS_OBJECT)
        putproperty(js, array->number, numberstring(js, js->objects[array->number].data++), item);

}

static unsigned int istemplate(struct js_engine *js, unsigned int node)
{

    struct html_node *element = &js->document->nodes[node];

    return element->type == HTML_NODE_ELEMENT && cstring_match(html_getstring(js->document, element->name), "template") && !html_getattribute(js->document, node, "shadowrootmode");

}

static unsigned int scriptnext(struct js_engine *js, unsigned int node, unsigned int root)
{

    if (!istemplate(js, node))
        return html_next(js->document, node, root);

    while (node && node != root)
    {

        if (js->document->nodes[node].next)
            return js->document->nodes[node].next;

        node = js->document->nodes[node].parent;

    }

    return 0;

}

static struct js_value query(struct js_engine *js, unsigned int root, char *selector, unsigned int all)
{

    struct js_value result = (all) ? newarray(js) : value(JS_NULL, 0);
    unsigned int node;

    for (node = scriptnext(js, root, root); node; node = scriptnext(js, node, root))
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

static void lowername(char *name, char *out)
{

    unsigned int i;

    for (i = 0; name[i] && i + 1 < SELECTORSIZE; i++)
        out[i] = (name[i] >= 'A' && name[i] <= 'Z') ? name[i] + 32 : name[i];

    out[i] = '\0';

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

static unsigned int writedeclaration(char *out, unsigned int count, char *name, unsigned int length, char *text, unsigned int size)
{

    while (length && isspace(name[length - 1]))
        length--;

    while (size && (isspace(text[0]) || text[0] == ':'))
    {

        text++;
        size--;

    }

    while (size && isspace(text[size - 1]))
        size--;

    if (!length || count + length + size + 5 >= STYLESIZE)
        return count;

    if (count)
        out[count++] = ' ';

    buffer_copy(out + count, name, length);

    count += length;
    out[count++] = ':';
    out[count++] = ' ';

    buffer_copy(out + count, text, size);

    count += size;
    out[count++] = ';';

    return count;

}

static void setstyle(struct js_engine *js, unsigned int node, char *property, char *newvalue, char *priority)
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

        if (i > start && !(end - start == length && buffer_match(style + start, name, length)))
            count = writedeclaration(out, count, style + start, end - start, style + end, i - end);

    }

    if (newvalue[0])
        count = writedeclaration(out, count, name, length, newvalue, cstring_length(newvalue));

    if (newvalue[0] && priority && cstring_match(priority, "important") && count + 13 < STYLESIZE)
    {

        buffer_copy(out + count - 1, " !important;", 12);

        count += 11;

    }

    out[count] = '\0';

    setattribute(js, node, "style", out);

    js->changed++;

}

static unsigned int trimlength(char *text, unsigned int length)
{

    while (length && isspace(text[length - 1]))
        length--;

    return length;

}

static unsigned int valuelength(char *text, unsigned int length)
{

    unsigned int size = trimlength(text, length);
    unsigned int bang;

    if (size < 10 || !buffer_match(text + size - 9, "important", 9))
        return size;

    bang = trimlength(text, size - 9);

    if (!bang || text[bang - 1] != '!')
        return size;

    return trimlength(text, bang - 1);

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

    return value(JS_STRING, addstring(js, style + found.start + colon, valuelength(style + found.start + colon, found.length - colon)));

}

static unsigned int styleentry(char *style, unsigned int index, struct declaration *entry)
{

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

        if (end == start)
            continue;

        if (count == index)
        {

            entry->start = start;
            entry->length = end - start;

        }

        count++;

    }

    return count;

}

static struct js_value computedvalue(struct js_engine *js, unsigned int node, char *property)
{

    char out[SELECTORSIZE];
    char name[SELECTORSIZE];
    unsigned int length = (js->computed) ? js->computed(node, property, out, SELECTORSIZE - 1) : 0;
    unsigned int count = 0;
    unsigned int i;

    if (length)
        return value(JS_STRING, addstring(js, out, length));

    for (i = 0; property[i] && count + 1 < SELECTORSIZE; i++)
    {

        if (property[i] == '-' && property[i + 1] && count)
        {

            i++;
            name[count++] = (property[i] >= 'a' && property[i] <= 'z') ? property[i] - 32 : property[i];

        }

        else
        {

            name[count++] = property[i];

        }

    }

    name[count] = '\0';

    return getstyle(js, node, name);

}

static unsigned int storagekey(struct js_engine *js, unsigned int store, int index, struct js_value *key)
{

    unsigned int count = 0;
    unsigned int property;

    for (property = js->objects[store].property; property; property = js->properties[property].next)
    {

        char *name = getstring(js, js->properties[property].name);

        if ((name[0] == '@' && name[1] == '@') || js->properties[property].value.type == JS_NULL)
            continue;

        if (key && (int)count == index)
        {

            key->type = JS_STRING;
            key->number = js->properties[property].name;

        }

        count++;

    }

    return count;

}

static unsigned int classword(struct js_engine *js, unsigned int node, int index, struct js_value *word)
{

    char *list = html_getattribute(js->document, node, "class");
    unsigned int count = 0;
    unsigned int i = 0;

    while (list && list[i])
    {

        unsigned int start;

        while (list[i] && isspace(list[i]))
            i++;

        start = i;

        while (list[i] && !isspace(list[i]))
            i++;

        if (i == start)
            continue;

        if (word && (int)count == index)
        {

            word->type = JS_STRING;
            word->number = addstring(js, list + start, i - start);

        }

        count++;

    }

    return count;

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

    setattribute(js, node, "class", out);

    js->changed++;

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

static unsigned int regexpflags(char *flags)
{

    unsigned int length = cstring_length(flags);
    unsigned int result = 0;

    if (buffer_findbyte(flags, length, 'i') < length)
        result |= REGEXP_IGNORECASE;

    if (buffer_findbyte(flags, length, 'm') < length)
        result |= REGEXP_MULTILINE;

    if (buffer_findbyte(flags, length, 's') < length)
        result |= REGEXP_DOTALL;

    return result;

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

    for (node = scriptnext(js, root, root); node; node = scriptnext(js, node, root))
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

static unsigned int istag(struct js_engine *js, unsigned int node, char *name)
{

    return js->document->nodes[node].type == HTML_NODE_ELEMENT && cstring_match(html_getstring(js->document, js->document->nodes[node].name), name);

}

static unsigned int closestform(struct js_engine *js, unsigned int node)
{

    for (node = js->document->nodes[node].parent; node; node = js->document->nodes[node].parent)
    {

        if (istag(js, node, "form"))
            return node;

    }

    return 0;

}

static int selectedindex(struct js_engine *js, unsigned int select)
{

    unsigned int node;
    int index = 0;
    int found = -1;

    for (node = html_next(js->document, select, select); node; node = html_next(js->document, node, select))
    {

        if (js->document->nodes[node].tag != HTML_TAG_OPTION)
            continue;

        if (found < 0 || html_getattribute(js->document, node, "selected"))
            found = index;

        index++;

    }

    return found;

}

static void setselectedindex(struct js_engine *js, unsigned int select, int wanted)
{

    unsigned int node;
    int index = 0;

    for (node = html_next(js->document, select, select); node; node = html_next(js->document, node, select))
    {

        if (js->document->nodes[node].tag != HTML_TAG_OPTION)
            continue;

        if (index == wanted)
            setattribute(js, node, "selected", "");
        else if (html_getattribute(js->document, node, "selected"))
            removeattribute(js, node, "selected");

        index++;

    }

    js->changed++;

}

static int optionindex(struct js_engine *js, unsigned int option)
{

    unsigned int select;
    unsigned int node;
    int index = 0;

    for (select = js->document->nodes[option].parent; select && js->document->nodes[select].tag != HTML_TAG_SELECT; select = js->document->nodes[select].parent);

    for (node = (select) ? html_next(js->document, select, select) : 0; node; node = html_next(js->document, node, select))
    {

        if (node == option)
            return index;

        if (js->document->nodes[node].tag == HTML_TAG_OPTION)
            index++;

    }

    return 0;

}

static void tablerows(struct js_engine *js, unsigned int table, struct js_value *rows)
{

    unsigned int node;

    for (node = html_next(js->document, table, table); node; node = html_next(js->document, node, table))
    {

        unsigned int owner;
        struct js_value row;

        if (js->document->nodes[node].tag != HTML_TAG_TR)
            continue;

        for (owner = js->document->nodes[node].parent; owner && owner != table && js->document->nodes[owner].tag != HTML_TAG_TABLE; owner = js->document->nodes[owner].parent);

        if (owner != table)
            continue;

        row = nodevalue(js, node);

        pusharray(js, rows, &row);

    }

}

static void childtags(struct js_engine *js, unsigned int parent, unsigned int first, unsigned int second, struct js_value *list)
{

    unsigned int node;

    for (node = js->document->nodes[parent].first; node; node = js->document->nodes[node].next)
    {

        struct js_value child;

        if (js->document->nodes[node].tag != first && js->document->nodes[node].tag != second)
            continue;

        child = nodevalue(js, node);

        pusharray(js, list, &child);

    }

}

static unsigned int controltext(struct js_engine *js, unsigned int node)
{

    char *text;

    if (js->document->nodes[node].tag == HTML_TAG_TEXTAREA)
        return textvalue(js, node).number;

    if (js->document->nodes[node].tag == HTML_TAG_SELECT)
        return selectvalue(js, node).number;

    text = html_getattribute(js->document, node, "value");

    return internstring(js, (text) ? text : "");

}

static unsigned int patternmatches(struct js_engine *js, char *pattern, char *text)
{

    unsigned int whole = concat(js, concat(js, internstring(js, "^(?:"), internstring(js, pattern)), internstring(js, ")$"));
    struct regexp *re;
    int found;

    if (js->regexcount >= JS_REGEXNEST)
        return 1;

    re = &js->regexes[js->regexcount++];

    if (!regexp_compile(re, getstring(js, whole), regexpflags("v")))
    {

        js->regexcount--;

        return 1;

    }

    found = regexp_search(re, text, cstring_length(text), 0);
    js->regexcount--;

    return found >= 0;

}

static unsigned int invalidreason(struct js_engine *js, struct js_value *element, unsigned int node)
{

    char *type = html_getattribute(js->document, node, "type");
    char *pattern = html_getattribute(js->document, node, "pattern");
    char *minimum = html_getattribute(js->document, node, "min");
    char *maximum = html_getattribute(js->document, node, "max");
    struct js_value custom = getproperty(js, element, internstring(js, "@@validity"));
    unsigned int tag = js->document->nodes[node].tag;
    char *text;

    if ((tag != HTML_TAG_INPUT && tag != HTML_TAG_TEXTAREA && tag != HTML_TAG_SELECT) || html_getattribute(js->document, node, "disabled"))
        return VALIDITY_VALID;

    text = getstring(js, controltext(js, node));

    if (custom.type == JS_STRING && getstring(js, custom.number)[0])
        return VALIDITY_CUSTOM;

    if (type && (cstring_match(type, "checkbox") || cstring_match(type, "radio")))
        return (html_getattribute(js->document, node, "required") && !html_getattribute(js->document, node, "checked")) ? VALIDITY_MISSING : VALIDITY_VALID;

    if (!text[0])
        return (html_getattribute(js->document, node, "required")) ? VALIDITY_MISSING : VALIDITY_VALID;

    if (type && cstring_match(type, "email") && (buffer_findbyte(text, cstring_length(text), '@') == 0 || buffer_findbyte(text, cstring_length(text), '@') >= cstring_length(text) - 1 || buffer_findbyte(text, cstring_length(text), ' ') < cstring_length(text)))
        return VALIDITY_TYPE;

    if (type && cstring_match(type, "url") && buffer_findbyte(text, cstring_length(text), ':') >= cstring_length(text))
        return VALIDITY_TYPE;

    if (pattern && tag == HTML_TAG_INPUT && !patternmatches(js, pattern, text))
        return VALIDITY_PATTERN;

    if (type && (cstring_match(type, "number") || cstring_match(type, "range")))
    {

        double number = stringreal(text);

        if (minimum && number < stringreal(minimum))
            return VALIDITY_UNDERFLOW;

        if (maximum && number > stringreal(maximum))
            return VALIDITY_OVERFLOW;

    }

    return VALIDITY_VALID;

}

static unsigned int formgetter(struct js_engine *js, struct js_value *target, unsigned int node, char *text, struct js_value *result)
{

    unsigned int tag = js->document->nodes[node].tag;
    unsigned int control = tag == HTML_TAG_INPUT || tag == HTML_TAG_TEXTAREA || tag == HTML_TAG_SELECT || tag == HTML_TAG_BUTTON;
    unsigned int section = tag == HTML_TAG_TBODY || tag == HTML_TAG_THEAD || tag == HTML_TAG_TFOOT;
    unsigned int form = istag(js, node, "form");

    if (!control && !section && !form && tag != HTML_TAG_OPTION && tag != HTML_TAG_TABLE && tag != HTML_TAG_TR)
        return 0;

    if (findproperty(js, target->number, internstring(js, text)))
        return 0;

    if (tag == HTML_TAG_SELECT && (cstring_match(text, "options") || cstring_match(text, "selectedOptions") || cstring_match(text, "length")))
    {

        struct js_value list = namedcollection(js, node, "option");

        if (cstring_match(text, "length"))
        {

            struct js_value count = value(JS_NUMBER, lengthof(js, &list));

            movevalue(result, &count);

            return 1;

        }

        if (cstring_match(text, "selectedOptions"))
        {

            int index = selectedindex(js, node);
            struct js_value chosen = newarray(js);
            struct js_value option = itemat(js, &list, (index < 0) ? 0 : index);

            if (index >= 0)
                pusharray(js, &chosen, &option);

            movevalue(result, &chosen);

            return 1;

        }

        movevalue(result, &list);

        return 1;

    }

    if (tag == HTML_TAG_SELECT && cstring_match(text, "selectedIndex"))
    {

        struct js_value index = value(JS_NUMBER, selectedindex(js, node));

        movevalue(result, &index);

        return 1;

    }

    if (tag == HTML_TAG_SELECT && cstring_match(text, "add"))
    {

        struct js_value method = value(JS_OBJECT, nativefor(js, NATIVE_SELECTADD));

        movevalue(result, &method);

        return 1;

    }

    if (tag == HTML_TAG_OPTION && (cstring_match(text, "text") || cstring_match(text, "label")))
    {

        unsigned int length = collecttext(js, node, js->text, TEXTSIZE);
        unsigned int start = 0;
        struct js_value label;

        while (start < length && (js->text[start] == ' ' || js->text[start] == '\n' || js->text[start] == '\t'))
            start++;

        while (length > start && (js->text[length - 1] == ' ' || js->text[length - 1] == '\n' || js->text[length - 1] == '\t'))
            length--;

        label = value(JS_STRING, addstring(js, js->text + start, length - start));

        movevalue(result, &label);

        return 1;

    }

    if (tag == HTML_TAG_OPTION && cstring_match(text, "index"))
    {

        struct js_value index = value(JS_NUMBER, optionindex(js, node));

        movevalue(result, &index);

        return 1;

    }

    if (form && (cstring_match(text, "length") || cstring_match(text, "reset")))
    {

        struct js_value elements = namedcollection(js, node, "button, fieldset, input, object, output, select, textarea");
        struct js_value answer = (cstring_match(text, "length")) ? value(JS_NUMBER, lengthof(js, &elements)) : value(JS_OBJECT, nativefor(js, NATIVE_NOOP));

        movevalue(result, &answer);

        return 1;

    }

    if ((form || control) && (cstring_match(text, "checkValidity") || cstring_match(text, "reportValidity")))
    {

        struct js_value method = value(JS_OBJECT, nativefor(js, NATIVE_CHECKVALIDITY));

        movevalue(result, &method);

        return 1;

    }

    if (control && cstring_match(text, "setCustomValidity"))
    {

        struct js_value method = value(JS_OBJECT, nativefor(js, NATIVE_SETCUSTOMVALIDITY));

        movevalue(result, &method);

        return 1;

    }

    if (control && cstring_match(text, "willValidate"))
    {

        struct js_value yes = value(JS_BOOLEAN, tag != HTML_TAG_BUTTON);

        movevalue(result, &yes);

        return 1;

    }

    if (control && (cstring_match(text, "validity") || cstring_match(text, "validationMessage")))
    {

        unsigned int reason = invalidreason(js, target, node);
        struct js_value validity;
        unsigned int i;

        if (cstring_match(text, "validationMessage"))
        {

            struct js_value custom = getproperty(js, target, internstring(js, "@@validity"));
            struct js_value message = (reason == VALIDITY_CUSTOM) ? copyvalue(&custom) : stringvalue(js, validitymessages[reason]);

            movevalue(result, &message);

            return 1;

        }

        validity = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

        for (i = 0; validity.number && i < VALIDITYFLAGS; i++)
        {

            struct js_value flag = value(JS_BOOLEAN, (i == VALIDITY_VALID) ? reason == VALIDITY_VALID : reason == i);

            putproperty(js, validity.number, internstring(js, validityflags[i]), &flag);

        }

        movevalue(result, &validity);

        return 1;

    }

    if (control && cstring_match(text, "form"))
    {

        struct js_value owner = (closestform(js, node)) ? nodevalue(js, closestform(js, node)) : value(JS_NULL, 0);

        movevalue(result, &owner);

        return 1;

    }

    if ((tag == HTML_TAG_INPUT || tag == HTML_TAG_TEXTAREA) && (cstring_match(text, "selectionStart") || cstring_match(text, "selectionEnd")))
    {

        struct js_value end = value(JS_NUMBER, cstring_length(getstring(js, controltext(js, node))));

        movevalue(result, &end);

        return 1;

    }

    if ((tag == HTML_TAG_INPUT || tag == HTML_TAG_TEXTAREA) && (cstring_match(text, "setSelectionRange") || cstring_match(text, "select")))
    {

        struct js_value method = value(JS_OBJECT, nativefor(js, (cstring_match(text, "select")) ? NATIVE_SELECTTEXT : NATIVE_SETSELECTION));

        movevalue(result, &method);

        return 1;

    }

    if (tag == HTML_TAG_TEXTAREA && (cstring_match(text, "textLength") || cstring_match(text, "type")))
    {

        struct js_value answer = (cstring_match(text, "type")) ? stringvalue(js, "textarea") : value(JS_NUMBER, cstring_length(getstring(js, controltext(js, node))));

        movevalue(result, &answer);

        return 1;

    }

    if ((tag == HTML_TAG_INPUT || tag == HTML_TAG_BUTTON || tag == HTML_TAG_SELECT) && cstring_match(text, "type"))
    {

        char *type = html_getattribute(js->document, node, "type");
        char lower[SELECTORSIZE];
        unsigned int i;
        struct js_value answer;

        for (i = 0; type && type[i] && i + 1 < SELECTORSIZE; i++)
            lower[i] = (type[i] >= 'A' && type[i] <= 'Z') ? type[i] + 32 : type[i];

        lower[i] = '\0';

        if (tag == HTML_TAG_SELECT)
            answer = stringvalue(js, (html_getattribute(js->document, node, "multiple")) ? "select-multiple" : "select-one");
        else if (tag == HTML_TAG_BUTTON)
            answer = stringvalue(js, (cstring_match(lower, "reset") || cstring_match(lower, "button")) ? lower : "submit");
        else
            answer = stringvalue(js, (i) ? lower : "text");

        movevalue(result, &answer);

        return 1;

    }

    if ((tag == HTML_TAG_TABLE || section) && cstring_match(text, "rows"))
    {

        struct js_value rows = newarray(js);

        if (tag == HTML_TAG_TABLE)
            tablerows(js, node, &rows);
        else
            childtags(js, node, HTML_TAG_TR, HTML_TAG_TR, &rows);

        movevalue(result, &rows);

        return 1;

    }

    if (tag == HTML_TAG_TABLE && (cstring_match(text, "tBodies") || cstring_match(text, "tHead") || cstring_match(text, "tFoot")))
    {

        unsigned int wanted = (cstring_match(text, "tBodies")) ? HTML_TAG_TBODY : (cstring_match(text, "tHead")) ? HTML_TAG_THEAD : HTML_TAG_TFOOT;
        struct js_value list = newarray(js);

        childtags(js, node, wanted, wanted, &list);

        if (cstring_match(text, "tBodies"))
        {

            movevalue(result, &list);

        }

        else
        {

            struct js_value first = (lengthof(js, &list)) ? itemat(js, &list, 0) : value(JS_NULL, 0);

            movevalue(result, &first);

        }

        return 1;

    }

    if ((tag == HTML_TAG_TABLE || section) && (cstring_match(text, "insertRow") || cstring_match(text, "deleteRow")))
    {

        struct js_value method = value(JS_OBJECT, nativefor(js, (cstring_match(text, "insertRow")) ? NATIVE_INSERTROW : NATIVE_DELETEROW));

        movevalue(result, &method);

        return 1;

    }

    if (tag == HTML_TAG_TR && cstring_match(text, "cells"))
    {

        struct js_value cells = newarray(js);

        childtags(js, node, HTML_TAG_TD, HTML_TAG_TH, &cells);
        movevalue(result, &cells);

        return 1;

    }

    if (tag == HTML_TAG_TR && (cstring_match(text, "insertCell") || cstring_match(text, "deleteCell")))
    {

        struct js_value method = value(JS_OBJECT, nativefor(js, (cstring_match(text, "insertCell")) ? NATIVE_INSERTCELL : NATIVE_DELETECELL));

        movevalue(result, &method);

        return 1;

    }

    if (tag == HTML_TAG_TR && cstring_match(text, "rowIndex"))
    {

        unsigned int table;
        struct js_value rows = newarray(js);
        struct js_value self = nodevalue(js, node);
        struct js_value index = value(JS_NUMBER, -1);
        unsigned int i;

        for (table = js->document->nodes[node].parent; table && js->document->nodes[table].tag != HTML_TAG_TABLE; table = js->document->nodes[table].parent);

        if (table)
            tablerows(js, table, &rows);

        for (i = 0; i < lengthof(js, &rows); i++)
        {

            struct js_value row = itemat(js, &rows, i);

            if (strictequal(js, &row, &self))
                index = value(JS_NUMBER, i);

        }

        movevalue(result, &index);

        return 1;

    }

    return 0;

}

static unsigned int formnamed(struct js_engine *js, unsigned int node, char *text, struct js_value *result)
{

    struct js_value elements;
    unsigned int i;

    if (!istag(js, node, "form") || !text[0] || cstring_isdigit(text[0]) || (text[0] == '@' && text[1] == '@'))
        return 0;

    elements = namedcollection(js, node, "button, fieldset, input, object, output, select, textarea");

    for (i = 0; i < lengthof(js, &elements); i++)
    {

        struct js_value element = itemat(js, &elements, i);
        unsigned int control = js->objects[element.number].data;
        char *name = html_getattribute(js->document, control, "name");
        char *id = html_getattribute(js->document, control, "id");

        if ((name && cstring_match(name, text)) || (id && cstring_match(id, text)))
        {

            movevalue(result, &element);

            return 1;

        }

    }

    return 0;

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

    for (i = 0; i < js->canvasopcount; i++)
    {

        if (js->canvasops[i].node != node)
            buffer_copy(&js->canvasops[kept++], &js->canvasops[i], sizeof (struct js_canvasop));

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

    if (child && isfragment(js, child))
    {

        while (js->document->nodes[child].first)
            placenode(js, parent, js->document->nodes[child].first, before);

    }

    else
    {

        placenode(js, parent, child, before);

    }

    runinserted(js);

}

static struct js_value templatecontent(struct js_engine *js, struct js_value *template)
{

    struct js_property *cached = findproperty(js, template->number, internstring(js, "@@content"));
    unsigned int fragment;
    unsigned int child;
    struct js_value content;

    if (cached)
        return copyvalue(&cached->value);

    fragment = html_createelement(js->document, "#document-fragment");

    for (child = js->document->nodes[js->objects[template->number].data].first; fragment && child; child = js->document->nodes[child].next)
        html_insert(js->document, fragment, html_clone(js->document, child, 1), 0);

    content = elementvalue(js, fragment);

    putproperty(js, template->number, internstring(js, "@@content"), &content);

    return copyvalue(&content);

}

static void measure(struct js_engine *js, unsigned int node, struct js_rect *rect)
{

    rect->x = 0;
    rect->y = 0;
    rect->w = 0;
    rect->h = 0;

    if (js->measure && node)
        js->measure(node, rect);

}

static int measured(struct js_engine *js, unsigned int node, char which)
{

    struct js_rect rect;

    measure(js, node, &rect);

    if (which == 'x')
        return rect.x;

    if (which == 'y')
        return rect.y;

    return (which == 'w') ? rect.w : rect.h;

}

static unsigned int equalnodes(struct js_engine *js, unsigned int a, unsigned int b)
{

    struct html_node *left = &js->document->nodes[a];
    struct html_node *right = &js->document->nodes[b];
    unsigned int x;
    unsigned int y;
    unsigned int i;

    if (left->type != right->type)
        return 0;

    if (left->type == HTML_NODE_TEXT || left->type == HTML_NODE_COMMENT)
        return left->length == right->length && buffer_match(html_getstring(js->document, left->text), html_getstring(js->document, right->text), left->length);

    if (!cstring_match(html_getstring(js->document, left->name), html_getstring(js->document, right->name)) || left->attributes != right->attributes)
        return 0;

    for (i = 0; i < left->attributes; i++)
    {

        struct html_attribute *attribute = &js->document->attributes[left->attribute + i];
        char *other = html_getattribute(js->document, b, html_getstring(js->document, attribute->name));

        if (!other || !cstring_match(other, html_getstring(js->document, attribute->value)))
            return 0;

    }

    for (x = left->first, y = right->first; x && y; x = js->document->nodes[x].next, y = js->document->nodes[y].next)
    {

        if (!equalnodes(js, x, y))
            return 0;

    }

    return !x && !y;

}

static unsigned int computedis(struct js_engine *js, unsigned int node, char *property, char *expected)
{

    char out[SELECTORSIZE];
    unsigned int length = (js->computed) ? js->computed(node, property, out, SELECTORSIZE - 1) : 0;

    out[length] = '\0';

    return length && cstring_match(out, expected);

}

static unsigned int isblanktext(struct js_engine *js, unsigned int node)
{

    char *text = html_getstring(js->document, js->document->nodes[node].text);
    unsigned int i;

    for (i = 0; i < js->document->nodes[node].length; i++)
    {

        if (!isspace(text[i]))
            return 0;

    }

    return 1;

}

static unsigned int withinnode(struct js_engine *js, unsigned int node, unsigned int root)
{

    for (node = js->document->nodes[node].parent; node; node = js->document->nodes[node].parent)
    {

        if (node == root)
            return 1;

    }

    return 0;

}

static unsigned int offsetparent(struct js_engine *js, unsigned int node)
{

    unsigned int parent;

    if (node == js->document->html || node == js->document->body || !isconnected(js, node) || computedis(js, node, "display", "none") || computedis(js, node, "position", "fixed"))
        return 0;

    for (parent = js->document->nodes[node].parent; parent && parent != js->document->body; parent = js->document->nodes[parent].parent)
    {

        unsigned int tag = js->document->nodes[parent].tag;

        if (!computedis(js, parent, "position", "static") && js->computed)
            return parent;

        if (tag == HTML_TAG_TD || tag == HTML_TAG_TH || tag == HTML_TAG_TABLE)
            return parent;

    }

    return js->document->body;

}

static unsigned int rectobject(struct js_engine *js, unsigned int node, unsigned int content)
{

    struct js_rect box;
    struct js_value rect = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
    unsigned int f;

    if (!rect.number)
        return 0;

    measure(js, node, &box);

    if (content)
    {

        box.x = 0;
        box.y = 0;

    }

    for (f = 0; f < RECTFIELDS; f++)
    {

        int number = (f == 0 || f == 4) ? box.x : (f == 1 || f == 5) ? box.y : (f == 2) ? box.w : (f == 3) ? box.h : (f == 6) ? box.x + box.w : box.y + box.h;
        struct js_value field = value(JS_NUMBER, number);

        putproperty(js, rect.number, internstring(js, rectfields[f]), &field);

    }

    addnative(js, rect.number, "toJSON", NATIVE_RECTJSON);

    return rect.number;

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
    struct js_value nothing = value(JS_NULL, 0);
    struct js_value name;
    struct js_value text;

    if (!created.number)
        return undefined();

    name = stringvalue(js, html_getstring(js->document, attribute->name));
    text = stringvalue(js, html_getstring(js->document, attribute->value));

    putproperty(js, created.number, internstring(js, "name"), &name);
    putproperty(js, created.number, internstring(js, "localName"), &name);
    putproperty(js, created.number, internstring(js, "value"), &text);
    putproperty(js, created.number, internstring(js, "namespaceURI"), &nothing);

    return created;

}

static struct js_value createdelement(struct js_engine *js, char *name)
{

    unsigned int node = html_createelement(js->document, name);
    struct js_value constructor = (node) ? customclass(js, node) : undefined();

    if (constructor.type == JS_OBJECT)
        upgradeelement(js, node, &constructor);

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

    return (prototype && prototype->value.type == JS_OBJECT) ? getproperty(js, &prototype->value, name) : undefined();

}

static unsigned int insvg(struct js_engine *js, unsigned int node)
{

    for (; node; node = js->document->nodes[node].parent)
    {

        char *name = html_getstring(js->document, js->document->nodes[node].name);

        if (js->document->nodes[node].type != HTML_NODE_ELEMENT)
            continue;

        if (cstring_match(name, "svg"))
            return 1;

        if (cstring_match(name, "foreignObject") || cstring_match(name, "foreignobject"))
            return 0;

    }

    return 0;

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
    unsigned int native = (kind == KIND_DOCUMENT) ? NATIVE_DOCUMENTTYPE : (kind == KIND_MAP) ? NATIVE_NEWMAP : (kind == KIND_SET) ? NATIVE_NEWSET : (kind == KIND_ARRAY) ? NATIVE_ARRAY : (kind == KIND_REGEX) ? NATIVE_REGEXP : (kind == KIND_PROMISE) ? NATIVE_PROMISE : 0;

    if (kind == KIND_ELEMENT)
        return elementprototype(js, js->objects[object].data);

    return (native) ? findproperty(js, js->natives[native], internstring(js, "prototype")) : 0;

}

static struct js_property *findchained(struct js_engine *js, unsigned int start, unsigned int name)
{

    struct js_object *object;

    for (object = &js->objects[start]; object; object = ((object->kind == KIND_PLAIN || object->kind == KIND_PROMISE || object->kind == KIND_ARRAY || object->kind == KIND_MAP || object->kind == KIND_SET || object->kind == KIND_ELEMENT) && object->parent) ? &js->objects[object->parent] : 0)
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

static unsigned int keyname(struct js_engine *js, struct js_value *key)
{

    return internstring(js, getstring(js, tostring(js, key)));

}

static unsigned int proxytrap(struct js_engine *js, struct js_value *proxy, char *name, struct call *call)
{

    struct js_property *handler = findproperty(js, proxy->number, internstring(js, "@@handler"));
    struct js_value trap;

    if (!handler || handler->value.type != JS_OBJECT)
        return 0;

    trap = getproperty(js, &handler->value, internstring(js, name));

    if (!isfunction(js, &trap))
        return 0;

    initcall(call, &trap, &handler->value);

    call->arguments[0] = proxytarget(js, proxy);
    call->count = 1;

    return 1;

}

static struct js_value proxyget(struct js_engine *js, struct js_value *proxy, unsigned int name)
{

    struct js_value target = proxytarget(js, proxy);
    struct call call;

    if (!proxytrap(js, proxy, "get", &call))
        return getproperty(js, &target, name);

    call.arguments[1] = value(JS_STRING, name);
    call.arguments[2] = copyvalue(proxy);
    call.count = 3;

    return callfunction(js, &call);

}

static void proxyset(struct js_engine *js, struct js_value *proxy, unsigned int name, struct js_value *newvalue)
{

    struct js_value target = proxytarget(js, proxy);
    struct call call;

    if (!proxytrap(js, proxy, "set", &call))
    {

        setproperty(js, &target, name, newvalue);

        return;

    }

    call.arguments[1] = value(JS_STRING, name);
    call.arguments[2] = copyvalue(newvalue);
    call.arguments[3] = copyvalue(proxy);
    call.count = 4;

    callfunction(js, &call);

}

static unsigned int proxyhas(struct js_engine *js, struct js_value *proxy, unsigned int name, unsigned int *handled)
{

    struct call call;
    struct js_value result;

    if (!proxytrap(js, proxy, "has", &call))
        return 0;

    handled[0] = 1;
    call.arguments[1] = value(JS_STRING, name);
    call.count = 2;
    result = callfunction(js, &call);

    return truthy(js, &result);

}

static unsigned int proxylength(struct js_engine *js, struct js_value *proxy)
{

    struct js_value length = proxyget(js, proxy, internstring(js, "length"));

    return (length.type == JS_NUMBER) ? (unsigned int)tonumber(js, &length) : 0;

}

static void proxypush(struct js_engine *js, struct js_value *proxy, struct js_value *item)
{

    proxyset(js, proxy, numberstring(js, proxylength(js, proxy)), item);

}

static void deleteproperty(struct js_engine *js, struct js_value *target, unsigned int name)
{

    struct call call;

    if (!isproxy(js, target))
    {

        removeproperty(js, target->number, name);

        return;

    }

    if (proxytrap(js, target, "deleteProperty", &call))
    {

        call.arguments[1] = value(JS_STRING, name);
        call.count = 2;

        callfunction(js, &call);

    }

    else
    {

        struct js_value inner = proxytarget(js, target);

        deleteproperty(js, &inner, name);

    }

}

static struct js_value proxykeys(struct js_engine *js, struct js_value *proxy, unsigned int values)
{

    struct js_value target = proxytarget(js, proxy);
    struct js_value keys;
    struct js_value result;
    struct call call;
    unsigned int i;

    if (!proxytrap(js, proxy, "ownKeys", &call))
    {

        keys = keysof(js, target.number, values & KEYS_ALL);

    }

    else if (values & KEYS_ALL)
    {

        keys = callfunction(js, &call);

    }

    else
    {

        struct js_value listed = callfunction(js, &call);

        keys = newarray(js);

        for (i = 0; i < lengthof(js, &listed) && !js->throwing; i++)
        {

            struct js_value key = itemat(js, &listed, i);
            unsigned int name = keyname(js, &key);
            unsigned int enumerable;
            struct call inner;

            if (getstring(js, name)[0] == '@' && getstring(js, name)[1] == '@')
                continue;

            if (proxytrap(js, proxy, "getOwnPropertyDescriptor", &inner))
            {

                struct js_value descriptor;
                struct js_value flag;

                inner.arguments[1] = value(JS_STRING, name);
                inner.count = 2;
                descriptor = callfunction(js, &inner);
                flag = (descriptor.type == JS_OBJECT) ? getproperty(js, &descriptor, internstring(js, "enumerable")) : undefined();
                enumerable = truthy(js, &flag);

            }

            else
            {

                struct js_property *property = (target.type == JS_OBJECT) ? findproperty(js, target.number, name) : 0;

                enumerable = property && isenumerable(js, property - js->properties);

            }

            if (enumerable)
                pusharray(js, &keys, &key);

        }

    }

    if (!(values & KEYS_VALUES))
        return keys;

    result = newarray(js);

    for (i = 0; i < lengthof(js, &keys); i++)
    {

        struct js_value key = itemat(js, &keys, i);
        struct js_value item = proxyget(js, proxy, keyname(js, &key));

        pusharray(js, &result, &item);

    }

    return result;

}

static struct js_value getproperty(struct js_engine *js, struct js_value *target, unsigned int name)
{

    char *text = getstring(js, name);
    struct js_object *object;
    struct js_property *property;
    struct js_value method;

    if (isproxy(js, target))
        return proxyget(js, target, name);

    if (target->type == JS_STRING)
    {

        if (cstring_match(text, "length"))
            return value(JS_NUMBER, unitcount(getstring(js, target->number), cstring_length(getstring(js, target->number))));

        if (cstring_match(text, "description") && issymboltext(getstring(js, target->number)))
            return value(JS_STRING, symboldescription(js, target->number));

        if (cstring_match(text, "toString") && issymboltext(getstring(js, target->number)))
            return value(JS_OBJECT, nativefor(js, NATIVE_SYMBOLTOSTRING));

        if (cstring_isdigit(text[0]))
        {

            unsigned int index = parseinteger(text);
            char *string = getstring(js, target->number);

            return (index < unitcount(string, cstring_length(string))) ? value(JS_STRING, unitslice(js, target->number, index, index + 1)) : undefined();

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

        if (cstring_match(text, "toExponential"))
            return value(JS_OBJECT, nativefor(js, NATIVE_TOEXPONENTIAL));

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

    if (cstring_match(text, "__proto__") && !findproperty(js, target->number, name))
    {

        unsigned int prototype = prototypeof(js, target);

        return (prototype) ? value(JS_OBJECT, prototype) : value(JS_NULL, 0);

    }

    switch (object->kind)
    {

    case KIND_ARRAY:
        if (cstring_match(text, "length"))
            return value(JS_NUMBER, object->data);

        if (cstring_match(text, "buffer") && typedof(js, target->number) && !findproperty(js, target->number, name))
            return objectvalue(typedbuffer(js, target));

        if (!cstring_isdigit(text[0]) && findmethod(js, arraymethods, ARRAYMETHODS, text).type == JS_OBJECT)
            return findmethod(js, arraymethods, ARRAYMETHODS, text);

        break;

    case KIND_ELEMENT:
        if (cstring_match(text, "nodeType"))
            return value(JS_NUMBER, (js->document->nodes[object->data].type == HTML_NODE_TEXT) ? 3 : (js->document->nodes[object->data].type == HTML_NODE_COMMENT) ? 8 : (isfragment(js, object->data)) ? 11 : 1);

        if (cstring_match(text, "isEqualNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ISEQUALNODE));

        if (cstring_match(text, "isSameNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ISSAMENODE));

        if (cstring_match(text, "before"))
            return value(JS_OBJECT, nativefor(js, NATIVE_BEFORE));

        if (cstring_match(text, "after"))
            return value(JS_OBJECT, nativefor(js, NATIVE_AFTER));

        if (cstring_match(text, "replaceWith"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REPLACEWITH));

        if (cstring_match(text, "cloneNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLONENODE));

        if (cstring_match(text, "contains"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CONTAINS));

        if (cstring_match(text, "parentNode") && object->data == js->document->html)
            return value(JS_OBJECT, js->documentobject);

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

        if (js->document->nodes[object->data].type == HTML_NODE_TEXT || js->document->nodes[object->data].type == HTML_NODE_COMMENT)
        {

            struct html_node *node = &js->document->nodes[object->data];

            if (cstring_match(text, "textContent") || cstring_match(text, "nodeValue") || cstring_match(text, "data") || cstring_match(text, "wholeText"))
                return value(JS_STRING, addstring(js, html_getstring(js->document, node->text), node->length));

            if (cstring_match(text, "length"))
                return value(JS_NUMBER, node->length);

            if (cstring_match(text, "nodeName"))
                return value(JS_STRING, internstring(js, (node->type == HTML_NODE_COMMENT) ? "#comment" : "#text"));

            if (cstring_match(text, "splitText"))
                return value(JS_OBJECT, nativefor(js, NATIVE_SPLITTEXT));

            if (cstring_match(text, "appendData"))
                return value(JS_OBJECT, nativefor(js, NATIVE_APPENDDATA));

            if (cstring_match(text, "insertData"))
                return value(JS_OBJECT, nativefor(js, NATIVE_INSERTDATA));

            if (cstring_match(text, "deleteData"))
                return value(JS_OBJECT, nativefor(js, NATIVE_DELETEDATA));

            if (cstring_match(text, "replaceData"))
                return value(JS_OBJECT, nativefor(js, NATIVE_REPLACEDATA));

            if (cstring_match(text, "substringData"))
                return value(JS_OBJECT, nativefor(js, NATIVE_SUBSTRINGDATA));

            if (cstring_match(text, "addEventListener"))
                return value(JS_OBJECT, nativefor(js, NATIVE_ADDEVENTLISTENER));

            if (cstring_match(text, "removeEventListener"))
                return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEEVENTLISTENER));

            if (cstring_match(text, "dispatchEvent"))
                return value(JS_OBJECT, nativefor(js, NATIVE_DISPATCHEVENT));

            if (cstring_match(text, "compareDocumentPosition"))
                return value(JS_OBJECT, nativefor(js, NATIVE_COMPAREPOSITION));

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

        if (cstring_match(text, "hasAttributes"))
            return value(JS_OBJECT, nativefor(js, NATIVE_HASATTRIBUTES));

        if (cstring_match(text, "setAttributeNS"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SETATTRIBUTENS));

        if (cstring_match(text, "getAttributeNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_GETATTRIBUTENODE));

        if (cstring_match(text, "removeAttributeNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEATTRIBUTENODE));

        if (cstring_match(text, "setAttributeNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SETATTRIBUTENODE));

        if (cstring_match(text, "getAttributeNS"))
            return value(JS_OBJECT, nativefor(js, NATIVE_GETATTRIBUTENS));

        if (cstring_match(text, "removeAttributeNS"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEATTRIBUTENS));

        if (cstring_match(text, "hasAttributeNS"))
            return value(JS_OBJECT, nativefor(js, NATIVE_HASATTRIBUTENS));

        if (cstring_match(text, "addEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ADDEVENTLISTENER));

        if (cstring_match(text, "removeEventListener"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEEVENTLISTENER));

        if (cstring_match(text, "namespaceURI") && js->document->nodes[object->data].type == HTML_NODE_ELEMENT)
            return value(JS_STRING, internstring(js, (insvg(js, object->data)) ? "http://www.w3.org/2000/svg" : "http://www.w3.org/1999/xhtml"));

        if (cstring_match(text, "localName") && js->document->nodes[object->data].type == HTML_NODE_ELEMENT)
            return stringvalue(js, html_getstring(js->document, js->document->nodes[object->data].name));

        if (cstring_match(text, "compareDocumentPosition"))
            return value(JS_OBJECT, nativefor(js, NATIVE_COMPAREPOSITION));

        if (cstring_match(text, "cssRules") && (js->document->nodes[object->data].tag == HTML_TAG_STYLE || js->document->nodes[object->data].tag == HTML_TAG_LINK))
            return objectvalue(cssrules(js, object->data));

        if ((cstring_match(text, "tagName") || cstring_match(text, "nodeName")) && js->document->nodes[object->data].type == HTML_NODE_ELEMENT && insvg(js, object->data))
            return stringvalue(js, html_getstring(js->document, js->document->nodes[object->data].name));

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

        if (object->data == js->document->html && cstring_match(text, "clientWidth"))
            return value(JS_NUMBER, js->viewwidth);

        if (object->data == js->document->html && cstring_match(text, "clientHeight"))
            return value(JS_NUMBER, js->viewheight);

        if (cstring_match(text, "offsetWidth") || cstring_match(text, "clientWidth") || cstring_match(text, "scrollWidth"))
            return value(JS_NUMBER, measured(js, object->data, 'w'));

        if (cstring_match(text, "offsetHeight") || cstring_match(text, "clientHeight") || cstring_match(text, "scrollHeight"))
            return value(JS_NUMBER, measured(js, object->data, 'h'));

        if (cstring_match(text, "offsetLeft"))
            return value(JS_NUMBER, measured(js, object->data, 'x'));

        if (cstring_match(text, "offsetTop"))
            return value(JS_NUMBER, measured(js, object->data, 'y'));

        if (cstring_match(text, "scrollTop") && (object->data == js->document->html || object->data == js->document->body) && !findproperty(js, target->number, name))
            return value(JS_NUMBER, js->scrolly);

        if ((cstring_match(text, "scrollTop") || cstring_match(text, "scrollLeft") || cstring_match(text, "clientTop") || cstring_match(text, "clientLeft")) && !findproperty(js, target->number, name))
            return value(JS_NUMBER, 0);

        if (cstring_match(text, "toggleAttribute"))
            return value(JS_OBJECT, nativefor(js, NATIVE_TOGGLEATTRIBUTE));

        if (cstring_match(text, "getContext"))
            return value(JS_OBJECT, nativefor(js, NATIVE_GETCONTEXT));

        if (js->document->nodes[object->data].tag == HTML_TAG_CANVAS && (cstring_match(text, "width") || cstring_match(text, "height")))
            return value(JS_NUMBER, attributenumber(js, object->data, text, (text[0] == 'w') ? 300 : 150));

        if (js->document->nodes[object->data].tag == HTML_TAG_IMG && cstring_match(text, "complete") && !findproperty(js, target->number, name))
            return value(JS_BOOLEAN, 1);

        if (js->document->nodes[object->data].tag == HTML_TAG_IMG && (cstring_match(text, "naturalWidth") || cstring_match(text, "naturalHeight")) && !findproperty(js, target->number, name))
            return value(JS_NUMBER, attributenumber(js, object->data, (text[7] == 'W') ? "width" : "height", 0));

        if (js->document->nodes[object->data].tag == HTML_TAG_IMG && cstring_match(text, "decode") && !findproperty(js, target->number, name))
            return value(JS_OBJECT, nativefor(js, NATIVE_RESOLVED));

        if (istag(js, object->data, "dialog") && (cstring_match(text, "showModal") || cstring_match(text, "show") || cstring_match(text, "close")) && !findproperty(js, target->number, name))
            return value(JS_OBJECT, nativefor(js, (cstring_match(text, "close")) ? NATIVE_DIALOGCLOSE : NATIVE_DIALOGSHOW));

        if (istag(js, object->data, "dialog") && cstring_match(text, "returnValue") && !findproperty(js, target->number, name))
            return stringvalue(js, "");

        if (js->document->nodes[object->data].tag == HTML_TAG_IMG && (cstring_match(text, "width") || cstring_match(text, "height")))
            return value(JS_NUMBER, attributenumber(js, object->data, text, (text[0] == 'w') ? measured(js, object->data, 'w') : measured(js, object->data, 'h')));

        if (js->document->nodes[object->data].tag == HTML_TAG_A && !findproperty(js, target->number, name) && html_getattribute(js->document, object->data, "href") && islocationfield(text))
            return linkpart(js, object->data, name);

        if (cstring_match(text, "attachShadow"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ATTACHSHADOW));

        if (cstring_match(text, "shadowRoot") && !findproperty(js, target->number, name))
            return (js->document->shadow[object->data] == HTML_SHADOW_HOST || findproperty(js, target->number, internstring(js, "@@shadow"))) ? value(JS_OBJECT, target->number) : value(JS_NULL, 0);

        if (cstring_match(text, "content") && js->document->nodes[object->data].type == HTML_NODE_ELEMENT && cstring_match(html_getstring(js->document, js->document->nodes[object->data].name), "template"))
            return templatecontent(js, target);

        if (cstring_match(text, "replaceChildren"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REPLACECHILDREN));

        if ((cstring_match(text, "sheet") || cstring_match(text, "ownerNode")) && (js->document->nodes[object->data].tag == HTML_TAG_STYLE || js->document->nodes[object->data].tag == HTML_TAG_LINK))
            return value(JS_OBJECT, target->number);

        if (cstring_match(text, "insertRule") && js->document->nodes[object->data].tag == HTML_TAG_STYLE)
            return value(JS_OBJECT, nativefor(js, NATIVE_INSERTRULE));

        if (cstring_match(text, "deleteRule") && js->document->nodes[object->data].tag == HTML_TAG_STYLE)
            return value(JS_OBJECT, nativefor(js, NATIVE_DELETERULE));

        if (cstring_match(text, "click"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLICK));

        if (cstring_match(text, "dispatchEvent"))
            return value(JS_OBJECT, nativefor(js, NATIVE_DISPATCHEVENT));

        if (cstring_match(text, "focus") || cstring_match(text, "blur"))
            return value(JS_OBJECT, nativefor(js, (cstring_match(text, "focus")) ? NATIVE_FOCUS : NATIVE_BLUR));

        if (cstring_match(text, "scrollIntoView"))
            return value(JS_OBJECT, nativefor(js, NATIVE_NOOP));

        if (cstring_match(text, "insertBefore"))
            return value(JS_OBJECT, nativefor(js, NATIVE_INSERTBEFORE));

        if (cstring_match(text, "removeChild"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVECHILD));

        if (cstring_match(text, "insertAdjacentHTML"))
            return value(JS_OBJECT, nativefor(js, NATIVE_INSERTADJACENTHTML));

        if (cstring_match(text, "innerHTML") || cstring_match(text, "outerHTML"))
            return innerhtml(js, object->data, text[0] == 'o');

        if (istemplate(js, object->data) && (cstring_match(text, "firstChild") || cstring_match(text, "lastChild") || cstring_match(text, "firstElementChild") || cstring_match(text, "lastElementChild")))
            return value(JS_NULL, 0);

        if (istemplate(js, object->data) && (cstring_match(text, "childNodes") || cstring_match(text, "children")))
            return newarray(js);

        if (istemplate(js, object->data) && cstring_match(text, "childElementCount"))
            return value(JS_NUMBER, 0);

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

            return copyvalue(&children);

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

        if (cstring_match(text, "firstElementChild") || cstring_match(text, "lastElementChild") || cstring_match(text, "nextElementSibling") || cstring_match(text, "previousElementSibling"))
        {

            unsigned int backwards = text[0] == 'p' || text[0] == 'l';
            unsigned int node = (text[0] == 'f') ? js->document->nodes[object->data].first : (text[0] == 'l') ? js->document->nodes[object->data].last : (text[0] == 'n') ? js->document->nodes[object->data].next : js->document->nodes[object->data].prev;

            while (node && (js->document->nodes[node].type != HTML_NODE_ELEMENT || html_isgenerated(js->document, node)))
                node = (backwards) ? js->document->nodes[node].prev : js->document->nodes[node].next;

            return elementvalue(js, node);

        }

        if (cstring_match(text, "childElementCount"))
        {

            unsigned int count = 0;
            unsigned int node;

            for (node = js->document->nodes[object->data].first; node; node = js->document->nodes[node].next)
            {

                if (js->document->nodes[node].type == HTML_NODE_ELEMENT && !html_isgenerated(js->document, node))
                    count++;

            }

            return value(JS_NUMBER, count);

        }

        if (cstring_match(text, "offsetParent"))
            return elementvalue(js, offsetparent(js, object->data));

        if (cstring_match(text, "getAttributeNames"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ATTRIBUTENAMES));

        if (cstring_match(text, "normalize"))
            return value(JS_OBJECT, nativefor(js, NATIVE_NORMALIZE));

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

            return copyvalue(&children);

        }

        {

            struct js_value found;

            if (formgetter(js, target, object->data, text, &found))
                return copyvalue(&found);

        }

        if (cstring_match(text, "textContent") || cstring_match(text, "innerText") || (cstring_match(text, "value") && js->document->nodes[object->data].tag == HTML_TAG_TEXTAREA) || (cstring_match(text, "text") && js->document->nodes[object->data].tag == HTML_TAG_SCRIPT))
            return textvalue(js, object->data);

        if (cstring_match(text, "value") && (js->document->nodes[object->data].tag == HTML_TAG_SELECT || (js->document->nodes[object->data].tag == HTML_TAG_OPTION && !html_getattribute(js->document, object->data, "value"))))
            return selectvalue(js, object->data);

        if (findreflection(js, target, text))
            return reflectedvalue(js, object->data, findreflection(js, target, text));

        if (attributename(text))
        {

            char *attribute = html_getattribute(js->document, object->data, attributename(text));
            unsigned int tag = js->document->nodes[object->data].tag;

            if (attribute && (cstring_match(text, "href") || cstring_match(text, "src")) && (tag == HTML_TAG_A || tag == HTML_TAG_IMG || tag == HTML_TAG_SCRIPT || tag == HTML_TAG_LINK))
                return value(JS_STRING, absoluteurl(js, internstring(js, attribute)));

            return (attribute) ? stringvalue(js, attribute) : value(JS_STRING, internstring(js, ""));

        }

        if (!findchained(js, target->number, name))
        {

            struct js_value found;

            if (formnamed(js, object->data, text, &found))
                return copyvalue(&found);

        }

        break;

    case KIND_DOCUMENT:
        if (cstring_match(text, "documentElement") || cstring_match(text, "firstChild") || cstring_match(text, "lastChild") || cstring_match(text, "firstElementChild") || cstring_match(text, "lastElementChild"))
            return elementvalue(js, js->document->html);

        if (cstring_match(text, "childNodes") || cstring_match(text, "children"))
        {

            struct js_value children = newarray(js);
            struct js_value root = elementvalue(js, js->document->html);

            if (root.type == JS_OBJECT)
                pusharray(js, &children, &root);

            return copyvalue(&children);

        }

        if (cstring_match(text, "childElementCount"))
            return value(JS_NUMBER, js->document->html != 0);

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

        if (cstring_match(text, "activeElement"))
            return elementvalue(js, (js->focusnode && isconnected(js, js->focusnode)) ? js->focusnode : js->document->body);

        if (cstring_match(text, "scrollingElement"))
            return elementvalue(js, js->document->html);

        if (cstring_match(text, "getSelection"))
            return value(JS_OBJECT, nativefor(js, NATIVE_GETSELECTION));

        if (cstring_match(text, "createRange"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATERANGE));

        if (cstring_match(text, "adoptNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_IDENTITY));

        if (cstring_match(text, "compatMode"))
            return stringvalue(js, "CSS1Compat");

        if (cstring_match(text, "doctype") && !findproperty(js, target->number, name))
        {

            struct js_value doctype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value html = stringvalue(js, "html");
            struct js_value empty = stringvalue(js, "");
            struct js_value type = value(JS_NUMBER, 10);

            if (!doctype.number)
                return undefined();

            putproperty(js, doctype.number, internstring(js, "name"), &html);
            putproperty(js, doctype.number, internstring(js, "nodeName"), &html);
            putproperty(js, doctype.number, internstring(js, "publicId"), &empty);
            putproperty(js, doctype.number, internstring(js, "systemId"), &empty);
            putproperty(js, doctype.number, internstring(js, "nodeType"), &type);
            putproperty(js, target->number, name, &doctype);

            return copyvalue(&doctype);

        }

        if (cstring_match(text, "characterSet") || cstring_match(text, "charset") || cstring_match(text, "inputEncoding"))
            return stringvalue(js, "UTF-8");

        if (cstring_match(text, "contentType"))
            return stringvalue(js, "text/html");

        if (cstring_match(text, "fonts") && !findproperty(js, target->number, name))
        {

            struct js_value fonts = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value loaded = stringvalue(js, "loaded");
            struct js_value zero = value(JS_NUMBER, 0);
            struct js_value ready;

            if (!fonts.number)
                return undefined();

            ready = promisevalue(js, PROMISE_FULFILLED, &fonts);

            putproperty(js, fonts.number, internstring(js, "status"), &loaded);
            putproperty(js, fonts.number, internstring(js, "size"), &zero);
            putproperty(js, fonts.number, internstring(js, "ready"), &ready);
            addnative(js, fonts.number, "check", NATIVE_YES);
            addnative(js, fonts.number, "load", NATIVE_RESOLVED);
            addnative(js, fonts.number, "add", NATIVE_NOOP);
            addnative(js, fonts.number, "delete", NATIVE_NOOP);
            addnative(js, fonts.number, "clear", NATIVE_NOOP);
            addnative(js, fonts.number, "forEach", NATIVE_NOOP);
            addnative(js, fonts.number, "addEventListener", NATIVE_NOOP);
            addnative(js, fonts.number, "removeEventListener", NATIVE_NOOP);
            putproperty(js, target->number, name, &fonts);

            return copyvalue(&fonts);

        }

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

        if (cstring_match(text, "createTreeWalker"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATEWALKER));

        if (cstring_match(text, "createNodeIterator"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATEITERATOR));

        if (cstring_match(text, "compareDocumentPosition"))
            return value(JS_OBJECT, nativefor(js, NATIVE_COMPAREPOSITION));

        if (cstring_match(text, "createEvent"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATEEVENT));

        if (cstring_match(text, "createDocumentFragment"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATEFRAGMENT));

        if (cstring_match(text, "importNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_IMPORTNODE));

        if (cstring_match(text, "readyState"))
            return value(JS_STRING, internstring(js, "complete"));

        if (cstring_match(text, "location"))
            return copyvalue(&findproperty(js, js->global, name)->value);

        if (cstring_match(text, "forms"))
            return namedcollection(js, 0, "form");

        if (cstring_match(text, "styleSheets"))
            return namedcollection(js, 0, "style, link[rel~=stylesheet]");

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

            for (node = 1; node < js->document->nodecount; node++)
            {

                char *named = (js->document->nodes[node].type == HTML_NODE_ELEMENT && !html_isgenerated(js->document, node)) ? html_getattribute(js->document, node, "name") : 0;

                if (named && cstring_match(named, text) && (cstring_match(html_getstring(js->document, js->document->nodes[node].name), "form") || js->document->nodes[node].tag == HTML_TAG_IMG))
                    return elementvalue(js, node);

            }

        }

        if (cstring_match(text, "createTextNode"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATETEXTNODE));

        if (cstring_match(text, "createComment"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CREATECOMMENT));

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

        if (cstring_match(text, "setTimeout"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SETTIMEOUT));

        if (cstring_match(text, "requestAnimationFrame"))
            return value(JS_OBJECT, nativefor(js, NATIVE_ANIMATIONFRAME));

        if (cstring_match(text, "scrollTo") || cstring_match(text, "scroll"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SCROLLTO));

        if (cstring_match(text, "scrollBy"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SCROLLBY));

        if (cstring_match(text, "scrollY") || cstring_match(text, "pageYOffset"))
            return value(JS_NUMBER, js->scrolly);

        if (cstring_match(text, "scrollX") || cstring_match(text, "pageXOffset"))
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

        if (cstring_match(text, "replace"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLASSREPLACE));

        if (cstring_match(text, "item"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLASSITEM));

        if (cstring_match(text, "forEach"))
            return value(JS_OBJECT, nativefor(js, NATIVE_CLASSFOREACH));

        if (cstring_match(text, "value") || cstring_match(text, "toString"))
        {

            char *list = html_getattribute(js->document, object->data, "class");

            if (text[0] == 't')
                return value(JS_OBJECT, nativefor(js, NATIVE_CLASSITEM));

            return (list) ? stringvalue(js, list) : value(JS_STRING, internstring(js, ""));

        }

        if (cstring_match(text, "length"))
            return value(JS_NUMBER, classword(js, object->data, -1, 0));

        if (cstring_isdigit(text[0]))
        {

            struct js_value word = undefined();

            classword(js, object->data, parseinteger(text), &word);

            return copyvalue(&word);

        }

        break;

    case KIND_ATTRIBUTES:
        {

            struct html_node *node = &js->document->nodes[object->data];
            unsigned int index;

            if (cstring_match(text, "length"))
                return value(JS_NUMBER, node->attributes);

            if (cstring_match(text, "getNamedItem") || cstring_match(text, "item"))
                return value(JS_OBJECT, nativefor(js, NATIVE_GETNAMEDITEM));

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

    case KIND_COMPUTED:
        if (cstring_match(text, "getPropertyValue"))
            return value(JS_OBJECT, nativefor(js, NATIVE_PROPERTYVALUE));

        {

            char property[SELECTORSIZE];
            unsigned int length = 0;
            unsigned int i;

            if (cstring_match(text, "cssFloat"))
                return computedvalue(js, object->data, "float");

            for (i = 0; text[i] && length + 2 < SELECTORSIZE; i++)
            {

                if (text[i] >= 'A' && text[i] <= 'Z')
                {

                    property[length++] = '-';
                    property[length++] = text[i] + 32;

                }

                else
                {

                    property[length++] = text[i];

                }

            }

            property[length] = '\0';

            return computedvalue(js, object->data, property);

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

        if (cstring_match(text, "getPropertyPriority"))
            return value(JS_OBJECT, nativefor(js, NATIVE_STYLEPRIORITY));

        if (cstring_match(text, "length") || cstring_isdigit(text[0]))
        {

            char *style = html_getattribute(js->document, object->data, "style");
            struct declaration entry;
            unsigned int count;

            entry.start = 0;
            entry.length = 0;
            count = styleentry(style, (text[0] == 'l') ? 0 : parseinteger(text), &entry);

            if (text[0] == 'l')
                return value(JS_NUMBER, count);

            return (entry.length) ? value(JS_STRING, addstring(js, style + entry.start, entry.length)) : undefined();

        }

        return getstyle(js, object->data, text);

    case KIND_STORAGE:
        if (cstring_match(text, "getItem"))
            return value(JS_OBJECT, nativefor(js, NATIVE_GETITEM));

        if (cstring_match(text, "setItem"))
            return value(JS_OBJECT, nativefor(js, NATIVE_SETITEM));

        if (cstring_match(text, "removeItem"))
            return value(JS_OBJECT, nativefor(js, NATIVE_REMOVEITEM));

        if (cstring_match(text, "key"))
            return value(JS_OBJECT, nativefor(js, NATIVE_STORAGEKEY));

        if (cstring_match(text, "clear"))
            return value(JS_OBJECT, nativefor(js, NATIVE_STORAGECLEAR));

        if (cstring_match(text, "length") && !findproperty(js, target->number, name))
            return value(JS_NUMBER, storagekey(js, target->number, -1, 0));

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
        property = findproperty(js, target->number, name);

        return (property) ? copyvalue(&property->value) : value(JS_OBJECT, nativefor(js, NATIVE_NOOP));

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

        if (cstring_match(text, "toString") && !findproperty(js, target->number, name))
            return value(JS_OBJECT, nativefor(js, NATIVE_TOSTRING));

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
            hideproperty(js, prototype.number, internstring(js, "constructor"));
            putproperty(js, target->number, name, &prototype);

            return copyvalue(&prototype);

        }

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

    if (!property)
    {

        struct js_property *prototype = builtinprototype(js, target->number);

        if (prototype && prototype->value.type == JS_OBJECT && prototype->value.number)
            property = findchained(js, prototype->value.number, name);

    }

    if (!property && js->objects[target->number].kind == KIND_FUNCTION && text[0] != '@')
    {

        struct js_property *inherited = findproperty(js, target->number, internstring(js, "@@proto"));

        if (inherited && inherited->value.type == JS_OBJECT && inherited->value.number != target->number && js->depth < DEPTHLIMIT)
        {

            struct js_value parent = objectvalue(inherited->value.number);
            struct js_value found;

            js->depth++;
            found = getproperty(js, &parent, name);
            js->depth--;

            return copyvalue(&found);

        }

    }

    if (property)
    {

        struct js_value *found = &property->value;

        if (found->type == JS_OBJECT && js->objects[found->number].kind == KIND_GETTER)
        {

            struct js_value getter = value(JS_OBJECT, js->objects[found->number].data);

            if (!js->objects[found->number].data)
                return undefined();

            return callwith(js, &getter, target);

        }

        return readbinding(js, &property->value);

    }

    if (cstring_match(text, "hasOwnProperty"))
        return value(JS_OBJECT, nativefor(js, NATIVE_HASOWNPROPERTY));

    if (cstring_match(text, "propertyIsEnumerable"))
        return value(JS_OBJECT, nativefor(js, NATIVE_ENUMERABLE));

    if (cstring_match(text, "isPrototypeOf"))
        return value(JS_OBJECT, nativefor(js, NATIVE_ISPROTOTYPEOF));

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

static void copyproperties(struct js_engine *js, struct js_value *to, struct js_value *from, unsigned int assign)
{

    unsigned int count = 0;
    unsigned int property;

    for (property = js->objects[from->number].property; property; property = js->properties[property].next)
        count++;

    while (count--)
    {

        struct js_value item;
        unsigned int i;

        property = js->objects[from->number].property;

        for (i = 0; i < count; i++)
            property = js->properties[property].next;

        if (getstring(js, js->properties[property].name)[0] == '@' && getstring(js, js->properties[property].name)[1] == '@')
            continue;

        if (js->properties[property].value.type == JS_OBJECT && js->objects[js->properties[property].value.number].kind == KIND_GETTER)
            item = getproperty(js, from, js->properties[property].name);
        else
            item = copyvalue(&js->properties[property].value);

        if (assign)
            setproperty(js, to, js->properties[property].name, &item);
        else
            putproperty(js, to->number, js->properties[property].name, &item);

    }

}

static unsigned int callsetter(struct js_engine *js, struct js_value *target, unsigned int name, struct js_value *newvalue)
{

    unsigned int current;

    for (current = target->number; current; current = (js->objects[current].kind == KIND_PLAIN || js->objects[current].kind == KIND_ELEMENT) ? js->objects[current].parent : 0)
    {

        struct js_property *property = findproperty(js, current, name);
        struct js_value setter;
        struct call call;

        if (!property)
            continue;

        if (property->value.type != JS_OBJECT || js->objects[property->value.number].kind != KIND_GETTER)
            return 0;

        if (!js->objects[property->value.number].parent)
        {

            unsigned int getter = js->objects[property->value.number].data;

            return !(getter && js->objects[getter].kind == KIND_NATIVE && js->objects[getter].data == NATIVE_DOMGETTER);

        }

        setter = value(JS_OBJECT, js->objects[property->value.number].parent);
        initcall(&call, &setter, target);
        call.arguments[0] = copyvalue(newvalue);

        call.count = 1;

        callfunction(js, &call);

        return 1;

    }

    return 0;

}

static void selectoption(struct js_engine *js, unsigned int select, char *wanted)
{

    unsigned int node;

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
            setattribute(js, node, "selected", "");
        else
            removeattribute(js, node, "selected");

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

    js->cookielines = (js->cookielines) ? concat(js, concat(js, js->cookielines, internstring(js, "\n")), addstring(js, line, length)) : addstring(js, line, length);

}

static void setprototype(struct js_engine *js, struct js_value *target, struct js_value *prototype)
{

    if (target->type == JS_OBJECT && (js->objects[target->number].kind == KIND_PLAIN || js->objects[target->number].kind == KIND_ARRAY))
        js->objects[target->number].parent = (prototype->type == JS_OBJECT) ? (unsigned int)prototype->number : 0;

    if (target->type == JS_OBJECT && js->objects[target->number].kind == KIND_PLAIN && prototype->type == JS_NULL)
    {

        struct js_value yes = value(JS_BOOLEAN, 1);

        putproperty(js, target->number, internstring(js, "@@nullproto"), &yes);

    }

    if (target->type == JS_OBJECT && js->objects[target->number].kind == KIND_FUNCTION && prototype->type == JS_OBJECT)
        putproperty(js, target->number, internstring(js, "@@proto"), prototype);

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

    if (isproxy(js, target))
    {

        proxyset(js, target, name, newvalue);

        return;

    }

    object = &js->objects[target->number];

    if (callsetter(js, target, name, newvalue))
        return;

    if ((newvalue->type == JS_OBJECT || newvalue->type == JS_NULL) && cstring_match(getstring(js, name), "__proto__") && !findproperty(js, target->number, name))
    {

        setprototype(js, target, newvalue);

        return;

    }

    if (object->kind == KIND_DOCUMENT && cstring_match(getstring(js, name), "cookie"))
    {

        writecookie(js, getstring(js, tostring(js, newvalue)));

        return;

    }

    if (object->kind == KIND_PLAIN && findproperty(js, target->number, internstring(js, "@@frozen")))
        return;

    if ((object->kind == KIND_PLAIN || object->kind == KIND_ARRAY) && !findproperty(js, target->number, name) && findproperty(js, target->number, internstring(js, "@@noextend")))
        return;

    if (object->kind == KIND_DATASET)
    {

        char attribute[SELECTORSIZE + 5];

        buffer_copy(attribute, "data-", 5);
        stylename(getstring(js, name), attribute + 5);
        setattribute(js, object->data, attribute, getstring(js, tostring(js, newvalue)));

        js->changed++;

        return;

    }

    if (object->kind == KIND_STYLE)
    {

        if (cstring_match(getstring(js, name), "cssText"))
        {

            setattribute(js, object->data, "style", getstring(js, tostring(js, newvalue)));

            js->changed++;

        }

        else
        {

            setstyle(js, object->data, getstring(js, name), getstring(js, tostring(js, newvalue)), 0);

        }

        return;

    }

    if (object->kind == KIND_DOCUMENT && cstring_match(getstring(js, name), "title"))
    {

        struct js_value title = query(js, 0, "title", 0);

        if (title.type == JS_OBJECT)
            replacechildren(js, js->objects[title.number].data, getstring(js, tostring(js, newvalue)), 0);

        return;

    }

    if (object->kind == KIND_ELEMENT && cstring_match(getstring(js, name), "innerHTML"))
    {

        char *source = getstring(js, tostring(js, newvalue));

        replacechildren(js, object->data, source, 1);

        js->changed++;

        return;

    }

    if (object->kind == KIND_ELEMENT && cstring_match(getstring(js, name), "innerText") && js->document->nodes[object->data].type == HTML_NODE_ELEMENT && js->document->nodes[object->data].tag != HTML_TAG_TEXTAREA)
    {

        char *text = getstring(js, tostring(js, newvalue));
        unsigned int markup = internstring(js, "");
        unsigned int start = 0;
        unsigned int i;

        for (i = 0; text[i]; i++)
        {

            char *entity = (text[i] == '&') ? "&amp;" : (text[i] == '<') ? "&lt;" : (text[i] == '>') ? "&gt;" : (text[i] == '\n') ? "<br>" : 0;

            if (!entity)
                continue;

            markup = concat(js, concat(js, markup, addstring(js, text + start, i - start)), internstring(js, entity));
            text = getstring(js, tostring(js, newvalue));
            start = i + 1;

        }

        markup = concat(js, markup, addstring(js, text + start, i - start));

        replacechildren(js, object->data, getstring(js, markup), 1);

        js->changed++;

        return;

    }

    if (object->kind == KIND_ELEMENT && ((cstring_match(getstring(js, name), "value") && js->document->nodes[object->data].tag == HTML_TAG_TEXTAREA) || cstring_match(getstring(js, name), "textContent") || cstring_match(getstring(js, name), "innerText") || (cstring_match(getstring(js, name), "text") && js->document->nodes[object->data].tag == HTML_TAG_SCRIPT) || ((js->document->nodes[object->data].type == HTML_NODE_TEXT || js->document->nodes[object->data].type == HTML_NODE_COMMENT) && (cstring_match(getstring(js, name), "nodeValue") || cstring_match(getstring(js, name), "data")))))
    {

        replacechildren(js, object->data, getstring(js, tostring(js, newvalue)), 0);

        js->changed++;

        return;

    }

    if (object->kind == KIND_ELEMENT && js->document->nodes[object->data].tag == HTML_TAG_CANVAS && (cstring_match(getstring(js, name), "width") || cstring_match(getstring(js, name), "height")))
    {

        setattribute(js, object->data, getstring(js, name), getstring(js, tostring(js, newvalue)));
        dropcanvas(js, object->data);

        js->changed++;

        return;

    }

    if (object->kind == KIND_ELEMENT && js->document->nodes[object->data].tag == HTML_TAG_IMG && (cstring_match(getstring(js, name), "width") || cstring_match(getstring(js, name), "height")))
    {

        setattribute(js, object->data, getstring(js, name), getstring(js, tostring(js, newvalue)));

        js->changed++;

        return;

    }

    if (object->kind == KIND_ELEMENT && js->document->nodes[object->data].tag == HTML_TAG_SELECT && cstring_match(getstring(js, name), "selectedIndex"))
    {

        setselectedindex(js, object->data, (int)tonumber(js, newvalue));

        return;

    }

    if (object->kind == KIND_ELEMENT && js->document->nodes[object->data].tag == HTML_TAG_SELECT && cstring_match(getstring(js, name), "value"))
    {

        selectoption(js, object->data, getstring(js, tostring(js, newvalue)));

        js->changed++;

        return;

    }

    if (object->kind == KIND_ELEMENT && findreflection(js, target, getstring(js, name)))
    {

        setreflected(js, object->data, findreflection(js, target, getstring(js, name)), newvalue);

        return;

    }

    if (object->kind == KIND_ELEMENT && attributename(getstring(js, name)))
    {

        setattribute(js, object->data, attributename(getstring(js, name)), getstring(js, tostring(js, newvalue)));

        js->changed++;

        return;

    }

    if (object->kind == KIND_ARRAY && cstring_match(getstring(js, name), "length"))
    {

        unsigned int length = tonumber(js, newvalue);
        unsigned int previous = 0;
        unsigned int property;

        if (length >= object->data)
        {

            object->data = length;

            return;

        }

        for (property = object->property; property; property = js->properties[property].next)
        {

            int index = indexof(getstring(js, js->properties[property].name));

            if (index >= 0 && (unsigned int)index >= length)
            {

                if (previous)
                    js->properties[previous].next = js->properties[property].next;
                else
                    object->property = js->properties[property].next;

                continue;

            }

            previous = property;

        }

        object->data = length;

        return;

    }

    if (object->kind == KIND_ARRAY && cstring_isdigit(getstring(js, name)[0]))
    {

        unsigned int index = parseinteger(getstring(js, name));
        unsigned int type = (object->parent) ? typedof(js, target->number) : 0;

        if (type)
        {

            struct js_value coerced = numbervalue(typedcoerce(type, toreal(js, newvalue)));

            if (index < object->data)
                putproperty(js, target->number, name, &coerced);

            return;

        }

        if (index >= object->data)
            object->data = index + 1;

    }

    putproperty(js, target->number, name, newvalue);

}

static struct js_value readbinding(struct js_engine *js, struct js_value *value)
{

    unsigned int depth;

    for (depth = 0; depth < BINDINGDEPTH && value->type == JS_OBJECT && js->objects[value->number].kind == KIND_BINDING; depth++)
    {

        struct js_property *property = findproperty(js, js->objects[value->number].parent, js->objects[value->number].data);

        if (!property)
            return undefined();

        value = &property->value;

    }

    return (value->type == JS_OBJECT && js->objects[value->number].kind == KIND_BINDING) ? undefined() : copyvalue(value);

}

static unsigned int findscope(struct js_engine *js, unsigned int scope, unsigned int name)
{

    while (scope)
    {

        if (findproperty(js, scope, name))
            return scope;

        if (js->objects[scope].kind == KIND_WITH && !(getstring(js, name)[0] == '@' || cstring_match(getstring(js, name), "this") || cstring_match(getstring(js, name), "arguments") || cstring_match(getstring(js, name), "new.target") || cstring_match(getstring(js, name), "super")))
        {

            struct js_value target = objectvalue(js->objects[scope].data);

            if (hasproperty(js, &target, name))
                return scope;

        }

        scope = js->objects[scope].parent;

    }

    return 0;

}

static struct js_value lookup(struct js_engine *js, unsigned int scope, unsigned int name)
{

    char *text = getstring(js, name);
    unsigned int found = findscope(js, scope, name);

    if (found && js->objects[found].kind == KIND_WITH && !findproperty(js, found, name))
    {

        struct js_value target = objectvalue(js->objects[found].data);

        return getproperty(js, &target, name);

    }

    if (found)
        return readbinding(js, &findproperty(js, found, name)->value);


    if (cstring_match(text, "undefined"))
        return undefined();

    if (cstring_match(text, "null"))
        return value(JS_NULL, 0);

    if (cstring_match(text, "true") || cstring_match(text, "false"))
        return value(JS_BOOLEAN, cstring_match(text, "true"));

    if (cstring_match(text, "this"))
        return value(JS_OBJECT, js->global);

    {

        struct js_value global = value(JS_OBJECT, js->global);
        struct js_value property = getproperty(js, &global, name);

        if (property.type != JS_UNDEFINED)
            return property;

    }

    {

        unsigned int node;

        for (node = 1; node < js->document->nodecount; node++)
        {

            char *id = (js->document->nodes[node].type == HTML_NODE_ELEMENT) ? html_getattribute(js->document, node, "id") : 0;

            if (id && cstring_match(id, text) && topnode(js, node) == js->document->html)
                return elementvalue(js, node);

        }

    }

    throwerror(js, NATIVE_REFERENCEERROR, "Variable is not defined");

    return undefined();

}

static void assignname(struct js_engine *js, unsigned int scope, unsigned int name, struct js_value *newvalue)
{

    unsigned int found = findscope(js, scope, name);

    if (found && js->objects[found].kind == KIND_WITH && !findproperty(js, found, name))
    {

        struct js_value target = objectvalue(js->objects[found].data);

        setproperty(js, &target, name, newvalue);

        return;

    }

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
    case NODE_WITH:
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
        call->function = copyvalue(function);

    if (self)
        call->self = copyvalue(self);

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

    if (isproxy(js, array))
        return proxylength(js, array);

    return (array->type == JS_OBJECT && js->objects[array->number].kind == KIND_ARRAY) ? js->objects[array->number].data : 0;

}

static unsigned int isholed(struct js_engine *js, struct js_value *array, unsigned int index)
{

    return array->type == JS_OBJECT && js->objects[array->number].kind == KIND_ARRAY && !typedof(js, array->number) && !findproperty(js, array->number, numberstring(js, index));

}

static int findentry(struct js_engine *js, struct js_value *entries, struct js_value *key)
{

    unsigned int i;

    for (i = 0; i < lengthof(js, entries); i += 2)
    {

        struct js_value item = itemat(js, entries, i);

        if (strictequal(js, &item, key) || (item.type == JS_NUMBER && key->type == JS_NUMBER && number_isnan(item.real) && number_isnan(key->real)))
            return i;

    }

    return -1;

}

static unsigned int containsitem(struct js_engine *js, struct js_value *list, struct js_value *key)
{

    unsigned int i;

    for (i = 0; i < lengthof(js, list); i++)
    {

        struct js_value item = itemat(js, list, i);

        if (strictequal(js, &item, key) || (item.type == JS_NUMBER && key->type == JS_NUMBER && number_isnan(item.real) && number_isnan(key->real)))
            return 1;

    }

    return 0;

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

static struct js_value drain(struct js_engine *js, struct js_value *source)
{

    struct js_value maker = getproperty(js, source, internstring(js, "@@iterator"));
    struct js_value iterator;
    struct js_value next;
    struct js_value result;
    unsigned int count;

    if (isfunction(js, &maker))
    {

        iterator = callwith(js, &maker, source);

        if (iterator.type != JS_OBJECT || js->objects[iterator.number].kind == KIND_ARRAY)
            return iterator;

    }

    else
    {

        iterator = copyvalue(source);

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

    result = copyvalue(source);

    if (kind == KIND_PROXY && isarray(js, source))
    {

        unsigned int length = lengthof(js, source);

        result = newarray(js);

        for (i = 0; i < length && !js->throwing; i++)
        {

            struct js_value item = itemat(js, source, i);

            pusharray(js, &result, &item);

        }

        return result;

    }

    if (source->type == JS_STRING)
    {

        unsigned int text = source->number;
        unsigned int start = 0;

        result = newarray(js);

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

    if (kind == KIND_CLASSLIST)
    {

        unsigned int owner = js->objects[source->number].data;
        unsigned int count = classword(js, owner, -1, 0);

        result = newarray(js);

        for (i = 0; i < count; i++)
        {

            struct js_value word = undefined();

            classword(js, owner, i, &word);
            pusharray(js, &result, &word);

        }

        return result;

    }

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

            item = copyvalue(&pair);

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
        each.arguments[each.count++] = copyvalue(extra);

    each.arguments[each.count++] = copyvalue(&item);
    each.arguments[each.count++] = value(JS_NUMBER, index);

    each.arguments[each.count++] = copyvalue(array);

    return callfunction(js, &each);

}

static int indexof(char *name)
{

    int index = 0;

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

    if (values & KEYS_VALUES)
        item = readbinding(js, &js->properties[property].value);
    else
        item = value(JS_STRING, js->properties[property].name);

    pusharray(js, result, &item);

}

static struct js_value keysof(struct js_engine *js, unsigned int object, unsigned int values)
{

    struct js_value self = value(JS_OBJECT, object);
    struct js_value result;
    unsigned int count = 0;
    int last = -1;
    unsigned int property;
    unsigned int i;

    if (isproxy(js, &self))
        return proxykeys(js, &self, values);

    result = newarray(js);

    if (js->objects[object].kind == KIND_DATASET)
    {

        struct html_node *node = &js->document->nodes[js->objects[object].data];

        for (i = 0; i < node->attributes; i++)
        {

            struct html_attribute *attribute = &js->document->attributes[node->attribute + i];
            char *name = html_getstring(js->document, attribute->name);
            char key[SELECTORSIZE];
            unsigned int length = 0;
            unsigned int j;
            struct js_value item;

            if (!buffer_match(name, "data-", 5))
                continue;

            for (j = 5; name[j] && length + 1 < SELECTORSIZE; j++)
            {

                if (name[j] == '-' && name[j + 1] >= 'a' && name[j + 1] <= 'z')
                    key[length++] = name[++j] - 32;
                else
                    key[length++] = name[j];

            }

            key[length] = '\0';
            item = (values) ? stringvalue(js, html_getstring(js->document, attribute->value)) : stringvalue(js, key);

            pusharray(js, &result, &item);

        }

        return result;

    }

    for (property = js->objects[object].property; property; property = js->properties[property].next)
        count++;

    while (1)
    {

        int least = -1;
        unsigned int found = 0;

        for (property = js->objects[object].property; property; property = js->properties[property].next)
        {

            int index = indexof(getstring(js, js->properties[property].name));

            if (!(values & KEYS_ALL) && !isenumerable(js, property))
                continue;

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

    for (i = count; i > 0; i--)
    {

        unsigned int position;
        char *name;

        property = js->objects[object].property;

        for (position = 1; position < i; position++)
            property = js->properties[property].next;

        name = getstring(js, js->properties[property].name);

        if (indexof(name) >= 0 || (name[0] == '@' && name[1] == '@') || (!(values & KEYS_ALL) && !isenumerable(js, property)))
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
        order.arguments[0] = copyvalue(a);
        order.arguments[1] = copyvalue(b);

        order.count = 2;
        result = callfunction(js, &order);
        difference = toreal(js, &result);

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

static unsigned int isjsonsymbol(struct js_engine *js, struct js_value *item)
{

    return item->type == JS_STRING && buffer_match(getstring(js, item->number), "@@symbol(", 9);

}

static void jsonprepare(struct output *output, struct js_value *holder, struct js_value *key, struct js_value *item)
{

    struct js_engine *js = output->js;

    if (item->type == JS_OBJECT && js->objects[item->number].kind == KIND_PLAIN)
    {

        struct js_value method = getproperty(js, item, internstring(js, "toJSON"));

        if (isfunction(js, &method))
        {

            struct js_value json = callargument(js, &method, item, key);

            movevalue(item, &json);

        }

    }

    if (isfunction(js, output->replacer))
    {

        struct call call;
        struct js_value replaced;

        initcall(&call, output->replacer, holder);

        call.arguments[0] = copyvalue(key);
        call.arguments[1] = copyvalue(item);
        call.count = 2;
        replaced = callfunction(js, &call);

        movevalue(item, &replaced);

    }

}

static void stringify(struct output *output, struct js_value *item, unsigned int depth)
{

    struct js_engine *js = output->js;
    unsigned int i;

    if (output->full || output->cyclic)
        return;

    if (isfunction(js, item) || item->type == JS_UNDEFINED || isjsonsymbol(js, item) || (item->type == JS_NUMBER && !number_isfinite(item->real)))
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

    for (i = 0; i < depth; i++)
    {

        if (output->path[i] == item->number)
        {

            output->cyclic = 1;

            return;

        }

    }

    output->path[depth] = item->number;

    if (isarray(js, item))
    {

        unsigned int length = lengthof(js, item);

        put(output, "[", 1);

        for (i = 0; i < length; i++)
        {

            struct js_value element = itemat(js, item, i);
            struct js_value index = value(JS_STRING, numberstring(js, i));

            jsonprepare(output, item, &index, &element);

            if (i)
                put(output, ",", 1);

            putindent(output, depth + 1);
            stringify(output, &element, depth + 1);

        }

        if (length)
            putindent(output, depth);

        put(output, "]", 1);

        return;

    }

    {

        struct js_value keys = (output->replacer->type == JS_OBJECT && isarray(js, output->replacer)) ? copyvalue(output->replacer) : keysof(js, item->number, 0);
        unsigned int written = 0;

        put(output, "{", 1);

        for (i = 0; i < lengthof(js, &keys); i++)
        {

            struct js_value key = itemat(js, &keys, i);
            struct js_value name = value(JS_STRING, internstring(js, getstring(js, tostring(js, &key))));
            struct js_value element;

            if (keys.number == output->replacer->number && !findproperty(js, item->number, name.number))
                continue;

            element = getproperty(js, item, name.number);

            jsonprepare(output, item, &name, &element);

            if (isfunction(js, &element) || element.type == JS_UNDEFINED || isjsonsymbol(js, &element))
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

static struct js_value jsonstringify(struct js_engine *js, struct js_value *item, struct js_value *replacer, struct js_value *gap)
{

    struct output output;
    unsigned int path[JSONDEPTH];
    struct js_value root;

    output.js = js;
    output.data = js->text;
    output.count = 0;
    output.size = JS_TEXTSIZE;
    output.full = 0;
    output.gap = "          ";
    output.gaplength = 0;
    output.cyclic = 0;
    output.path = path;
    output.replacer = replacer;

    movevalue(&root, item);

    {

        struct js_value holder = (isfunction(js, replacer)) ? value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0)) : undefined();
        struct js_value empty = value(JS_STRING, internstring(js, ""));

        if (holder.type == JS_OBJECT && holder.number)
            putproperty(js, holder.number, empty.number, item);

        jsonprepare(&output, &holder, &empty, &root);

    }

    if (root.type == JS_UNDEFINED || isfunction(js, &root) || isjsonsymbol(js, &root))
        return undefined();

    if (gap->type == JS_NUMBER)
        output.gaplength = (gap->number < 0) ? 0 : (gap->number > 10) ? 10 : gap->number;

    if (gap->type == JS_STRING)
    {

        output.gap = getstring(js, gap->number);
        output.gaplength = cstring_length(output.gap);
        output.gaplength = (output.gaplength > 10) ? 10 : output.gaplength;

    }

    stringify(&output, &root, 0);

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

static int jsonhex(char *text)
{

    int codepoint = 0;
    unsigned int i;

    for (i = 0; i < 4; i++)
    {

        int digit = hexdigit(text[i]);

        if (digit < 0)
            return -1;

        codepoint = codepoint * 16 + digit;

    }

    return codepoint;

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

            if (js->stringcount + 6 >= JS_STRINGSIZE)
            {

                reader->failed = 1;

                return undefined();

            }

            if (next == '\\' && text[reader->offset] == 'u')
            {

                int codepoint = jsonhex(text + reader->offset + 1);

                if (codepoint < 0)
                {

                    reader->failed = 1;

                    return undefined();

                }

                reader->offset += 5;

                if (codepoint >= 0xD800 && codepoint < 0xDC00 && text[reader->offset] == '\\' && text[reader->offset + 1] == 'u')
                {

                    int low = jsonhex(text + reader->offset + 2);

                    if (low >= 0xDC00 && low < 0xE000)
                    {

                        codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);
                        reader->offset += 6;

                    }

                }

                js->stringcount += utf8_write(js->strings + js->stringcount, 4, codepoint);

                continue;

            }

            if (next == '\\' && text[reader->offset])
            {

                next = text[reader->offset++];
                next = (next == 'n') ? '\n' : (next == 't') ? '\t' : (next == 'r') ? '\r' : (next == 'b') ? '\b' : (next == 'f') ? '\f' : next;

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

        unsigned int start = reader->offset;

        reader->offset++;

        while (cstring_isdigit(text[reader->offset]) || text[reader->offset] == '.' || text[reader->offset] == 'e' || text[reader->offset] == 'E' || ((text[reader->offset] == '+' || text[reader->offset] == '-') && (text[reader->offset - 1] == 'e' || text[reader->offset - 1] == 'E')))
            reader->offset++;

        return numbervalue(literalreal(text + start, reader->offset - start));

    }

    reader->failed = 1;

    return undefined();

}

static void jsonrevive(struct js_engine *js, struct js_value *holder, struct js_value *name, struct js_value *reviver, unsigned int depth, struct js_value *result)
{

    struct js_value current = getproperty(js, holder, name->number);
    struct js_value returned;
    struct call call;

    if (current.type == JS_OBJECT && !isfunction(js, &current) && depth < JSONDEPTH)
    {

        unsigned int i;

        if (isarray(js, &current))
        {

            for (i = 0; i < lengthof(js, &current); i++)
            {

                struct js_value index = value(JS_STRING, internstring(js, getstring(js, numberstring(js, i))));
                struct js_value revived;

                jsonrevive(js, &current, &index, reviver, depth + 1, &revived);
                setitem(js, &current, i, &revived);

            }

        }

        else
        {

            struct js_value keys = keysof(js, current.number, 0);

            for (i = 0; i < lengthof(js, &keys); i++)
            {

                struct js_value key = itemat(js, &keys, i);
                struct js_value revived;

                jsonrevive(js, &current, &key, reviver, depth + 1, &revived);

                if (revived.type == JS_UNDEFINED)
                    deleteproperty(js, &current, key.number);
                else
                    putproperty(js, current.number, key.number, &revived);

            }

        }

    }

    initcall(&call, reviver, holder);

    call.arguments[0] = copyvalue(name);
    call.arguments[1] = copyvalue(&current);
    call.count = 2;
    returned = callfunction(js, &call);

    movevalue(result, &returned);

}

static struct js_value matchresult(struct js_engine *js, struct regexp *re)
{

    struct js_value result = newarray(js);
    struct js_value index = value(JS_NUMBER, unitcount(re->text, re->captures[0].start));
    unsigned int i;

    for (i = 0; i < re->groups; i++)
    {

        struct js_value item = (re->captures[i].start >= 0) ? value(JS_STRING, addstring(js, re->text + re->captures[i].start, re->captures[i].end - re->captures[i].start)) : undefined();

        pusharray(js, &result, &item);

    }

    if (result.type == JS_OBJECT)
        putproperty(js, result.number, internstring(js, "index"), &index);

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

static unsigned int expandreplacement(struct js_engine *js, struct regexp *re, struct js_value *replacement, unsigned int result)
{

    char *text;
    unsigned int i;
    unsigned int start = 0;

    if (isfunction(js, replacement))
    {

        struct call call;
        struct js_value returned;

        initcall(&call, replacement, 0);

        for (i = 0; i < re->groups && call.count < ARGUMENTS - 2; i++)
            call.arguments[call.count++] = (re->captures[i].start >= 0) ? value(JS_STRING, addstring(js, re->text + re->captures[i].start, re->captures[i].end - re->captures[i].start)) : undefined();

        call.arguments[call.count++] = value(JS_NUMBER, unitcount(re->text, re->captures[0].start));
        call.arguments[call.count++] = value(JS_STRING, addstring(js, re->text, re->length));
        returned = callfunction(js, &call);

        return concat(js, result, tostring(js, &returned));

    }

    text = getstring(js, tostring(js, replacement));

    for (i = 0; text[i]; i++)
    {

        unsigned int group = REGEXP_CAPTURES;
        unsigned int skip = 2;

        if (text[i] != '$')
            continue;

        if (text[i + 1] == '`' || text[i + 1] == '\'')
        {

            result = concat(js, result, addstring(js, getstring(js, tostring(js, replacement)) + start, i - start));

            if (text[i + 1] == '`')
                result = concat(js, result, addstring(js, re->text, re->captures[0].start));
            else
                result = concat(js, result, addstring(js, re->text + re->captures[0].end, re->length - re->captures[0].end));

            text = getstring(js, tostring(js, replacement));
            start = i + 2;
            i++;

            continue;

        }

        if (cstring_isdigit(text[i + 1]) || text[i + 1] == '&')
            group = (text[i + 1] == '&') ? 0 : (unsigned int)(text[i + 1] - '0');
        else if (text[i + 1] == '<' && re->namecount)
        {

            unsigned int end = i + 2;

            while (text[end] && text[end] != '>')
                end++;

            if (!text[end])
                continue;

            group = regexp_findname(re, text + i + 2, end - i - 2);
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

static struct js_value regexreplacein(struct js_engine *js, struct regexp *re, struct js_value *subject, struct js_value *regex, struct js_value *replacement)
{

    unsigned int global = isglobal(js, regex);
    unsigned int result = internstring(js, "");
    unsigned int source = tostring(js, subject);
    int position = 0;

    if (!regexp_compile(re, getstring(js, js->objects[regex->number].data), regexpflags(regexflags(js, regex))))
        return value(JS_STRING, source);

    while (position <= (int)cstring_length(getstring(js, source)) && !js->throwing)
    {

        int found = regexp_search(re, getstring(js, source), cstring_length(getstring(js, source)), position);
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

            unsigned int step = (found < (int)cstring_length(getstring(js, source))) ? unitsize(getstring(js, source)[found]) : 1;

            if (found < (int)cstring_length(getstring(js, source)))
                result = concat(js, result, addstring(js, getstring(js, source) + found, step));

            end = found + step;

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

static struct js_value regexmatchin(struct js_engine *js, struct regexp *re, struct js_value *subject, struct js_value *regex, unsigned int native)
{

    unsigned int source = tostring(js, subject);
    struct js_value lastindex = getproperty(js, regex, internstring(js, "lastIndex"));
    unsigned int global = isglobal(js, regex);
    int position = (global && (native == NATIVE_EXEC || native == NATIVE_TEST)) ? (int)unitbyte(getstring(js, source), cstring_length(getstring(js, source)), tonumber(js, &lastindex)) : 0;
    struct js_value all = (global && native == NATIVE_MATCH) ? newarray(js) : value(JS_NULL, 0);
    int found;

    if (!regexp_compile(re, getstring(js, js->objects[regex->number].data), regexpflags(regexflags(js, regex))))
    {

        throwerror(js, NATIVE_SYNTAXERROR, "Unsupported regular expression");

        return undefined();

    }

    while (position <= (int)cstring_length(getstring(js, source)) && (found = regexp_search(re, getstring(js, source), cstring_length(getstring(js, source)), position)) >= 0)
    {

        struct js_value item;

        if (native == NATIVE_TEST && global)
        {

            struct js_value next = value(JS_NUMBER, unitcount(getstring(js, source), re->captures[0].end) + (re->captures[0].end == found));

            setproperty(js, regex, internstring(js, "lastIndex"), &next);

        }

        if (native == NATIVE_TEST)
            return value(JS_BOOLEAN, 1);

        if (native == NATIVE_SEARCH)
            return value(JS_NUMBER, unitcount(getstring(js, source), found));

        if (!(global && native == NATIVE_MATCH))
        {

            if (global)
            {

                struct js_value next = value(JS_NUMBER, unitcount(getstring(js, source), re->captures[0].end) + (re->captures[0].end == found));

                setproperty(js, regex, internstring(js, "lastIndex"), &next);

            }

            return matchresult(js, re);

        }

        item = value(JS_STRING, addstring(js, getstring(js, source) + found, re->captures[0].end - found));

        pusharray(js, &all, &item);

        position = (re->captures[0].end > found) ? re->captures[0].end : found + unitsize(getstring(js, source)[found]);

    }

    if ((native == NATIVE_EXEC || native == NATIVE_TEST) && global)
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

        piece = value(JS_STRING, addstring(js, getstring(js, self->number) + start, (size) ? i - start : unitsize(getstring(js, self->number)[i])));

        pusharray(js, &result, &piece);

        start = (size) ? i + size : i + unitsize(getstring(js, self->number)[i]);
        i = (size) ? i + size - 1 : start - 1;

    }

    if (size)
    {

        struct js_value piece = value(JS_STRING, addstring(js, getstring(js, self->number) + start, cstring_length(getstring(js, self->number) + start)));

        pusharray(js, &result, &piece);

    }

    return result;

}

static struct js_value regexsplitin(struct js_engine *js, struct regexp *re, struct js_value *subject, struct js_value *regex)
{

    struct js_value result = newarray(js);
    unsigned int source = tostring(js, subject);
    int position = 0;
    int from = 0;
    struct js_value piece;

    if (!regexp_compile(re, getstring(js, js->objects[regex->number].data), regexpflags(regexflags(js, regex))))
        return result;

    while (position < (int)cstring_length(getstring(js, source)))
    {

        int found = regexp_search(re, getstring(js, source), cstring_length(getstring(js, source)), position);

        if (found < 0)
            break;

        if (re->captures[0].end == found)
        {

            position = found + unitsize(getstring(js, source)[found]);

            if (found == from)
                continue;

        }

        piece = value(JS_STRING, addstring(js, getstring(js, source) + from, found - from));

        pusharray(js, &result, &piece);

        from = re->captures[0].end;
        position = (re->captures[0].end > found) ? re->captures[0].end : found + unitsize(getstring(js, source)[found]);

    }

    piece = value(JS_STRING, addstring(js, getstring(js, source) + from, cstring_length(getstring(js, source) + from)));

    pusharray(js, &result, &piece);

    return result;

}

static struct js_value regexsplit(struct js_engine *js, struct js_value *subject, struct js_value *regex)
{

    struct js_value result;

    if (js->regexcount >= JS_REGEXNEST)
    {

        throwerror(js, NATIVE_TYPEERROR, "Regular expressions nested too deep");

        return undefined();

    }

    js->regexcount++;
    result = regexsplitin(js, &js->regexes[js->regexcount - 1], subject, regex);
    js->regexcount--;

    return copyvalue(&result);

}

static void urlpart(struct js_engine *js, unsigned int object, char *name, char *text, unsigned int length)
{

    struct js_value part = value(JS_STRING, addstring(js, text, length));

    putproperty(js, object, internstring(js, name), &part);

}

static unsigned int urlorigin(struct js_engine *js, char *text, unsigned int length)
{

    unsigned int scheme = buffer_findbyte(text, length, ':');
    unsigned int end;

    if (scheme + 2 >= length || text[scheme + 1] != '/' || text[scheme + 2] != '/')
        return internstring(js, "null");

    for (end = scheme + 3; end < length && text[end] != '/' && text[end] != '?' && text[end] != '#'; end++);

    return addstring(js, text, end);

}

static unsigned int normalizeurl(char *text, unsigned int length)
{

    unsigned int scheme = buffer_findbyte(text, length, ':');
    unsigned int host = scheme + 3;
    unsigned int end;
    unsigned int port;
    unsigned int i;
    char *defaults = 0;

    for (i = 0; i < scheme; i++)
        text[i] = (text[i] >= 'A' && text[i] <= 'Z') ? text[i] + 32 : text[i];

    if (scheme + 2 >= length || text[scheme + 1] != '/' || text[scheme + 2] != '/')
        return length;

    if ((scheme == 4 && buffer_match(text, "http", 4)) || (scheme == 2 && buffer_match(text, "ws", 2)))
        defaults = "80";
    else if ((scheme == 5 && buffer_match(text, "https", 5)) || (scheme == 3 && buffer_match(text, "wss", 3)))
        defaults = "443";
    else if (scheme == 3 && buffer_match(text, "ftp", 3))
        defaults = "21";
    else if (!(scheme == 4 && buffer_match(text, "file", 4)))
        return length;

    for (end = host; end < length && text[end] != '/' && text[end] != '?' && text[end] != '#'; end++);

    for (i = end; i > host && text[i - 1] != '@'; i--);

    for (host = i; i < end; i++)
        text[i] = (text[i] >= 'A' && text[i] <= 'Z') ? text[i] + 32 : text[i];

    for (port = host; port < end && text[port] != ':'; port++);

    if (defaults && port < end && end - port - 1 == cstring_length(defaults) && buffer_match(text + port + 1, defaults, end - port - 1))
    {

        buffer_copy(text + port, text + end, length - end);

        length -= end - port;

    }

    return length;

}

static void spliturl(struct js_engine *js, unsigned int object, char *text, unsigned int length)
{

    unsigned int scheme = buffer_findbyte(text, length, ':');
    unsigned int host = (scheme + 2 < length && text[scheme + 1] == '/' && text[scheme + 2] == '/') ? scheme + 3 : scheme + 1;
    unsigned int path;
    unsigned int query;
    unsigned int fragment;
    unsigned int port;

    unsigned int user = host;
    unsigned int secret;
    unsigned int at;
    struct js_value slashes = value(JS_BOOLEAN, host == scheme + 3);
    struct js_value origin;

    for (path = host; host == scheme + 3 && path < length && text[path] != '/' && text[path] != '?' && text[path] != '#'; path++);
    for (at = path; at > host && text[at - 1] != '@'; at--);

    if (at > host)
        host = at;

    for (secret = user; secret + 1 < host && text[secret] != ':'; secret++);
    for (port = host; port < path && text[port] != ':'; port++);
    for (query = path; query < length && text[query] != '?' && text[query] != '#'; query++);
    for (fragment = query; fragment < length && text[fragment] != '#'; fragment++);

    urlpart(js, object, "href", text, length);
    urlpart(js, object, "protocol", text, (scheme < length) ? scheme + 1 : 0);
    urlpart(js, object, "username", text + user, (host > user) ? secret - user : 0);
    urlpart(js, object, "password", text + secret + 1, (host > user && secret + 1 < host) ? host - secret - 2 : 0);
    urlpart(js, object, "host", text + host, path - host);
    urlpart(js, object, "hostname", text + host, port - host);
    urlpart(js, object, "port", text + port + 1, (port < path) ? path - port - 1 : 0);
    if (truthy(js, &slashes))
        origin = value(JS_STRING, concat(js, addstring(js, text, user), addstring(js, text + host, path - host)));
    else if (scheme == 4 && buffer_match(text, "blob", 4) && hasscheme(text + path))
        origin = value(JS_STRING, urlorigin(js, text + path, query - path));
    else
        origin = stringvalue(js, "null");

    putproperty(js, object, internstring(js, "origin"), &origin);
    putproperty(js, object, internstring(js, "@@slashes"), &slashes);
    urlpart(js, object, "pathname", (query > path || !truthy(js, &slashes)) ? text + path : "/", (query > path || !truthy(js, &slashes)) ? query - path : 1);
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

static void urlaccessors(struct js_engine *js, unsigned int url)
{

    struct js_value gethref = objectvalue(js->natives[NATIVE_URLHREF]);
    struct js_value sethref = objectvalue(js->natives[NATIVE_URLSETHREF]);
    struct js_value getsearch = objectvalue(js->natives[NATIVE_URLSEARCH]);
    struct js_value setsearch = objectvalue(js->natives[NATIVE_URLSETSEARCH]);

    putaccessor(js, url, internstring(js, "href"), ACCESSOR_GET, &gethref);
    putaccessor(js, url, internstring(js, "href"), ACCESSOR_SET, &sethref);
    putaccessor(js, url, internstring(js, "search"), ACCESSOR_GET, &getsearch);
    putaccessor(js, url, internstring(js, "search"), ACCESSOR_SET, &setsearch);

}

static unsigned int hasscheme(char *text)
{

    unsigned int i;

    for (i = 0; cstring_isalpha(text[i]) || (i && (cstring_isdigit(text[i]) || text[i] == '+' || text[i] == '-' || text[i] == '.')); i++);

    return i > 0 && text[i] == ':';

}

static unsigned int composeurl(struct js_engine *js, struct js_value *url)
{

    struct js_value protocol = getproperty(js, url, internstring(js, "protocol"));
    struct js_value slashes = getproperty(js, url, internstring(js, "@@slashes"));
    struct js_value username = getproperty(js, url, internstring(js, "username"));
    struct js_value password = getproperty(js, url, internstring(js, "password"));
    struct js_value hostname = getproperty(js, url, internstring(js, "hostname"));
    struct js_value port = getproperty(js, url, internstring(js, "port"));
    struct js_value pathname = getproperty(js, url, internstring(js, "pathname"));
    struct js_value search = getproperty(js, url, internstring(js, "search"));
    struct js_value hash = getproperty(js, url, internstring(js, "hash"));
    char *path = getstring(js, tostring(js, &pathname));
    char *fragment = getstring(js, tostring(js, &hash));
    unsigned int text = tostring(js, &protocol);

    if (truthy(js, &slashes))
        text = concat(js, text, internstring(js, "//"));

    if (getstring(js, tostring(js, &username))[0])
    {

        text = concat(js, text, tostring(js, &username));

        if (getstring(js, tostring(js, &password))[0])
            text = concat(js, concat(js, text, internstring(js, ":")), tostring(js, &password));

        text = concat(js, text, internstring(js, "@"));

    }

    text = concat(js, text, tostring(js, &hostname));

    if (getstring(js, tostring(js, &port))[0])
        text = concat(js, concat(js, text, internstring(js, ":")), tostring(js, &port));

    if (truthy(js, &slashes) && path[0] != '/')
        text = concat(js, text, internstring(js, "/"));

    text = concat(js, text, tostring(js, &pathname));
    text = concat(js, text, tostring(js, &search));

    if (fragment[0] && fragment[0] != '#')
        text = concat(js, text, internstring(js, "#"));

    if (fragment[0] && !(fragment[0] == '#' && !fragment[1]))
        text = concat(js, text, tostring(js, &hash));

    return text;

}

static unsigned int paramstext(struct js_engine *js, struct js_value *params)
{

    struct js_value function = value(JS_OBJECT, js->natives[NATIVE_URLSEARCH]);
    struct call serialize;

    initcall(&serialize, &function, params);

    {

        struct js_value serialized = callparams(js, NATIVE_PARAMSTOSTRING, &serialize);

        return tostring(js, &serialized);

    }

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

    length = normalizeurl(text, length);
    path = buffer_findbyte(text, length, ':') + 1;

    if (path + 1 < length && text[path] == '/' && text[path + 1] == '/')
    {

        path += 2;

        while (path < length && text[path] != '/' && text[path] != '?' && text[path] != '#')
            path++;

    }

    if (path < length && text[path] == '/')
        length = removedots(text, path, length);
    url = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    params = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

    if (!url.number || !params.number)
        return undefined();

    spliturl(js, url.number, text, length);
    addnative(js, url.number, "toString", NATIVE_URLHREF);
    addnative(js, url.number, "toJSON", NATIVE_URLHREF);

    search = getproperty(js, &url, internstring(js, "search"));
    entries = paramsobject(js, &params);

    parseparams(js, &entries, getstring(js, search.number));
    putproperty(js, url.number, internstring(js, "searchParams"), &params);
    putproperty(js, url.number, internstring(js, "@@rawsearch"), &search);

    {

        struct js_value serialized = value(JS_STRING, paramstext(js, &params));

        putproperty(js, url.number, internstring(js, "@@rawserialized"), &serialized);

    }

    urlaccessors(js, url.number);

    return url;

}

static void defineproperty(struct js_engine *js, struct js_value *target, unsigned int name, struct js_value *descriptor)
{

    struct js_value getter = getproperty(js, descriptor, internstring(js, "get"));
    struct js_value setter = getproperty(js, descriptor, internstring(js, "set"));
    struct js_value enumerable = getproperty(js, descriptor, internstring(js, "enumerable"));
    unsigned int existed = target->type == JS_OBJECT && findproperty(js, target->number, name);
    struct js_property *property;

    if (isfunction(js, &getter) || isfunction(js, &setter))
    {

        if (isfunction(js, &getter))
            putaccessor(js, target->number, name, ACCESSOR_GET, &getter);

        if (isfunction(js, &setter))
            putaccessor(js, target->number, name, ACCESSOR_SET, &setter);

    }

    else if ((descriptor->type == JS_OBJECT && findproperty(js, descriptor->number, internstring(js, "value"))) || !findproperty(js, target->number, name))
    {

        struct js_value item = getproperty(js, descriptor, internstring(js, "value"));
        struct js_property *current = (target->type == JS_OBJECT && !isproxy(js, target)) ? findproperty(js, target->number, name) : 0;

        if (current && current->value.type == JS_OBJECT && js->objects[current->value.number].kind == KIND_GETTER)
            movevalue(&current->value, &item);
        else if (target->type == JS_OBJECT && !isproxy(js, target) && (js->objects[target->number].kind == KIND_PLAIN || js->objects[target->number].kind == KIND_FUNCTION))
            putproperty(js, target->number, name, &item);
        else
            setproperty(js, target, name, &item);

    }

    property = (target->type == JS_OBJECT) ? findproperty(js, target->number, name) : 0;

    if (property && (!existed || enumerable.type != JS_UNDEFINED))
        setenumerable(js, property - js->properties, truthy(js, &enumerable));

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

    job->value = copyvalue(item);

}

static void settlepromise(struct js_engine *js, unsigned int object, unsigned int state, struct js_value *result)
{

    struct js_promise *promise = promiseof(js, object);
    struct js_value none = undefined();
    unsigned int reaction;

    if (promise->state != PROMISE_PENDING)
        return;

    promise->state = state;

    promise->result = copyvalue(result);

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

        call.arguments[0] = copyvalue(argument);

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

    result = copyvalue(&source->result);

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

                struct js_value error = newerror(js, NATIVE_AGGREGATEERROR, "All promises were rejected");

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
            call.arguments[0] = copyvalue(&resolve);
            call.arguments[1] = copyvalue(&reject);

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

    for (count = 0; js->jobcount && count < JOBCHAIN; count++)
    {

        struct js_job job;
        struct js_job *next = &js->jobs[js->jobfirst];

        job.kind = next->kind;
        job.reaction = next->reaction;
        job.source = next->source;

        job.value = copyvalue(&next->value);

        js->jobfirst = (js->jobfirst + 1) % JS_JOBS;
        js->jobcount--;

        runjob(js, &job);

    }

}

static unsigned int queuetimer(struct js_engine *js, unsigned int function, double delay)
{

    if (js->timercount >= JS_TIMERS)
        return 0;

    if (!(delay > 0))
        delay = 0;

    js->timerid++;
    js->timers[js->timercount] = function;
    js->timerids[js->timercount] = js->timerid;
    js->timerdue[js->timercount] = js->ticks + delay;
    js->timerrepeat[js->timercount] = 0;
    js->timerend[js->timercount] = 0;
    js->timeruser[js->timercount] = 0;
    js->timercount++;

    return js->timerid;

}

static unsigned int runtimer(struct js_engine *js)
{

    struct js_value function;
    unsigned int steps = js->steps;
    unsigned int earliest;
    unsigned int user;
    unsigned int i;

    if (js->timernext >= js->timercount)
        return 0;

    earliest = js->timernext;

    for (i = js->timernext + 1; i < js->timercount; i++)
    {

        if (js->timerdue[i] < js->timerdue[earliest])
            earliest = i;

    }

    function = value(JS_OBJECT, js->timers[earliest]);

    if (js->timerdue[earliest] > js->ticks)
        js->ticks = js->timerdue[earliest];

    if (function.number && js->timerrepeat[earliest] > 0 && js->timerdue[earliest] + js->timerrepeat[earliest] <= js->timerend[earliest] && js->timercount < JS_TIMERS)
    {

        js->timers[js->timercount] = js->timers[earliest];
        js->timerids[js->timercount] = js->timerids[earliest];
        js->timerdue[js->timercount] = js->timerdue[earliest] + js->timerrepeat[earliest];
        js->timerrepeat[js->timercount] = js->timerrepeat[earliest];
        js->timerend[js->timercount] = js->timerend[earliest];
        js->timeruser[js->timercount] = js->timeruser[earliest];
        js->timercount++;

    }

    user = js->timeruser[earliest];

    for (i = earliest; i > js->timernext; i--)
    {

        js->timers[i] = js->timers[i - 1];
        js->timerids[i] = js->timerids[i - 1];
        js->timerdue[i] = js->timerdue[i - 1];
        js->timerrepeat[i] = js->timerrepeat[i - 1];
        js->timerend[i] = js->timerend[i - 1];
        js->timeruser[i] = js->timeruser[i - 1];

    }

    js->timernext++;

    if (!function.number)
        return 1;

    js->steps = 0;
    js->throwing = 0;
    js->intimer = user;

    callargument(js, &function, 0, 0);

    if (js->throwing)
        js->errors++;

    js->throwing = 0;
    js->steps = steps;

    runjobs(js);

    js->intimer = 0;

    return 1;

}

static struct js_value awaitvalue(struct js_engine *js, struct js_value *operand)
{

    struct js_value result;
    struct js_promise *promise;
    unsigned int object;
    unsigned int rounds;

    result = copyvalue(operand);

    if (!ispromise(js, operand) && !isthenable(js, operand))
        return result;

    object = topromise(js, operand);

    if (!object)
        return undefined();

    promise = promiseof(js, object);

    for (rounds = 0; promise->state == PROMISE_PENDING && rounds < AWAITROUNDS; rounds++)
    {

        runjobs(js);

        if (promise->state == PROMISE_PENDING && !js->jobcount && !runtimer(js))
            break;

    }

    result = copyvalue(&promise->result);

    if (promise->state == PROMISE_FULFILLED)
        return copyvalue(&result);

    js->throwing = 1;

    if (promise->state == PROMISE_PENDING)
    {

        js->suspended = 1;
        js->thrown = undefined();

    }

    else
    {

        js->thrown = copyvalue(&promise->result);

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

    if (js->stringcount + response->count + 1 > JS_STRINGSIZE)
    {

        js->errors++;

        return value(JS_STRING, internstring(js, ""));

    }

    return value(JS_STRING, addstring(js, response->data, response->count));

}

static void loadurl(struct js_engine *js, struct js_value *method, struct js_value *url, struct js_value *body, struct js_value *type, struct js_response *response)
{

    char *verb = (method->type == JS_STRING) ? getstring(js, method->number) : "GET";
    unsigned int length = cstring_length(verb);
    unsigned int text = (body->type > JS_NULL) ? tostring(js, body) : 0;
    struct js_request request;

    response->data = 0;
    response->count = 0;
    response->status = 0;

    if (!js->load || !((length == 3 && findword(verb, length, "get")) || (length == 4 && findword(verb, length, "post"))))
        return;

    request.url = getstring(js, tostring(js, url));
    request.method = (length == 3) ? "GET" : "POST";
    request.body = (text) ? getstring(js, text) : "";
    request.count = (text) ? cstring_length(request.body) : 0;

    if (type->type == JS_STRING)
        request.type = getstring(js, type->number);
    else
        request.type = (body->type == JS_OBJECT) ? "application/x-www-form-urlencoded;charset=UTF-8" : "text/plain;charset=UTF-8";

    js->load(&request, response);

}

static struct js_value contenttype(struct js_engine *js, struct js_value *headers)
{

    struct js_value type;

    if (headers->type != JS_OBJECT)
        return undefined();

    if (findproperty(js, headers->number, internstring(js, "@@entries")))
    {

        struct js_value entries = paramsof(js, headers);
        unsigned int i;

        for (i = 0; i < lengthof(js, &entries); i++)
        {

            struct js_value pair = itemat(js, &entries, i);
            struct js_value name = itemat(js, &pair, 0);

            if (cstring_match(getstring(js, tostring(js, &name)), "content-type"))
                return itemat(js, &pair, 1);

        }

        return undefined();

    }

    type = getproperty(js, headers, internstring(js, "Content-Type"));

    return (type.type == JS_STRING) ? copyvalue(&type) : getproperty(js, headers, internstring(js, "content-type"));

}

static unsigned int absoluteurl(struct js_engine *js, unsigned int text)
{

    struct js_value address = value(JS_STRING, text);
    struct js_value base = value(JS_STRING, js->locationhref);
    struct js_value url;
    unsigned int throwing = js->throwing;

    if (!js->locationhref || !getstring(js, text)[0])
        return text;

    url = newurl(js, &address, &base);

    if (js->throwing && !throwing)
    {

        js->throwing = 0;

        return text;

    }

    return (url.type == JS_OBJECT) ? getproperty(js, &url, internstring(js, "href")).number : text;

}

static unsigned int guesstype(struct js_engine *js, char *url)
{

    unsigned int length = 0;

    while (url[length] && url[length] != '?' && url[length] != '#')
        length++;

    if (length >= 5 && buffer_match(url + length - 5, ".json", 5))
        return internstring(js, "application/json");

    if ((length >= 5 && buffer_match(url + length - 5, ".html", 5)) || (length >= 4 && buffer_match(url + length - 4, ".htm", 4)))
        return internstring(js, "text/html");

    if ((length >= 3 && buffer_match(url + length - 3, ".js", 3)) || (length >= 4 && buffer_match(url + length - 4, ".mjs", 4)))
        return internstring(js, "text/javascript");

    if (length >= 4 && buffer_match(url + length - 4, ".css", 4))
        return internstring(js, "text/css");

    if (length >= 4 && buffer_match(url + length - 4, ".svg", 4))
        return internstring(js, "image/svg+xml");

    if (length >= 4 && buffer_match(url + length - 4, ".xml", 4))
        return internstring(js, "application/xml");

    return internstring(js, "text/plain");

}

static void headermethod(struct js_engine *js, unsigned int headers, char *name, unsigned int native)
{

    struct js_value method = objectvalue(newobject(js, KIND_NATIVE, 0, NATIVE_HEADERCALL));
    struct js_value target = value(JS_NUMBER, native);

    if (!method.number)
        return;

    putproperty(js, method.number, internstring(js, "@@native"), &target);
    putproperty(js, headers, internstring(js, name), &method);

}

static void addheader(struct js_engine *js, struct js_value *entries, struct js_value *name, struct js_value *text)
{

    char lower[SELECTORSIZE];

    lowername(getstring(js, tostring(js, name)), lower);
    addparam(js, entries, internstring(js, lower), tostring(js, text));

}

static void fillheaders(struct js_engine *js, struct js_value *headers, struct js_value *init)
{

    struct js_value entries;
    unsigned int i;

    paramsobject(js, headers);
    headermethod(js, headers->number, "get", NATIVE_PARAMSGET);
    headermethod(js, headers->number, "set", NATIVE_PARAMSSET);
    headermethod(js, headers->number, "has", NATIVE_PARAMSHAS);
    headermethod(js, headers->number, "delete", NATIVE_PARAMSDELETE);
    headermethod(js, headers->number, "append", NATIVE_PARAMSAPPEND);

    entries = paramsof(js, headers);

    if (!init || init->type != JS_OBJECT)
        return;

    if (findproperty(js, init->number, internstring(js, "@@entries")))
    {

        struct js_value others = paramsof(js, init);

        for (i = 0; i < lengthof(js, &others); i++)
        {

            struct js_value pair = itemat(js, &others, i);
            struct js_value name = itemat(js, &pair, 0);
            struct js_value text = itemat(js, &pair, 1);

            addheader(js, &entries, &name, &text);

        }

    }

    else if (js->objects[init->number].kind == KIND_ARRAY)
    {

        for (i = 0; i < lengthof(js, init); i++)
        {

            struct js_value pair = itemat(js, init, i);
            struct js_value name = itemat(js, &pair, 0);
            struct js_value text = itemat(js, &pair, 1);

            addheader(js, &entries, &name, &text);

        }

    }

    else
    {

        struct js_value keys = keysof(js, init->number, 0);

        for (i = 0; i < lengthof(js, &keys); i++)
        {

            struct js_value key = itemat(js, &keys, i);
            struct js_value text = getproperty(js, init, tostring(js, &key));

            addheader(js, &entries, &key, &text);

        }

    }

}

static struct js_value newheaders(struct js_engine *js, struct js_value *init)
{

    struct js_property *prototype = findproperty(js, js->natives[NATIVE_HEADERS], internstring(js, "prototype"));
    struct js_value headers = objectvalue(newobject(js, KIND_PLAIN, (prototype && prototype->value.type == JS_OBJECT) ? (unsigned int)prototype->value.number : 0, 0));

    if (headers.number)
        fillheaders(js, &headers, init);

    return headers;

}

static void fillresponse(struct js_engine *js, struct js_value *response, unsigned int code, struct js_value *headers, struct js_value *body, struct js_value *url)
{

    struct js_value ok = value(JS_BOOLEAN, code >= 200 && code < 300);
    struct js_value no = value(JS_BOOLEAN, 0);
    struct js_value status = value(JS_NUMBER, code);
    struct js_value text = stringvalue(js, (ok.number) ? "OK" : "");
    struct js_value kind = stringvalue(js, "basic");

    addnative(js, response->number, "text", NATIVE_RESPONSETEXT);
    addnative(js, response->number, "json", NATIVE_RESPONSEJSON);
    addnative(js, response->number, "clone", NATIVE_RESPONSECLONE);
    putproperty(js, response->number, internstring(js, "ok"), &ok);
    putproperty(js, response->number, internstring(js, "status"), &status);
    putproperty(js, response->number, internstring(js, "statusText"), &text);
    putproperty(js, response->number, internstring(js, "url"), url);
    putproperty(js, response->number, internstring(js, "type"), &kind);
    putproperty(js, response->number, internstring(js, "redirected"), &no);
    putproperty(js, response->number, internstring(js, "bodyUsed"), &no);
    putproperty(js, response->number, internstring(js, "headers"), headers);
    putproperty(js, response->number, internstring(js, "@@body"), body);

}

static struct js_value newresponse(struct js_engine *js, struct js_value *url, struct js_response *loaded)
{

    struct js_property *prototype = findproperty(js, js->natives[NATIVE_RESPONSE], internstring(js, "prototype"));
    struct js_value response = objectvalue(newobject(js, KIND_PLAIN, (prototype && prototype->value.type == JS_OBJECT) ? (unsigned int)prototype->value.number : 0, 0));
    struct js_value headers = newheaders(js, 0);
    struct js_value body;

    if (!response.number || !headers.number)
        return undefined();

    body = bodystring(js, loaded);

    if (loaded->status)
    {

        struct js_value name = stringvalue(js, "content-type");
        struct js_value type = value(JS_STRING, guesstype(js, getstring(js, tostring(js, url))));
        struct js_value entries = paramsof(js, &headers);

        addheader(js, &entries, &name, &type);
        putproperty(js, headers.number, internstring(js, "@@type"), &type);

    }

    fillresponse(js, &response, loaded->status, &headers, &body, url);

    return response;

}

static struct js_value parsejson(struct js_engine *js, struct js_value *text)
{

    struct js_value parse = value(JS_OBJECT, js->natives[NATIVE_PARSE]);

    return callargument(js, &parse, 0, text);

}

static void dispatchobject(struct js_engine *js, struct js_value *target, struct js_value *event)
{

    char name[SELECTORSIZE];
    struct js_value kind = getproperty(js, event, internstring(js, "type"));
    struct js_value phase = value(JS_NUMBER, PHASE_TARGET);
    char *type = getstring(js, tostring(js, &kind));
    struct js_value handler;
    struct js_value listeners;
    unsigned int i;

    putproperty(js, event->number, internstring(js, "target"), target);
    putproperty(js, event->number, internstring(js, "currentTarget"), target);
    putproperty(js, event->number, internstring(js, "eventPhase"), &phase);

    name[cstring_write_fmt(name, SELECTORSIZE - 1, 0, "on%s", type)] = '\0';
    handler = getproperty(js, target, internstring(js, name));

    if (isfunction(js, &handler))
        callhandler(js, &handler, target, event);

    listeners = getproperty(js, target, internstring(js, "@@listeners"));

    for (i = 0; listeners.type == JS_OBJECT && i + 1 < lengthof(js, &listeners); i += 2)
    {

        struct js_value listened = itemat(js, &listeners, i);
        struct js_value function = itemat(js, &listeners, i + 1);

        if (function.type == JS_OBJECT && cstring_match(getstring(js, tostring(js, &listened)), type))
            callhandler(js, &function, target, event);

    }

}

static void fireobject(struct js_engine *js, struct js_value *target, char *type, struct js_value *data)
{

    struct js_value event = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    struct js_value kind = stringvalue(js, type);

    if (!event.number)
        return;

    putproperty(js, event.number, internstring(js, "type"), &kind);

    if (data)
        putproperty(js, event.number, internstring(js, "data"), data);

    dispatchobject(js, target, &event);

}

static void objectlisten(struct js_engine *js, struct js_value *target, struct js_value *type, struct js_value *function)
{

    struct js_value listeners = getproperty(js, target, internstring(js, "@@listeners"));
    unsigned int i;

    if (listeners.type != JS_OBJECT)
    {

        listeners = newarray(js);

        putproperty(js, target->number, internstring(js, "@@listeners"), &listeners);

    }

    for (i = 0; i + 1 < lengthof(js, &listeners); i += 2)
    {

        struct js_value listened = itemat(js, &listeners, i);
        struct js_value other = itemat(js, &listeners, i + 1);

        if (other.type == JS_OBJECT && other.number == function->number && cstring_match(getstring(js, tostring(js, &listened)), getstring(js, tostring(js, type))))
            return;

    }

    pusharray(js, &listeners, type);
    pusharray(js, &listeners, function);

}

static void objectunlisten(struct js_engine *js, struct js_value *target, struct js_value *type, struct js_value *function)
{

    struct js_value listeners = getproperty(js, target, internstring(js, "@@listeners"));
    struct js_value kept = newarray(js);
    unsigned int i;

    for (i = 0; listeners.type == JS_OBJECT && i + 1 < lengthof(js, &listeners); i += 2)
    {

        struct js_value listened = itemat(js, &listeners, i);
        struct js_value other = itemat(js, &listeners, i + 1);

        if (function->type == JS_OBJECT && other.type == JS_OBJECT && other.number == function->number && cstring_match(getstring(js, tostring(js, &listened)), getstring(js, tostring(js, type))))
            continue;

        pusharray(js, &kept, &listened);
        pusharray(js, &kept, &other);

    }

    if (listeners.type == JS_OBJECT)
        putproperty(js, target->number, internstring(js, "@@listeners"), &kept);

}

static unsigned int isaborted(struct js_engine *js, unsigned int signal)
{

    struct js_value object = objectvalue(signal);
    struct js_value aborted = getproperty(js, &object, internstring(js, "aborted"));

    return truthy(js, &aborted);

}

static unsigned int listenflags(struct js_engine *js, struct js_value *options)
{

    unsigned int flags = 0;

    if (options->type == JS_BOOLEAN)
        return (options->number) ? LISTEN_CAPTURE : 0;

    if (options->type != JS_OBJECT)
        return 0;

    flags |= optionflag(js, options, "capture", LISTEN_CAPTURE);
    flags |= optionflag(js, options, "once", LISTEN_ONCE);

    return flags;

}

static struct js_listener *newlistener(struct js_engine *js)
{

    unsigned int kept = 0;
    unsigned int i;

    if (js->listenercount < JS_LISTENERS)
        return &js->listeners[js->listenercount++];

    for (i = 0; i < js->listenercount; i++)
    {

        if (!js->listeners[i].function)
            continue;

        if (kept != i)
            buffer_copy(&js->listeners[kept], &js->listeners[i], sizeof (struct js_listener));

        kept++;

    }

    js->listenercount = kept;

    return (kept < JS_LISTENERS) ? &js->listeners[js->listenercount++] : 0;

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

    if (status.number && url.type == JS_STRING)
    {

        struct js_value type = value(JS_STRING, guesstype(js, getstring(js, url.number)));

        putproperty(js, xhr->number, internstring(js, "@@type"), &type);

        url = value(JS_STRING, absoluteurl(js, url.number));

    }

    response = copyvalue(&body);

    if (kind.type == JS_STRING && cstring_match(getstring(js, kind.number), "json"))
    {

        response = parsejson(js, &body);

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
    fireobject(js, xhr, "readystatechange", 0);
    fireobject(js, xhr, (status.number) ? "load" : "error", 0);
    fireobject(js, xhr, "loadend", 0);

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

        result = number_exp(number_log((x < 0) ? -x : x) / 3.0);
        result = (2.0 * result + ((x < 0) ? -x : x) / (result * result)) / 3.0;

        return numbervalue((x < 0) ? -result : result);

    case MATH_EXP:
        return numbervalue(number_exp(x));

    case MATH_LOG:
        return numbervalue(number_log(x));

    case MATH_LOG2:
    case MATH_LOG10:
        {

            double base = (function == MATH_LOG2) ? 2.0 : 10.0;
            double result = number_log(x) / ((function == MATH_LOG2) ? 0.6931471805599453 : 2.302585092994046);
            double whole = number_round(result);

            if (number_isfinite(result) && result - whole < 1e-9 && whole - result < 1e-9 && number_pow(base, whole) == x)
                result = whole;

            return numbervalue(result);

        }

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

    case MATH_ACOSH:
        return numbervalue(number_log(x + number_sqrt(x * x - 1.0)));

    case MATH_ASINH:
        return numbervalue((x < 0) ? -number_log(-x + number_sqrt(x * x + 1.0)) : number_log(x + number_sqrt(x * x + 1.0)));

    case MATH_ATANH:
        return numbervalue(0.5 * number_log((1.0 + x) / (1.0 - x)));

    case MATH_COSH:
        return numbervalue((number_exp(x) + number_exp(-x)) / 2.0);

    case MATH_SINH:
        return numbervalue((number_exp(x) - number_exp(-x)) / 2.0);

    case MATH_TANH:
        if (x > 20.0)
            return numbervalue(1.0);

        if (x < -20.0)
            return numbervalue(-1.0);

        return numbervalue((number_exp(2.0 * x) - 1.0) / (number_exp(2.0 * x) + 1.0));

    case MATH_EXPM1:
        return numbervalue((x > -1e-5 && x < 1e-5) ? x + x * x / 2.0 : number_exp(x) - 1.0);

    case MATH_LOG1P:
        return numbervalue((x > -1e-5 && x < 1e-5) ? x - x * x / 2.0 : number_log(1.0 + x));

    case MATH_FROUND:
        return numbervalue((double)(float)x);

    case MATH_IMUL:
        {

            unsigned int a = (unsigned int)number_toint32(x);
            unsigned int b = (unsigned int)number_toint32(y);

            return numbervalue((double)(int)(a * b));

        }

    case MATH_CLZ32:
        {

            unsigned int bits = (unsigned int)number_toint32(x);
            unsigned int count = 0;

            if (!bits)
                return numbervalue(32);

            while (!(bits & 0x80000000))
            {

                bits <<= 1;
                count++;

            }

            return numbervalue(count);

        }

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

    case NATIVE_TOEXPONENTIAL:
        if (!number_isfinite(number))
        {

            number_format(number, text);

        }

        else
        {

            double magnitude = (number < 0) ? -number : number;
            int exponent = (magnitude == 0) ? 0 : (int)number_floor(number_log(magnitude) / 2.302585092994046);
            double mantissa = (magnitude == 0) ? 0 : magnitude / number_pow(10, exponent);
            unsigned int power;
            unsigned int length;

            if (mantissa >= 10)
            {

                mantissa /= 10;
                exponent++;

            }

            if (mantissa > 0 && mantissa < 1)
            {

                mantissa *= 10;
                exponent--;

            }

            if (digits >= 0 && number_round(mantissa * number_pow(10, digits)) >= 10 * number_pow(10, digits))
            {

                mantissa /= 10;
                exponent++;

            }

            if (number < 0)
                mantissa = -mantissa;

            length = (digits < 0) ? number_format(mantissa, text) : number_fixed(mantissa, digits, text);
            power = (exponent < 0) ? -exponent : exponent;
            text[length++] = 'e';
            text[length++] = (exponent < 0) ? '-' : '+';
            length += cstring_write_fmt(text, NUMBER_TEXTSIZE * 4 - 1, length, "%u", &power);
            text[length] = '\0';

        }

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

static unsigned int localegrouped(struct js_engine *js, double number, unsigned int decimals, unsigned int minimum, char *group, char *point)
{

    char plain[NUMBER_TEXTSIZE * 4];
    char text[NUMBER_TEXTSIZE * 8];
    unsigned int length;
    unsigned int whole;
    unsigned int offset = 0;
    unsigned int start;
    unsigned int i;

    if (!number_isfinite(number))
        return realstring(js, number);

    if (decimals > 20)
        decimals = 20;

    length = number_fixed(number, decimals, plain);

    if (buffer_findbyte(plain, length, 'e') < length)
        return internstring(js, plain);

    while (decimals > minimum && length && plain[length - 1] == '0')
    {

        length--;
        decimals--;

    }

    if (length && plain[length - 1] == '.')
        length--;

    plain[length] = '\0';
    start = (plain[0] == '-') ? 1 : 0;

    for (whole = start; whole < length && plain[whole] != '.'; whole++);

    for (i = 0; i < length && offset + 8 < NUMBER_TEXTSIZE * 8; i++)
    {

        if (i > start && i < whole && (whole - i) % 3 == 0)
        {

            buffer_copy(text + offset, group, cstring_length(group));

            offset += cstring_length(group);

        }

        if (plain[i] == '.')
        {

            buffer_copy(text + offset, point, cstring_length(point));

            offset += cstring_length(point);

        }

        else
        {

            text[offset++] = plain[i];

        }

    }

    text[offset] = '\0';

    return internstring(js, text);

}

struct dateparts
{

    char *types[DATEPARTS];
    unsigned int values[DATEPARTS];
    unsigned int count;

};

static unsigned int datelanguage(struct js_engine *js, struct js_value *locale)
{

    struct js_value first = (locale->type == JS_OBJECT && isarray(js, locale)) ? itemat(js, locale, 0) : copyvalue(locale);
    char *name = (first.type == JS_STRING) ? getstring(js, first.number) : "en-US";
    char language[3];

    language[0] = (name[0] >= 'A' && name[0] <= 'Z') ? name[0] + 32 : name[0];
    language[1] = (name[0] && name[1] >= 'A' && name[1] <= 'Z') ? name[1] + 32 : (name[0]) ? name[1] : '\0';
    language[2] = '\0';

    if (cstring_match(language, "en"))
        return (name[2] == '-' && !(name[3] == 'U' && name[4] == 'S') && !(name[3] == 'C' && name[4] == 'A')) ? DATE_GB : DATE_US;

    if (cstring_match(language, "de"))
        return DATE_DE;

    if (cstring_match(language, "sv"))
        return DATE_SV;

    if (cstring_match(language, "fr"))
        return DATE_FR;

    if (cstring_match(language, "es"))
        return DATE_ES;

    return DATE_US;

}

static void addpart(struct js_engine *js, struct dateparts *parts, char *type, char *text)
{

    if (parts->count < DATEPARTS && text[0])
    {

        parts->types[parts->count] = type;
        parts->values[parts->count] = internstring(js, text);
        parts->count++;

    }

}

static void addnumber(struct js_engine *js, struct dateparts *parts, char *type, int number, unsigned int pad)
{

    char text[NUMBER_TEXTSIZE];
    unsigned int length = 0;

    if (pad && number < 10 && number >= 0)
        text[length++] = '0';

    length += number_format(number, text + length);
    text[length] = '\0';

    addpart(js, parts, type, text);

}

static char *dateoption(struct js_engine *js, struct js_value *options, char *name)
{

    struct js_value item = (options->type == JS_OBJECT) ? getproperty(js, options, internstring(js, name)) : undefined();

    return (item.type == JS_STRING) ? getstring(js, item.number) : 0;

}

static void datepieces(struct js_engine *js, struct js_value *locale, struct js_value *options, double time, unsigned int kind, struct dateparts *parts)
{

    unsigned int language = datelanguage(js, locale);
    char *weekday = dateoption(js, options, "weekday");
    char *year = dateoption(js, options, "year");
    char *month = dateoption(js, options, "month");
    char *day = dateoption(js, options, "day");
    char *hour = dateoption(js, options, "hour");
    char *minute = dateoption(js, options, "minute");
    char *second = dateoption(js, options, "second");
    char *datestyle = dateoption(js, options, "dateStyle");
    char *timestyle = dateoption(js, options, "timeStyle");
    char *cycle = dateoption(js, options, "hourCycle");
    struct js_value twelve = (options->type == JS_OBJECT) ? getproperty(js, options, internstring(js, "hour12")) : undefined();
    unsigned int clock12 = (twelve.type != JS_UNDEFINED) ? truthy(js, &twelve) : (cycle) ? (cstring_match(cycle, "h12") || cstring_match(cycle, "h11")) : language == DATE_US;
    unsigned int zone = 0;
    unsigned int textual;
    unsigned int padday;
    unsigned int hasdate;
    unsigned int hastime;
    struct date_parts date = date_split((number_isnan(time)) ? 0 : time);

    parts->count = 0;

    if (number_isnan(time))
    {

        addpart(js, parts, "literal", "Invalid Date");

        return;

    }

    if (datestyle)
    {

        unsigned int full = cstring_match(datestyle, "full");
        unsigned int brief = cstring_match(datestyle, "short");

        weekday = (full) ? "long" : 0;
        month = (full || cstring_match(datestyle, "long")) ? "long" : (brief || (cstring_match(datestyle, "medium") && language == DATE_DE)) ? "2-digit" : "short";
        day = (month[0] == '2') ? "2-digit" : "numeric";
        year = (brief && language != DATE_SV && language != DATE_GB && language != DATE_FR) ? "2-digit" : "numeric";

        if (brief && (language == DATE_US || language == DATE_ES))
            month = day = "numeric";

    }

    if (timestyle)
    {

        hour = "numeric";
        minute = "2-digit";
        second = (cstring_match(timestyle, "short")) ? 0 : "2-digit";
        zone = (cstring_match(timestyle, "full")) ? 2 : (cstring_match(timestyle, "long")) ? 1 : 0;

    }

    if (!datestyle && !timestyle && !weekday && !year && !month && !day && !hour && !minute && !second)
    {

        if (kind != DATE_LOCALETIME)
            year = month = day = "numeric";

        if (kind == DATE_LOCALETIME || kind == DATE_LOCALE)
            hour = minute = second = "numeric";

    }

    textual = month && !cstring_match(month, "numeric") && month[0] != '2';
    padday = (day && day[0] == '2') || ((month && month[0] == '2') && language != DATE_US && language != DATE_ES) || (!textual && (language == DATE_GB || language == DATE_SV || language == DATE_FR));
    hasdate = weekday || year || month || day;
    hastime = hour || minute || second;

    if (weekday && !year && !month && !day)
    {

        addpart(js, parts, "weekday", ((weekday[0] == 'l') ? daylong : dayshort)[language][date.weekday]);

    }

    else if (hasdate && textual)
    {

        char *name = (month[0] == 'l') ? monthlong[language][date.month] : monthshort[language][date.month];
        char narrow[2];

        if (cstring_match(month, "narrow"))
        {

            narrow[0] = monthlong[language][date.month][0];
            narrow[1] = '\0';
            name = narrow;

        }

        if (weekday)
        {

            addpart(js, parts, "weekday", ((weekday[0] == 'l') ? daylong : dayshort)[language][date.weekday]);
            addpart(js, parts, "literal", (language == DATE_SV || language == DATE_FR) ? " " : ", ");

        }

        if (language == DATE_US)
        {

            addpart(js, parts, "month", name);

            if (day)
            {

                addpart(js, parts, "literal", " ");
                addnumber(js, parts, "day", date.day, padday);

            }

            if (year)
            {

                addpart(js, parts, "literal", (day) ? ", " : " ");
                addnumber(js, parts, "year", (year[0] == '2') ? date.year % 100 : date.year, year[0] == '2');

            }

        }

        else
        {

            unsigned int spanish = language == DATE_ES && month[0] == 'l';

            if (day)
            {

                addnumber(js, parts, "day", date.day, 0);
                addpart(js, parts, "literal", (language == DATE_DE) ? ". " : (spanish) ? " de " : " ");

            }

            addpart(js, parts, "month", name);

            if (year)
            {

                addpart(js, parts, "literal", (spanish) ? " de " : " ");
                addnumber(js, parts, "year", (year[0] == '2') ? date.year % 100 : date.year, year[0] == '2');

            }

        }

    }

    else if (hasdate)
    {

        char *separator = (language == DATE_DE) ? "." : (language == DATE_SV) ? "-" : "/";
        unsigned int padmonth = (month && month[0] == '2') || (!textual && (language == DATE_GB || language == DATE_SV || language == DATE_FR));
        unsigned int written = 0;
        unsigned int i;

        if (weekday)
        {

            addpart(js, parts, "weekday", ((weekday[0] == 'l') ? daylong : dayshort)[language][date.weekday]);
            addpart(js, parts, "literal", (language == DATE_SV || language == DATE_FR) ? " " : ", ");

        }

        for (i = 0; i < DATEFIELDS; i++)
        {

            unsigned int field = (language == DATE_US) ? i : (language == DATE_SV) ? (i + 2) % DATEFIELDS : (i == 0) ? 1 : (i == 1) ? 0 : 2;
            char *option = (field == 0) ? month : (field == 1) ? day : year;

            if (!option)
                continue;

            if (written++)
                addpart(js, parts, "literal", separator);

            if (field == 0)
                addnumber(js, parts, "month", date.month + 1, padmonth);
            else if (field == 1)
                addnumber(js, parts, "day", date.day, padday);
            else
                addnumber(js, parts, "year", (option[0] == '2') ? date.year % 100 : date.year, option[0] == '2');

        }

    }

    if (hasdate && hastime)
    {

        unsigned int at = (datestyle && (cstring_match(datestyle, "full") || cstring_match(datestyle, "long"))) || (!datestyle && month && month[0] == 'l');

        if (at && language == DATE_DE)
            addpart(js, parts, "literal", " um ");
        else if (at && language == DATE_FR)
            addpart(js, parts, "literal", " \xc3\xa0 ");
        else if (at && (language == DATE_US || language == DATE_GB))
            addpart(js, parts, "literal", " at ");
        else
            addpart(js, parts, "literal", (language == DATE_SV || language == DATE_FR) ? " " : ", ");

    }

    if (hour)
    {

        int shown = (clock12) ? ((date.hours % 12) ? date.hours % 12 : 12) : date.hours;

        addnumber(js, parts, "hour", shown, !clock12 || hour[0] == '2');

    }

    if (minute)
    {

        if (hour)
            addpart(js, parts, "literal", ":");

        addnumber(js, parts, "minute", date.minutes, hour || (minute[0] == '2') || second);

    }

    if (second)
    {

        if (hour || minute)
            addpart(js, parts, "literal", ":");

        addnumber(js, parts, "second", date.seconds, hour || minute || (second[0] == '2'));

    }

    if (hour && clock12)
    {

        addpart(js, parts, "literal", " ");
        addpart(js, parts, "dayPeriod", (date.hours < 12) ? "AM" : "PM");

    }

    if (zone)
    {

        addpart(js, parts, "literal", " ");
        addpart(js, parts, "timeZoneName", (zone == 2 && (language == DATE_US || language == DATE_GB)) ? "Coordinated Universal Time" : "UTC");

    }

}

static unsigned int intldate(struct js_engine *js, struct js_value *locale, struct js_value *options, double time, unsigned int kind)
{

    struct dateparts parts;
    unsigned int result = internstring(js, "");
    unsigned int i;

    datepieces(js, locale, options, time, kind, &parts);

    for (i = 0; i < parts.count; i++)
        result = concat(js, result, parts.values[i]);

    return result;

}

static unsigned int localestyle(struct js_engine *js, struct js_value *locale)
{

    struct js_value first = (locale->type == JS_OBJECT && isarray(js, locale)) ? itemat(js, locale, 0) : copyvalue(locale);
    char *name = (first.type == JS_STRING) ? getstring(js, first.number) : "en";
    char *dotted = "de es it nl pt id da tr el ro hr sl sr";
    char *spaced = "sv nb no fi ru pl cs sk uk hu bg lt lv et";
    char language[3];

    language[0] = (name[0] >= 'A' && name[0] <= 'Z') ? name[0] + 32 : name[0];
    language[1] = (name[0] && name[1] >= 'A' && name[1] <= 'Z') ? name[1] + 32 : (name[0]) ? name[1] : '\0';
    language[2] = '\0';

    if (language[1] && findword(dotted, cstring_length(dotted), language))
        return 1;

    if (cstring_match(language, "fr"))
        return 2;

    if (language[1] && findword(spaced, cstring_length(spaced), language))
        return 3;

    return 0;

}

static unsigned int currencysymbol(struct js_engine *js, char *code)
{

    if (cstring_match(code, "USD"))
        return internstring(js, "$");

    if (cstring_match(code, "EUR"))
        return internstring(js, "\xe2\x82\xac");

    if (cstring_match(code, "GBP"))
        return internstring(js, "\xc2\xa3");

    if (cstring_match(code, "JPY"))
        return internstring(js, "\xc2\xa5");

    if (cstring_match(code, "INR"))
        return internstring(js, "\xe2\x82\xb9");

    if (cstring_match(code, "CNY"))
        return internstring(js, "CN\xc2\xa5");

    if (cstring_match(code, "KRW"))
        return internstring(js, "\xe2\x82\xa9");

    return concat(js, internstring(js, code), internstring(js, "\xc2\xa0"));

}

static unsigned int intlformat(struct js_engine *js, struct js_value *locale, struct js_value *options, double number)
{

    struct js_value style = (options->type == JS_OBJECT) ? getproperty(js, options, internstring(js, "style")) : undefined();
    struct js_value currency = (options->type == JS_OBJECT) ? getproperty(js, options, internstring(js, "currency")) : undefined();
    struct js_value least = (options->type == JS_OBJECT) ? getproperty(js, options, internstring(js, "minimumFractionDigits")) : undefined();
    struct js_value most = (options->type == JS_OBJECT) ? getproperty(js, options, internstring(js, "maximumFractionDigits")) : undefined();
    struct js_value notation = (options->type == JS_OBJECT) ? getproperty(js, options, internstring(js, "notation")) : undefined();
    char *kind = (style.type == JS_STRING) ? getstring(js, style.number) : "decimal";
    char *code = (currency.type == JS_STRING) ? getstring(js, currency.number) : "USD";
    unsigned int iscurrency = cstring_match(kind, "currency");
    unsigned int ispercent = cstring_match(kind, "percent");
    unsigned int minimum = (iscurrency) ? ((cstring_match(code, "JPY") || cstring_match(code, "KRW")) ? 0 : 2) : 0;
    unsigned int maximum = (iscurrency) ? minimum : (ispercent) ? 0 : 3;
    unsigned int prefix = internstring(js, "");
    unsigned int suffix = internstring(js, "");
    unsigned int text;
    unsigned int separators = localestyle(js, locale);
    char *group = localegroups[separators];
    char *point = localepoints[separators];

    if (ispercent)
    {

        number *= 100;
        suffix = internstring(js, "%");

    }

    if (cstring_match(kind, "unit"))
    {

        char *unit = dateoption(js, options, "unit");
        unsigned int i;

        for (i = 0; unit && i < UNITNAMES; i++)
        {

            if (cstring_match(unit, unitnames[i][0]))
                break;

        }

        if (unit)
            suffix = concat(js, internstring(js, (i < UNITNAMES && (unitnames[i][1][0] == '%' || (unsigned char)unitnames[i][1][0] == 0xC2)) ? "" : " "), internstring(js, (i < UNITNAMES) ? unitnames[i][1] : unit));

    }

    if (notation.type == JS_STRING && cstring_match(getstring(js, notation.number), "compact"))
    {

        double magnitude = (number < 0) ? -number : number;
        char *units[COMPACTUNITS] = {"K", "M", "B", "T"};
        unsigned int i;

        for (i = COMPACTUNITS; i > 0; i--)
        {

            double scale = number_pow(1000, i);

            if (magnitude >= scale)
            {

                number /= scale;
                suffix = concat(js, internstring(js, units[i - 1]), suffix);
                maximum = (magnitude / scale < 10) ? 1 : 0;

                break;

            }

        }

        if (!i)
            maximum = 0;

    }

    if (least.type != JS_UNDEFINED)
        minimum = toreal(js, &least);

    if (most.type != JS_UNDEFINED)
        maximum = toreal(js, &most);
    else if (minimum > maximum)
        maximum = minimum;

    if (minimum > maximum)
        minimum = maximum;

    if (iscurrency && cstring_match(point, ","))
        suffix = concat(js, internstring(js, "\xc2\xa0"), concat(js, internstring(js, (cstring_match(code, "EUR")) ? "\xe2\x82\xac" : code), suffix));
    else if (iscurrency)
        prefix = currencysymbol(js, code);

    text = localegrouped(js, (number < 0) ? -number : number, maximum, minimum, group, point);

    if (number < 0 && !cstring_match(getstring(js, text), "0"))
        prefix = concat(js, internstring(js, "-"), prefix);

    return concat(js, concat(js, prefix, text), suffix);

}

static unsigned int localestring(struct js_engine *js, double number)
{

    return localegrouped(js, number, 3, 0, ",", ".");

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
    putproperty(js, event.number, internstring(js, "isTrusted"), &yes);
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

    return value(JS_OBJECT, result.number);

}

static unsigned int casemap(unsigned int code, unsigned int upper)
{

    if (upper)
    {

        if ((code >= 0xE0 && code <= 0xFE && code != 0xF7) || (code >= 0x3B1 && code <= 0x3C9 && code != 0x3C2) || (code >= 0x430 && code <= 0x44F))
            return code - 0x20;

        if (code == 0x3C2)
            return 0x3A3;

        if (code >= 0x450 && code <= 0x45F)
            return code - 0x50;

        if (code == 0xFF)
            return 0x178;

        if (((code >= 0x100 && code <= 0x137) || (code >= 0x14A && code <= 0x177)) && (code & 1))
            return code - 1;

        if (((code >= 0x139 && code <= 0x148) || (code >= 0x179 && code <= 0x17E)) && !(code & 1))
            return code - 1;

    }

    else
    {

        if ((code >= 0xC0 && code <= 0xDE && code != 0xD7) || (code >= 0x391 && code <= 0x3A9 && code != 0x3A2) || (code >= 0x410 && code <= 0x42F))
            return code + 0x20;

        if (code >= 0x400 && code <= 0x40F)
            return code + 0x50;

        if (code == 0x178)
            return 0xFF;

        if (((code >= 0x100 && code <= 0x137) || (code >= 0x14A && code <= 0x177)) && !(code & 1))
            return code + 1;

        if (((code >= 0x139 && code <= 0x148) || (code >= 0x179 && code <= 0x17E)) && (code & 1))
            return code + 1;

    }

    return code;

}

static unsigned int unitsize(char c)
{

    unsigned char lead = (unsigned char)c;

    return (lead < 0x80) ? 1 : (lead < 0xE0) ? 2 : (lead < 0xF0) ? 3 : 4;

}

static unsigned int unitcount(char *text, unsigned int bytes)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < bytes; i++)
    {

        if (((unsigned char)text[i] & 0xC0) != 0x80)
            count += ((unsigned char)text[i] >= 0xF0) ? 2 : 1;

    }

    return count;

}

static unsigned int unitbyte(char *text, unsigned int length, unsigned int units)
{

    unsigned int offset = 0;
    unsigned int count = 0;

    while (offset < length && count < units)
    {

        count += ((unsigned char)text[offset] >= 0xF0) ? 2 : 1;
        offset += unitsize(text[offset]);

    }

    return (offset < length) ? offset : length;

}

static int unitcode(char *text, unsigned int unit, unsigned int whole)
{

    unsigned int length = cstring_length(text);
    unsigned int offset = 0;

    while (offset < length)
    {

        unsigned int code;
        unsigned int size = utf8_read(text + offset, length - offset, &code);
        unsigned int units = (code >= 0x10000) ? 2 : 1;

        if (!size)
            return -1;

        if (unit < units && units == 2 && (unit || !whole))
            return (unit) ? 0xDC00 + ((code - 0x10000) & 0x3FF) : 0xD800 + ((code - 0x10000) >> 10);

        if (unit < units)
            return code;

        unit -= units;
        offset += size;

    }

    return -1;

}

static unsigned int unitslice(struct js_engine *js, unsigned int string, unsigned int start, unsigned int end)
{

    char *text = getstring(js, string);
    unsigned int length = cstring_length(text);
    unsigned int from = unitbyte(text, length, start);
    unsigned int to = unitbyte(text, length, end);

    return substringof(js, string, length, from, (to > from) ? to - from : 0);

}

static unsigned int encodeuri(struct js_engine *js, char *text, unsigned int mode)
{

    unsigned int start = js->stringcount;
    unsigned int length = cstring_length(text);
    unsigned int i;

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

    result = copyvalue(item);

    if (item->type != JS_OBJECT || js->throwing || (js->objects[item->number].kind != KIND_PLAIN && js->objects[item->number].kind != KIND_ARRAY && js->objects[item->number].kind != KIND_MAP && js->objects[item->number].kind != KIND_SET))
        return result;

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

    if (js->objects[item->number].kind == KIND_MAP || js->objects[item->number].kind == KIND_SET)
    {

        struct js_value entries = value(JS_OBJECT, js->objects[item->number].data);
        struct js_value copies = newarray(js);
        struct js_value made = value(JS_OBJECT, newobject(js, js->objects[item->number].kind, js->objects[item->number].parent, 0));

        if (!made.number || copies.type != JS_OBJECT)
            return result;

        js->objects[made.number].data = copies.number;
        js->cloneoriginals[js->clonecount] = item->number;
        js->clonecopies[js->clonecount] = made.number;
        js->clonecount++;

        for (i = 0; i < lengthof(js, &entries) && !js->throwing; i++)
        {

            struct js_value element = itemat(js, &entries, i);
            struct js_value copy = deepclone(js, base, &element);

            pusharray(js, &copies, &copy);

        }

        return made;

    }

    result = (js->objects[item->number].kind == KIND_ARRAY) ? newarray(js) : value(JS_OBJECT, newobject(js, KIND_PLAIN, (js->objects[item->number].parent == js->date) ? js->date : 0, 0));

    if (result.type != JS_OBJECT || !result.number)
        return result;

    js->cloneoriginals[js->clonecount] = item->number;
    js->clonecopies[js->clonecount] = result.number;
    js->clonecount++;

    if (js->objects[item->number].parent == js->date)
    {

        struct js_value time = getproperty(js, item, internstring(js, "@@time"));

        putproperty(js, result.number, internstring(js, "@@time"), &time);

        return result;

    }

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

    unsigned int base = js->clonecount;
    struct js_value result = deepclone(js, base, item);

    js->clonecount = base;

    return copyvalue(&result);

}

static double dateargument(struct js_engine *js, struct call *call, unsigned int start)
{

    double parts[7] = {1970, 0, 1, 0, 0, 0, 0};
    unsigned int i;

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

    if (self->type != JS_OBJECT || js->objects[self->number].parent != js->date || findproperty(js, self->number, internstring(js, "@@time")))
    {

        date_format(currenttime(js), DATE_STRING, text);

        return value(JS_STRING, internstring(js, text));

    }

    if (!call->count)
        time = numbervalue(currenttime(js));
    else if (call->count > 1)
        time = numbervalue(dateargument(js, call, 0));
    else if (call->arguments[0].type == JS_STRING)
        time = numbervalue(date_parse(getstring(js, call->arguments[0].number)));
    else if (call->arguments[0].type == JS_OBJECT && findproperty(js, call->arguments[0].number, internstring(js, "@@time")))
        time = numbervalue(timeof(js, &call->arguments[0]));
    else
        time = numbervalue(number_trunc(toreal(js, &call->arguments[0])));

    if (!(time.real <= 8.64e15 && time.real >= -8.64e15))
        time = numbervalue(number_nan());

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

        if (entry->field == DATE_LOCALE || entry->field == DATE_LOCALEDATE || entry->field == DATE_LOCALETIME)
            return value(JS_STRING, intldate(js, &call->arguments[0], &call->arguments[1], time, entry->field));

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

    for (node = html_next(js->document, form, form); node; node = html_next(js->document, node, form))
    {

        char *name = html_getattribute(js->document, node, "name");
        char *type = html_getattribute(js->document, node, "type");
        char *text = html_getattribute(js->document, node, "value");
        unsigned int tag = js->document->nodes[node].tag;
        unsigned int checkable = type && (cstring_match(type, "checkbox") || cstring_match(type, "radio"));

        if (!name || (tag != HTML_TAG_INPUT && tag != HTML_TAG_SELECT && tag != HTML_TAG_TEXTAREA) || html_getattribute(js->document, node, "disabled"))
            continue;

        if (checkable && !html_getattribute(js->document, node, "checked"))
            continue;

        if (type && (cstring_match(type, "submit") || cstring_match(type, "button") || cstring_match(type, "file") || cstring_match(type, "reset") || cstring_match(type, "image")))
            continue;

        addparam(js, entries, internstring(js, name), (checkable && !text) ? internstring(js, "on") : (tag == HTML_TAG_INPUT) ? internstring(js, (text) ? text : "") : controltext(js, node));

    }

}

static struct js_value formquery(struct js_engine *js, struct js_value *params, unsigned int form)
{

    struct js_value serialize = value(JS_OBJECT, js->natives[NATIVE_PARAMSTOSTRING]);
    struct js_value entries = paramsof(js, params);

    collectform(js, &entries, form);

    return callargument(js, &serialize, params, 0);

}

static struct js_value paramsobject(struct js_engine *js, struct js_value *params)
{

    unsigned int i;

    struct js_value size = objectvalue(js->natives[NATIVE_PARAMSSIZE]);

    for (i = 0; i < PARAMSMETHODS; i++)
        addnative(js, params->number, paramsmethods[i].name, paramsmethods[i].native);

    addnative(js, params->number, "sort", NATIVE_PARAMSSORT);
    putaccessor(js, params->number, internstring(js, "size"), ACCESSOR_GET, &size);

    return paramsof(js, params);

}

static struct js_value newparams(struct js_engine *js, struct call *call, unsigned int form)
{

    struct js_value params = (call->self.type == JS_OBJECT) ? copyvalue(&call->self) : value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
    struct js_value *source = &call->arguments[0];
    struct js_value entries;
    unsigned int i;

    if (params.type != JS_OBJECT || !params.number)
        return undefined();

    entries = paramsobject(js, &params);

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

    else if (source->type == JS_OBJECT && findproperty(js, source->number, internstring(js, "@@entries")))
    {

        struct js_value pairs = paramsof(js, source);

        for (i = 0; i < lengthof(js, &pairs); i++)
        {

            struct js_value pair = itemat(js, &pairs, i);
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
                each.arguments[0] = copyvalue(&item);
                each.arguments[1] = copyvalue(&name);
                each.arguments[2] = copyvalue(&call->self);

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
    struct js_value locale = getproperty(js, format, internstring(js, "@@locale"));

    return intlformat(js, &locale, &options, number);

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

    js->changed++;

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

    scale = number_sqrt((m[0] * m[3] - m[1] * m[2] < 0) ? m[1] * m[2] - m[0] * m[3] : m[0] * m[3] - m[1] * m[2]);

    switch (method)
    {

    case CANVAS_FILLRECT:
    case CANVAS_STROKERECT:
        if (m[1] != 0 || m[2] != 0)
        {

            double width[6];

            width[0] = canvasnumber(js, context, "lineWidth") * scale;
            width[1] = 0;
            width[2] = 0;
            width[3] = 0;
            width[4] = 0;
            width[5] = 0;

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

            double width[6];

            width[0] = canvasnumber(js, context, "lineWidth") * scale;
            width[1] = 0;
            width[2] = 0;
            width[3] = 0;
            width[4] = 0;
            width[5] = 0;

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
                struct js_value matrix = itemat(js, &stack, top);
                struct js_value fill = itemat(js, &stack, top + 1);
                struct js_value stroke = itemat(js, &stack, top + 2);
                struct js_value line = itemat(js, &stack, top + 3);
                struct js_value alpha = itemat(js, &stack, top + 4);

                putproperty(js, context->number, internstring(js, "@@matrix"), &matrix);
                putproperty(js, context->number, internstring(js, "fillStyle"), &fill);
                putproperty(js, context->number, internstring(js, "strokeStyle"), &stroke);
                putproperty(js, context->number, internstring(js, "lineWidth"), &line);
                putproperty(js, context->number, internstring(js, "globalAlpha"), &alpha);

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

    struct js_value original = copyvalue(&call->self);
    struct js_value length = getproperty(js, &original, internstring(js, "length"));
    struct js_value copy = newarray(js);
    int count = (int)tonumber(js, &length);
    struct js_value result;
    int i;

    if (count < 0 || count > ARRAYLIKE)
        count = 0;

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

static unsigned int csssupports(struct js_engine *js, struct js_value *property, struct js_value *setting)
{

    char *condition = js->strings + js->stringcount;
    unsigned int size = JS_STRINGSIZE - js->stringcount;
    char *text = getstring(js, tostring(js, property));
    unsigned int length;

    if (setting)
        length = cstring_write_fmt(condition, size, 0, "(%s: %s)", text, getstring(js, tostring(js, setting)));
    else if (text[0] == '(' || buffer_match(text, "selector(", 9))
        length = cstring_write_fmt(condition, size, 0, "%s", text);
    else
        length = cstring_write_fmt(condition, size, 0, "(%s)", text);

    if (length + 1 >= size)
        return 0;

    return css_supports(condition, length);

}

static unsigned int cssescape(struct js_engine *js, char *text)
{

    unsigned int start = js->stringcount;
    unsigned int length = cstring_length(text);
    unsigned int i;

    if (start + length * 4 + 1 > JS_STRINGSIZE)
        return internstring(js, "");

    for (i = 0; i < length; i++)
    {

        unsigned char c = text[i];

        if ((i == 0 && c >= '0' && c <= '9') || (i == 1 && c >= '0' && c <= '9' && text[0] == '-'))
        {

            js->strings[js->stringcount++] = '\\';
            js->strings[js->stringcount++] = '3';
            js->strings[js->stringcount++] = c;
            js->strings[js->stringcount++] = ' ';

        }

        else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c >= 0x80)
        {

            js->strings[js->stringcount++] = c;

        }

        else
        {

            js->strings[js->stringcount++] = '\\';
            js->strings[js->stringcount++] = c;

        }

    }

    js->strings[js->stringcount++] = '\0';

    return start;

}

static struct js_value owndescriptors(struct js_engine *js, struct js_value *object)
{

    struct js_value getter = value(JS_OBJECT, js->natives[NATIVE_GETOWNDESCRIPTOR]);
    unsigned int result = newobject(js, KIND_PLAIN, 0, 0);
    struct js_value keys;
    unsigned int i;

    if (object->type != JS_OBJECT || !result)
        return value(JS_OBJECT, result);

    keys = keysof(js, object->number, 0);

    for (i = 0; i < lengthof(js, &keys); i++)
    {

        struct js_value key = itemat(js, &keys, i);
        struct js_value descriptor;
        struct call inner;

        initcall(&inner, &getter, 0);

        inner.arguments[0] = copyvalue(object);
        inner.arguments[1] = copyvalue(&key);
        inner.count = 2;
        descriptor = callfunction(js, &inner);

        putproperty(js, result, tostring(js, &key), &descriptor);

    }

    return value(JS_OBJECT, result);

}

static struct js_value reflectcall(struct js_engine *js, struct js_value *function, struct js_value *self, struct js_value *list, unsigned int constructing)
{

    unsigned int length = lengthof(js, list);
    struct call inner;
    unsigned int i;

    initcall(&inner, function, self);

    for (i = 0; i < length && i < ARGUMENTS; i++)
        inner.arguments[i] = itemat(js, list, i);

    inner.count = i;

    return (constructing) ? construct(js, &inner) : callfunction(js, &inner);

}

static unsigned int walkernode(struct js_engine *js, struct js_value *target)
{

    if (target->type == JS_OBJECT && js->objects[target->number].kind == KIND_DOCUMENT)
        return js->document->html;

    return nodeof(js, target);

}

static unsigned int newdocument(struct js_engine *js, char *source)
{

    struct js_value parsed = elementvalue(js, html_createelement(js->document, "html"));
    struct js_value head = elementvalue(js, html_createelement(js->document, "head"));
    struct js_value body = elementvalue(js, html_createelement(js->document, "body"));

    if (parsed.type != JS_OBJECT || head.type != JS_OBJECT || body.type != JS_OBJECT)
        return 0;

    html_insert(js->document, nodeof(js, &parsed), nodeof(js, &head), 0);
    html_insert(js->document, nodeof(js, &parsed), nodeof(js, &body), 0);
    html_parsefragment(js->document, nodeof(js, &body), source, cstring_length(source));
    putproperty(js, parsed.number, internstring(js, "head"), &head);
    putproperty(js, parsed.number, internstring(js, "body"), &body);
    putproperty(js, parsed.number, internstring(js, "documentElement"), &parsed);
    addnative(js, parsed.number, "createElement", NATIVE_CREATEELEMENT);
    addnative(js, parsed.number, "createElementNS", NATIVE_CREATEELEMENTNS);
    addnative(js, parsed.number, "createTextNode", NATIVE_CREATETEXTNODE);
    addnative(js, parsed.number, "createDocumentFragment", NATIVE_CREATEFRAGMENT);
    addnative(js, parsed.number, "importNode", NATIVE_IMPORTNODE);
    addnative(js, parsed.number, "createNodeIterator", NATIVE_CREATEITERATOR);
    addnative(js, parsed.number, "createTreeWalker", NATIVE_CREATEWALKER);

    return parsed.number;

}

static unsigned int ruleoffset(char *source, unsigned int index)
{

    unsigned int depth = 0;
    unsigned int quote = 0;
    unsigned int count = 0;
    unsigned int i;

    if (index == 0)
        return 0;

    for (i = 0; source[i]; i++)
    {

        char c = source[i];

        if (quote)
        {

            if (c == '\\' && source[i + 1])
                i++;
            else if ((unsigned int)c == quote)
                quote = 0;

            continue;

        }

        if (c == '"' || c == '\'')
            quote = (unsigned int)c;
        else if (c == '{')
            depth++;
        else if ((c == '}' && depth && --depth == 0) || (c == ';' && !depth))
            count++;
        else
            continue;

        if (count == index && index != RULESCOUNT)
            return i + 1;

    }

    return (index == RULESCOUNT) ? count : i;

}

static void ruledeclarations(struct js_engine *js, struct js_value *style, char *text)
{

    unsigned int i = 0;

    while (text[i])
    {

        char name[SELECTORSIZE];
        char camel[SELECTORSIZE];
        unsigned int length = 0;
        unsigned int count = 0;
        unsigned int start;
        unsigned int end;
        unsigned int j;
        struct js_value item;

        while (text[i] == ' ' || text[i] == '\n' || text[i] == '\t' || text[i] == ';')
            i++;

        for (; text[i] && text[i] != ':' && text[i] != ';'; i++)
        {

            if (text[i] != ' ' && text[i] != '\n' && text[i] != '\t' && length + 1 < SELECTORSIZE)
                name[length++] = text[i];

        }

        name[length] = '\0';

        for (j = 0; j < length; j++)
        {

            if (name[j] == '-' && j && name[j + 1] >= 'a' && name[j + 1] <= 'z')
                camel[count++] = name[++j] - 32;
            else if (name[j] != '-')
                camel[count++] = name[j];

        }

        camel[count] = '\0';

        if (text[i] != ':')
            continue;

        for (start = ++i; text[start] == ' '; start++);
        for (end = start; text[end] && text[end] != ';'; end++);

        i = end;

        while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\n'))
            end--;

        if (!length)
            continue;

        item = value(JS_STRING, addstring(js, text + start, end - start));

        putproperty(js, style->number, internstring(js, name), &item);
        putproperty(js, style->number, internstring(js, camel), &item);

    }

}

static unsigned int cssrules(struct js_engine *js, unsigned int element)
{

    struct js_value text = textvalue(js, element);
    struct js_value rules = newarray(js);
    char *source;
    unsigned int depth = 0;
    unsigned int start = 0;
    unsigned int quote = 0;
    unsigned int i;

    if (text.type != JS_STRING || !rules.number)
        return rules.number;

    source = getstring(js, text.number);

    for (i = 0; source[i]; i++)
    {

        char c = source[i];
        unsigned int end = 0;

        if (quote)
        {

            if (c == '\\' && source[i + 1])
                i++;
            else if ((unsigned int)c == quote)
                quote = 0;

            continue;

        }

        if (c == '"' || c == '\'')
            quote = (unsigned int)c;
        else if (c == '{')
            depth++;
        else if (c == '}' && depth)
            end = (--depth == 0);
        else if (c == ';' && !depth)
            end = 1;

        if (end)
        {

            struct js_value rule = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
            struct js_value css;
            struct js_value selector;
            unsigned int open = start;

            while (source[start] == ' ' || source[start] == '\n' || source[start] == '\t' || source[start] == '\r')
                start++;

            while (open < i && source[open] != '{')
                open++;

            if (!rule.number)
                break;

            css = value(JS_STRING, addstring(js, source + start, i + 1 - start));

            {

                unsigned int stop = open;

                while (stop > start && (source[stop - 1] == ' ' || source[stop - 1] == '\n' || source[stop - 1] == '\t'))
                    stop--;

                selector = value(JS_STRING, addstring(js, source + start, stop - start));

            }

            putproperty(js, rule.number, internstring(js, "cssText"), &css);
            putproperty(js, rule.number, internstring(js, "selectorText"), &selector);

            if (open < i)
            {

                struct js_value style = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
                struct js_value declarations = value(JS_STRING, addstring(js, source + open + 1, i - open - 1));

                if (style.number)
                {

                    ruledeclarations(js, &style, getstring(js, declarations.number));
                    putproperty(js, style.number, internstring(js, "cssText"), &declarations);
                    putproperty(js, rule.number, internstring(js, "style"), &style);

                }

            }

            pusharray(js, &rules, &rule);

            start = i + 1;

        }

    }

    return rules.number;

}

static unsigned int prototypeof(struct js_engine *js, struct js_value *target)
{

    struct js_object *object;
    struct js_property *found;

    if (target->type != JS_OBJECT)
        return 0;

    object = &js->objects[target->number];

    switch (object->kind)
    {

    case KIND_PLAIN:
        if (object->parent || findproperty(js, target->number, internstring(js, "@@nullproto")))
            return object->parent;

        found = findproperty(js, js->natives[NATIVE_OBJECT], internstring(js, "prototype"));

        return (found && found->value.type == JS_OBJECT && found->value.number != target->number) ? (unsigned int)found->value.number : 0;

    case KIND_MAP:
    case KIND_SET:
    case KIND_PROMISE:
        return object->parent;

    case KIND_ARRAY:
        if (object->parent)
            return object->parent;

        found = findproperty(js, js->natives[NATIVE_ARRAY], internstring(js, "prototype"));

        return (found && found->value.type == JS_OBJECT) ? (unsigned int)found->value.number : 0;

    case KIND_FUNCTION:
        found = findproperty(js, target->number, internstring(js, "@@proto"));

        if (found && found->value.type == JS_OBJECT)
            return found->value.number;

        if ((js->nodes[object->data].c & FUNCTION_ASYNC) && !(js->nodes[object->data].c & FUNCTION_DERIVED))
        {

            found = findproperty(js, js->natives[NATIVE_ASYNCFUNCTION], internstring(js, "prototype"));

            if (found && found->value.type == JS_OBJECT)
                return found->value.number;

        }

        if (js->nodes[object->data].c & FUNCTION_DERIVED)
        {

            struct js_value parent = lookup(js, object->parent, internstring(js, "super"));

            js->throwing = 0;

            if (parent.type == JS_OBJECT)
                return parent.number;

        }

    case KIND_NATIVE:
    case KIND_BOUND:
        found = findproperty(js, js->natives[NATIVE_FUNCTION], internstring(js, "prototype"));

        return (found && found->value.type == JS_OBJECT) ? (unsigned int)found->value.number : 0;

    }

    return 0;

}

static unsigned int typedof(struct js_engine *js, unsigned int object)
{

    unsigned int parent = js->objects[object].parent;
    unsigned int i;

    if (!parent || js->objects[object].kind != KIND_ARRAY)
        return 0;

    for (i = 0; i < JS_TYPEDS; i++)
    {

        if (js->typed[i] == parent)
            return i + 1;

    }

    return 0;

}

static double typedcoerce(unsigned int type, double number)
{

    int whole;

    switch (type)
    {

    case 1:
        whole = number_toint32(number) & 0xFF;

        return (double)((whole ^ 0x80) - 0x80);

    case 2:
        return (double)(number_toint32(number) & 0xFF);

    case 3:
        if (number_isnan(number) || number <= 0)
            return 0;

        if (number >= 255)
            return 255;

        whole = (int)number_floor(number);

        if (number - whole > 0.5 || (number - whole == 0.5 && (whole & 1)))
            whole++;

        return (double)whole;

    case 4:
        whole = number_toint32(number) & 0xFFFF;

        return (double)((whole ^ 0x8000) - 0x8000);

    case 5:
        return (double)(number_toint32(number) & 0xFFFF);

    case 6:
        return (double)number_toint32(number);

    case 7:
        return (double)(unsigned int)number_toint32(number);

    case 8:
        return (number_isfinite(number)) ? (double)(float)number : number;

    }

    return number;

}

static double decodebytes(unsigned char *bytes, unsigned int type)
{

    unsigned int size = typedsizes[type - 1];
    double low = 0;
    double high = 0;
    double scale = 1;
    unsigned int i;

    for (i = 0; i < size; i++)
    {

        if (i < 4)
            low += bytes[i] * scale;
        else
            high += bytes[i] * scale;

        scale = (i == 3) ? 1 : scale * 256;

    }

    if (type == 8)
    {

        double mantissa = number_mod(low, 8388608.0);
        int exponent = (int)number_mod(number_floor(low / 8388608.0), 256.0);
        double sign = (low >= 2147483648.0) ? -1 : 1;

        if (exponent == 255)
            return (mantissa) ? number_nan() : sign * number_infinity();

        return sign * ((exponent) ? (1 + mantissa / 8388608.0) * number_pow(2, exponent - 127) : mantissa * number_pow(2, -149));

    }

    if (type == 9)
    {

        double mantissa = number_mod(high, 1048576.0) * 4294967296.0 + low;
        int exponent = (int)number_mod(number_floor(high / 1048576.0), 2048.0);
        double sign = (high >= 2147483648.0) ? -1 : 1;

        if (exponent == 2047)
            return (mantissa) ? number_nan() : sign * number_infinity();

        return sign * ((exponent) ? (1 + mantissa / 4503599627370496.0) * number_pow(2, exponent - 1023) : mantissa * number_pow(2, -537) * number_pow(2, -537));

    }

    return typedcoerce(type, low);

}

static void encodebytes(double number, unsigned int type, unsigned char *bytes)
{

    unsigned int size = typedsizes[type - 1];
    double low;
    double high = 0;
    unsigned int i;

    if (type == 8 || type == 9)
    {

        unsigned int bias = (type == 8) ? 127 : 1023;
        unsigned int top = (type == 8) ? 255 : 2047;
        double fraction = (type == 8) ? 8388608.0 : 4503599627370496.0;
        double sign = (number < 0 || (number == 0 && 1 / number < 0)) ? 1 : 0;
        double magnitude = (number < 0) ? -number : number;
        double mantissa = 0;
        int exponent = 0;

        if (number_isnan(number))
        {

            exponent = top;
            mantissa = fraction / 2;
            sign = 0;

        }

        else if (!number_isfinite(number))
        {

            exponent = top;

        }

        else if (magnitude != 0)
        {

            int power = 0;
            double scaled = magnitude;

            while (scaled >= 2 && power < 2048)
            {

                scaled /= 2;
                power++;

            }

            while (scaled < 1 && power > -2048)
            {

                scaled *= 2;
                power--;

            }

            if (power + (int)bias <= 0)
            {

                mantissa = number_round(magnitude * number_pow(2, (type == 8) ? 75 : 537) * number_pow(2, (type == 8) ? 74 : 537));

            }

            else
            {

                mantissa = number_round((scaled - 1) * fraction);
                exponent = power + bias;

                if (mantissa >= fraction)
                {

                    mantissa = 0;
                    exponent++;

                }

                if (exponent >= (int)top)
                {

                    exponent = top;
                    mantissa = 0;

                }

            }

        }

        if (type == 8)
        {

            low = sign * 2147483648.0 + exponent * fraction + mantissa;

        }

        else
        {

            low = number_mod(mantissa, 4294967296.0);
            high = sign * 2147483648.0 + exponent * 1048576.0 + number_floor(mantissa / 4294967296.0);

        }

    }

    else
    {

        low = typedcoerce(type, number);

        if (low < 0)
            low += number_pow(2, size * 8);

    }

    for (i = 0; i < size; i++)
    {

        double part = (i < 4) ? low : high;
        unsigned int shift = (i < 4) ? i : i - 4;

        bytes[i] = (unsigned char)number_mod(number_floor(part / number_pow(256, shift)), 256);

    }

}

static double typedread(struct js_engine *js, struct js_value *bytes, unsigned int offset, unsigned int type)
{

    unsigned char raw[TYPEDBYTES];
    unsigned int i;

    for (i = 0; i < typedsizes[type - 1]; i++)
    {

        struct js_value byte = itemat(js, bytes, offset + i);

        raw[i] = (unsigned char)(tonumber(js, &byte) & 0xFF);

    }

    return decodebytes(raw, type);

}

static unsigned int typedbuffer(struct js_engine *js, struct js_value *view)
{

    unsigned int type = typedof(js, view->number);
    struct js_value buffer = value(JS_OBJECT, newobject(js, KIND_ARRAY, js->arraybuffer, 0));
    struct js_value size;
    unsigned int i;

    if (!buffer.number || !type)
        return buffer.number;

    for (i = 0; i < lengthof(js, view); i++)
    {

        struct js_value item = itemat(js, view, i);
        unsigned char raw[TYPEDBYTES];
        unsigned int j;

        encodebytes(toreal(js, &item), type, raw);

        for (j = 0; j < typedsizes[type - 1]; j++)
        {

            struct js_value byte = value(JS_NUMBER, raw[j]);

            pusharray(js, &buffer, &byte);

        }

    }

    size = value(JS_NUMBER, lengthof(js, &buffer));

    putproperty(js, buffer.number, internstring(js, "byteLength"), &size);

    return buffer.number;

}

static unsigned int stringbuffer(struct js_engine *js, char *text)
{

    struct js_value buffer = value(JS_OBJECT, newobject(js, KIND_ARRAY, js->arraybuffer, 0));
    struct js_value size;
    unsigned int i;

    if (!buffer.number)
        return 0;

    for (i = 0; text[i]; i++)
    {

        struct js_value byte = value(JS_NUMBER, (unsigned char)text[i]);

        pusharray(js, &buffer, &byte);

    }

    size = value(JS_NUMBER, i);

    putproperty(js, buffer.number, internstring(js, "byteLength"), &size);

    return buffer.number;

}

static unsigned int blobprototype(struct js_engine *js)
{

    struct js_value constructor = value(JS_OBJECT, js->natives[NATIVE_BLOB]);
    struct js_value prototype = getproperty(js, &constructor, internstring(js, "prototype"));

    return (prototype.type == JS_OBJECT) ? (unsigned int)prototype.number : 0;

}

static void fillblob(struct js_engine *js, struct js_value *blob, struct js_value *parts, struct js_value *options)
{

    struct js_value items = (parts->type == JS_OBJECT) ? listof(js, parts) : newarray(js);
    struct js_value type = (options->type == JS_OBJECT) ? getproperty(js, options, internstring(js, "type")) : undefined();
    unsigned int data = internstring(js, "");
    struct js_value text;
    struct js_value size;
    struct js_value media;
    unsigned int i;

    for (i = 0; i < lengthof(js, &items); i++)
    {

        struct js_value item = itemat(js, &items, i);
        struct js_value inner = (item.type == JS_OBJECT) ? getproperty(js, &item, internstring(js, "@@data")) : undefined();

        if (inner.type == JS_STRING)
        {

            data = concat(js, data, inner.number);

        }

        else if (item.type == JS_OBJECT && js->objects[item.number].kind == KIND_ARRAY && (typedof(js, item.number) || js->objects[item.number].parent == js->arraybuffer))
        {

            struct js_value bytes = (typedof(js, item.number) > 3) ? objectvalue(typedbuffer(js, &item)) : copyvalue(&item);
            unsigned int j;

            for (j = 0; j < lengthof(js, &bytes) && j < TEXTSIZE - 1; j++)
            {

                struct js_value byte = itemat(js, &bytes, j);

                js->text[j] = (char)(tonumber(js, &byte) & 0xFF);

                if (!js->text[j])
                    js->text[j] = ' ';

            }

            data = concat(js, data, addstring(js, js->text, j));

        }

        else
        {

            data = concat(js, data, tostring(js, &item));

        }

    }

    text = value(JS_STRING, data);
    size = value(JS_NUMBER, cstring_length(getstring(js, data)));
    media = (type.type == JS_STRING) ? value(JS_STRING, tostring(js, &type)) : stringvalue(js, "");

    putproperty(js, blob->number, internstring(js, "@@data"), &text);
    putproperty(js, blob->number, internstring(js, "size"), &size);
    putproperty(js, blob->number, internstring(js, "type"), &media);
    addnative(js, blob->number, "text", NATIVE_BLOBTEXT);
    addnative(js, blob->number, "arrayBuffer", NATIVE_BLOBBUFFER);
    addnative(js, blob->number, "slice", NATIVE_BLOBSLICE);

}

static unsigned int newtyped(struct js_engine *js, unsigned int type, struct call *call)
{

    struct js_value array = value(JS_OBJECT, newobject(js, KIND_ARRAY, (type) ? js->typed[type - 1] : js->arraybuffer, 0));
    struct js_value *first = &call->arguments[0];
    struct js_value zero = value(JS_NUMBER, 0);
    struct js_value size;
    unsigned int count = 0;
    unsigned int i;

    if (!array.number)
        return 0;

    if (call->count && first->type == JS_OBJECT && js->objects[first->number].kind == KIND_ARRAY && js->objects[first->number].parent == js->arraybuffer && js->arraybuffer && type)
    {

        unsigned int width = typedsizes[type - 1];
        unsigned int bytes = lengthof(js, first);
        unsigned int offset = (call->count > 1) ? (unsigned int)tonumber(js, &call->arguments[1]) : 0;

        count = (call->count > 2 && call->arguments[2].type != JS_UNDEFINED) ? (unsigned int)tonumber(js, &call->arguments[2]) : (bytes > offset) ? (bytes - offset) / width : 0;

        for (i = 0; i < count && offset + (i + 1) * width <= bytes; i++)
        {

            struct js_value item = numbervalue(typedread(js, first, offset + i * width, type));

            pusharray(js, &array, &item);

        }

    }

    else if (call->count && first->type == JS_OBJECT)
    {

        struct js_value items = listof(js, first);

        count = lengthof(js, &items);

        for (i = 0; i < count; i++)
        {

            struct js_value item = itemat(js, &items, i);
            struct js_value coerced = numbervalue(typedcoerce(type, toreal(js, &item)));

            pusharray(js, &array, &coerced);

        }

    }

    else
    {

        count = (call->count) ? (unsigned int)tonumber(js, first) : 0;

        if (count > JS_PROPERTIES / 2)
        {

            throwerror(js, NATIVE_RANGEERROR, "Array buffer allocation failed");

            return 0;

        }

        for (i = 0; i < count; i++)
            pusharray(js, &array, &zero);

    }

    size = value(JS_NUMBER, lengthof(js, &array) * ((type) ? typedsizes[type - 1] : 1));

    putproperty(js, array.number, internstring(js, "byteLength"), &size);

    if (type)
    {

        zero = value(JS_NUMBER, 0);

        putproperty(js, array.number, internstring(js, "byteOffset"), &zero);

    }

    return array.number;

}

static unsigned int functiontext(struct js_engine *js, struct js_value *function)
{

    struct js_object *object = &js->objects[function->number];
    struct js_node *node;
    unsigned int name;

    if (object->kind == KIND_NATIVE)
    {

        struct js_property *named = findproperty(js, function->number, internstring(js, "name"));

        name = (named && named->value.type == JS_STRING) ? (unsigned int)named->value.number : internstring(js, "");

        return concat(js, concat(js, internstring(js, "function "), name), internstring(js, "() { [native code] }"));

    }

    if (object->kind != KIND_FUNCTION)
        return internstring(js, "function () { [native code] }");

    node = &js->nodes[object->data];
    name = (node->value) ? (unsigned int)node->value : internstring(js, "");

    if (node->c & FUNCTION_CLASS)
        return concat(js, concat(js, internstring(js, "class "), name), internstring(js, " { }"));

    if (node->c & FUNCTION_ARROW)
        return internstring(js, (node->c & FUNCTION_ASYNC) ? "async () => { }" : "() => { }");

    name = concat(js, internstring(js, (node->c & FUNCTION_GENERATOR) ? "function* " : "function "), name);

    if (node->c & FUNCTION_ASYNC)
        name = concat(js, internstring(js, "async "), name);

    return concat(js, name, internstring(js, "() { }"));

}

static unsigned int objecttag(struct js_engine *js, struct js_value *self)
{

    struct js_value tag;
    struct js_value error = value(JS_OBJECT, js->natives[NATIVE_ERROR]);
    unsigned int kind;
    unsigned int type;

    switch (self->type)
    {

    case JS_UNDEFINED:
        return internstring(js, "Undefined");

    case JS_NULL:
        return internstring(js, "Null");

    case JS_STRING:
        return internstring(js, (getstring(js, self->number)[0] == '@' && getstring(js, self->number)[1] == '@') ? "Symbol" : "String");

    case JS_NUMBER:
        return internstring(js, "Number");

    case JS_BOOLEAN:
        return internstring(js, "Boolean");

    }

    kind = js->objects[self->number].kind;
    tag = getproperty(js, self, internstring(js, "@@toStringTag"));

    if (tag.type == JS_STRING)
        return tag.number;

    type = typedof(js, self->number);

    if (type)
        return internstring(js, typednames[type - 1]);

    if (kind == KIND_ARRAY && js->objects[self->number].parent && js->objects[self->number].parent == js->arraybuffer)
        return internstring(js, "ArrayBuffer");

    if (kind == KIND_ARRAY && findproperty(js, self->number, internstring(js, "@@arguments")))
        return internstring(js, "Arguments");

    if (kind == KIND_ARRAY)
        return internstring(js, "Array");

    if (isfunction(js, self))
        return internstring(js, "Function");

    if (kind == KIND_ELEMENT)
        return internstring(js, "HTMLElement");

    if (kind == KIND_REGEX)
        return internstring(js, "RegExp");

    if (kind == KIND_MAP)
        return internstring(js, "Map");

    if (kind == KIND_SET)
        return internstring(js, "Set");

    if (kind == KIND_PROMISE)
        return internstring(js, "Promise");

    if (kind == KIND_DOCUMENT)
        return internstring(js, "HTMLDocument");

    if (kind == KIND_WINDOW)
        return internstring(js, "Window");

    if (kind == KIND_PLAIN && findproperty(js, self->number, internstring(js, "@@time")))
        return internstring(js, "Date");

    if (kind == KIND_PLAIN && instanceof(js, self, &error))
        return internstring(js, "Error");

    return internstring(js, "Object");

}

static struct js_value callnative(struct js_engine *js, struct call *call)
{

    struct js_object *native = &js->objects[call->function.number];
    struct js_value *self = &call->self;
    struct js_value *first = &call->arguments[0];
    struct js_value *second = &call->arguments[1];
    unsigned int kind = (self->type == JS_OBJECT) ? js->objects[self->number].kind : 0;
    unsigned int element = (kind == KIND_ELEMENT) ? js->objects[self->number].data : 0;
    unsigned int store = (kind == KIND_STORAGE) ? (unsigned int)self->number : js->storage;
    unsigned int node;
    unsigned int i;

    if ((kind == KIND_PLAIN || kind == KIND_PROXY || self->type == JS_STRING) && isarraynative(native->data, self->type == JS_STRING))
        return callarraylike(js, call, native->data);

    if (self->type <= JS_NULL && (native->data == NATIVE_SLICE || native->data == NATIVE_MAP || native->data == NATIVE_FILTER || native->data == NATIVE_FOREACH || native->data == NATIVE_JOIN || native->data == NATIVE_PUSH || native->data == NATIVE_SPLICE || native->data == NATIVE_INDEXOF || native->data == NATIVE_REDUCE || native->data == NATIVE_SOME || native->data == NATIVE_EVERY))
    {

        throwerror(js, NATIVE_TYPEERROR, "Method called on null or undefined");

        return undefined();

    }

    if (native->data >= NATIVE_MATH && native->data < NATIVE_MATH + MATHFUNCTIONS)
        return callmath(js, native->data - NATIVE_MATH, call);

    if (native->data >= NATIVE_MATHEXTRA && native->data < NATIVE_MATHEXTRA + MATHEXTRAS)
        return callmath(js, MATH_ACOSH + native->data - NATIVE_MATHEXTRA, call);

    if (native->data >= NATIVE_DATEMETHOD && native->data < NATIVE_DATEMETHOD + DATEMETHODS)
        return calldate(js, native->data - NATIVE_DATEMETHOD, call);

    if (native->data >= NATIVE_CANVAS && native->data < NATIVE_CANVAS + CANVASMETHODS)
        return callcanvas(js, native->data - NATIVE_CANVAS, call);

    if (native->data >= NATIVE_TYPED && native->data < NATIVE_TYPED + JS_TYPEDS)
        return objectvalue(newtyped(js, native->data - NATIVE_TYPED + 1, call));

    switch (native->data)
    {

    case NATIVE_SCROLLTO:
    case NATIVE_SCROLLBY:
        {

            struct js_value top = (first->type == JS_OBJECT) ? getproperty(js, first, internstring(js, "top")) : copyvalue(second);
            int y;

            if (top.type != JS_NUMBER)
                return undefined();

            y = (int)tonumber(js, &top) + ((native->data == NATIVE_SCROLLBY) ? js->scrolly : 0);
            js->scrollrequest = (unsigned int)((y > 0) ? y : 0) + 1;

            return undefined();

        }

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

            return copyvalue(&list);

        }

    case NATIVE_INSERTRULE:
    case NATIVE_DELETERULE:
        if (element)
        {

            struct js_value text = textvalue(js, element);
            char *source = (text.type == JS_STRING) ? getstring(js, text.number) : "";
            unsigned int index = (native->data == NATIVE_INSERTRULE) ? ((call->count >= 2) ? (unsigned int)tonumber(js, second) : 0) : (unsigned int)tonumber(js, first);
            unsigned int count = ruleoffset(source, RULESCOUNT);
            unsigned int length = ruleoffset(source, RULESALL);
            unsigned int start = ruleoffset(source, index);
            unsigned int end = (native->data == NATIVE_INSERTRULE) ? start : ruleoffset(source, index + 1);
            unsigned int rules;

            if (index > count || (native->data == NATIVE_DELETERULE && index == count))
            {

                throwerror(js, NATIVE_DOMEXCEPTION, "Index out of range");

                return undefined();

            }

            rules = addstring(js, source, start);

            if (native->data == NATIVE_INSERTRULE)
                rules = concat(js, concat(js, rules, tostring(js, first)), internstring(js, "\n"));

            rules = concat(js, rules, addstring(js, source + end, length - end));

            replacechildren(js, element, getstring(js, rules), 0);

            js->changed++;

            return (native->data == NATIVE_INSERTRULE) ? value(JS_NUMBER, index) : undefined();

        }

        return undefined();

    case NATIVE_ROOTNODE:
        node = topnode(js, element);

        return (node == js->document->html) ? value(JS_OBJECT, js->documentobject) : nodevalue(js, node);

    case NATIVE_HASCHILDREN:
        for (node = (element) ? js->document->nodes[element].first : 0; node && html_isgenerated(js->document, node); node = js->document->nodes[node].next);

        return value(JS_BOOLEAN, node != 0);

    case NATIVE_NAMEDITEM:
        {

            struct js_value item = (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, getstring(js, tostring(js, first)))) : undefined();

            return (item.type == JS_OBJECT && js->objects[item.number].kind == KIND_ELEMENT) ? copyvalue(&item) : value(JS_NULL, 0);

        }

    case NATIVE_QUERYSELECTOR:
    case NATIVE_QUERYSELECTORALL:
        if (!selectorvalid(getstring(js, tostring(js, first))))
        {

            throwerror(js, NATIVE_SYNTAXERROR, "is not a valid selector");

            return undefined();

        }

        return query(js, element, getstring(js, tostring(js, first)), native->data == NATIVE_QUERYSELECTORALL);

    case NATIVE_BYCLASS:
    case NATIVE_BYTAG:
        {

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
        if (!selectorvalid(getstring(js, tostring(js, first))))
        {

            throwerror(js, NATIVE_SYNTAXERROR, "is not a valid selector");

            return undefined();

        }

        for (node = element; node && js->document->nodes[node].type == HTML_NODE_ELEMENT; node = js->document->nodes[node].parent)
        {

            if (matchlist(js, element, node, getstring(js, tostring(js, first))))
                return elementvalue(js, node);

        }

        return value(JS_NULL, 0);

    case NATIVE_MATCHES:
        if (!selectorvalid(getstring(js, tostring(js, first))))
        {

            throwerror(js, NATIVE_SYNTAXERROR, "is not a valid selector");

            return undefined();

        }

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

    case NATIVE_CLASSITEM:
        if (kind == KIND_CLASSLIST)
        {

            struct js_value word = value(JS_NULL, 0);
            char *list = html_getattribute(js->document, js->objects[self->number].data, "class");

            if (!call->count)
                return (list) ? stringvalue(js, list) : value(JS_STRING, internstring(js, ""));

            classword(js, js->objects[self->number].data, (int)toreal(js, first), &word);

            return copyvalue(&word);

        }

        return value(JS_NULL, 0);

    case NATIVE_CLASSREPLACE:
        if (kind == KIND_CLASSLIST)
        {

            unsigned int owner = js->objects[self->number].data;
            char *old = getstring(js, tostring(js, first));
            char *fresh = getstring(js, tostring(js, second));

            char *list = html_getattribute(js->document, owner, "class");
            unsigned int count = classword(js, owner, -1, 0);
            unsigned int result = internstring(js, "");
            unsigned int placed = 0;

            if (!hasword(list, old, cstring_length(old)) || !fresh[0])
                return value(JS_BOOLEAN, 0);

            for (i = 0; i < count; i++)
            {

                struct js_value word = undefined();
                char *token;

                classword(js, owner, i, &word);

                token = getstring(js, word.number);

                if (cstring_match(token, old) || cstring_match(token, fresh))
                {

                    if (placed++)
                        continue;

                    token = fresh;

                }

                result = concat(js, concat(js, result, internstring(js, (cstring_length(getstring(js, result))) ? " " : "")), internstring(js, token));

            }

            setattribute(js, owner, "class", getstring(js, result));

            js->changed++;

            return value(JS_BOOLEAN, 1);

        }

        return value(JS_BOOLEAN, 0);

    case NATIVE_CLASSFOREACH:
        if (kind == KIND_CLASSLIST && isfunction(js, first))
        {

            unsigned int owner = js->objects[self->number].data;
            unsigned int count = classword(js, owner, -1, 0);

            for (i = 0; i < count && !js->throwing; i++)
            {

                struct js_value word = undefined();
                struct call each;

                classword(js, owner, i, &word);
                initcall(&each, first, second);
                each.arguments[0] = copyvalue(&word);
                each.arguments[1] = value(JS_NUMBER, i);
                each.arguments[2] = copyvalue(self);
                each.count = 3;

                callfunction(js, &each);

            }

        }

        return undefined();

    case NATIVE_ISEQUALNODE:
        return value(JS_BOOLEAN, element && nodeof(js, first) && equalnodes(js, element, nodeof(js, first)));

    case NATIVE_ISSAMENODE:
        return value(JS_BOOLEAN, self->type == JS_OBJECT && first->type == JS_OBJECT && self->number == first->number);

    case NATIVE_SPLITTEXT:
        if (element && js->document->nodes[element].type == HTML_NODE_TEXT)
        {

            struct html_node *text = &js->document->nodes[element];
            unsigned int offset = (unsigned int)toreal(js, first);
            unsigned int rest;

            if (offset > text->length)
            {

                throwerror(js, NATIVE_RANGEERROR, "Offset out of range");

                return undefined();

            }

            rest = html_createtext(js->document, "");

            if (!rest)
                return undefined();

            js->document->nodes[rest].text = js->document->nodes[element].text + offset;
            js->document->nodes[rest].length = js->document->nodes[element].length - offset;
            js->document->nodes[element].length = offset;

            if (js->document->nodes[element].parent)
                placenode(js, js->document->nodes[element].parent, rest, js->document->nodes[element].next);

            js->changed++;

            return nodevalue(js, rest);

        }

        return undefined();

    case NATIVE_APPENDDATA:
    case NATIVE_INSERTDATA:
    case NATIVE_DELETEDATA:
    case NATIVE_REPLACEDATA:
    case NATIVE_SUBSTRINGDATA:
        if (element && (js->document->nodes[element].type == HTML_NODE_TEXT || js->document->nodes[element].type == HTML_NODE_COMMENT))
        {

            struct html_node *text = &js->document->nodes[element];
            char *data = html_getstring(js->document, text->text);
            unsigned int length = text->length;
            unsigned int offset = (native->data == NATIVE_APPENDDATA) ? length : (unsigned int)toreal(js, first);
            unsigned int count = (native->data == NATIVE_APPENDDATA || native->data == NATIVE_INSERTDATA) ? 0 : (unsigned int)toreal(js, second);
            char *insert = (native->data == NATIVE_APPENDDATA) ? getstring(js, tostring(js, first)) : (native->data == NATIVE_INSERTDATA) ? getstring(js, tostring(js, second)) : (native->data == NATIVE_REPLACEDATA) ? getstring(js, tostring(js, &call->arguments[2])) : "";
            unsigned int size = cstring_length(insert);
            char *out;
            unsigned int total;

            if (offset > length)
            {

                throwerror(js, NATIVE_RANGEERROR, "Offset out of range");

                return undefined();

            }

            if (count > length - offset)
                count = length - offset;

            if (native->data == NATIVE_SUBSTRINGDATA)
                return value(JS_STRING, addstring(js, data + offset, count));

            total = length - count + size;
            out = js->text;

            if (total + 1 > JS_TEXTSIZE)
                return undefined();

            buffer_copy(out, data, offset);
            buffer_copy(out + offset, insert, size);
            buffer_copy(out + offset + size, data + offset + count, length - offset - count);

            out[total] = '\0';

            replacechildren(js, element, out, 0);

            js->changed++;

        }

        return undefined();

    case NATIVE_ATTRIBUTENAMES:
        {

            struct js_value names = newarray(js);

            for (i = 0; element && js->document->nodes[element].type == HTML_NODE_ELEMENT && i < js->document->nodes[element].attributes; i++)
            {

                struct js_value name = stringvalue(js, html_getstring(js->document, js->document->attributes[js->document->nodes[element].attribute + i].name));

                pusharray(js, &names, &name);

            }

            return copyvalue(&names);

        }

    case NATIVE_NORMALIZE:
        for (node = (element) ? js->document->nodes[element].first : 0; node; node = js->document->nodes[node].next)
        {

            while (js->document->nodes[node].type == HTML_NODE_TEXT && js->document->nodes[node].next && js->document->nodes[js->document->nodes[node].next].type == HTML_NODE_TEXT)
            {

                unsigned int next = js->document->nodes[node].next;
                unsigned int length = js->document->nodes[node].length;
                unsigned int size = js->document->nodes[next].length;

                if (length + size + 1 > JS_TEXTSIZE)
                    break;

                buffer_copy(js->text, html_getstring(js->document, js->document->nodes[node].text), length);
                buffer_copy(js->text + length, html_getstring(js->document, js->document->nodes[next].text), size);

                js->text[length + size] = '\0';

                replacechildren(js, node, js->text, 0);
                dropnode(js, next);

            }

            if (js->document->nodes[node].type == HTML_NODE_TEXT && !js->document->nodes[node].length && js->document->nodes[node].next)
            {

                unsigned int next = js->document->nodes[node].next;

                dropnode(js, node);

                node = next;

            }

        }

        js->changed++;

        return undefined();

    case NATIVE_GETNAMEDITEM:
        if (kind == KIND_ATTRIBUTES)
        {

            unsigned int name = (first->type == JS_NUMBER) ? numberstring(js, (int)first->number) : tostring(js, first);
            struct js_value found = getproperty(js, self, name);

            if (found.type == JS_UNDEFINED)
                return value(JS_NULL, 0);

            return copyvalue(&found);

        }

        return value(JS_NULL, 0);

    case NATIVE_HASATTRIBUTES:
        return value(JS_BOOLEAN, element && js->document->nodes[element].type == HTML_NODE_ELEMENT && js->document->nodes[element].attributes > 0);

    case NATIVE_ATTACHSHADOW:
        if (element && js->document->nodes[element].type == HTML_NODE_ELEMENT)
        {

            struct js_value yes = value(JS_BOOLEAN, 1);
            unsigned int child;

            for (child = js->document->nodes[element].first; child; child = js->document->nodes[child].next)
            {

                if (js->document->nodes[child].type == HTML_NODE_ELEMENT || (js->document->nodes[child].type == HTML_NODE_TEXT && !isblanktext(js, child)))
                    break;

            }

            if (!child && !js->document->shadow[element])
                js->document->shadow[element] = HTML_SHADOW_HOST;

            putproperty(js, self->number, internstring(js, "@@shadow"), &yes);

            return copyvalue(self);

        }

        return undefined();

    case NATIVE_GETATTRIBUTENODE:
        if (element && js->document->nodes[element].type == HTML_NODE_ELEMENT)
        {

            char name[SELECTORSIZE];
            unsigned int index;

            lowername(getstring(js, tostring(js, first)), name);

            index = findattribute(js, element, name);

            if (index < js->document->nodes[element].attributes)
                return attributevalue(js, js->document->nodes[element].attribute + index);

        }

        return value(JS_NULL, 0);

    case NATIVE_REMOVEATTRIBUTENODE:
    case NATIVE_SETATTRIBUTENODE:
        if (element && first->type == JS_OBJECT)
        {

            struct js_value name = getproperty(js, first, internstring(js, "name"));
            struct js_value text = getproperty(js, first, internstring(js, "value"));

            if (native->data == NATIVE_SETATTRIBUTENODE)
                setattribute(js, element, getstring(js, tostring(js, &name)), getstring(js, tostring(js, &text)));
            else
                removeattribute(js, element, getstring(js, tostring(js, &name)));

            js->changed++;

            return (native->data == NATIVE_SETATTRIBUTENODE) ? value(JS_NULL, 0) : copyvalue(first);

        }

        return value(JS_NULL, 0);

    case NATIVE_DOMGETTER:
        if (kind == KIND_ELEMENT || kind == KIND_DOCUMENT)
        {

            struct js_value field = getproperty(js, &call->function, internstring(js, "@@name"));

            return getproperty(js, self, tostring(js, &field));

        }

        return undefined();

    case NATIVE_RECTJSON:
        {

            struct js_value copy = objectvalue(newobject(js, KIND_PLAIN, 0, 0));

            for (i = 0; copy.number && self->type == JS_OBJECT && i < RECTFIELDS; i++)
            {

                struct js_value field = getproperty(js, self, internstring(js, rectfields[i]));

                putproperty(js, copy.number, internstring(js, rectfields[i]), &field);

            }

            return copy;

        }

    case NATIVE_FOREACH:
        if (self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY && isfunction(js, first))
        {

            for (i = 0; i < js->objects[self->number].data && !js->throwing; i++)
            {

                struct js_value item;
                struct call each;

                if (isholed(js, self, i))
                    continue;

                item = getproperty(js, self, numberstring(js, i));

                initcall(&each, first, &item);
                each.arguments[0] = copyvalue(&item);
                each.arguments[2] = copyvalue(self);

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

                return copyvalue(&result);

            }

            for (i = 0; i < call->count; i++)
                pusharray(js, &result, &call->arguments[i]);

            return copyvalue(&result);

        }

    case NATIVE_ISARRAY:
        return value(JS_BOOLEAN, isarray(js, first) && !typedof(js, unwrapproxy(js, first)) && js->objects[unwrapproxy(js, first)].parent != js->arraybuffer);

    case NATIVE_DATAVIEW:
        if (self->type == JS_OBJECT && (unsigned int)self->number != js->global && first->type == JS_OBJECT && js->objects[first->number].kind == KIND_ARRAY && js->objects[first->number].parent == js->arraybuffer)
        {

            unsigned int bytes = lengthof(js, first);
            struct js_value offset = value(JS_NUMBER, (second->type == JS_UNDEFINED) ? 0 : (int)tonumber(js, second));
            struct js_value length = value(JS_NUMBER, (call->arguments[2].type == JS_UNDEFINED) ? (int)bytes - offset.number : (int)tonumber(js, &call->arguments[2]));

            if (offset.number < 0 || length.number < 0 || offset.number + length.number > (int)bytes)
            {

                throwerror(js, NATIVE_RANGEERROR, "Invalid DataView length");

                return undefined();

            }

            putproperty(js, self->number, internstring(js, "buffer"), first);
            putproperty(js, self->number, internstring(js, "byteOffset"), &offset);
            putproperty(js, self->number, internstring(js, "byteLength"), &length);

            for (i = 0; i < DATAVIEWTYPES; i++)
            {

                addnative(js, self->number, getstring(js, concat(js, internstring(js, "get"), internstring(js, dataviewnames[i]))), NATIVE_DATAGETINT8 + i);
                addnative(js, self->number, getstring(js, concat(js, internstring(js, "set"), internstring(js, dataviewnames[i]))), NATIVE_DATASETINT8 + i);

            }

            return copyvalue(self);

        }

        throwerror(js, NATIVE_TYPEERROR, "First argument to DataView constructor must be an ArrayBuffer");

        return undefined();

    case NATIVE_DATAGETINT8:
    case NATIVE_DATAGETUINT8:
    case NATIVE_DATAGETINT16:
    case NATIVE_DATAGETUINT16:
    case NATIVE_DATAGETINT32:
    case NATIVE_DATAGETUINT32:
    case NATIVE_DATAGETFLOAT32:
    case NATIVE_DATAGETFLOAT64:
    case NATIVE_DATASETINT8:
    case NATIVE_DATASETUINT8:
    case NATIVE_DATASETINT16:
    case NATIVE_DATASETUINT16:
    case NATIVE_DATASETINT32:
    case NATIVE_DATASETUINT32:
    case NATIVE_DATASETFLOAT32:
    case NATIVE_DATASETFLOAT64:
        {

            unsigned int setter = native->data >= NATIVE_DATASETINT8;
            unsigned int type = dataviewtypes[native->data - ((setter) ? NATIVE_DATASETINT8 : NATIVE_DATAGETINT8)];
            unsigned int size = typedsizes[type - 1];
            struct js_value buffer = (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, "buffer")) : undefined();
            struct js_value base = (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, "byteOffset")) : undefined();
            struct js_value span = (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, "byteLength")) : undefined();
            struct js_value *order = (setter) ? &call->arguments[2] : second;
            unsigned int little = truthy(js, order);
            int offset = (int)tonumber(js, first);
            unsigned char raw[TYPEDBYTES];

            if (buffer.type != JS_OBJECT || offset < 0 || offset + (int)size > (int)tonumber(js, &span))
            {

                throwerror(js, NATIVE_RANGEERROR, "Offset is outside the bounds of the DataView");

                return undefined();

            }

            offset += (int)tonumber(js, &base);

            if (setter)
            {

                encodebytes(toreal(js, second), type, raw);

                for (i = 0; i < size; i++)
                {

                    struct js_value byte = value(JS_NUMBER, raw[(little) ? i : size - 1 - i]);

                    setitem(js, &buffer, offset + i, &byte);

                }

                return undefined();

            }

            for (i = 0; i < size; i++)
            {

                struct js_value byte = itemat(js, &buffer, offset + i);

                raw[(little) ? i : size - 1 - i] = (unsigned char)(tonumber(js, &byte) & 0xFF);

            }

            return numbervalue(decodebytes(raw, type));

        }

    case NATIVE_BLOB:
    case NATIVE_FILE:
        if (self->type == JS_OBJECT && (unsigned int)self->number != js->global)
        {

            struct js_value *options = (native->data == NATIVE_FILE) ? &call->arguments[2] : second;

            fillblob(js, self, first, options);

            if (native->data == NATIVE_FILE)
            {

                struct js_value name = value(JS_STRING, tostring(js, second));
                struct js_value modified = (options->type == JS_OBJECT) ? getproperty(js, options, internstring(js, "lastModified")) : undefined();
                struct js_value stamp = numbervalue(currenttime(js));

                putproperty(js, self->number, internstring(js, "name"), &name);
                putproperty(js, self->number, internstring(js, "lastModified"), (modified.type == JS_UNDEFINED) ? &stamp : &modified);

            }

            return copyvalue(self);

        }

        return undefined();

    case NATIVE_BLOBTEXT:
    case NATIVE_BLOBBUFFER:
        {

            struct js_value data = (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, "@@data")) : undefined();
            struct js_value result = (data.type != JS_STRING) ? stringvalue(js, "") : (native->data == NATIVE_BLOBBUFFER) ? objectvalue(stringbuffer(js, getstring(js, data.number))) : copyvalue(&data);

            return promisevalue(js, PROMISE_FULFILLED, &result);

        }

    case NATIVE_BLOBSLICE:
        {

            struct js_value data = (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, "@@data")) : undefined();
            struct js_value blob = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value parts = newarray(js);
            struct js_value options = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            char *text = (data.type == JS_STRING) ? getstring(js, data.number) : "";
            int length = cstring_length(text);
            int start = relativeindex(js, first, length, 0);
            int end = relativeindex(js, second, length, length);
            struct js_value piece = value(JS_STRING, addstring(js, text + start, (end > start) ? end - start : 0));

            if (!blob.number || !options.number)
                return undefined();

            js->objects[blob.number].parent = blobprototype(js);
            pusharray(js, &parts, &piece);

            if (call->arguments[2].type == JS_STRING)
                putproperty(js, options.number, internstring(js, "type"), &call->arguments[2]);

            fillblob(js, &blob, &parts, &options);

            return copyvalue(&blob);

        }

    case NATIVE_CREATEOBJECTURL:
        {

            struct js_value registry = value(JS_OBJECT, js->natives[NATIVE_NEWURL]);
            struct js_value location = lookup(js, js->global, internstring(js, "location"));
            struct js_value origin = (location.type == JS_OBJECT) ? getproperty(js, &location, internstring(js, "origin")) : stringvalue(js, "null");
            struct js_value method = value(JS_OBJECT, js->natives[NATIVE_RANDOMUUID]);
            struct js_value uuid = callargument(js, &method, 0, 0);
            unsigned int url = concat(js, concat(js, concat(js, internstring(js, "blob:"), tostring(js, &origin)), internstring(js, "/")), tostring(js, &uuid));

            js->throwing = 0;

            putproperty(js, registry.number, concat(js, internstring(js, "@@blob:"), url), first);

            return value(JS_STRING, url);

        }

    case NATIVE_REVOKEOBJECTURL:
        {

            struct js_value registry = value(JS_OBJECT, js->natives[NATIVE_NEWURL]);

            deleteproperty(js, &registry, concat(js, internstring(js, "@@blob:"), tostring(js, first)));

            return undefined();

        }

    case NATIVE_FILEREADER:
        if (self->type == JS_OBJECT && (unsigned int)self->number != js->global)
        {

            struct js_value zero = value(JS_NUMBER, 0);
            struct js_value nothing = value(JS_NULL, 0);

            putproperty(js, self->number, internstring(js, "readyState"), &zero);
            putproperty(js, self->number, internstring(js, "result"), &nothing);
            putproperty(js, self->number, internstring(js, "error"), &nothing);
            addnative(js, self->number, "readAsText", NATIVE_READAS);
            addnative(js, self->number, "readAsDataURL", NATIVE_READASURL);
            addnative(js, self->number, "readAsArrayBuffer", NATIVE_READASBUFFER);
            addnative(js, self->number, "readAsBinaryString", NATIVE_READAS);
            addnative(js, self->number, "abort", NATIVE_NOOP);
            addnative(js, self->number, "addEventListener", NATIVE_XHRLISTEN);
            addnative(js, self->number, "removeEventListener", NATIVE_NOOP);

            return copyvalue(self);

        }

        return undefined();

    case NATIVE_READAS:
    case NATIVE_READASURL:
    case NATIVE_READASBUFFER:
        if (self->type == JS_OBJECT && first->type == JS_OBJECT)
        {

            struct js_value data = getproperty(js, first, internstring(js, "@@data"));
            struct js_value type = getproperty(js, first, internstring(js, "type"));
            struct js_value loading = value(JS_NUMBER, 1);
            struct js_value deliver = objectvalue(newobject(js, KIND_NATIVE, 0, NATIVE_READERDELIVER));
            char *text = (data.type == JS_STRING) ? getstring(js, data.number) : "";
            unsigned int media = (type.type == JS_STRING && getstring(js, type.number)[0]) ? (unsigned int)type.number : internstring(js, "application/octet-stream");
            struct js_value result = (native->data == NATIVE_READASBUFFER) ? objectvalue(stringbuffer(js, text)) : (native->data == NATIVE_READASURL) ? value(JS_STRING, concat(js, concat(js, concat(js, internstring(js, "data:"), media), internstring(js, ";base64,")), base64(js, getstring(js, data.number), 1))) : copyvalue(&data);

            if (!deliver.number)
                return undefined();

            putproperty(js, self->number, internstring(js, "readyState"), &loading);
            putproperty(js, self->number, internstring(js, "@@result"), &result);
            putproperty(js, deliver.number, internstring(js, "@@reader"), self);
            queuejob(js, JOB_CALL, 0, 0, &deliver);

        }

        return undefined();

    case NATIVE_READERDELIVER:
        {

            struct js_value reader = getproperty(js, &call->function, internstring(js, "@@reader"));
            struct js_value result = (reader.type == JS_OBJECT) ? getproperty(js, &reader, internstring(js, "@@result")) : undefined();
            struct js_value done = value(JS_NUMBER, 2);

            if (reader.type != JS_OBJECT)
                return undefined();

            putproperty(js, reader.number, internstring(js, "readyState"), &done);
            putproperty(js, reader.number, internstring(js, "result"), &result);
            fireobject(js, &reader, "load", 0);
            fireobject(js, &reader, "loadend", 0);

            return undefined();

        }

    case NATIVE_ARRAYBUFFER:
        return objectvalue(newtyped(js, 0, call));

    case NATIVE_ISVIEW:
        return value(JS_BOOLEAN, first->type == JS_OBJECT && typedof(js, first->number));

    case NATIVE_TYPEDSET:
        {

            unsigned int type = (self->type == JS_OBJECT) ? typedof(js, self->number) : 0;
            struct js_value items = listof(js, first);
            unsigned int offset = (call->count > 1) ? (unsigned int)tonumber(js, second) : 0;
            unsigned int length = lengthof(js, self);

            if (!type)
                return undefined();

            if (offset + lengthof(js, &items) > length)
            {

                throwerror(js, NATIVE_RANGEERROR, "offset is out of bounds");

                return undefined();

            }

            for (i = 0; i < lengthof(js, &items); i++)
            {

                struct js_value item = itemat(js, &items, i);
                struct js_value coerced = numbervalue(typedcoerce(type, toreal(js, &item)));

                putproperty(js, self->number, numberstring(js, offset + i), &coerced);

            }

            return undefined();

        }

    case NATIVE_SUBARRAY:
        {

            unsigned int type = (self->type == JS_OBJECT) ? typedof(js, self->number) : 0;
            int length = (int)lengthof(js, self);
            int start = (call->count && first->type != JS_UNDEFINED) ? tonumber(js, first) : 0;
            int end = (call->count > 1 && second->type != JS_UNDEFINED) ? tonumber(js, second) : length;
            struct call made;
            struct js_value part = newarray(js);

            if (!type)
                return undefined();

            start = (start < 0) ? ((start + length < 0) ? 0 : start + length) : ((start > length) ? length : start);
            end = (end < 0) ? ((end + length < 0) ? 0 : end + length) : ((end > length) ? length : end);

            for (i = (unsigned int)start; (int)i < end; i++)
            {

                struct js_value item = itemat(js, self, i);

                pusharray(js, &part, &item);

            }

            initcall(&made, 0, 0);

            made.arguments[0] = copyvalue(&part);
            made.count = 1;

            return objectvalue(newtyped(js, type, &made));

        }

    case NATIVE_STRINGRAW:
        {

            struct js_value raw = getproperty(js, first, internstring(js, "raw"));
            unsigned int length = lengthof(js, &raw);
            unsigned int text = internstring(js, "");

            for (i = 0; i < length && !js->throwing; i++)
            {

                struct js_value part = itemat(js, &raw, i);

                text = concat(js, text, tostring(js, &part));

                if (i + 1 < length && i + 1 < call->count)
                    text = concat(js, text, tostring(js, &call->arguments[i + 1]));

            }

            return value(JS_STRING, text);

        }

    case NATIVE_REVOCABLE:
        {

            struct js_value result = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value revoke = value(JS_OBJECT, js->natives[NATIVE_NOOP]);
            struct js_value proxy;

            if (first->type != JS_OBJECT || second->type != JS_OBJECT || !result.number)
            {

                throwerror(js, NATIVE_TYPEERROR, "Cannot create proxy with a non-object as target or handler");

                return undefined();

            }

            proxy = value(JS_OBJECT, newobject(js, KIND_PROXY, 0, first->number));

            if (proxy.number)
                putproperty(js, proxy.number, internstring(js, "@@handler"), second);

            putproperty(js, result.number, internstring(js, "proxy"), &proxy);
            putproperty(js, result.number, internstring(js, "revoke"), &revoke);

            return value(JS_OBJECT, result.number);

        }

    case NATIVE_CAPTURESTACK:
        if (first->type == JS_OBJECT)
        {

            struct js_value stack = value(JS_STRING, internstring(js, "Error\n    at <anonymous>"));

            putproperty(js, first->number, internstring(js, "stack"), &stack);

        }

        return undefined();

    case NATIVE_BIGINT:
        return numbervalue(number_trunc(toreal(js, first)));

    case NATIVE_BIGINTN:
    case NATIVE_BIGINTSIGNED:
        {

            double bits = number_pow(2, toreal(js, first));
            double number = number_mod(number_trunc(toreal(js, second)), bits);

            if (number < 0)
                number += bits;

            if (native->data == NATIVE_BIGINTSIGNED && number >= bits / 2)
                number -= bits;

            return numbervalue(number);

        }

    case NATIVE_XPATHEVALUATOR:
        {

            struct js_value evaluator = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value create = value(JS_OBJECT, js->natives[NATIVE_XPATHEVALUATOR]);
            struct js_value evaluate = value(JS_OBJECT, js->natives[NATIVE_XPATHEVALUATE]);

            if (!evaluator.number)
                return undefined();

            putproperty(js, evaluator.number, internstring(js, "createExpression"), &create);
            putproperty(js, evaluator.number, internstring(js, "evaluate"), &evaluate);

            return value(JS_OBJECT, evaluator.number);

        }

    case NATIVE_XPATHEVALUATE:
        {

            struct js_value result = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value nothing = value(JS_NULL, 0);
            struct js_value zero = value(JS_NUMBER, 0);
            struct js_value none = value(JS_OBJECT, js->natives[NATIVE_ZERO]);

            if (!result.number)
                return undefined();

            putproperty(js, result.number, internstring(js, "snapshotLength"), &zero);
            putproperty(js, result.number, internstring(js, "singleNodeValue"), &nothing);
            putproperty(js, result.number, internstring(js, "snapshotItem"), &none);
            putproperty(js, result.number, internstring(js, "iterateNext"), &none);

            return value(JS_OBJECT, result.number);

        }

    case NATIVE_NEWWEAKMAP:
    case NATIVE_NEWWEAKSET:
        {

            struct js_value tag = value(JS_STRING, internstring(js, (native->data == NATIVE_NEWWEAKMAP) ? "WeakMap" : "WeakSet"));
            struct js_value maker = objectvalue(js->natives[(native->data == NATIVE_NEWWEAKMAP) ? NATIVE_NEWMAP : NATIVE_NEWSET]);
            struct js_value collection = callargument(js, &maker, self, first);

            if (collection.type == JS_OBJECT)
                putproperty(js, collection.number, internstring(js, "@@toStringTag"), &tag);

            return copyvalue(&collection);

        }

    case NATIVE_ASYNCDRAIN:
        {

            struct js_value maker = getproperty(js, first, internstring(js, "@@asyncIterator"));
            struct js_value list = newarray(js);
            unsigned int count;

            if (!isfunction(js, &maker) || (first->type == JS_OBJECT && findproperty(js, first->number, internstring(js, "@@async"))))
            {

                struct js_value items = listof(js, first);

                for (i = 0; i < lengthof(js, &items) && !js->throwing; i++)
                {

                    struct js_value item = itemat(js, &items, i);
                    struct js_value settled = awaitvalue(js, &item);

                    if (!js->throwing)
                        pusharray(js, &list, &settled);

                }

                return copyvalue(&list);

            }

            {

                struct js_value iterator = callwith(js, &maker, first);
                struct js_value next = getproperty(js, &iterator, internstring(js, "next"));

                for (count = 0; count < GENERATORLIMIT * 4 && list.type == JS_OBJECT && isfunction(js, &next) && !js->throwing; count++)
                {

                    struct js_value step = callwith(js, &next, &iterator);
                    struct js_value settled = awaitvalue(js, &step);
                    struct js_value done = (settled.type == JS_OBJECT) ? getproperty(js, &settled, internstring(js, "done")) : value(JS_BOOLEAN, 1);
                    struct js_value item = (settled.type == JS_OBJECT) ? getproperty(js, &settled, internstring(js, "value")) : undefined();

                    if (js->throwing || truthy(js, &done))
                        break;

                    pusharray(js, &list, &item);

                }

            }

            return copyvalue(&list);

        }

    case NATIVE_CREATECOMMENT:
        return nodevalue(js, html_createcomment(js->document, (call->count) ? getstring(js, tostring(js, first)) : ""));

    case NATIVE_FUNCTION:
    case NATIVE_ASYNCFUNCTION:
        {

            unsigned int made = compilefunction(js, call, (native->data == NATIVE_ASYNCFUNCTION) ? "(async function anonymous(" : "(function anonymous(");

            return (made) ? objectvalue(made) : undefined();

        }

    case NATIVE_EVAL:
        {

            unsigned int scope = (js->evalscope) ? js->evalscope : js->global;
            unsigned int node;

            js->evalscope = 0;

            if (first->type != JS_STRING)
                return copyvalue(first);

            node = parsesource(js, first->number, 1);

            if (node)
                return evaluate(js, node, scope);

            node = parsesource(js, first->number, 0);

            if (!node)
            {

                throwerror(js, NATIVE_SYNTAXERROR, "Invalid or unexpected token");

                return undefined();

            }

            {

                struct completion completion;

                completion.type = COMPLETION_NORMAL;

                hoistlist(js, (scope == js->global) ? scope : functionscope(js, scope), node);

                return execlist(js, node, scope, &completion);

            }

        }

    case NATIVE_PROXY:
        {

            struct js_value proxy;

            if (first->type != JS_OBJECT || second->type != JS_OBJECT)
            {

                throwerror(js, NATIVE_TYPEERROR, "Cannot create proxy with a non-object as target or handler");

                return undefined();

            }

            proxy = value(JS_OBJECT, newobject(js, KIND_PROXY, 0, first->number));

            if (proxy.number)
                putproperty(js, proxy.number, internstring(js, "@@handler"), second);

            return value(JS_OBJECT, proxy.number);

        }

    case NATIVE_REFLECTGET:
        return getproperty(js, first, keyname(js, second));

    case NATIVE_REFLECTSET:
        setproperty(js, first, keyname(js, second), &call->arguments[2]);

        return value(JS_BOOLEAN, !js->throwing);

    case NATIVE_REFLECTHAS:
        return value(JS_BOOLEAN, first->type == JS_OBJECT && hasproperty(js, first, keyname(js, second)));

    case NATIVE_REFLECTDELETE:
        if (first->type == JS_OBJECT)
            deleteproperty(js, first, keyname(js, second));

        return value(JS_BOOLEAN, 1);

    case NATIVE_REFLECTOWNKEYS:
    case NATIVE_OWNNAMES:
        if (first->type == JS_OBJECT && js->objects[first->number].kind == KIND_ARRAY)
        {

            struct js_value result = keysof(js, first->number, KEYS_ALL);
            struct js_value length = value(JS_STRING, internstring(js, "length"));

            pusharray(js, &result, &length);

            return copyvalue(&result);

        }

        return (first->type == JS_OBJECT) ? keysof(js, first->number, KEYS_ALL) : newarray(js);

    case NATIVE_REFLECTAPPLY:
        return reflectcall(js, first, second, &call->arguments[2], 0);

    case NATIVE_REFLECTCONSTRUCT:
        return reflectcall(js, first, 0, second, 1);

    case NATIVE_REFLECTTRUE:
        return value(JS_BOOLEAN, 1);

    case NATIVE_ARRAYFROM:
        {

            struct js_value result = newarray(js);
            struct js_value list = listof(js, first);
            unsigned int length = 0;

            first = &list;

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

            return copyvalue(&result);

        }

    case NATIVE_OBJECT:
        return (first->type == JS_OBJECT) ? copyvalue(&call->arguments[0]) : value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));

    case NATIVE_KEYS:
    case NATIVE_VALUES:
        if (self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY)
        {

            struct js_value result = newarray(js);

            for (i = 0; i < js->objects[self->number].data; i++)
            {

                struct js_value index = (native->data == NATIVE_VALUES) ? itemat(js, self, i) : value(JS_NUMBER, i);

                pusharray(js, &result, &index);

            }

            return copyvalue(&result);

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

            return copyvalue(&result);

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

            return value(JS_STRING, concat(js, concat(js, internstring(js, "[object "), objecttag(js, self)), internstring(js, "]")));

        }

    case NATIVE_EVENT:
        {

            struct js_value event = newevent(js, internstring(js, getstring(js, tostring(js, first))));

            if (event.number)
            {

                struct js_value bubbles = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "bubbles")) : value(JS_BOOLEAN, 0);
                struct js_value cancelable = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "cancelable")) : value(JS_BOOLEAN, 0);
                struct js_value detail = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "detail")) : value(JS_NULL, 0);
                struct js_value no = value(JS_BOOLEAN, 0);
                struct js_value zero = value(JS_NUMBER, 0);

                if (second->type == JS_OBJECT)
                {

                    struct js_value keys = keysof(js, second->number, 0);
                    unsigned int count = lengthof(js, &keys);

                    for (i = 0; i < count; i++)
                    {

                        struct js_value key = itemat(js, &keys, i);
                        struct js_value field = getproperty(js, second, tostring(js, &key));

                        if (!cstring_match(getstring(js, tostring(js, &key)), "type"))
                            putproperty(js, event.number, tostring(js, &key), &field);

                    }

                }

                bubbles = value(JS_BOOLEAN, truthy(js, &bubbles));
                cancelable = value(JS_BOOLEAN, truthy(js, &cancelable));

                putproperty(js, event.number, internstring(js, "bubbles"), &bubbles);
                putproperty(js, event.number, internstring(js, "cancelable"), &cancelable);
                putproperty(js, event.number, internstring(js, "detail"), &detail);
                putproperty(js, event.number, internstring(js, "isTrusted"), &no);
                putproperty(js, event.number, internstring(js, "eventPhase"), &zero);

                for (i = 0; i < KEYFIELDS; i++)
                {

                    if (!findproperty(js, event.number, internstring(js, keyfields[i])))
                        putproperty(js, event.number, internstring(js, keyfields[i]), &zero);

                }

            }

            return copyvalue(&event);

        }

    case NATIVE_CREATEEVENT:
        {

            struct js_value event = newevent(js, internstring(js, ""));

            if (event.number)
            {

                addnative(js, event.number, "initEvent", NATIVE_INITEVENT);
                addnative(js, event.number, "initCustomEvent", NATIVE_INITEVENT);

            }

            return copyvalue(&event);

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
        if (kind == KIND_PLAIN && (unsigned int)self->number != js->global && first->type == JS_OBJECT)
        {

            struct js_value prevented;

            dispatchobject(js, self, first);

            prevented = getproperty(js, first, internstring(js, "defaultPrevented"));

            return value(JS_BOOLEAN, !truthy(js, &prevented));

        }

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
        return (nodeof(js, first)) ? value(JS_OBJECT, newobject(js, KIND_COMPUTED, 0, nodeof(js, first))) : undefined();

    case NATIVE_SETSTYLEPROPERTY:
    case NATIVE_REMOVESTYLEPROPERTY:
        if (kind == KIND_STYLE)
        {

            setstyle(js, js->objects[self->number].data, getstring(js, tostring(js, first)), (native->data == NATIVE_SETSTYLEPROPERTY) ? getstring(js, tostring(js, second)) : "", (native->data == NATIVE_SETSTYLEPROPERTY && call->count > 2) ? getstring(js, tostring(js, &call->arguments[2])) : 0);

            js->changed++;

        }

        return undefined();

    case NATIVE_STYLEPRIORITY:
        if (kind == KIND_STYLE)
        {

            char *style = html_getattribute(js->document, js->objects[self->number].data, "style");
            char name[SELECTORSIZE];
            struct declaration found = findstyle(style, name, stylename(getstring(js, tostring(js, first)), name));
            unsigned int colon;

            if (found.length)
            {

                colon = buffer_findbyte(style + found.start, found.length, ':') + 1;

                if (valuelength(style + found.start + colon, found.length - colon) != trimlength(style + found.start + colon, found.length - colon))
                    return value(JS_STRING, internstring(js, "important"));

            }

        }

        return value(JS_STRING, internstring(js, ""));

    case NATIVE_PROPERTYVALUE:
        if (kind == KIND_COMPUTED)
            return computedvalue(js, js->objects[self->number].data, getstring(js, tostring(js, first)));

        if (kind == KIND_STYLE)
        {

            char *text = getstring(js, tostring(js, first));
            char *name = getstring(js, addstring(js, text, cstring_length(text)));
            unsigned int count = 0;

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
        {

            unsigned int prototype = prototypeof(js, first);

            return (prototype) ? objectvalue(prototype) : value(JS_NULL, 0);

        }

    case NATIVE_SETPROTOTYPE:
        setprototype(js, first, second);

        return copyvalue(&call->arguments[0]);

    case NATIVE_SYMBOL:
        {

            unsigned int text = concat(js, concat(js, internstring(js, "@@symbol("), (first->type == JS_UNDEFINED) ? internstring(js, "") : tostring(js, first)), internstring(js, ")#"));

            return value(JS_STRING, concat(js, text, numberstring(js, ++js->symbolcount)));

        }

    case NATIVE_SYMBOLFOR:
        return value(JS_STRING, concat(js, concat(js, internstring(js, "@@symbol("), tostring(js, first)), internstring(js, ")")));

    case NATIVE_SYMBOLKEYFOR:
        {

            char *text = (first->type == JS_STRING) ? getstring(js, first->number) : "";
            unsigned int length = cstring_length(text);

            if (length < 10 || !buffer_match(text, "@@symbol(", 9) || text[length - 1] != ')')
                return undefined();

            return value(JS_STRING, addstring(js, text + 9, length - 10));

        }

    case NATIVE_ASSIGN:
        for (i = 1; i < call->count && first->type == JS_OBJECT; i++)
        {

            if (call->arguments[i].type != JS_OBJECT)
                continue;

            copyproperties(js, first, &call->arguments[i], 1);

        }

        return call->arguments[0];

    case NATIVE_CREATE:
        {

            struct js_value created = objectvalue(newobject(js, KIND_PLAIN, (first->type == JS_OBJECT) ? (unsigned int)first->number : 0, 0));
            struct js_value yes = value(JS_BOOLEAN, 1);

            if (created.number && first->type == JS_NULL)
                putproperty(js, created.number, internstring(js, "@@nullproto"), &yes);

            if (created.number && second->type == JS_OBJECT)
            {

                struct js_value keys = keysof(js, second->number, 0);

                for (i = 0; i < lengthof(js, &keys); i++)
                {

                    struct js_value key = itemat(js, &keys, i);
                    struct js_value descriptor = getproperty(js, second, key.number);

                    if (descriptor.type == JS_OBJECT)
                        defineproperty(js, &created, key.number, &descriptor);

                }

            }

            return copyvalue(&created);

        }

    case NATIVE_IDENTITY:
        return copyvalue(&call->arguments[0]);

    case NATIVE_FETCH:
        {

            struct js_value request = (first->type == JS_OBJECT && findproperty(js, first->number, internstring(js, "@@request"))) ? copyvalue(first) : undefined();
            struct js_value url = (request.type == JS_OBJECT) ? getproperty(js, first, internstring(js, "url")) : value(JS_STRING, tostring(js, first));
            struct js_value method = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "method")) : (request.type == JS_OBJECT) ? getproperty(js, &request, internstring(js, "method")) : undefined();
            struct js_value body = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "body")) : (request.type == JS_OBJECT) ? getproperty(js, &request, internstring(js, "@@body")) : undefined();
            struct js_value headers = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "headers")) : (request.type == JS_OBJECT) ? getproperty(js, &request, internstring(js, "headers")) : undefined();
            struct js_value type = contenttype(js, &headers);
            struct js_response loaded;

            if (type.type == JS_UNDEFINED && request.type == JS_OBJECT && second->type == JS_OBJECT)
            {

                struct js_value own = getproperty(js, &request, internstring(js, "headers"));

                type = contenttype(js, &own);

            }

            loadurl(js, &method, &url, &body, &type, &loaded);

            if (!loaded.status)
            {

                struct js_value error = newerror(js, NATIVE_TYPEERROR, "Failed to fetch");

                return promisevalue(js, PROMISE_REJECTED, &error);

            }

            {

                struct js_value response = newresponse(js, &url, &loaded);

                return promisevalue(js, PROMISE_FULFILLED, &response);

            }

        }

    case NATIVE_WEAKREF:
        if (self->type == JS_OBJECT && (unsigned int)self->number != js->global && first->type == JS_OBJECT)
        {

            putproperty(js, self->number, internstring(js, "@@target"), first);
            addnative(js, self->number, "deref", NATIVE_DEREF);

            return copyvalue(self);

        }

        throwerror(js, NATIVE_TYPEERROR, "WeakRef: target must be an object");

        return undefined();

    case NATIVE_DEREF:
        return (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, "@@target")) : undefined();

    case NATIVE_FINALIZATION:
        if (self->type == JS_OBJECT && (unsigned int)self->number != js->global)
        {

            addnative(js, self->number, "register", NATIVE_NOOP);
            addnative(js, self->number, "unregister", NATIVE_NOOP);

            return copyvalue(self);

        }

        return undefined();

    case NATIVE_UTTERANCE:
        if (self->type == JS_OBJECT && (unsigned int)self->number != js->global)
        {

            struct js_value text = (call->count) ? value(JS_STRING, tostring(js, first)) : stringvalue(js, "");
            struct js_value one = value(JS_NUMBER, 1);
            struct js_value empty = stringvalue(js, "");
            struct js_value nothing = value(JS_NULL, 0);

            putproperty(js, self->number, internstring(js, "text"), &text);
            putproperty(js, self->number, internstring(js, "lang"), &empty);
            putproperty(js, self->number, internstring(js, "voice"), &nothing);
            putproperty(js, self->number, internstring(js, "rate"), &one);
            putproperty(js, self->number, internstring(js, "pitch"), &one);
            putproperty(js, self->number, internstring(js, "volume"), &one);
            addnative(js, self->number, "addEventListener", NATIVE_XHRLISTEN);
            addnative(js, self->number, "removeEventListener", NATIVE_NOOP);

            return copyvalue(self);

        }

        return undefined();

    case NATIVE_HEADERS:
        if (self->type == JS_OBJECT && (unsigned int)self->number != js->global)
        {

            fillheaders(js, self, first);

            return copyvalue(self);

        }

        return newheaders(js, first);

    case NATIVE_HEADERCALL:
        {

            struct js_value target = getproperty(js, &call->function, internstring(js, "@@native"));
            char lower[SELECTORSIZE];

            lowername(getstring(js, tostring(js, first)), lower);

            {

                struct js_value lowered = stringvalue(js, lower);

                movevalue(&call->arguments[0], &lowered);

            }

            return callparams(js, (unsigned int)target.number, call);

        }

    case NATIVE_RESPONSE:
    case NATIVE_RESPONSESTATIC:
        {

            struct js_property *prototype = findproperty(js, js->natives[NATIVE_RESPONSE], internstring(js, "prototype"));
            struct js_value response = (native->data == NATIVE_RESPONSE && self->type == JS_OBJECT && (unsigned int)self->number != js->global) ? copyvalue(self) : objectvalue(newobject(js, KIND_PLAIN, (prototype && prototype->value.type == JS_OBJECT) ? (unsigned int)prototype->value.number : 0, 0));
            struct js_value init = (second->type == JS_OBJECT) ? copyvalue(second) : undefined();
            struct js_value status = (init.type == JS_OBJECT) ? getproperty(js, &init, internstring(js, "status")) : undefined();
            struct js_value given = (init.type == JS_OBJECT) ? getproperty(js, &init, internstring(js, "headers")) : undefined();
            struct js_value headers = newheaders(js, &given);
            struct js_value empty = stringvalue(js, "");
            struct js_value body;

            if (!response.number || !headers.number)
                return undefined();

            if (native->data == NATIVE_RESPONSESTATIC)
            {

                struct js_value stringify = objectvalue(js->natives[NATIVE_STRINGIFY]);
                struct js_value name = stringvalue(js, "content-type");
                struct js_value type = stringvalue(js, "application/json");
                struct js_value entries = paramsof(js, &headers);

                body = callargument(js, &stringify, 0, first);

                addheader(js, &entries, &name, &type);

            }

            else
            {

                body = (first->type == JS_UNDEFINED || first->type == JS_NULL) ? stringvalue(js, "") : value(JS_STRING, tostring(js, first));

            }

            fillresponse(js, &response, (status.type == JS_UNDEFINED) ? 200 : (unsigned int)toreal(js, &status), &headers, &body, &empty);

            if (init.type == JS_OBJECT)
            {

                struct js_value text = getproperty(js, &init, internstring(js, "statusText"));

                if (text.type == JS_STRING)
                    putproperty(js, response.number, internstring(js, "statusText"), &text);

            }

            return copyvalue(&response);

        }

    case NATIVE_RESPONSECLONE:
    case NATIVE_REQUESTCLONE:
        if (self->type == JS_OBJECT)
        {

            struct js_value copy = objectvalue(newobject(js, KIND_PLAIN, js->objects[self->number].parent, 0));
            struct js_value headers = getproperty(js, self, internstring(js, "headers"));
            struct js_value fresh;

            if (!copy.number)
                return undefined();

            copyproperties(js, &copy, self, 1);

            fresh = newheaders(js, &headers);

            putproperty(js, copy.number, internstring(js, "headers"), &fresh);

            return copyvalue(&copy);

        }

        return undefined();

    case NATIVE_REQUEST:
        {

            struct js_property *prototype = findproperty(js, js->natives[NATIVE_REQUEST], internstring(js, "prototype"));
            struct js_value request = (self->type == JS_OBJECT && (unsigned int)self->number != js->global) ? copyvalue(self) : objectvalue(newobject(js, KIND_PLAIN, (prototype && prototype->value.type == JS_OBJECT) ? (unsigned int)prototype->value.number : 0, 0));
            struct js_value source = (first->type == JS_OBJECT && findproperty(js, first->number, internstring(js, "@@request"))) ? copyvalue(first) : undefined();
            struct js_value address = (source.type == JS_OBJECT) ? getproperty(js, &source, internstring(js, "url")) : value(JS_STRING, tostring(js, first));
            struct js_value method = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "method")) : (source.type == JS_OBJECT) ? getproperty(js, &source, internstring(js, "method")) : undefined();
            struct js_value given = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "headers")) : (source.type == JS_OBJECT) ? getproperty(js, &source, internstring(js, "headers")) : undefined();
            struct js_value body = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "body")) : (source.type == JS_OBJECT) ? getproperty(js, &source, internstring(js, "@@body")) : undefined();
            struct js_value signal = (second->type == JS_OBJECT) ? getproperty(js, second, internstring(js, "signal")) : undefined();
            struct js_value headers = newheaders(js, &given);
            struct js_value url = value(JS_STRING, absoluteurl(js, tostring(js, &address)));
            struct js_value yes = value(JS_BOOLEAN, 1);
            char upper[SELECTORSIZE];
            char *verb;

            if (!request.number || !headers.number)
                return undefined();

            verb = (method.type == JS_UNDEFINED) ? "GET" : getstring(js, tostring(js, &method));

            for (i = 0; verb[i] && i + 1 < SELECTORSIZE; i++)
                upper[i] = (verb[i] >= 'a' && verb[i] <= 'z') ? verb[i] - 32 : verb[i];

            upper[i] = '\0';

            {

                struct js_value upperised = stringvalue(js, upper);

                putproperty(js, request.number, internstring(js, "method"), &upperised);

            }

            putproperty(js, request.number, internstring(js, "url"), &url);
            putproperty(js, request.number, internstring(js, "headers"), &headers);
            putproperty(js, request.number, internstring(js, "@@body"), &body);
            putproperty(js, request.number, internstring(js, "@@request"), &yes);

            if (signal.type == JS_OBJECT)
                putproperty(js, request.number, internstring(js, "signal"), &signal);

            addnative(js, request.number, "clone", NATIVE_REQUESTCLONE);
            addnative(js, request.number, "text", NATIVE_RESPONSETEXT);
            addnative(js, request.number, "json", NATIVE_RESPONSEJSON);

            return request;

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
        {

            struct js_property *type = (self->type == JS_OBJECT) ? findproperty(js, self->number, internstring(js, "@@type")) : 0;
            char *name = getstring(js, tostring(js, first));

            if (type && cstring_length(name) == 12 && findword(name, 12, "content-type"))
                return copyvalue(&type->value);

            return value(JS_NULL, 0);

        }

    case NATIVE_XHRALLHEADERS:
        {

            struct js_property *type = (self->type == JS_OBJECT) ? findproperty(js, self->number, internstring(js, "@@type")) : 0;

            if (!type || type->value.type != JS_STRING)
                return value(JS_STRING, internstring(js, ""));

            return value(JS_STRING, concat(js, concat(js, internstring(js, "content-type: "), type->value.number), internstring(js, "\r\n")));

        }

    case NATIVE_GENERATORNEXT:
    case NATIVE_GENERATORRETURN:
        {

            struct js_value step = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value position = getproperty(js, self, internstring(js, "@@index"));
            int at = (native->data == NATIVE_GENERATORRETURN) ? (int)lengthof(js, self) : tonumber(js, &position);
            struct js_value item = (at < (int)lengthof(js, self)) ? itemat(js, self, at) : (native->data == NATIVE_GENERATORRETURN) ? copyvalue(first) : (at == (int)lengthof(js, self)) ? getproperty(js, self, internstring(js, "@@result")) : undefined();
            struct js_value done = value(JS_BOOLEAN, at >= (int)lengthof(js, self));
            struct js_value after = value(JS_NUMBER, at + 1);

            if (!step.number || self->type != JS_OBJECT)
                return undefined();

            putproperty(js, self->number, internstring(js, "@@index"), &after);

            if (findproperty(js, self->number, internstring(js, "@@async")))
            {

                unsigned int promise = newpromise(js);
                struct js_value awaited = awaitvalue(js, &item);

                if (!promise)
                    return undefined();

                if (js->throwing)
                {

                    js->throwing = 0;
                    js->suspended = 0;

                    settlepromise(js, promise, PROMISE_REJECTED, &js->thrown);

                    return value(JS_OBJECT, promise);

                }

                putproperty(js, step.number, internstring(js, "value"), &awaited);
                putproperty(js, step.number, internstring(js, "done"), &done);
                settlepromise(js, promise, PROMISE_FULFILLED, &step);

                return value(JS_OBJECT, promise);

            }

            putproperty(js, step.number, internstring(js, "value"), &item);
            putproperty(js, step.number, internstring(js, "done"), &done);

            return copyvalue(&step);

        }

    case NATIVE_GENERATORTHROW:
        if (self->type == JS_OBJECT)
        {

            struct js_value end = value(JS_NUMBER, lengthof(js, self) + 1);

            putproperty(js, self->number, internstring(js, "@@index"), &end);

        }

        js->throwing = 1;
        js->thrown = copyvalue(first);

        return undefined();

    case NATIVE_INTERSECTIONOBSERVER:
    case NATIVE_RESIZEOBSERVER:
        {

            struct js_value observer = (self->type == JS_OBJECT && (unsigned int)self->number != js->global) ? copyvalue(self) : objectvalue(newobject(js, KIND_PLAIN, 0, 0));
            struct js_value nothing = objectvalue(js->natives[NATIVE_ZERO]);
            struct js_value norecords = objectvalue(js->natives[NATIVE_NORECORDS]);
            struct js_value observe = objectvalue(js->natives[NATIVE_OBSERVETARGET]);
            struct js_value disconnect = objectvalue(js->natives[NATIVE_OBSERVERSTOP]);
            struct js_value kind = value(JS_NUMBER, native->data == NATIVE_RESIZEOBSERVER);

            if (!observer.number)
                return undefined();

            putproperty(js, observer.number, internstring(js, "@@callback"), first);
            putproperty(js, observer.number, internstring(js, "@@resize"), &kind);
            putproperty(js, observer.number, internstring(js, "observe"), &observe);
            putproperty(js, observer.number, internstring(js, "unobserve"), &nothing);
            putproperty(js, observer.number, internstring(js, "disconnect"), &disconnect);
            putproperty(js, observer.number, internstring(js, "takeRecords"), &norecords);

            return copyvalue(&observer);

        }

    case NATIVE_OBSERVETARGET:
        if (self->type == JS_OBJECT && first->type == JS_OBJECT && js->timercount < JS_TIMERS)
        {

            struct js_value fire = objectvalue(newobject(js, KIND_NATIVE, 0, NATIVE_OBSERVERFIRE));

            if (!fire.number)
                return undefined();

            putproperty(js, fire.number, internstring(js, "@@observer"), self);
            putproperty(js, fire.number, internstring(js, "@@target"), first);

            queuetimer(js, fire.number, 0);

        }

        return undefined();

    case NATIVE_OBSERVERSTOP:
        if (self->type == JS_OBJECT)
        {

            struct js_value yes = value(JS_BOOLEAN, 1);

            putproperty(js, self->number, internstring(js, "@@stopped"), &yes);

        }

        return undefined();

    case NATIVE_OBSERVERFIRE:
        {

            struct js_value observer = getproperty(js, &call->function, internstring(js, "@@observer"));
            struct js_value target = getproperty(js, &call->function, internstring(js, "@@target"));
            struct js_value callback = getproperty(js, &observer, internstring(js, "@@callback"));
            struct js_value resize = getproperty(js, &observer, internstring(js, "@@resize"));
            struct js_value stopped = getproperty(js, &observer, internstring(js, "@@stopped"));
            struct js_value entry = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
            struct js_value entries = newarray(js);
            struct js_value rect = objectvalue(rectobject(js, nodeof(js, &target), 0));
            struct js_value time = numbervalue(js->ticks);
            struct js_value bound = objectvalue(newobject(js, KIND_BOUND, 0, (unsigned int)callback.number));
            struct js_value arguments = newarray(js);

            if (truthy(js, &stopped) || !isfunction(js, &callback) || !entry.number || !rect.number || !bound.number)
                return undefined();

            putproperty(js, entry.number, internstring(js, "target"), &target);
            putproperty(js, entry.number, internstring(js, "time"), &time);

            if (truthy(js, &resize))
            {

                struct js_value content = objectvalue(rectobject(js, nodeof(js, &target), 1));
                struct js_value size = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
                struct js_value sizes = newarray(js);
                struct js_value across = getproperty(js, &content, internstring(js, "width"));
                struct js_value down = getproperty(js, &content, internstring(js, "height"));

                if (size.number)
                {

                    putproperty(js, size.number, internstring(js, "inlineSize"), &across);
                    putproperty(js, size.number, internstring(js, "blockSize"), &down);
                    pusharray(js, &sizes, &size);

                }

                putproperty(js, entry.number, internstring(js, "contentRect"), &content);
                putproperty(js, entry.number, internstring(js, "contentBoxSize"), &sizes);
                putproperty(js, entry.number, internstring(js, "borderBoxSize"), &sizes);

            }

            else
            {

                struct js_value yes = value(JS_BOOLEAN, 1);
                struct js_value one = value(JS_NUMBER, 1);
                struct js_value nothing = value(JS_NULL, 0);

                putproperty(js, entry.number, internstring(js, "isIntersecting"), &yes);
                putproperty(js, entry.number, internstring(js, "intersectionRatio"), &one);
                putproperty(js, entry.number, internstring(js, "boundingClientRect"), &rect);
                putproperty(js, entry.number, internstring(js, "intersectionRect"), &rect);
                putproperty(js, entry.number, internstring(js, "rootBounds"), &nothing);

            }

            pusharray(js, &entries, &entry);
            pusharray(js, &arguments, &entries);
            pusharray(js, &arguments, &observer);
            putproperty(js, bound.number, internstring(js, "this"), &observer);
            putproperty(js, bound.number, internstring(js, "arguments"), &arguments);
            callwith(js, &bound, &observer);

            return undefined();

        }

    case NATIVE_OBSERVER:
        {

            struct js_value observer = (self->type == JS_OBJECT && (unsigned int)self->number != js->global) ? copyvalue(self) : objectvalue(newobject(js, KIND_PLAIN, 0, 0));
            struct js_value records = newarray(js);

            if (!observer.number)
                return undefined();

            putproperty(js, observer.number, internstring(js, "@@callback"), first);
            putproperty(js, observer.number, internstring(js, "@@records"), &records);
            addnative(js, observer.number, "observe", NATIVE_MUTATIONOBSERVE);
            addnative(js, observer.number, "disconnect", NATIVE_MUTATIONSTOP);
            addnative(js, observer.number, "takeRecords", NATIVE_MUTATIONTAKE);

            return observer;

        }

    case NATIVE_MUTATIONOBSERVE:
        node = nodeof(js, first);

        if (self->type == JS_OBJECT && node && second->type == JS_OBJECT)
        {

            struct js_value filter = getproperty(js, second, internstring(js, "attributeFilter"));
            struct js_observation *observation = 0;
            unsigned int flags = 0;

            flags |= optionflag(js, second, "childList", OBSERVE_CHILDLIST);
            flags |= optionflag(js, second, "attributes", OBSERVE_ATTRIBUTES);
            flags |= optionflag(js, second, "characterData", OBSERVE_CHARACTERDATA);
            flags |= optionflag(js, second, "subtree", OBSERVE_SUBTREE);
            flags |= optionflag(js, second, "attributeOldValue", OBSERVE_ATTRIBUTEOLD);
            flags |= optionflag(js, second, "characterDataOldValue", OBSERVE_CHARACTEROLD);

            if ((flags & OBSERVE_ATTRIBUTEOLD) || filter.type == JS_OBJECT)
                flags |= OBSERVE_ATTRIBUTES;

            if (flags & OBSERVE_CHARACTEROLD)
                flags |= OBSERVE_CHARACTERDATA;

            for (i = 0; i < js->observationcount; i++)
            {

                if (js->observations[i].observer == (unsigned int)self->number && js->observations[i].node == node)
                    observation = &js->observations[i];

            }

            if (!observation && js->observationcount < JS_OBSERVATIONS)
                observation = &js->observations[js->observationcount++];

            if (!observation)
            {

                js->errors++;

                return undefined();

            }

            observation->observer = self->number;
            observation->node = node;
            observation->flags = flags;
            observation->filter = (filter.type == JS_OBJECT) ? filter.number : 0;

        }

        return undefined();

    case NATIVE_MUTATIONSTOP:
        for (i = 0; self->type == JS_OBJECT && i < js->observationcount; i++)
        {

            if (js->observations[i].observer != (unsigned int)self->number)
                continue;

            js->observationcount--;
            js->observations[i].observer = js->observations[js->observationcount].observer;
            js->observations[i].node = js->observations[js->observationcount].node;
            js->observations[i].flags = js->observations[js->observationcount].flags;
            js->observations[i].filter = js->observations[js->observationcount].filter;
            i--;

        }

        if (self->type == JS_OBJECT)
        {

            struct js_value records = newarray(js);

            putproperty(js, self->number, internstring(js, "@@records"), &records);

        }

        return undefined();

    case NATIVE_MUTATIONTAKE:
        if (self->type == JS_OBJECT)
        {

            struct js_value records = getproperty(js, self, internstring(js, "@@records"));
            struct js_value fresh = newarray(js);

            putproperty(js, self->number, internstring(js, "@@records"), &fresh);

            if (records.type == JS_OBJECT)
                return copyvalue(&records);

            return newarray(js);

        }

        return newarray(js);

    case NATIVE_MUTATIONDELIVER:
        {

            struct js_value observer = getproperty(js, &call->function, internstring(js, "@@observer"));
            struct js_value records = getproperty(js, &observer, internstring(js, "@@records"));
            struct js_value callback = getproperty(js, &observer, internstring(js, "@@callback"));
            struct js_value fresh = newarray(js);
            struct js_value no = value(JS_BOOLEAN, 0);
            struct call deliver;

            if (observer.type != JS_OBJECT)
                return undefined();

            putproperty(js, observer.number, internstring(js, "@@queued"), &no);
            putproperty(js, observer.number, internstring(js, "@@records"), &fresh);

            if (records.type != JS_OBJECT || !lengthof(js, &records) || !isfunction(js, &callback))
                return undefined();

            initcall(&deliver, &callback, &observer);
            deliver.arguments[0] = copyvalue(&records);
            deliver.arguments[1] = copyvalue(&observer);
            deliver.count = 2;

            callfunction(js, &deliver);

            return undefined();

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
                executor.arguments[0] = copyvalue(&resolve);
                executor.arguments[1] = copyvalue(&reject);

                executor.count = 2;

                callfunction(js, &executor);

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

                reason = copyvalue(&js->thrown);
                js->throwing = 0;

                return promisevalue(js, PROMISE_REJECTED, &reason);

            }

            if (!promise.number || !load.number || js->timercount >= JS_TIMERS)
            {

                js->errors++;

                return value(promise.type, promise.number);

            }

            pusharray(js, &arguments, &address);
            putproperty(js, load.number, internstring(js, "this"), &promise);
            putproperty(js, load.number, internstring(js, "arguments"), &arguments);

            queuetimer(js, load.number, 0);

            return copyvalue(&promise);

        }

    case NATIVE_IMPORTLOAD:
        if (self->type == JS_OBJECT && first->type == JS_STRING)
        {

            unsigned int module = fetchmodule(js, first->number);
            struct js_value result = (module) ? value(JS_OBJECT, js->modules[module - 1].namespace) : copyvalue(&js->thrown);

            js->throwing = 0;

            settlepromise(js, self->number, (module) ? PROMISE_FULFILLED : PROMISE_REJECTED, &result);

        }

        return undefined();

    case NATIVE_QUEUEMICROTASK:
        if (isfunction(js, first))
            queuejob(js, JOB_CALL, 0, 0, first);

        return undefined();

    case NATIVE_NEWURL:
    case NATIVE_URLCANPARSE:
    case NATIVE_URLPARSE:
        if (second->type == JS_UNDEFINED && !hasscheme(getstring(js, tostring(js, first))))
        {

            if (native->data == NATIVE_URLCANPARSE)
                return value(JS_BOOLEAN, 0);

            if (native->data == NATIVE_URLPARSE)
                return value(JS_NULL, 0);

            throwerror(js, NATIVE_TYPEERROR, "Invalid URL");

            return undefined();

        }

        if (native->data == NATIVE_URLCANPARSE)
            return value(JS_BOOLEAN, 1);

        return newurl(js, first, second);

    case NATIVE_URLHREF:
        return (self->type == JS_OBJECT) ? value(JS_STRING, composeurl(js, self)) : undefined();

    case NATIVE_URLSETHREF:
        if (self->type == JS_OBJECT)
        {

            char *href = getstring(js, tostring(js, first));
            struct js_value params = getproperty(js, self, internstring(js, "searchParams"));
            struct js_value entries = newarray(js);
            struct js_value search;

            spliturl(js, self->number, href, cstring_length(href));

            {

                struct js_value part = getproperty(js, self, internstring(js, "search"));

                movevalue(&search, &part);

            }

            if (params.type == JS_OBJECT)
            {

                putproperty(js, params.number, internstring(js, "@@entries"), &entries);
                parseparams(js, &entries, getstring(js, tostring(js, &search)));

            }

            urlaccessors(js, self->number);

        }

        return undefined();

    case NATIVE_URLSEARCH:
        if (self->type == JS_OBJECT)
        {

            struct js_value params = getproperty(js, self, internstring(js, "searchParams"));
            struct js_value raw = getproperty(js, self, internstring(js, "@@rawsearch"));
            struct js_value original = getproperty(js, self, internstring(js, "@@rawserialized"));
            unsigned int text;

            if (params.type != JS_OBJECT)
                return value(JS_STRING, internstring(js, ""));

            text = paramstext(js, &params);

            if (raw.type == JS_STRING && original.type == JS_STRING && cstring_match(getstring(js, original.number), getstring(js, text)))
                return (cstring_match(getstring(js, raw.number), "?")) ? stringvalue(js, "") : copyvalue(&raw);

            return (getstring(js, text)[0]) ? value(JS_STRING, concat(js, internstring(js, "?"), text)) : value(JS_STRING, internstring(js, ""));

        }

        return undefined();

    case NATIVE_URLSETSEARCH:
        if (self->type == JS_OBJECT)
        {

            struct js_value params = getproperty(js, self, internstring(js, "searchParams"));
            struct js_value entries = newarray(js);

            if (params.type == JS_OBJECT)
            {

                putproperty(js, params.number, internstring(js, "@@entries"), &entries);
                parseparams(js, &entries, getstring(js, tostring(js, first)));
                deleteproperty(js, self, internstring(js, "@@rawserialized"));

            }

        }

        return undefined();

    case NATIVE_PARAMSSIZE:
        {

            struct js_value entries = paramsof(js, self);

            return value(JS_NUMBER, lengthof(js, &entries));

        }

    case NATIVE_PARAMSSORT:
        {

            struct js_value entries = paramsof(js, self);
            unsigned int count = lengthof(js, &entries);
            unsigned int j;

            for (i = 1; i < count; i++)
            {

                struct js_value pair = itemat(js, &entries, i);
                struct js_value name = itemat(js, &pair, 0);

                for (j = i; j > 0; j--)
                {

                    struct js_value other = itemat(js, &entries, j - 1);
                    struct js_value key = itemat(js, &other, 0);

                    if (comparestrings(getstring(js, tostring(js, &key)), getstring(js, tostring(js, &name))) <= 0)
                        break;

                    putproperty(js, entries.number, numberstring(js, j), &other);

                }

                putproperty(js, entries.number, numberstring(js, j), &pair);

            }

        }

        return undefined();

    case NATIVE_GETOWNDESCRIPTOR:
        if (isproxy(js, first))
        {

            struct js_value target = proxytarget(js, first);
            struct call inner;

            if (proxytrap(js, first, "getOwnPropertyDescriptor", &inner))
            {

                inner.arguments[1] = copyvalue(second);
                inner.count = 2;

                return callfunction(js, &inner);

            }

            initcall(&inner, &call->function, 0);

            inner.arguments[0] = copyvalue(&target);
            inner.arguments[1] = copyvalue(second);
            inner.count = 2;

            return callfunction(js, &inner);

        }

        {

            struct js_property *property = (first->type == JS_OBJECT) ? findproperty(js, first->number, internstring(js, getstring(js, tostring(js, second)))) : 0;
            struct js_value descriptor;
            struct js_value yes = value(JS_BOOLEAN, 1);

            if (!property && first->type == JS_OBJECT && js->objects[first->number].kind == KIND_ARRAY && cstring_match(getstring(js, tostring(js, second)), "length"))
            {

                struct js_value no = value(JS_BOOLEAN, 0);
                struct js_value length = value(JS_NUMBER, lengthof(js, first));

                descriptor = objectvalue(newobject(js, KIND_PLAIN, 0, 0));

                if (!descriptor.number)
                    return undefined();

                putproperty(js, descriptor.number, internstring(js, "value"), &length);
                putproperty(js, descriptor.number, internstring(js, "writable"), &yes);
                putproperty(js, descriptor.number, internstring(js, "enumerable"), &no);
                putproperty(js, descriptor.number, internstring(js, "configurable"), &no);

                return descriptor;

            }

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

            {

                struct js_value enumerable = value(JS_BOOLEAN, isenumerable(js, property - js->properties));

                if (!(property->value.type == JS_OBJECT && js->objects[property->value.number].kind == KIND_GETTER))
                    putproperty(js, descriptor.number, internstring(js, "writable"), &yes);

                putproperty(js, descriptor.number, internstring(js, "enumerable"), &enumerable);
                putproperty(js, descriptor.number, internstring(js, "configurable"), &yes);

            }

            return copyvalue(&descriptor);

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
        return jsonstringify(js, first, second, &call->arguments[2]);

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
            else if (isfunction(js, second))
            {

                struct js_value holder = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
                struct js_value empty = value(JS_STRING, internstring(js, ""));

                putproperty(js, holder.number, empty.number, &result);
                jsonrevive(js, &holder, &empty, second, 0, &result);

            }

            return copyvalue(&result);

        }


    case NATIVE_CLEARTIMER:
        for (i = js->timernext; first->type == JS_NUMBER && i < js->timercount; i++)
        {

            if (js->timerids[i] == (unsigned int)first->number)
                js->timers[i] = 0;

        }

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

    case NATIVE_ISSAFEINTEGER:
        return value(JS_BOOLEAN, first->type == JS_NUMBER && number_isfinite(first->real) && number_floor(first->real) == first->real && first->real <= 9007199254740991.0 && first->real >= -9007199254740991.0);

    case NATIVE_STRING:
        if (call->count && first->type == JS_STRING && issymboltext(getstring(js, first->number)))
            return value(JS_STRING, symboltext(js, first->number));

        return value(JS_STRING, (call->count) ? tostring(js, first) : internstring(js, ""));

    case NATIVE_SYMBOLTOSTRING:
        return (self->type == JS_STRING && issymboltext(getstring(js, self->number))) ? value(JS_STRING, symboltext(js, self->number)) : undefined();

    case NATIVE_BOOLEAN:
        return value(JS_BOOLEAN, truthy(js, first));

    case NATIVE_AGGREGATEERROR:
        {

            struct js_value error = newerror(js, NATIVE_AGGREGATEERROR, (second->type == JS_UNDEFINED) ? "" : getstring(js, tostring(js, second)));
            struct js_value errors = listof(js, first);

            if (error.type == JS_OBJECT)
                putproperty(js, error.number, internstring(js, "errors"), &errors);

            return copyvalue(&error);

        }

    case NATIVE_ERROR:
    case NATIVE_TYPEERROR:
    case NATIVE_RANGEERROR:
    case NATIVE_REFERENCEERROR:
    case NATIVE_SYNTAXERROR:
    case NATIVE_EVALERROR:
    case NATIVE_URIERROR:
        {

            struct js_value error = newerror(js, native->data, (first->type == JS_UNDEFINED) ? "" : getstring(js, tostring(js, first)));

            if (error.type == JS_OBJECT && second->type == JS_OBJECT && hasproperty(js, second, internstring(js, "cause")))
            {

                struct js_value cause = getproperty(js, second, internstring(js, "cause"));

                putproperty(js, error.number, internstring(js, "cause"), &cause);

            }

            return copyvalue(&error);

        }

    case NATIVE_CSSSUPPORTS:
        return value(JS_BOOLEAN, csssupports(js, first, (second->type == JS_UNDEFINED) ? 0 : second));

    case NATIVE_CSSESCAPE:
        return value(JS_STRING, cssescape(js, getstring(js, tostring(js, first))));

    case NATIVE_DOMEXCEPTION:
        {

            struct js_value error = newerror(js, native->data, (first->type == JS_UNDEFINED) ? "" : getstring(js, tostring(js, first)));

            if (error.type == JS_OBJECT && second->type != JS_UNDEFINED)
            {

                struct js_value name = value(JS_STRING, tostring(js, second));

                putproperty(js, error.number, internstring(js, "name"), &name);

            }

            return value(error.type, error.number);

        }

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

            unsigned int parsed = newdocument(js, getstring(js, tostring(js, first)));

            return (parsed) ? objectvalue(parsed) : undefined();

        }

    case NATIVE_CREATEHTMLDOCUMENT:
        {

            unsigned int parsed = newdocument(js, "");

            if (parsed && call->count && first->type != JS_UNDEFINED)
            {

                struct js_value title = value(JS_STRING, tostring(js, first));

                putproperty(js, parsed, internstring(js, "title"), &title);

            }

            return (parsed) ? objectvalue(parsed) : undefined();

        }

    case NATIVE_CREATEWALKER:
    case NATIVE_CREATEITERATOR:
        {

            struct js_value walker = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
            struct js_value next = objectvalue(js->natives[NATIVE_WALKERNEXT]);
            struct js_value show = (call->count > 1 && second->type != JS_UNDEFINED) ? copyvalue(second) : numbervalue(4294967295.0);
            struct js_value filter = (call->count > 2) ? copyvalue(&call->arguments[2]) : value(JS_NULL, 0);
            struct js_value before = value(JS_BOOLEAN, native->data == NATIVE_CREATEITERATOR);

            if (!walker.number || first->type != JS_OBJECT)
                return undefined();

            putproperty(js, walker.number, internstring(js, "root"), first);
            putproperty(js, walker.number, internstring(js, "currentNode"), first);
            putproperty(js, walker.number, internstring(js, "referenceNode"), first);
            putproperty(js, walker.number, internstring(js, "whatToShow"), &show);
            putproperty(js, walker.number, internstring(js, "filter"), &filter);
            putproperty(js, walker.number, internstring(js, "nextNode"), &next);
            putproperty(js, walker.number, internstring(js, "@@before"), &before);

            return copyvalue(&walker);

        }

    case NATIVE_WALKERNEXT:
        {

            struct js_value rootvalue = getproperty(js, self, internstring(js, "root"));
            struct js_value current = getproperty(js, self, internstring(js, "currentNode"));
            struct js_value show = getproperty(js, self, internstring(js, "whatToShow"));
            struct js_value filter = getproperty(js, self, internstring(js, "filter"));
            struct js_value before = getproperty(js, self, internstring(js, "@@before"));
            unsigned int mask = (unsigned int)toreal(js, &show);
            unsigned int root = walkernode(js, &rootvalue);
            unsigned int candidate = walkernode(js, &current);

            if (!root || self->type != JS_OBJECT)
                return value(JS_NULL, 0);

            if (candidate && candidate != root && current.type == JS_OBJECT && findproperty(js, self->number, internstring(js, "@@yielded")) && getproperty(js, self, internstring(js, "@@yielded")).number == current.number && getproperty(js, self, internstring(js, "@@parent")).number != (int)js->document->nodes[candidate].parent)
            {

                struct js_value preceding = getproperty(js, self, internstring(js, "@@preceding"));

                candidate = walkernode(js, &preceding);

                if (!candidate || (candidate != root && !withinnode(js, candidate, root)))
                    candidate = root;

            }

            if (truthy(js, &before))
            {

                struct js_value no = value(JS_BOOLEAN, 0);

                putproperty(js, self->number, internstring(js, "@@before"), &no);

            }

            else
            {

                candidate = scriptnext(js, candidate, root);

            }

            for (; candidate && !js->throwing; candidate = scriptnext(js, candidate, root))
            {

                struct js_value found;
                unsigned int type = js->document->nodes[candidate].type;

                if (html_isgenerated(js->document, candidate))
                    continue;

                if (!(mask & ((type == HTML_NODE_TEXT) ? 4 : (type == HTML_NODE_COMMENT) ? 128 : (type == HTML_NODE_ELEMENT) ? 1 : 0)))
                    continue;

                found = nodevalue(js, candidate);

                if (filter.type == JS_OBJECT)
                {

                    struct js_value method = (isfunction(js, &filter)) ? copyvalue(&filter) : getproperty(js, &filter, internstring(js, "acceptNode"));
                    struct js_value verdict = callargument(js, &method, &filter, &found);

                    if (toreal(js, &verdict) != 1)
                        continue;

                }

                {

                    unsigned int previous = js->document->nodes[candidate].prev;
                    struct js_value parent = value(JS_NUMBER, js->document->nodes[candidate].parent);
                    struct js_value preceding;

                    while (previous && js->document->nodes[previous].last)
                        previous = js->document->nodes[previous].last;

                    preceding = nodevalue(js, (previous) ? previous : js->document->nodes[candidate].parent);

                    putproperty(js, self->number, internstring(js, "@@preceding"), &preceding);
                    putproperty(js, self->number, internstring(js, "@@yielded"), &found);
                    putproperty(js, self->number, internstring(js, "@@parent"), &parent);

                }

                putproperty(js, self->number, internstring(js, "currentNode"), &found);
                putproperty(js, self->number, internstring(js, "referenceNode"), &found);

                return copyvalue(&found);

            }

            return value(JS_NULL, 0);

        }

    case NATIVE_COMPAREPOSITION:
        {

            unsigned int other = nodeof(js, first);
            unsigned int root;

            if (kind == KIND_DOCUMENT)
                return value(JS_NUMBER, (other && topnode(js, other) == js->document->html) ? 20 : 37);

            if (!element || !other)
                return value(JS_NUMBER, (first->type == JS_OBJECT && js->objects[first->number].kind == KIND_DOCUMENT) ? ((topnode(js, element) == js->document->html) ? 10 : 35) : 0);

            if (other == element)
                return value(JS_NUMBER, 0);

            for (node = js->document->nodes[other].parent; node; node = js->document->nodes[node].parent)
            {

                if (node == element)
                    return value(JS_NUMBER, 20);

            }

            for (node = js->document->nodes[element].parent; node; node = js->document->nodes[node].parent)
            {

                if (node == other)
                    return value(JS_NUMBER, 10);

            }

            root = topnode(js, element);

            if (root != topnode(js, other))
                return value(JS_NUMBER, (element < other) ? 37 : 35);

            for (node = root; node; node = html_next(js->document, node, root))
            {

                if (node == element)
                    return value(JS_NUMBER, 4);

                if (node == other)
                    return value(JS_NUMBER, 2);

            }

            return value(JS_NUMBER, 0);

        }

    case NATIVE_REPLACECHILDREN:
        if (element)
        {

            struct mutation mutation;

            beginchildren(js, &mutation, element);

            while (js->document->nodes[element].first)
                html_remove(js->document, js->document->nodes[element].first);

            for (i = 0; i < call->count; i++)
                html_insert(js->document, element, argumentnode(js, &call->arguments[i]), 0);

            endchildren(js, &mutation);

            js->changed++;

        }

        return undefined();

    case NATIVE_CLICK:
        if (element)
            bubble(js, element, internstring(js, "click"), 0);

        return undefined();

    case NATIVE_DATE:
        return makedate(js, call);

    case NATIVE_DATENOW:
        return numbervalue(currenttime(js));

    case NATIVE_DATEPARSE:
        return numbervalue(date_parse(getstring(js, tostring(js, first))));

    case NATIVE_DATEUTC:
        return numbervalue(dateargument(js, call, 0));

    case NATIVE_ZERO:
        return value(JS_NUMBER, 0);

    case NATIVE_TOFIXED:
    case NATIVE_TOPRECISION:
    case NATIVE_TOEXPONENTIAL:
    case NATIVE_TOLOCALESTRING:
        if (native->data == NATIVE_TOLOCALESTRING && self->type == JS_NUMBER)
            return value(JS_STRING, intlformat(js, first, second, self->real));

        return value(JS_STRING, formatnumber(js, native->data, toreal(js, self), first));

    case NATIVE_TOSTRING:
        if (self->type == JS_NUMBER && call->count && first->type != JS_UNDEFINED)
            return value(JS_STRING, formatnumber(js, NATIVE_TOSTRING, self->real, first));

        if (isfunction(js, self))
            return value(JS_STRING, functiontext(js, self));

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

            for (i = unitcount(getstring(js, result), cstring_length(getstring(js, result))); i < length && !js->throwing; i++)
            {

                unsigned int padunits = unitcount(getstring(js, pad), size);
                unsigned int fill = unitcount(getstring(js, filler), cstring_length(getstring(js, filler)));

                filler = concat(js, filler, unitslice(js, pad, fill % padunits, fill % padunits + 1));

            }

            return value(JS_STRING, (native->data == NATIVE_PADSTART) ? concat(js, filler, result) : concat(js, result, filler));

        }

    case NATIVE_CHARCODEAT:
        if (self->type == JS_STRING)
        {

            int codepoint = unitcode(getstring(js, self->number), tonumber(js, first), 0);

            return (codepoint >= 0) ? value(JS_NUMBER, codepoint) : numbervalue(number_nan());

        }

        return undefined();

    case NATIVE_FROMCHARCODE:
    case NATIVE_FROMCODEPOINT:
        {

            unsigned int result = internstring(js, "");

            for (i = 0; i < call->count; i++)
            {

                char text[4];
                unsigned int code = (native->data == NATIVE_FROMCODEPOINT) ? (unsigned int)tonumber(js, &call->arguments[i]) : (tonumber(js, &call->arguments[i]) & 0xFFFF);
                unsigned int length;

                if (code >= 0xD800 && code < 0xDC00 && i + 1 < call->count)
                {

                    unsigned int low = tonumber(js, &call->arguments[i + 1]) & 0xFFFF;

                    if (low >= 0xDC00 && low < 0xE000)
                    {

                        code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                        i++;

                    }

                }

                length = utf8_write(text, 4, code);
                result = concat(js, result, addstring(js, text, length));

            }

            return value(JS_STRING, result);

        }

    case NATIVE_SUBSTR:
        if (self->type == JS_STRING)
        {

            int length = unitcount(getstring(js, self->number), cstring_length(getstring(js, self->number)));
            int start = tonumber(js, first);
            int count = (call->count >= 2) ? tonumber(js, second) : length;

            start = (start < 0) ? ((start + length < 0) ? 0 : start + length) : ((start > length) ? length : start);
            count = (count < 0) ? 0 : (start + count > length) ? length - start : count;

            return value(JS_STRING, unitslice(js, self->number, start, start + count));

        }

        return undefined();

    case NATIVE_LASTINDEXOF:
        if (self->type == JS_STRING)
        {

            char *haystack = getstring(js, self->number);
            char *needle = getstring(js, tostring(js, first));
            int length = cstring_length(needle);
            int position;

            position = (int)cstring_length(haystack) - length;

            if (call->count > 1 && second->type != JS_UNDEFINED && !number_isnan(toreal(js, second)))
            {

                int limit = (toreal(js, second) < 0) ? 0 : (int)unitbyte(haystack, cstring_length(haystack), (unsigned int)toreal(js, second));

                if (limit < position)
                    position = limit;

            }

            for (; position >= 0; position--)
            {

                if (buffer_match(haystack + position, needle, length))
                    return value(JS_NUMBER, unitcount(haystack, position));

            }

            return value(JS_NUMBER, -1);

        }

        {

            int length = lengthof(js, self);
            double from = (call->count > 1) ? toreal(js, second) : length - 1;
            int position = (number_isnan(from)) ? 0 : (from < 0) ? length + (int)from : (from >= length) ? length - 1 : (int)from;

            for (; position >= 0; position--)
            {

                struct js_value item = itemat(js, self, position);

                if (strictequal(js, &item, first))
                    return value(JS_NUMBER, position);

            }

            return value(JS_NUMBER, -1);

        }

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

                struct js_value item;
                struct js_value answer;

                if (native->data != NATIVE_FIND && native->data != NATIVE_FINDINDEX && isholed(js, self, i))
                    continue;

                item = itemat(js, self, i);
                answer = callback(js, first, self, i, 0);

                if (native->data == NATIVE_MAP)
                    setitem(js, &result, i, &answer);
                else if (native->data == NATIVE_FILTER && truthy(js, &answer))
                    pusharray(js, &result, &item);
                else if (native->data == NATIVE_FIND && truthy(js, &answer))
                    return copyvalue(&item);
                else if (native->data == NATIVE_FINDINDEX && truthy(js, &answer))
                    return value(JS_NUMBER, i);
                else if (native->data == NATIVE_SOME && truthy(js, &answer))
                    return value(JS_BOOLEAN, 1);
                else if (native->data == NATIVE_EVERY && !truthy(js, &answer))
                    return value(JS_BOOLEAN, 0);

            }

            if (native->data == NATIVE_MAP && result.type == JS_OBJECT && js->objects[result.number].data < length)
                js->objects[result.number].data = length;

            if (native->data == NATIVE_FINDINDEX)
                return value(JS_NUMBER, -1);

            if (native->data == NATIVE_SOME || native->data == NATIVE_EVERY)
                return value(JS_BOOLEAN, native->data == NATIVE_EVERY);

            return copyvalue(&result);

        }

    case NATIVE_REDUCE:
        {

            unsigned int length = lengthof(js, self);
            struct js_value total = (call->count >= 2) ? copyvalue(&call->arguments[1]) : itemat(js, self, 0);

            if (!isfunction(js, first))
            {

                throwerror(js, NATIVE_TYPEERROR, "Value is not a function");

                return undefined();

            }

            for (i = (call->count >= 2) ? 0 : 1; i < length && !js->throwing; i++)
            {

                if (!isholed(js, self, i))
                    {

                    struct js_value next = callback(js, first, self, i, &total);

                    movevalue(&total, &next);

                }

            }

            return copyvalue(&total);

        }

    case NATIVE_REDUCERIGHT:
        {

            unsigned int length = lengthof(js, self);
            struct js_value total = (call->count >= 2) ? copyvalue(&call->arguments[1]) : itemat(js, self, length - 1);

            if (!isfunction(js, first))
            {

                throwerror(js, NATIVE_TYPEERROR, "Value is not a function");

                return undefined();

            }

            for (i = (call->count >= 2) ? length : length - 1; i > 0 && !js->throwing; i--)
                total = callback(js, first, self, i - 1, &total);

            return copyvalue(&total);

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
                return (native->data == NATIVE_FINDLAST) ? copyvalue(&item) : value(JS_NUMBER, i - 1);

        }

        return (native->data == NATIVE_FINDLAST) ? undefined() : value(JS_NUMBER, -1);

    case NATIVE_AT:
        {

            int length = (self->type == JS_STRING) ? (int)unitcount(getstring(js, self->number), cstring_length(getstring(js, self->number))) : (int)lengthof(js, self);
            int index = number_toint32(toreal(js, first));

            if (index < 0)
                index += length;

            if (index < 0 || index >= length)
                return undefined();

            if (self->type == JS_STRING)
                return value(JS_STRING, unitslice(js, self->number, index, index + 1));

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

                struct js_value mapped = newarray(js);

                for (i = 0; i < lengthof(js, self) && !js->throwing; i++)
                {

                    struct js_value answer = callback(js, first, self, i, 0);

                    pusharray(js, &mapped, &answer);

                }

                source = copyvalue(&mapped);

            }

            else
            {

                source = copyvalue(self);

            }

            flatten(js, &result, &source, (depth > FLATDEPTH) ? FLATDEPTH + 1 : (depth >= 1) ? (unsigned int)depth : 0, 0);

            return copyvalue(&result);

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
    case NATIVE_TOSPLICED:
        {

            struct js_value copy = copyarray(js, self);
            struct js_value method = value(JS_OBJECT, js->natives[(native->data == NATIVE_TOSORTED) ? NATIVE_SORT : (native->data == NATIVE_TOSPLICED) ? NATIVE_SPLICE : NATIVE_REVERSE]);
            struct call inner;

            initcall(&inner, &method, &copy);

            for (i = 0; i < call->count; i++)
                inner.arguments[i] = copyvalue(&call->arguments[i]);

            inner.count = call->count;

            callfunction(js, &inner);

            return copyvalue(&copy);

        }

    case NATIVE_WITH:
        {

            struct js_value copy = copyarray(js, self);
            double position = toreal(js, first);
            int length = lengthof(js, &copy);
            int index = (number_isnan(position)) ? 0 : (position < 0) ? length + (int)position : (int)position;

            if (index < 0 || index >= length)
            {

                throwerror(js, NATIVE_RANGEERROR, "Invalid index");

                return undefined();

            }

            setitem(js, &copy, index, second);

            return copyvalue(&copy);

        }

    case NATIVE_COPYWITHIN:
        {

            struct js_value copy = copyarray(js, self);
            int length = lengthof(js, self);
            int target = relativeindex(js, first, length, 0);
            int start = relativeindex(js, second, length, 0);
            int end = relativeindex(js, &call->arguments[2], length, length);
            int k;

            for (k = 0; start + k < end && target + k < length; k++)
            {

                struct js_value item = itemat(js, &copy, start + k);

                setitem(js, self, target + k, &item);

            }

            return copyvalue(&call->self);

        }

    case NATIVE_GROUPBY:
    case NATIVE_MAPGROUPBY:
        {

            struct js_value items = listof(js, first);
            struct js_value result = value(JS_OBJECT, newobject(js, (native->data == NATIVE_MAPGROUPBY) ? KIND_MAP : KIND_PLAIN, 0, 0));
            struct js_value entries = newarray(js);

            if (!result.number || entries.type != JS_OBJECT)
                return undefined();

            if (native->data == NATIVE_MAPGROUPBY)
                js->objects[result.number].data = entries.number;

            for (i = 0; i < lengthof(js, &items) && !js->throwing; i++)
            {

                struct js_value item = itemat(js, &items, i);
                struct js_value key = callback(js, second, &items, i, 0);
                unsigned int name = (native->data == NATIVE_GROUPBY) ? internstring(js, getstring(js, tostring(js, &key))) : 0;
                int found = (native->data == NATIVE_MAPGROUPBY) ? findentry(js, &entries, &key) : -1;
                struct js_value existing = (native->data == NATIVE_MAPGROUPBY) ? ((found >= 0) ? itemat(js, &entries, found + 1) : undefined()) : getproperty(js, &result, name);

                if (js->throwing)
                    break;

                if (existing.type != JS_OBJECT)
                {

                    struct js_value group = newarray(js);

                    if (native->data == NATIVE_MAPGROUPBY)
                        putentry(js, &entries, &key, &group);
                    else
                        putproperty(js, result.number, name, &group);

                    pusharray(js, &group, &item);

                }

                else
                {

                    pusharray(js, &existing, &item);

                }

            }

            if (native->data == NATIVE_GROUPBY)
            {

                struct js_value yes = value(JS_BOOLEAN, 1);

                putproperty(js, result.number, internstring(js, "@@nullproto"), &yes);

            }

            return copyvalue(&result);

        }

    case NATIVE_WELLFORMED:
        return value(JS_BOOLEAN, 1);

    case NATIVE_ARRAYOF:
        {

            struct js_value result = newarray(js);

            for (i = 0; i < call->count; i++)
                pusharray(js, &result, &call->arguments[i]);

            return copyvalue(&result);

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
                return copyvalue(&result);

            setproperty(js, first, internstring(js, "lastIndex"), &zero);

            for (i = 0; i < GENERATORLIMIT && !js->throwing; i++)
            {

                struct js_value position = getproperty(js, first, internstring(js, "lastIndex"));
                struct js_value match = regexmatch(js, self, first, NATIVE_EXEC);
                struct js_value after = getproperty(js, first, internstring(js, "lastIndex"));

                if (match.type != JS_OBJECT)
                    break;

                pusharray(js, &result, &match);

                if (tonumber(js, &after) <= tonumber(js, &position))
                {

                    after = value(JS_NUMBER, tonumber(js, &position) + 1);

                    setproperty(js, first, internstring(js, "lastIndex"), &after);

                }

            }

            return copyvalue(&result);

        }

    case NATIVE_LOCALECOMPARE:
        {

            int order = comparestrings(getstring(js, tostring(js, self)), getstring(js, tostring(js, first)));

            return value(JS_NUMBER, (order > 0) ? 1 : (order < 0) ? -1 : 0);

        }

    case NATIVE_CODEPOINTAT:
        {

            int codepoint = (self->type == JS_STRING) ? unitcode(getstring(js, self->number), tonumber(js, first), 1) : -1;

            if (codepoint >= 0)
                return value(JS_NUMBER, codepoint);

            return undefined();

        }

    case NATIVE_SELF:
        return copyvalue(&call->self);

    case NATIVE_GETCONTEXT:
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

    case NATIVE_SEAL:
    case NATIVE_PREVENTEXTENSIONS:
        if (first->type == JS_OBJECT)
        {

            struct js_value yes = value(JS_BOOLEAN, 1);

            putproperty(js, first->number, internstring(js, "@@noextend"), &yes);

            if (native->data == NATIVE_SEAL)
                putproperty(js, first->number, internstring(js, "@@sealed"), &yes);

        }

        return copyvalue(&call->arguments[0]);

    case NATIVE_ISSEALED:
        return value(JS_BOOLEAN, first->type != JS_OBJECT || findproperty(js, first->number, internstring(js, "@@frozen")) || findproperty(js, first->number, internstring(js, "@@sealed")));

    case NATIVE_ISEXTENSIBLE:
        return value(JS_BOOLEAN, first->type == JS_OBJECT && !findproperty(js, first->number, internstring(js, "@@frozen")) && !findproperty(js, first->number, internstring(js, "@@noextend")));

    case NATIVE_OBJECTIS:
        if (first->type == JS_NUMBER && second->type == JS_NUMBER)
        {

            double a = tonumber(js, first);
            double b = tonumber(js, second);

            if (a != a && b != b)
                return value(JS_BOOLEAN, 1);

            if (a == 0 && b == 0)
                return value(JS_BOOLEAN, (1.0 / a > 0) == (1.0 / b > 0));

            return value(JS_BOOLEAN, a == b);

        }

        return value(JS_BOOLEAN, strictequal(js, first, second));

    case NATIVE_OWNDESCRIPTORS:
        return owndescriptors(js, first);

    case NATIVE_WITHRESOLVERS:
        {

            unsigned int object = newpromise(js);
            struct js_value result = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value promise = value(JS_OBJECT, object);
            struct js_value resolve;
            struct js_value reject;

            if (!object || !result.number)
                return undefined();

            resolve = resolvingfunction(js, NATIVE_RESOLVEFUNCTION, object);
            reject = resolvingfunction(js, NATIVE_REJECTFUNCTION, object);

            putproperty(js, result.number, internstring(js, "promise"), &promise);
            putproperty(js, result.number, internstring(js, "resolve"), &resolve);
            putproperty(js, result.number, internstring(js, "reject"), &reject);

            return value(JS_OBJECT, result.number);

        }

    case NATIVE_ISFROZEN:
        return value(JS_BOOLEAN, first->type != JS_OBJECT || findproperty(js, first->number, internstring(js, "@@frozen")) != 0);

    case NATIVE_NUMBERFORMAT:
    case NATIVE_DATETIMEFORMAT:
    case NATIVE_PLURALRULES:
    case NATIVE_RELATIVETIME:
    case NATIVE_COLLATOR:
        if (self->type == JS_OBJECT)
        {

            if (second->type == JS_OBJECT)
                putproperty(js, self->number, internstring(js, "@@options"), second);

            putproperty(js, self->number, internstring(js, "@@locale"), first);
            addnative(js, self->number, "format", (native->data == NATIVE_NUMBERFORMAT) ? NATIVE_FORMATNUMBER : (native->data == NATIVE_DATETIMEFORMAT) ? NATIVE_FORMATDATE : NATIVE_FORMATRELATIVE);
            addnative(js, self->number, "select", NATIVE_PLURALSELECT);
            addnative(js, self->number, "compare", NATIVE_LOCALECOMPARE);
            addnative(js, self->number, "resolvedOptions", NATIVE_RESOLVEDOPTIONS);

            if (native->data == NATIVE_DATETIMEFORMAT)
                addnative(js, self->number, "formatToParts", NATIVE_FORMATPARTS);

        }

        return call->self;

    case NATIVE_LISTFORMAT:
    case NATIVE_SEGMENTER:
    case NATIVE_DISPLAYNAMES:
        if (self->type == JS_OBJECT)
        {

            if (second->type == JS_OBJECT)
                putproperty(js, self->number, internstring(js, "@@options"), second);

            putproperty(js, self->number, internstring(js, "@@locale"), first);

            if (native->data == NATIVE_SEGMENTER)
                addnative(js, self->number, "segment", NATIVE_SEGMENT);
            else if (native->data == NATIVE_DISPLAYNAMES)
                addnative(js, self->number, "of", NATIVE_IDENTITY);
            else
                addnative(js, self->number, "format", NATIVE_FORMATLIST);

            addnative(js, self->number, "resolvedOptions", NATIVE_RESOLVEDOPTIONS);

        }

        return copyvalue(&call->self);

    case NATIVE_FORMATLIST:
        {

            struct js_value options = getproperty(js, self, internstring(js, "@@options"));
            struct js_value locale = getproperty(js, self, internstring(js, "@@locale"));
            struct js_value items = listof(js, first);
            char *type = dateoption(js, &options, "type");
            unsigned int language = datelanguage(js, &locale);
            unsigned int disjunction = type && cstring_match(type, "disjunction");
            unsigned int unit = type && cstring_match(type, "unit");
            unsigned int count = lengthof(js, &items);
            unsigned int result = internstring(js, "");

            for (i = 0; i < count; i++)
            {

                struct js_value item = itemat(js, &items, i);

                if (i && i == count - 1 && !unit)
                {

                    result = concat(js, result, internstring(js, (count > 2 && language <= DATE_GB) ? ", " : " "));
                    result = concat(js, result, internstring(js, (disjunction) ? listor[language] : listand[language]));

                }

                else if (i)
                {

                    result = concat(js, result, internstring(js, ", "));

                }

                result = concat(js, result, tostring(js, &item));

            }

            return value(JS_STRING, result);

        }

    case NATIVE_SEGMENT:
        {

            struct js_value options = getproperty(js, self, internstring(js, "@@options"));
            char *granularity = dateoption(js, &options, "granularity");
            unsigned int words = granularity && cstring_match(granularity, "word");
            unsigned int sentences = granularity && cstring_match(granularity, "sentence");
            struct js_value input = value(JS_STRING, tostring(js, first));
            struct js_value result = newarray(js);
            unsigned int start = 0;
            unsigned int index = 0;
            char *text = getstring(js, input.number);

            while (text[start])
            {

                unsigned int end = start + 1;
                unsigned int wordlike = 0;
                unsigned int position;
                struct js_value segment = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
                struct js_value offset = value(JS_NUMBER, index);
                struct js_value piece;

                while (text[end] && ((unsigned char)text[end] & 0xC0) == 0x80)
                    end++;

                if (words && (cstring_isalpha(text[start]) || cstring_isdigit(text[start]) || (unsigned char)text[start] >= 0x80))
                {

                    wordlike = 1;

                    while (text[end] && (cstring_isalpha(text[end]) || cstring_isdigit(text[end]) || (unsigned char)text[end] >= 0x80 || text[end] == '\'' || text[end] == '_'))
                        end++;

                }

                else if (words && text[start] == ' ')
                {

                    while (text[end] == ' ')
                        end++;

                }

                else if (sentences)
                {

                    while (text[end] && !((text[end - 1] == '.' || text[end - 1] == '!' || text[end - 1] == '?') && text[end] == ' '))
                        end++;

                    while (text[end] == ' ')
                        end++;

                }

                if (!segment.number)
                    break;

                piece = value(JS_STRING, addstring(js, text + start, end - start));
                text = getstring(js, input.number);

                putproperty(js, segment.number, internstring(js, "segment"), &piece);
                putproperty(js, segment.number, internstring(js, "index"), &offset);
                putproperty(js, segment.number, internstring(js, "input"), &input);

                if (words)
                {

                    struct js_value like = value(JS_BOOLEAN, wordlike);

                    putproperty(js, segment.number, internstring(js, "isWordLike"), &like);

                }

                pusharray(js, &result, &segment);

                for (position = start; position < end; position++)
                {

                    if (((unsigned char)text[position] & 0xC0) != 0x80)
                        index += ((unsigned char)text[position] >= 0xF0) ? 2 : 1;

                }

                start = end;

            }

            return copyvalue(&result);

        }

    case NATIVE_CANONICALLOCALES:
        if (first->type == JS_STRING)
        {

            struct js_value result = newarray(js);

            pusharray(js, &result, first);

            return copyvalue(&result);

        }

        return (first->type == JS_UNDEFINED) ? newarray(js) : listof(js, first);

    case NATIVE_FORMATNUMBER:
        return value(JS_STRING, intlnumber(js, self, toreal(js, first)));

    case NATIVE_FORMATDATE:
        {

            struct js_value options = getproperty(js, self, internstring(js, "@@options"));
            struct js_value locale = getproperty(js, self, internstring(js, "@@locale"));

            return value(JS_STRING, intldate(js, &locale, &options, (first->type == JS_UNDEFINED) ? currenttime(js) : toreal(js, first), DATE_LOCALEDATE));

        }

    case NATIVE_FORMATPARTS:
        {

            struct js_value options = getproperty(js, self, internstring(js, "@@options"));
            struct js_value locale = getproperty(js, self, internstring(js, "@@locale"));
            struct js_value result = newarray(js);
            struct dateparts parts;

            datepieces(js, &locale, &options, (first->type == JS_UNDEFINED) ? currenttime(js) : toreal(js, first), DATE_LOCALEDATE, &parts);

            for (i = 0; i < parts.count; i++)
            {

                struct js_value part = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
                struct js_value type = stringvalue(js, parts.types[i]);
                struct js_value text = value(JS_STRING, parts.values[i]);

                if (!part.number)
                    break;

                putproperty(js, part.number, internstring(js, "type"), &type);
                putproperty(js, part.number, internstring(js, "value"), &text);
                pusharray(js, &result, &part);

            }

            return copyvalue(&result);

        }

    case NATIVE_PLURALSELECT:
        {

            struct js_value options = getproperty(js, self, internstring(js, "@@options"));
            struct js_value locale = getproperty(js, self, internstring(js, "@@locale"));
            char *type = dateoption(js, &options, "type");
            unsigned int language = datelanguage(js, &locale);
            double count = toreal(js, first);
            int whole = (int)count;

            if (type && cstring_match(type, "ordinal"))
            {

                if (language > DATE_GB || count != whole)
                    return stringvalue(js, "other");

                if (whole < 0)
                    whole = -whole;

                return stringvalue(js, (whole % 10 == 1 && whole % 100 != 11) ? "one" : (whole % 10 == 2 && whole % 100 != 12) ? "two" : (whole % 10 == 3 && whole % 100 != 13) ? "few" : "other");

            }

            if (language == DATE_FR)
                return stringvalue(js, (count >= 0 && count < 2) ? "one" : "other");

            return stringvalue(js, (count == 1) ? "one" : "other");

        }

    case NATIVE_FORMATRELATIVE:
        {

            struct js_value options = getproperty(js, self, internstring(js, "@@options"));
            char *numeric = dateoption(js, &options, "numeric");
            double amount = toreal(js, first);
            double size = (amount < 0) ? -amount : amount;
            char *unit = getstring(js, tostring(js, second));
            unsigned int length = cstring_length(unit);
            unsigned int text = realstring(js, size);

            if (length && unit[length - 1] == 's')
                length--;

            if (numeric && cstring_match(numeric, "auto") && (amount == 0 || amount == 1 || amount == -1))
            {

                unsigned int name = addstring(js, unit, length);

                if (cstring_match(getstring(js, name), "day"))
                    return stringvalue(js, (amount == 0) ? "today" : (amount < 0) ? "yesterday" : "tomorrow");

                if (cstring_match(getstring(js, name), "second") && amount == 0)
                    return stringvalue(js, "now");

                return value(JS_STRING, concat(js, internstring(js, (amount == 0) ? "this " : (amount < 0) ? "last " : "next "), name));

            }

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

            if (length * 2 > JS_SCRATCH || js->scratchbusy)
            {

                throwerror(js, NATIVE_RANGEERROR, "Array too long to sort");

                return call->self;

            }

            js->scratchbusy = 1;

            for (i = 0; i < length; i++)
            {

                struct js_value item = itemat(js, self, (native->data == NATIVE_REVERSE) ? length - 1 - i : i);

                js->scratch[i] = copyvalue(&item);

            }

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
                            js->scratch[length + out++] = copyvalue(&js->scratch[left++]);
                        else
                            js->scratch[length + out++] = copyvalue(&js->scratch[right++]);

                    }

                }

                for (i = 0; i < length; i++)
                    js->scratch[i] = copyvalue(&js->scratch[length + i]);

            }

            for (i = 0; i < length; i++)
                setitem(js, self, i, &js->scratch[i]);

            js->scratchbusy = 0;

            return copyvalue(&call->self);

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

                struct js_value item;

                if (isholed(js, self, i))
                {

                    js->objects[result.number].data++;

                    continue;

                }

                item = itemat(js, self, i);

                pusharray(js, &result, &item);

            }

            for (argument = 0; argument < call->count; argument++)
            {

                if (lengthof(js, &call->arguments[argument]) || (call->arguments[argument].type == JS_OBJECT && js->objects[call->arguments[argument].number].kind == KIND_ARRAY))
                {

                    for (i = 0; i < lengthof(js, &call->arguments[argument]); i++)
                    {

                        struct js_value item;

                        if (isholed(js, &call->arguments[argument], i))
                        {

                            js->objects[result.number].data++;

                            continue;

                        }

                        item = itemat(js, &call->arguments[argument], i);

                        pusharray(js, &result, &item);

                    }

                }

                else
                {

                    pusharray(js, &result, &call->arguments[argument]);

                }

            }

            return copyvalue(&result);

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

            return copyvalue(&item);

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

                return copyvalue(&result);

            }

            start = (start < 0) ? ((start + (int)length < 0) ? 0 : start + (int)length) : ((start > (int)length) ? (int)length : start);
            removed = (removed < 0) ? 0 : (start + removed > (int)length) ? (int)length - start : removed;

            for (i = 0; i < (unsigned int)start; i++)
            {

                struct js_value item = itemat(js, self, i);

                js->scratch[count++] = copyvalue(&item);

            }

            for (i = 0; i < added; i++)
                js->scratch[count++] = copyvalue(&call->arguments[skip + i]);

            for (i = start; i < (unsigned int)(start + removed); i++)
            {

                struct js_value item = itemat(js, self, i);

                pusharray(js, &result, &item);

            }

            for (i = start + removed; i < length; i++)
            {

                struct js_value item = itemat(js, self, i);

                js->scratch[count++] = copyvalue(&item);

            }

            for (i = 0; i < count; i++)
                setitem(js, self, i, &js->scratch[i]);

            js->objects[self->number].data = count;

            return (native->data == NATIVE_UNSHIFT) ? value(JS_NUMBER, count) : copyvalue(&result);

        }

    case NATIVE_FILL:
        for (i = relativeindex(js, second, lengthof(js, self), 0); i < (unsigned int)relativeindex(js, &call->arguments[2], lengthof(js, self), lengthof(js, self)); i++)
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

                items = objectvalue(split(js, first, &empty).number);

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

            return copyvalue(&collection);

        }

    case NATIVE_SETUNION:
    case NATIVE_SETINTERSECTION:
    case NATIVE_SETDIFFERENCE:
    case NATIVE_SETSYMMETRIC:
    case NATIVE_SETSUBSET:
    case NATIVE_SETSUPERSET:
    case NATIVE_SETDISJOINT:
        {

            struct js_value own;
            struct js_value mine = newarray(js);
            struct js_value theirs = newarray(js);
            struct js_value result;
            struct js_value entries;
            unsigned int answer = 1;

            if (kind != KIND_SET)
                return undefined();

            own = value(JS_OBJECT, js->objects[self->number].data);

            for (i = 0; i < lengthof(js, &own); i += 2)
            {

                struct js_value item = itemat(js, &own, i);

                pusharray(js, &mine, &item);

            }

            if (first->type == JS_OBJECT && (js->objects[first->number].kind == KIND_SET || js->objects[first->number].kind == KIND_MAP))
            {

                struct js_value other = value(JS_OBJECT, js->objects[first->number].data);

                for (i = 0; i < lengthof(js, &other); i += 2)
                {

                    struct js_value item = itemat(js, &other, i);

                    pusharray(js, &theirs, &item);

                }

            }

            else
            {

                struct js_value listed = listof(js, first);

                movevalue(&theirs, &listed);

            }

            if (native->data == NATIVE_SETSUBSET || native->data == NATIVE_SETDISJOINT)
            {

                for (i = 0; i < lengthof(js, &mine) && answer; i++)
                {

                    struct js_value item = itemat(js, &mine, i);

                    answer = containsitem(js, &theirs, &item) == (native->data == NATIVE_SETSUBSET);

                }

                return value(JS_BOOLEAN, answer);

            }

            if (native->data == NATIVE_SETSUPERSET)
            {

                for (i = 0; i < lengthof(js, &theirs) && answer; i++)
                {

                    struct js_value item = itemat(js, &theirs, i);

                    answer = containsitem(js, &mine, &item);

                }

                return value(JS_BOOLEAN, answer);

            }

            {

                struct js_value made = value(JS_OBJECT, newobject(js, KIND_SET, js->objects[self->number].parent, 0));
                struct js_value fresh = newarray(js);

                movevalue(&result, &made);
                movevalue(&entries, &fresh);

            }

            if (!result.number || entries.type != JS_OBJECT)
                return undefined();

            js->objects[result.number].data = entries.number;

            for (i = 0; i < lengthof(js, &mine); i++)
            {

                struct js_value item = itemat(js, &mine, i);
                unsigned int shared = containsitem(js, &theirs, &item);

                if (native->data == NATIVE_SETUNION || (native->data == NATIVE_SETINTERSECTION && shared) || ((native->data == NATIVE_SETDIFFERENCE || native->data == NATIVE_SETSYMMETRIC) && !shared))
                    putentry(js, &entries, &item, &item);

            }

            for (i = 0; i < lengthof(js, &theirs) && (native->data == NATIVE_SETUNION || native->data == NATIVE_SETSYMMETRIC); i++)
            {

                struct js_value item = itemat(js, &theirs, i);

                if (native->data == NATIVE_SETUNION || !containsitem(js, &mine, &item))
                    putentry(js, &entries, &item, &item);

            }

            return copyvalue(&result);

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

                return copyvalue(&call->self);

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

                    each.arguments[0] = copyvalue(&item);
                    each.arguments[1] = copyvalue(&key);
                    each.arguments[2] = copyvalue(&call->self);
                    each.count = 3;

                    callfunction(js, &each);

                }

                return undefined();

            case NATIVE_COLLECTIONENTRIES:
                if (kind == KIND_MAP)
                    return listof(js, self);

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

                            item = copyvalue(&pair);

                        }

                        pusharray(js, &result, &item);

                    }

                    return copyvalue(&result);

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
                    inner.arguments[inner.count++] = copyvalue(&call->arguments[i]);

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

            {

                struct js_value name = getproperty(js, self, internstring(js, "name"));
                struct js_value bounded = value(JS_STRING, concat(js, internstring(js, "bound "), (name.type == JS_STRING) ? (unsigned int)name.number : internstring(js, "")));

                putproperty(js, bound.number, internstring(js, "name"), &bounded);

            }

            return copyvalue(&bound);

        }

        return undefined();

    case NATIVE_HASOWNPROPERTY:
        {

            char *key = getstring(js, tostring(js, first));

            if (self->type == JS_STRING)
                return value(JS_BOOLEAN, cstring_match(key, "length") || (cstring_isdigit(key[0]) && parseinteger(key) < cstring_length(getstring(js, self->number))));

            if (self->type != JS_OBJECT)
                return value(JS_BOOLEAN, 0);

            if (cstring_match(key, "length") && (js->objects[unwrapproxy(js, self)].kind == KIND_ARRAY || isfunction(js, self)))
                return value(JS_BOOLEAN, 1);

            return value(JS_BOOLEAN, findproperty(js, unwrapproxy(js, self), internstring(js, key)) != 0);

        }

    case NATIVE_OWNSYMBOLS:
        {

            struct js_value result = newarray(js);
            unsigned int property;

            for (property = (first->type == JS_OBJECT) ? js->objects[first->number].property : 0; property; property = js->properties[property].next)
            {

                struct js_value key = value(JS_STRING, js->properties[property].name);

                if (issymboltext(getstring(js, key.number)))
                    pusharray(js, &result, &key);

            }

            return copyvalue(&result);

        }

    case NATIVE_ISPROTOTYPEOF:
        {

            struct js_value object = value(JS_OBJECT, nativefor(js, NATIVE_OBJECT));
            struct js_value root = getproperty(js, &object, internstring(js, "prototype"));
            unsigned int current;

            if (self->type != JS_OBJECT || first->type != JS_OBJECT)
                return value(JS_BOOLEAN, 0);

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

            struct js_property *property = (self->type == JS_OBJECT && !(name[0] == '@' && name[1] == '@')) ? findproperty(js, self->number, internstring(js, name)) : 0;

            return value(JS_BOOLEAN, property && isenumerable(js, property - js->properties));

        }

    case NATIVE_HASOWN:
        return value(JS_BOOLEAN, first->type == JS_OBJECT && findproperty(js, unwrapproxy(js, first), internstring(js, getstring(js, tostring(js, second)))) != 0);

    case NATIVE_CREATEELEMENT:
        return createdelement(js, getstring(js, tostring(js, first)));

    case NATIVE_SELECTADD:
        if (element && first->type == JS_OBJECT && nodeof(js, first))
        {

            unsigned int before = (second->type == JS_OBJECT) ? nodeof(js, second) : 0;

            if (second->type == JS_NUMBER)
            {

                struct js_value options = namedcollection(js, element, "option");
                struct js_value option = itemat(js, &options, tonumber(js, second));

                before = (option.type == JS_OBJECT) ? nodeof(js, &option) : 0;

            }

            insertnode(js, (before) ? js->document->nodes[before].parent : element, nodeof(js, first), before);

        }

        return undefined();

    case NATIVE_CHECKVALIDITY:
        if (element && istag(js, element, "form"))
        {

            struct js_value elements = namedcollection(js, element, "input, select, textarea");

            for (i = 0; i < lengthof(js, &elements); i++)
            {

                struct js_value control = itemat(js, &elements, i);

                if (invalidreason(js, &control, nodeof(js, &control)) != VALIDITY_VALID)
                    return value(JS_BOOLEAN, 0);

            }

            return value(JS_BOOLEAN, 1);

        }

        return value(JS_BOOLEAN, !element || invalidreason(js, self, element) == VALIDITY_VALID);

    case NATIVE_SETCUSTOMVALIDITY:
        if (self->type == JS_OBJECT)
        {

            struct js_value message = value(JS_STRING, tostring(js, first));

            putproperty(js, self->number, internstring(js, "@@validity"), &message);

        }

        return undefined();

    case NATIVE_SETSELECTION:
    case NATIVE_SELECTTEXT:
        if (self->type == JS_OBJECT && element)
        {

            int length = cstring_length(getstring(js, controltext(js, element)));
            struct js_value start = value(JS_NUMBER, (native->data == NATIVE_SELECTTEXT) ? 0 : relativeindex(js, first, length, 0));
            struct js_value end = value(JS_NUMBER, (native->data == NATIVE_SELECTTEXT) ? length : relativeindex(js, second, length, length));

            if (start.number > end.number)
                start.number = start.real = end.number;

            putproperty(js, self->number, internstring(js, "selectionStart"), &start);
            putproperty(js, self->number, internstring(js, "selectionEnd"), &end);

        }

        return undefined();

    case NATIVE_INSERTROW:
    case NATIVE_INSERTCELL:
        if (element)
        {

            struct js_value list = newarray(js);
            struct js_value made = createdelement(js, (native->data == NATIVE_INSERTROW) ? "tr" : "td");
            int index = (first->type == JS_UNDEFINED) ? -1 : (int)tonumber(js, first);
            unsigned int parent = element;
            unsigned int before = 0;

            if (made.type != JS_OBJECT)
                return undefined();

            if (native->data == NATIVE_INSERTCELL)
                childtags(js, element, HTML_TAG_TD, HTML_TAG_TH, &list);
            else if (js->document->nodes[element].tag == HTML_TAG_TABLE)
                tablerows(js, element, &list);
            else
                childtags(js, element, HTML_TAG_TR, HTML_TAG_TR, &list);

            if (index < -1 || index > (int)lengthof(js, &list))
            {

                throwerror(js, NATIVE_DOMEXCEPTION, "Index out of range");

                return undefined();

            }

            if (index >= 0 && index < (int)lengthof(js, &list))
            {

                struct js_value next = itemat(js, &list, index);

                before = nodeof(js, &next);
                parent = js->document->nodes[before].parent;

            }

            else if (native->data == NATIVE_INSERTROW && js->document->nodes[element].tag == HTML_TAG_TABLE)
            {

                struct js_value last = itemat(js, &list, lengthof(js, &list) - 1);

                if (lengthof(js, &list))
                {

                    parent = js->document->nodes[nodeof(js, &last)].parent;

                }

                else
                {

                    struct js_value body = createdelement(js, "tbody");

                    if (body.type != JS_OBJECT)
                        return undefined();

                    insertnode(js, element, nodeof(js, &body), 0);

                    parent = nodeof(js, &body);

                }

            }

            insertnode(js, parent, nodeof(js, &made), before);

            return copyvalue(&made);

        }

        return undefined();

    case NATIVE_DELETEROW:
    case NATIVE_DELETECELL:
        if (element)
        {

            struct js_value list = newarray(js);
            int index = (int)tonumber(js, first);
            struct js_value doomed;

            if (native->data == NATIVE_DELETECELL)
                childtags(js, element, HTML_TAG_TD, HTML_TAG_TH, &list);
            else if (js->document->nodes[element].tag == HTML_TAG_TABLE)
                tablerows(js, element, &list);
            else
                childtags(js, element, HTML_TAG_TR, HTML_TAG_TR, &list);

            if (index == -1)
                index = lengthof(js, &list) - 1;

            if (index < 0 || index >= (int)lengthof(js, &list))
            {

                if (index != -1 && lengthof(js, &list))
                    throwerror(js, NATIVE_DOMEXCEPTION, "Index out of range");

                return undefined();

            }

            doomed = itemat(js, &list, index);

            dropnode(js, nodeof(js, &doomed));

            js->changed++;

        }

        return undefined();

    case NATIVE_OPTION:
        {

            struct js_value option = createdelement(js, "option");

            if (option.type != JS_OBJECT)
                return undefined();

            if (call->count > 0 && first->type != JS_UNDEFINED)
                insertnode(js, js->objects[option.number].data, html_createtext(js->document, getstring(js, tostring(js, first))), 0);

            if (call->count > 1 && second->type != JS_UNDEFINED)
                setattribute(js, js->objects[option.number].data, "value", getstring(js, tostring(js, second)));

            if ((call->count > 2 && truthy(js, &call->arguments[2])) || (call->count > 3 && truthy(js, &call->arguments[3])))
                setattribute(js, js->objects[option.number].data, "selected", "");

            return copyvalue(&option);

        }

    case NATIVE_PROMPT:
        return value(JS_NULL, 0);

    case NATIVE_YES:
        return value(JS_BOOLEAN, 1);

    case NATIVE_RESOLVED:
        {

            struct js_value result = (kind == KIND_PLAIN) ? newarray(js) : undefined();

            return promisevalue(js, PROMISE_FULFILLED, &result);

        }

    case NATIVE_DIALOGSHOW:
    case NATIVE_DIALOGCLOSE:
        if (element)
        {

            if (native->data == NATIVE_DIALOGSHOW)
            {

                setattribute(js, element, "open", "");

            }

            else if (html_getattribute(js->document, element, "open"))
            {

                if (call->count && first->type != JS_UNDEFINED)
                {

                    struct js_value answer = value(JS_STRING, tostring(js, first));

                    putproperty(js, self->number, internstring(js, "returnValue"), &answer);

                }

                removeattribute(js, element, "open");
                bubble(js, element, internstring(js, "close"), 0);

            }

            js->changed++;

        }

        return undefined();

    case NATIVE_FOCUS:
        if (element && isconnected(js, element) && js->focusnode != element)
        {

            js->focusnode = element;

            bubble(js, element, internstring(js, "focusin"), 0);

        }

        return undefined();

    case NATIVE_BLUR:
        if (element && js->focusnode == element)
        {

            js->focusnode = 0;

            bubble(js, element, internstring(js, "focusout"), 0);

        }

        return undefined();

    case NATIVE_GETSELECTION:
    case NATIVE_CREATERANGE:
        {

            struct js_value made = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            struct js_value zero = value(JS_NUMBER, 0);
            struct js_value yes = value(JS_BOOLEAN, 1);
            struct js_value document = value(JS_OBJECT, js->documentobject);

            if (!made.number)
                return undefined();

            if (native->data == NATIVE_GETSELECTION)
            {

                struct js_value none = stringvalue(js, "None");
                struct js_value nothing = value(JS_NULL, 0);

                putproperty(js, made.number, internstring(js, "rangeCount"), &zero);
                putproperty(js, made.number, internstring(js, "isCollapsed"), &yes);
                putproperty(js, made.number, internstring(js, "type"), &none);
                putproperty(js, made.number, internstring(js, "anchorNode"), &nothing);
                putproperty(js, made.number, internstring(js, "focusNode"), &nothing);
                putproperty(js, made.number, internstring(js, "anchorOffset"), &zero);
                putproperty(js, made.number, internstring(js, "focusOffset"), &zero);

                for (i = 0; i < SELECTIONMETHODS; i++)
                    addnative(js, made.number, selectionmethods[i], NATIVE_NOOP);

                addnative(js, made.number, "getRangeAt", NATIVE_CREATERANGE);
                addnative(js, made.number, "toString", NATIVE_RANGETEXT);

                return copyvalue(&made);

            }

            putproperty(js, made.number, internstring(js, "collapsed"), &yes);
            putproperty(js, made.number, internstring(js, "startOffset"), &zero);
            putproperty(js, made.number, internstring(js, "endOffset"), &zero);
            putproperty(js, made.number, internstring(js, "startContainer"), &document);
            putproperty(js, made.number, internstring(js, "endContainer"), &document);
            putproperty(js, made.number, internstring(js, "commonAncestorContainer"), &document);

            for (i = 0; i < RANGEMETHODS; i++)
                addnative(js, made.number, rangemethods[i], NATIVE_NOOP);

            addnative(js, made.number, "selectNode", NATIVE_RANGESELECT);
            addnative(js, made.number, "selectNodeContents", NATIVE_RANGESELECT);
            addnative(js, made.number, "toString", NATIVE_RANGETEXT);
            addnative(js, made.number, "createContextualFragment", NATIVE_RANGEFRAGMENT);
            addnative(js, made.number, "getBoundingClientRect", NATIVE_RANGERECT);
            addnative(js, made.number, "getClientRects", NATIVE_RANGERECT);
            addnative(js, made.number, "cloneRange", NATIVE_SELF);

            return copyvalue(&made);

        }

    case NATIVE_RANGESELECT:
        if (self->type == JS_OBJECT && first->type == JS_OBJECT && nodeof(js, first))
        {

            struct js_value no = value(JS_BOOLEAN, 0);
            struct js_value count = value(JS_NUMBER, 0);

            for (node = js->document->nodes[nodeof(js, first)].first; node; node = js->document->nodes[node].next)
                count.number++;

            count.real = count.number;

            putproperty(js, self->number, internstring(js, "@@node"), first);
            putproperty(js, self->number, internstring(js, "collapsed"), &no);
            putproperty(js, self->number, internstring(js, "startContainer"), first);
            putproperty(js, self->number, internstring(js, "endContainer"), first);
            putproperty(js, self->number, internstring(js, "commonAncestorContainer"), first);
            putproperty(js, self->number, internstring(js, "endOffset"), &count);

        }

        return undefined();

    case NATIVE_RANGETEXT:
        {

            struct js_value target = (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, "@@node")) : undefined();

            return (target.type == JS_OBJECT && nodeof(js, &target)) ? textvalue(js, nodeof(js, &target)) : stringvalue(js, "");

        }

    case NATIVE_RANGEFRAGMENT:
        {

            struct js_value fragment = elementvalue(js, html_createelement(js->document, "#document-fragment"));

            if (fragment.type == JS_OBJECT)
                replacechildren(js, nodeof(js, &fragment), getstring(js, tostring(js, first)), 1);

            return copyvalue(&fragment);

        }

    case NATIVE_RANGERECT:
        {

            struct js_value target = (self->type == JS_OBJECT) ? getproperty(js, self, internstring(js, "@@node")) : undefined();
            struct js_value rect = objectvalue(rectobject(js, (target.type == JS_OBJECT) ? nodeof(js, &target) : 0, 0));

            return copyvalue(&rect);

        }

    case NATIVE_IMAGE:
        {

            struct js_value image = createdelement(js, "img");

            if (image.type == JS_OBJECT && call->count > 0)
                setattribute(js, js->objects[image.number].data, "width", getstring(js, tostring(js, first)));

            if (image.type == JS_OBJECT && call->count > 1)
                setattribute(js, js->objects[image.number].data, "height", getstring(js, tostring(js, second)));

            return copyvalue(&image);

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

            js->changed++;

        }

        return (call->count) ? call->arguments[0] : undefined();

    case NATIVE_INSERTBEFORE:
        if (element)
        {

            insertnode(js, element, argumentnode(js, first), nodeof(js, second));

            js->changed++;

        }

        return call->arguments[0];

    case NATIVE_REMOVECHILD:
        if (element && nodeof(js, first) && js->document->nodes[nodeof(js, first)].parent == element)
        {

            dropnode(js, nodeof(js, first));

            js->changed++;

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
                dropnode(js, element);

            js->changed++;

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
                setattribute(js, element, attribute, "");
            else if (!want && present)
                removeattribute(js, element, attribute);

            js->changed++;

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

            struct js_value rect = objectvalue(rectobject(js, element, 0));
            struct js_value list;

            if (!rect.number)
                return undefined();

            if (native->data == NATIVE_RECT)
                return copyvalue(&rect);

            list = objectvalue(newarray(js).number);

            pusharray(js, &list, &rect);

            return copyvalue(&list);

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

            if (params.number)
            {

                struct js_property *location = findproperty(js, js->global, internstring(js, "location"));
                struct js_value query = formquery(js, &params, element);
                struct js_value href;
                unsigned int posting = method && cstring_length(method) == 4 && findword(method, 4, "post");

                action = (action) ? action : "";

                if (posting && action[0])
                    href = value(JS_STRING, internstring(js, action));
                else if (posting && location && location->value.type == JS_OBJECT)
                    href = getproperty(js, &location->value, internstring(js, "href"));
                else
                    href = value(JS_STRING, concat(js, internstring(js, action), concat(js, internstring(js, (buffer_findbyte(action, cstring_length(action), '?') < cstring_length(action)) ? "&" : "?"), tostring(js, &query))));

                js->posturl = (posting) ? (unsigned int)href.number : 0;
                js->postbody = (posting) ? tostring(js, &query) : 0;

                if (location && location->value.type == JS_OBJECT)
                    putproperty(js, location->value.number, internstring(js, "href"), &href);

            }

        }

        return undefined();

    case NATIVE_IDLECALLBACK:
    case NATIVE_POSTMESSAGE:
        {

            struct js_value later = value(JS_OBJECT, newobject(js, KIND_NATIVE, 0, (native->data == NATIVE_IDLECALLBACK) ? NATIVE_IDLERUN : NATIVE_MESSAGERUN));

            if (!later.number || js->timercount >= JS_TIMERS || (native->data == NATIVE_IDLECALLBACK && !isfunction(js, first)))
                return value(JS_NUMBER, 0);

            putproperty(js, later.number, internstring(js, "@@argument"), first);

            i = queuetimer(js, later.number, 0);

            return (native->data == NATIVE_IDLECALLBACK) ? value(JS_NUMBER, i) : undefined();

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

                placenode(js, parent, child, js->document->nodes[js->writeafter].next);

                js->writeafter = child;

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

            js->changed++;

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
    case NATIVE_HISTORYPUSH:
        if (self->type == JS_OBJECT)
            putproperty(js, self->number, internstring(js, "state"), first);

        if (self->type == JS_OBJECT && native->data == NATIVE_HISTORYPUSH)
        {

            struct js_value length = getproperty(js, self, internstring(js, "length"));

            length = value(JS_NUMBER, toreal(js, &length) + 1);

            putproperty(js, self->number, internstring(js, "length"), &length);

        }

        if (call->count > 2 && call->arguments[2].type != JS_UNDEFINED && call->arguments[2].type != JS_NULL && js->locationhref)
        {

            struct js_value base = value(JS_STRING, js->locationhref);
            struct js_value url = newurl(js, &call->arguments[2], &base);
            struct js_property *location = findproperty(js, js->global, internstring(js, "location"));

            if (url.type == JS_OBJECT && location && location->value.type == JS_OBJECT)
            {

                unsigned int href = composeurl(js, &url);

                spliturl(js, location->value.number, getstring(js, href), cstring_length(getstring(js, href)));

                js->locationhref = href;

            }

        }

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
            addnative(js, self->number, "getAllResponseHeaders", NATIVE_XHRALLHEADERS);
            addnative(js, self->number, "addEventListener", NATIVE_XHRLISTEN);
            addnative(js, self->number, "removeEventListener", NATIVE_NOOP);
            addnative(js, self->number, "overrideMimeType", NATIVE_NOOP);

            {

                struct js_value upload = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
                struct js_value no = value(JS_BOOLEAN, 0);

                if (upload.number)
                {

                    addnative(js, upload.number, "addEventListener", NATIVE_NOOP);
                    addnative(js, upload.number, "removeEventListener", NATIVE_NOOP);

                }

                putproperty(js, self->number, internstring(js, "upload"), &upload);
                putproperty(js, self->number, internstring(js, "withCredentials"), &no);
                putproperty(js, self->number, internstring(js, "timeout"), &zero);

            }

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
            struct js_response loaded;
            struct js_value status;
            struct js_value body;
            struct js_value finish;

            loadurl(js, &method, &url, first, &type, &loaded);

            status = value(JS_NUMBER, loaded.status);
            body = bodystring(js, &loaded);

            putproperty(js, self->number, internstring(js, "@@status"), &status);
            putproperty(js, self->number, internstring(js, "@@body"), &body);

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

            queuetimer(js, finish.number, 0);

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

            if (self->type == JS_OBJECT && cstring_length(name) == 12 && findword(name, 12, "content-type"))
            {

                struct js_value type = value(JS_STRING, tostring(js, second));

                putproperty(js, self->number, internstring(js, "@@type"), &type);

            }

        }

        return undefined();

    case NATIVE_XHRLISTEN:
        if (self->type == JS_OBJECT && second->type == JS_OBJECT)
            objectlisten(js, self, first, second);

        return undefined();

    case NATIVE_MESSAGECHANNEL:
        if (self->type == JS_OBJECT)
        {

            struct js_value ports[2];

            for (i = 0; i < 2; i++)
            {

                struct js_value listeners = newarray(js);

                ports[i] = objectvalue(newobject(js, KIND_PLAIN, 0, 0));

                if (!ports[i].number)
                    return undefined();

                putproperty(js, ports[i].number, internstring(js, "@@listeners"), &listeners);
                addnative(js, ports[i].number, "postMessage", NATIVE_PORTPOST);
                addnative(js, ports[i].number, "addEventListener", NATIVE_XHRLISTEN);
                addnative(js, ports[i].number, "removeEventListener", NATIVE_NOOP);
                addnative(js, ports[i].number, "start", NATIVE_NOOP);
                addnative(js, ports[i].number, "close", NATIVE_NOOP);

            }

            putproperty(js, ports[0].number, internstring(js, "@@other"), &ports[1]);
            putproperty(js, ports[1].number, internstring(js, "@@other"), &ports[0]);
            putproperty(js, self->number, internstring(js, "port1"), &ports[0]);
            putproperty(js, self->number, internstring(js, "port2"), &ports[1]);

        }

        return call->self;

    case NATIVE_PORTPOST:
        {

            struct js_value later = objectvalue(newobject(js, KIND_NATIVE, 0, NATIVE_PORTRUN));
            struct js_value other = getproperty(js, self, internstring(js, "@@other"));

            if (!later.number || other.type != JS_OBJECT)
                return undefined();

            putproperty(js, later.number, internstring(js, "@@argument"), first);
            putproperty(js, later.number, internstring(js, "@@port"), &other);

            if (!queuetimer(js, later.number, 0))
                js->errors++;

            return undefined();

        }

    case NATIVE_PORTRUN:
        {

            struct js_value data = getproperty(js, &call->function, internstring(js, "@@argument"));
            struct js_value port = getproperty(js, &call->function, internstring(js, "@@port"));

            fireobject(js, &port, "message", &data);

            return undefined();

        }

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

            struct js_value result = newarray(js);
            char *text = getstring(js, tostring(js, first));

            for (i = 0; text[i]; i++)
            {

                struct js_value byte = value(JS_NUMBER, (unsigned char)text[i]);

                pusharray(js, &result, &byte);

            }

            return copyvalue(&result);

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
        if (self->type == JS_OBJECT && isfunction(js, second))
        {

            char name[SELECTORSIZE];

            lowername(getstring(js, tostring(js, first)), name);

            if (findproperty(js, self->number, internstring(js, name)))
            {

                throwerror(js, NATIVE_DOMEXCEPTION, "This name has already been used with this registry");

                return undefined();

            }

            putproperty(js, self->number, internstring(js, name), second);

            js->customs = self->number;
            js->customcount++;

            for (node = js->document->html; node; node = html_next(js->document, node, js->document->html))
            {

                if (js->document->nodes[node].type == HTML_NODE_ELEMENT && cstring_match(html_getstring(js->document, js->document->nodes[node].name), name) && !html_isgenerated(js->document, node))
                {

                    struct js_value element = nodevalue(js, node);

                    upgradeelement(js, node, second);
                    customcallback(js, &element, "connectedCallback", 0, 0);

                }

            }

        }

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

            dropnode(js, element);

            js->changed++;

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

            js->changed++;

        }

        return undefined();

    case NATIVE_SETTIMEOUT:
    case NATIVE_SETINTERVAL:
    case NATIVE_ANIMATIONFRAME:
        if (!isfunction(js, first))
            return value(JS_NUMBER, 0);

        if (js->timercount >= JS_TIMERS)
        {

            js->errors++;

            return value(JS_NUMBER, 0);

        }

        if ((js->intimer || native->data == NATIVE_SETINTERVAL) && native->data != NATIVE_ANIMATIONFRAME && toreal(js, second) > CHAINDELAY)
            return value(JS_NUMBER, ++js->timerid);

        if (native->data == NATIVE_ANIMATIONFRAME || call->count > 2)
        {

            struct js_value bound = value(JS_OBJECT, newobject(js, KIND_BOUND, 0, first->number));
            struct js_value arguments = newarray(js);
            struct js_value nothing = undefined();

            if (!bound.number)
                return value(JS_NUMBER, 0);

            if (native->data == NATIVE_ANIMATIONFRAME)
            {

                struct js_value stamp = numbervalue(js->ticks + 16);

                pusharray(js, &arguments, &stamp);

            }

            for (i = 2; i < call->count; i++)
                pusharray(js, &arguments, &call->arguments[i]);

            putproperty(js, bound.number, internstring(js, "this"), &nothing);
            putproperty(js, bound.number, internstring(js, "arguments"), &arguments);

            i = queuetimer(js, bound.number, (native->data == NATIVE_ANIMATIONFRAME) ? 16 : toreal(js, second));

        }

        else
        {

            i = queuetimer(js, first->number, toreal(js, second));

        }

        if (i)
            js->timeruser[js->timercount - 1] = 1;

        if (i && native->data == NATIVE_SETINTERVAL)
        {

            double delay = toreal(js, second);

            js->timerrepeat[js->timercount - 1] = (delay > 1) ? delay : 1;
            js->timerend[js->timercount - 1] = js->ticks + INTERVALSPAN;

        }

        return value(JS_NUMBER, i);


    case NATIVE_STARTSWITH:
    case NATIVE_ENDSWITH:
    case NATIVE_INCLUDES:
        if (self->type == JS_STRING)
        {

            char *haystack = getstring(js, self->number);
            char *needle = getstring(js, tostring(js, first));
            unsigned int length = cstring_length(haystack);
            unsigned int units = unitcount(haystack, length);
            unsigned int size = cstring_length(needle);
            unsigned int start = (second->type == JS_UNDEFINED || toreal(js, second) < 0) ? 0 : unitbyte(haystack, length, relativeindex(js, second, units, 0));

            if (native->data == NATIVE_ENDSWITH)
                length = unitbyte(haystack, length, relativeindex(js, second, units, units));

            if (native->data == NATIVE_ENDSWITH)
                return value(JS_BOOLEAN, size <= length && buffer_match(haystack + length - size, needle, size));

            if (start + size > length)
                return value(JS_BOOLEAN, 0);

            if (native->data == NATIVE_STARTSWITH)
                return value(JS_BOOLEAN, buffer_match(haystack + start, needle, size));

            for (i = start; i + size <= length; i++)
            {

                if (buffer_match(haystack + i, needle, size))
                    return value(JS_BOOLEAN, 1);

            }

            return value(JS_BOOLEAN, 0);

        }

        if (native->data == NATIVE_INCLUDES && self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY)
        {

            for (i = relativeindex(js, second, js->objects[self->number].data, 0); i < js->objects[self->number].data; i++)
            {

                struct js_value item = getproperty(js, self, numberstring(js, i));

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
            char *string = getstring(js, self->number);

            return (index < unitcount(string, cstring_length(string))) ? value(JS_STRING, unitslice(js, self->number, index, index + 1)) : value(JS_STRING, internstring(js, ""));

        }

        return undefined();

    case NATIVE_SUBSTRING:
        if (self->type == JS_STRING)
        {

            int length = unitcount(getstring(js, self->number), cstring_length(getstring(js, self->number)));
            int start = (call->count) ? tonumber(js, first) : 0;
            int end = (call->count >= 2 && second->type != JS_UNDEFINED) ? tonumber(js, second) : length;
            int low;
            int high;

            start = (start < 0) ? 0 : (start > length) ? length : start;
            end = (end < 0) ? 0 : (end > length) ? length : end;
            low = (start < end) ? start : end;
            high = (start < end) ? end : start;

            return value(JS_STRING, unitslice(js, self->number, low, high));

        }

        return undefined();

    case NATIVE_SLICE:
        {

            unsigned int array = self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY;
            int length = (array) ? (int)js->objects[self->number].data : (self->type == JS_STRING) ? (int)unitcount(getstring(js, self->number), cstring_length(getstring(js, self->number))) : 0;
            int start = (call->count) ? tonumber(js, first) : 0;
            int end = (call->count >= 2 && second->type != JS_UNDEFINED) ? tonumber(js, second) : length;
            struct js_value result;

            start = (start < 0) ? ((start + length < 0) ? 0 : start + length) : ((start > length) ? length : start);
            end = (end < 0) ? ((end + length < 0) ? 0 : end + length) : ((end > length) ? length : end);
            end = (end < start) ? start : end;

            if (self->type == JS_STRING)
                return value(JS_STRING, unitslice(js, self->number, start, end));

            if (!array)
                return undefined();

            result = objectvalue(newarray(js).number);

            for (; start < end; start++)
            {

                struct js_value item = getproperty(js, self, numberstring(js, start));

                pusharray(js, &result, &item);

            }

            return copyvalue(&result);

        }

    case NATIVE_SPLIT:
        if (self->type == JS_STRING)
        {

            struct js_value result = (isregex(js, first)) ? regexsplit(js, self, first) : split(js, self, first);

            if (second->type != JS_UNDEFINED && result.type == JS_OBJECT && lengthof(js, &result) > (unsigned int)toreal(js, second))
            {

                struct js_value limit = value(JS_NUMBER, (int)toreal(js, second));

                setproperty(js, &result, internstring(js, "length"), &limit);

            }

            return copyvalue(&result);

        }

        return undefined();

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

                    struct regexp *re;
                    unsigned int result;

                    if (js->regexcount >= JS_REGEXNEST)
                        return value(JS_STRING, self->number);

                    re = &js->regexes[js->regexcount++];
                    re->text = text;
                    re->length = cstring_length(text);
                    re->groups = 1;
                    re->namecount = 0;
                    re->captures[0].start = i;
                    re->captures[0].end = i + size;
                    result = expandreplacement(js, re, second, addstring(js, text, i));
                    js->regexcount--;
                    text = getstring(js, self->number);

                    return value(JS_STRING, concat(js, result, addstring(js, text + i + size, cstring_length(text + i + size))));

                }

            }

        }

        return (self->type == JS_STRING) ? value(JS_STRING, self->number) : undefined();

    case NATIVE_ADDEVENTLISTENER:
        if (call->count < 2 || second->type != JS_OBJECT)
            return undefined();

        if (kind == KIND_PLAIN && (unsigned int)self->number != js->global)
        {

            objectlisten(js, self, first, second);

            return undefined();

        }

        {

            unsigned int target = (kind == KIND_MEDIA) ? JS_MEDIA : element;
            unsigned int type = internstring(js, getstring(js, tostring(js, first)));
            unsigned int flags = listenflags(js, &call->arguments[2]);
            struct js_value signal = (call->count > 2 && call->arguments[2].type == JS_OBJECT) ? getproperty(js, &call->arguments[2], internstring(js, "signal")) : undefined();
            struct js_listener *listener;

            if (signal.type == JS_OBJECT && isaborted(js, signal.number))
                return undefined();

            for (i = 0; i < js->listenercount; i++)
            {

                listener = &js->listeners[i];

                if (listener->node == target && listener->type == type && listener->function == (unsigned int)second->number && (listener->flags & LISTEN_CAPTURE) == (flags & LISTEN_CAPTURE))
                    return undefined();

            }

            listener = newlistener(js);

            if (!listener)
            {

                js->errors++;

                return undefined();

            }

            listener->node = target;
            listener->type = type;
            listener->function = second->number;
            listener->flags = flags;
            listener->signal = (signal.type == JS_OBJECT) ? signal.number : 0;

        }

        return undefined();

    case NATIVE_REMOVEEVENTLISTENER:
        if (kind == KIND_PLAIN && (unsigned int)self->number != js->global)
        {

            objectunlisten(js, self, first, second);

            return undefined();

        }

        {

            unsigned int target = (kind == KIND_MEDIA) ? JS_MEDIA : element;
            unsigned int type = internstring(js, getstring(js, tostring(js, first)));
            unsigned int capture = listenflags(js, &call->arguments[2]) & LISTEN_CAPTURE;

            for (i = 0; second->type == JS_OBJECT && i < js->listenercount; i++)
            {

                struct js_listener *listener = &js->listeners[i];

                if (listener->node == target && listener->type == type && listener->function == (unsigned int)second->number && (listener->flags & LISTEN_CAPTURE) == capture)
                {

                    listener->function = 0;
                    listener->type = 0;

                    break;

                }

            }

        }

        return undefined();

    case NATIVE_SETATTRIBUTE:
    case NATIVE_SETATTRIBUTENS:
        if (element)
        {

            char name[SELECTORSIZE];

            lowername(getstring(js, tostring(js, (native->data == NATIVE_SETATTRIBUTENS) ? second : first)), name);
            setattribute(js, element, name, getstring(js, tostring(js, (native->data == NATIVE_SETATTRIBUTENS) ? &call->arguments[2] : second)));

            js->changed++;

        }

        return undefined();

    case NATIVE_GETATTRIBUTE:
    case NATIVE_GETATTRIBUTENS:
    case NATIVE_HASATTRIBUTE:
    case NATIVE_HASATTRIBUTENS:
        {

            char name[SELECTORSIZE];
            char *attribute;

            lowername(getstring(js, tostring(js, (native->data == NATIVE_GETATTRIBUTENS || native->data == NATIVE_HASATTRIBUTENS) ? second : first)), name);

            attribute = (element && js->document->nodes[element].type == HTML_NODE_ELEMENT) ? html_getattribute(js->document, element, name) : 0;

            if (native->data == NATIVE_HASATTRIBUTE || native->data == NATIVE_HASATTRIBUTENS)
                return value(JS_BOOLEAN, attribute != 0);

            return (attribute) ? stringvalue(js, attribute) : value(JS_NULL, 0);

        }

    case NATIVE_REMOVEATTRIBUTE:
    case NATIVE_REMOVEATTRIBUTENS:
        if (element)
        {

            char name[SELECTORSIZE];

            lowername(getstring(js, tostring(js, (native->data == NATIVE_REMOVEATTRIBUTENS) ? second : first)), name);
            removeattribute(js, element, name);

            js->changed++;

        }

        return undefined();

    case NATIVE_MATCHMEDIA:
        return value(JS_OBJECT, newobject(js, KIND_MEDIA, 0, tostring(js, first)));

    case NATIVE_GETITEM:
        {

            struct js_property *property = findproperty(js, store, internstring(js, getstring(js, tostring(js, first))));

            return (property) ? copyvalue(&property->value) : value(JS_NULL, 0);

        }

    case NATIVE_SETITEM:
        {

            struct js_value text = value(JS_STRING, tostring(js, second));

            putproperty(js, store, internstring(js, getstring(js, tostring(js, first))), &text);

        }

        return undefined();

    case NATIVE_REMOVEITEM:
        removeproperty(js, store, internstring(js, getstring(js, tostring(js, first))));

        return undefined();

    case NATIVE_STORAGEKEY:
        {

            struct js_value key = value(JS_NULL, 0);

            storagekey(js, store, (int)toreal(js, first), &key);

            return copyvalue(&key);

        }

    case NATIVE_STORAGECLEAR:
        while (js->objects[store].property)
            removeproperty(js, store, js->properties[js->objects[store].property].name);

        return undefined();

    case NATIVE_INDEXOF:
        if (self->type == JS_STRING)
        {

            char *haystack = getstring(js, self->number);
            char *needle = getstring(js, tostring(js, first));
            unsigned int length = cstring_length(needle);

            unsigned int total = cstring_length(haystack);

            for (i = (second->type == JS_UNDEFINED || toreal(js, second) < 0) ? 0 : unitbyte(haystack, total, relativeindex(js, second, unitcount(haystack, total), 0)); i + length <= total; i++)
            {

                if (buffer_match(haystack + i, needle, length))
                    return value(JS_NUMBER, unitcount(haystack, i));

            }

            return value(JS_NUMBER, -1);

        }

        if (self->type == JS_OBJECT && js->objects[self->number].kind == KIND_ARRAY)
        {

            for (i = relativeindex(js, second, js->objects[self->number].data, 0); i < js->objects[self->number].data; i++)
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
            return value(JS_STRING, joinarray(js, self->number, (call->count && first->type != JS_UNDEFINED) ? getstring(js, tostring(js, first)) : ","));

        return undefined();

    case NATIVE_TOUPPERCASE:
    case NATIVE_TOLOWERCASE:
        if (self->type == JS_STRING)
        {

            struct js_value result = stringvalue(js, getstring(js, self->number));
            char *text = getstring(js, result.number);
            unsigned int length = cstring_length(text);

            for (i = 0; i < length; i++)
            {

                unsigned int code;
                unsigned int size;
                unsigned int mapped;

                if (native->data == NATIVE_TOUPPERCASE && text[i] >= 'a' && text[i] <= 'z')
                    text[i] -= 32;

                if (native->data == NATIVE_TOLOWERCASE && text[i] >= 'A' && text[i] <= 'Z')
                    text[i] += 32;

                if ((unsigned char)text[i] < 0x80)
                    continue;

                size = utf8_read(text + i, length - i, &code);

                if (!size)
                    continue;

                if (code == 0xDF && native->data == NATIVE_TOUPPERCASE && size == 2)
                {

                    text[i] = 'S';
                    text[i + 1] = 'S';

                }

                else
                {

                    char encoded[4];

                    mapped = casemap(code, native->data == NATIVE_TOUPPERCASE);

                    if (mapped != code && utf8_write(encoded, 4, mapped) == size)
                        buffer_copy(text + i, encoded, size);

                }

                i += size - 1;

            }

            return copyvalue(&result);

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
    struct js_value rethrow = value(JS_OBJECT, nativefor(js, NATIVE_GENERATORTHROW));
    struct js_value index = value(JS_NUMBER, 0);
    struct completion completion;
    unsigned int outer = js->generator;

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

    if (completion.type == COMPLETION_RETURN)
        putproperty(js, values.number, internstring(js, "@@result"), &completion.value);

    putproperty(js, values.number, internstring(js, "next"), &next);
    putproperty(js, values.number, internstring(js, "return"), &stop);
    putproperty(js, values.number, internstring(js, "throw"), &rethrow);
    putproperty(js, values.number, internstring(js, "@@index"), &index);

    return values;

}

static struct js_value callproxy(struct js_engine *js, struct call *call, unsigned int constructing)
{

    struct js_value proxy = copyvalue(&call->function);
    struct js_value arguments = newarray(js);
    struct call trap;
    unsigned int i;

    for (i = 0; i < call->count; i++)
        pusharray(js, &arguments, &call->arguments[i]);

    if (!proxytrap(js, &proxy, (constructing) ? "construct" : "apply", &trap))
    {

        call->function = proxytarget(js, &proxy);

        return (constructing) ? construct(js, call) : callfunction(js, call);

    }

    trap.arguments[1] = (constructing) ? copyvalue(&arguments) : copyvalue(&call->self);
    trap.arguments[2] = (constructing) ? copyvalue(&proxy) : copyvalue(&arguments);
    trap.count = 3;

    return callfunction(js, &trap);

}

static unsigned int isiterating(struct js_engine *js, unsigned int native, struct js_value *self)
{

    if (self->type != JS_OBJECT || js->objects[self->number].kind == KIND_NATIVE || self->number == (int)js->global)
        return 0;

    switch (native)
    {

    case NATIVE_KEYS:
    case NATIVE_VALUES:
    case NATIVE_ARRAYENTRIES:
    case NATIVE_COLLECTIONKEYS:
    case NATIVE_COLLECTIONVALUES:
    case NATIVE_COLLECTIONENTRIES:
    case NATIVE_PARAMSENTRIES:
    case NATIVE_PARAMSKEYS:
    case NATIVE_PARAMSVALUES:
        return 1;

    }

    return 0;

}

static struct js_value callfunction(struct js_engine *js, struct call *call)
{

    struct js_object *function;
    struct js_node *node;
    struct completion completion;
    struct js_value result;
    struct js_value target = (!js->constructing) ? undefined() : (js->newtarget) ? value(JS_OBJECT, js->newtarget) : copyvalue(&call->function);
    unsigned int scope;
    unsigned int parameter;
    unsigned int i = 0;

    js->constructing = 0;
    js->newtarget = 0;

    if (!isfunction(js, &call->function))
    {

        throwerror(js, NATIVE_TYPEERROR, "Value is not a function");

        return undefined();

    }

    if (js->objects[call->function.number].kind == KIND_PROXY)
        return callproxy(js, call, 0);

    function = &js->objects[call->function.number];

    if (function->kind == KIND_NATIVE)
    {

        result = callnative(js, call);

        if (isiterating(js, function->data, &call->self) && result.type == JS_OBJECT && js->objects[result.number].kind == KIND_ARRAY)
        {

            struct js_value next = value(JS_OBJECT, js->natives[NATIVE_GENERATORNEXT]);
            struct js_value index = value(JS_NUMBER, 0);

            putproperty(js, result.number, internstring(js, "next"), &next);
            putproperty(js, result.number, internstring(js, "@@index"), &index);

        }

        return result;

    }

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
            bound.arguments[bound.count++] = copyvalue(&call->arguments[i]);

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

        if (node->value && !(node->c & FUNCTION_INFERRED))
            declare(js, scope, node->value, &call->function);

        if (node->c & (FUNCTION_NEWTARGET | FUNCTION_CLASS))
            declare(js, scope, internstring(js, "new.target"), &target);

    }

    if (node->c & FUNCTION_ARGUMENTS)
    {

        struct js_value arguments = newarray(js);
        struct js_value tag = value(JS_STRING, internstring(js, "Arguments"));

        for (i = 0; i < call->count; i++)
            pusharray(js, &arguments, &call->arguments[i]);

        if (arguments.type == JS_OBJECT)
            putproperty(js, arguments.number, internstring(js, "@@arguments"), &tag);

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
                parent.arguments[i] = copyvalue(&call->arguments[i]);

            parent.count = call->count;

            if (target.type == JS_OBJECT && constructor.type == JS_OBJECT && js->objects[constructor.number].kind == KIND_FUNCTION)
            {

                js->constructing = 1;
                js->newtarget = target.number;

            }

            made = callfunction(js, &parent);

            if (constructor.type == JS_OBJECT && js->objects[constructor.number].kind == KIND_NATIVE)
                adoptnative(js, &call->self, &made);

        }

    }

    for (parameter = node->a; parameter; parameter = js->nodes[parameter].next)
    {

        struct js_value argument = undefined();

        if (i < call->count)
            argument = copyvalue(&call->arguments[i]);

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

        if (node->c & FUNCTION_ASYNC && result.type == JS_OBJECT)
        {

            struct js_value yes = value(JS_BOOLEAN, 1);

            putproperty(js, result.number, internstring(js, "@@async"), &yes);

        }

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
                call->arguments[call->count++] = copyvalue(&evaluated);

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

    if (isproxy(js, target))
    {

        unsigned int handled = 0;
        unsigned int found = proxyhas(js, target, name, &handled);
        struct js_value inner = proxytarget(js, target);

        return (handled) ? found : hasproperty(js, &inner, name);

    }

    return findproperty(js, target->number, name) || getproperty(js, target, name).type != JS_UNDEFINED;

}

static unsigned int instanceof(struct js_engine *js, struct js_value *object, struct js_value *constructor)
{

    struct js_value prototype;
    unsigned int current;

    if (constructor->type == JS_OBJECT && findproperty(js, constructor->number, internstring(js, "@@hasInstance")))
    {

        struct js_value method = getproperty(js, constructor, internstring(js, "@@hasInstance"));

        if (isfunction(js, &method))
        {

            struct js_value answer = callargument(js, &method, constructor, object);

            return truthy(js, &answer);

        }

    }

    if (object->type != JS_OBJECT || !isfunction(js, constructor))
        return 0;

    if (isproxy(js, object))
    {

        struct js_value inner = proxytarget(js, object);

        return instanceof(js, &inner, constructor);

    }

    if (constructor->number == (int)nativefor(js, NATIVE_ARRAY))
        return js->objects[object->number].kind == KIND_ARRAY;

    if (constructor->number == (int)nativefor(js, NATIVE_OBJECT))
    {

        unsigned int last = object->number;

        while (js->objects[last].kind == KIND_PLAIN && js->objects[last].parent)
            last = js->objects[last].parent;

        return !(js->objects[last].kind == KIND_PLAIN && findproperty(js, last, internstring(js, "@@nullproto")));

    }

    if (constructor->number == (int)nativefor(js, NATIVE_ELEMENT))
        return js->objects[object->number].kind == KIND_ELEMENT && js->document->nodes[js->objects[object->number].data].type == HTML_NODE_ELEMENT;

    if (constructor->number == (int)nativefor(js, NATIVE_DOCUMENTTYPE))
        return js->objects[object->number].kind == KIND_DOCUMENT;

    if (constructor->number == (int)nativefor(js, NATIVE_NEWMAP) || constructor->number == (int)nativefor(js, NATIVE_NEWWEAKMAP))
        return js->objects[object->number].kind == KIND_MAP;

    if (constructor->number == (int)nativefor(js, NATIVE_NEWSET) || constructor->number == (int)nativefor(js, NATIVE_NEWWEAKSET))
        return js->objects[object->number].kind == KIND_SET;

    if (js->objects[constructor->number].kind == KIND_NATIVE && js->objects[constructor->number].data == NATIVE_ELEMENT)
    {

        struct js_value tag = getproperty(js, constructor, internstring(js, "@@tag"));
        struct js_object *element = &js->objects[object->number];

        if (element->kind == KIND_ELEMENT && tag.type == JS_STRING && cstring_match(getstring(js, tag.number), "@svg"))
            return insvg(js, element->data);

        if (tag.type == JS_STRING && cstring_match(getstring(js, tag.number), "@node"))
            return element->kind == KIND_ELEMENT || element->kind == KIND_DOCUMENT;

        if (tag.type == JS_STRING && cstring_match(getstring(js, tag.number), "@fragment"))
            return element->kind == KIND_ELEMENT && isfragment(js, element->data);

        if (tag.type == JS_STRING && cstring_match(getstring(js, tag.number), "@shadow"))
            return 0;

        if (tag.type == JS_STRING && cstring_match(getstring(js, tag.number), "@text"))
            return element->kind == KIND_ELEMENT && js->document->nodes[element->data].type == HTML_NODE_TEXT;

        if (tag.type == JS_STRING && cstring_match(getstring(js, tag.number), "@comment"))
            return element->kind == KIND_ELEMENT && js->document->nodes[element->data].type == HTML_NODE_COMMENT;

        if (tag.type == JS_STRING && cstring_match(getstring(js, tag.number), "@data"))
            return element->kind == KIND_ELEMENT && (js->document->nodes[element->data].type == HTML_NODE_TEXT || js->document->nodes[element->data].type == HTML_NODE_COMMENT);

        return element->kind == KIND_ELEMENT && tag.type == JS_STRING && cstring_match(html_getstring(js->document, js->document->nodes[element->data].name), getstring(js, tag.number));

    }

    if (constructor->number == (int)nativefor(js, NATIVE_PROMISE))
        return js->objects[object->number].kind == KIND_PROMISE;

    prototype = getproperty(js, constructor, internstring(js, "prototype"));

    if (prototype.type != JS_OBJECT)
        return 0;

    for (current = js->objects[object->number].parent; current && (js->objects[object->number].kind == KIND_PLAIN || js->objects[object->number].kind == KIND_ARRAY || js->objects[object->number].kind == KIND_MAP || js->objects[object->number].kind == KIND_SET || js->objects[object->number].kind == KIND_ELEMENT); current = js->objects[current].parent)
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
        {

            struct js_value left;
            struct js_value right;

            if (a->type == JS_OBJECT && primitiveof(js, a, "default", &left))
                a = &left;

            if (b->type == JS_OBJECT && primitiveof(js, b, "default", &right))
                b = &right;

            if (a->type == JS_STRING || b->type == JS_STRING || a->type == JS_OBJECT || b->type == JS_OBJECT)
                return value(JS_STRING, concat(js, tostring(js, a), tostring(js, b)));

            return numbervalue(toreal(js, a) + toreal(js, b));

        }

    case OP_CONCAT:
        return value(JS_STRING, concat(js, tostring(js, a), tostring(js, b)));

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

static void storedefault(struct js_engine *js, unsigned int target, unsigned int scope, struct js_value *item);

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

    else if (node->type == NODE_ARRAY)
    {

        struct js_value list = listof(js, newvalue);
        unsigned int child;
        unsigned int i = 0;

        if (newvalue->type <= JS_NULL)
            throwerror(js, NATIVE_TYPEERROR, "Value is not iterable");

        for (child = node->a; child && !js->throwing; child = js->nodes[child].next, i++)
        {

            struct js_value item;

            if (js->nodes[child].type == NODE_SPREAD)
            {

                struct js_value rest = newarray(js);
                unsigned int j;

                for (j = i; j < lengthof(js, &list); j++)
                {

                    struct js_value part = itemat(js, &list, j);

                    pusharray(js, &rest, &part);

                }

                store(js, js->nodes[child].a, scope, &rest);

                break;

            }

            if (js->nodes[child].type == NODE_HOLE || (js->nodes[child].type == NODE_NAME && cstring_match(getstring(js, js->nodes[child].value), "undefined")))
                continue;

            item = itemat(js, &list, i);

            storedefault(js, child, scope, &item);

        }

    }

    else if (node->type == NODE_OBJECT)
    {

        struct js_value used = newarray(js);
        unsigned int child;

        if (newvalue->type <= JS_NULL)
            throwerror(js, NATIVE_TYPEERROR, "Cannot destructure undefined or null");

        for (child = node->a; child && !js->throwing; child = js->nodes[child].next)
        {

            struct js_node *property = &js->nodes[child];
            struct js_value key;
            struct js_value item;

            if (property->c == 1)
            {

                struct js_value rest = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
                struct js_value keys = (newvalue->type == JS_OBJECT) ? keysof(js, newvalue->number, 0) : newarray(js);
                unsigned int i;

                for (i = 0; i < lengthof(js, &keys) && rest.number; i++)
                {

                    struct js_value name = itemat(js, &keys, i);
                    unsigned int j;
                    unsigned int skip = 0;

                    for (j = 0; j < lengthof(js, &used); j++)
                    {

                        struct js_value taken = itemat(js, &used, j);

                        if (taken.number == name.number)
                            skip = 1;

                    }

                    if (!skip)
                    {

                        item = getproperty(js, newvalue, name.number);

                        putproperty(js, rest.number, name.number, &item);

                    }

                }

                store(js, property->a, scope, &rest);

                continue;

            }

            key = (property->c == 2) ? evaluate(js, property->b, scope) : value(JS_STRING, property->value);
            key = value(JS_STRING, keyname(js, &key));
            item = getproperty(js, newvalue, key.number);

            pusharray(js, &used, &key);
            storedefault(js, property->a, scope, &item);

        }

    }

    else
    {

        throwerror(js, NATIVE_SYNTAXERROR, "Invalid assignment target");

    }

}

static void storedefault(struct js_engine *js, unsigned int target, unsigned int scope, struct js_value *item)
{

    struct js_node *node = &js->nodes[target];

    if (node->type == NODE_ASSIGN && node->op == OP_ASSIGN)
    {

        struct js_value fallback;

        if (item->type != JS_UNDEFINED)
        {

            store(js, node->a, scope, item);

            return;

        }

        fallback = evaluate(js, node->b, scope);

        if (!js->throwing)
            store(js, node->a, scope, &fallback);

        return;

    }

    store(js, target, scope, item);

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
        name = (issymboltext(getstring(js, operand->number))) ? "symbol" : "string";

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

    js->objects[self->number].kind = kind;
    js->objects[self->number].data = js->objects[made->number].data;

    for (index = js->objects[made->number].property; index; index = js->properties[index].next)
        putproperty(js, self->number, js->properties[index].name, &js->properties[index].value);

}

static struct js_value construct(struct js_engine *js, struct call *call)
{

    struct js_value prototype;
    struct js_value result;

    if (isproxy(js, &call->function))
        return callproxy(js, call, 1);

    prototype = getproperty(js, &call->function, internstring(js, "prototype"));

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

    return (result.type == JS_OBJECT) ? copyvalue(&result) : copyvalue(&call->self);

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
        struct js_value self = lookup(js, scope, internstring(js, "this"));
        struct js_value function = getproperty(js, &prototype, callee->value);

        call->self = copyvalue(&self);
        call->function = copyvalue(&function);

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
        {

            struct js_value self = lookup(js, scope, internstring(js, "this"));

            call->self = copyvalue(&self);

        }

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
    {

        if (!node->op && js->nodes[node->a].type == NODE_NAME && cstring_match(getstring(js, js->nodes[node->a].value), "super") && call.function.type == JS_OBJECT && js->objects[call.function.number].kind == KIND_FUNCTION)
        {

            struct js_value target = lookup(js, scope, internstring(js, "new.target"));

            js->throwing = 0;

            if (target.type == JS_OBJECT)
            {

                js->constructing = 1;
                js->newtarget = target.number;

            }

        }

        if (!node->op && js->nodes[node->a].type == NODE_NAME && cstring_match(getstring(js, js->nodes[node->a].value), "eval") && call.function.type == JS_OBJECT && (unsigned int)call.function.number == js->natives[NATIVE_EVAL])
            js->evalscope = scope;

        result = (node->op) ? construct(js, &call) : callfunction(js, &call);
        js->evalscope = 0;

    }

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

    if (node->value)
        declare(js, classscope, node->value, &constructor);

    fields = newarray(js);

    putproperty(js, prototype.number, internstring(js, "constructor"), &constructor);
    hideproperty(js, prototype.number, internstring(js, "constructor"));
    putproperty(js, constructor.number, internstring(js, "prototype"), &prototype);
    putproperty(js, constructor.number, internstring(js, "@@fields"), &fields);

    if (parent.type == JS_OBJECT)
    {

        unsigned int property;

        for (property = js->objects[parent.number].property; property; property = js->properties[property].next)
        {

            struct js_value item;

            if (findproperty(js, constructor.number, js->properties[property].name))
                continue;

            item = copyvalue(&js->properties[property].value);

            if (item.type == JS_OBJECT && js->objects[item.number].kind == KIND_GETTER)
                item = value(JS_OBJECT, newobject(js, KIND_GETTER, js->objects[item.number].parent, js->objects[item.number].data));

            putproperty(js, constructor.number, js->properties[property].name, &item);
            hideproperty(js, constructor.number, js->properties[property].name);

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

        hideproperty(js, (flags & MEMBER_STATIC) ? (unsigned int)constructor.number : (unsigned int)prototype.number, key);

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

        if (node->op && object)
        {

            b = value(JS_OBJECT, object);

            putproperty(js, object, internstring(js, "raw"), &b);

        }

        for (child = node->a; child && object; child = js->nodes[child].next)
        {

            unsigned int i;

            if (js->nodes[child].type == NODE_HOLE)
            {

                js->objects[object].data = ++count;

                continue;

            }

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
                    copyproperties(js, &b, &a, 0);

                continue;

            }

            if (js->nodes[child].c == 2)
            {

                b = evaluate(js, js->nodes[child].b, scope);
                name = internstring(js, getstring(js, tostring(js, &b)));

            }

            if (js->nodes[child].c == 0 && cstring_match(getstring(js, name), "__proto__"))
            {

                js->objects[object].parent = (a.type == JS_OBJECT) ? (unsigned int)a.number : 0;

                if (a.type == JS_NULL)
                {

                    b = value(JS_BOOLEAN, 1);

                    putproperty(js, object, internstring(js, "@@nullproto"), &b);

                }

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
        if (js->nodes[node->a].type == NODE_MEMBER || js->nodes[node->a].type == NODE_INDEX)
        {

            struct js_value object = evaluate(js, js->nodes[node->a].a, scope);
            unsigned int name;

            if (js->throwing)
                return undefined();

            name = propertyname(js, node->a, scope);

            if (js->throwing)
                return undefined();

            if (node->op == OP_ASSIGN)
            {

                {

                    struct js_value right = evaluate(js, node->b, scope);

                    movevalue(&b, &right);

                }

            }

            else
            {

                a = getproperty(js, &object, name);

                if (js->throwing)
                    return undefined();

                if (node->op == OP_AND || node->op == OP_OR || node->op == OP_NULLISH)
                {

                    if ((node->op == OP_AND) ? !truthy(js, &a) : (node->op == OP_OR) ? truthy(js, &a) : a.type > JS_NULL)
                        return a;

                    {

                        struct js_value right = evaluate(js, node->b, scope);

                        movevalue(&b, &right);

                    }

                }

                else
                {

                    struct js_value right = evaluate(js, node->b, scope);
                    struct js_value merged = combine(js, node->op, &a, &right);

                    movevalue(&b, &merged);

                }

            }

            if (!js->throwing)
                setproperty(js, &object, name, &b);

            return b;

        }

        if (node->op == OP_ASSIGN)
        {

            b = evaluate(js, node->b, scope);

        }

        else if (node->op == OP_AND || node->op == OP_OR || node->op == OP_NULLISH)
        {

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
        if (node->op == OP_IN && js->nodes[node->a].type == NODE_NAME && getstring(js, js->nodes[node->a].value)[0] == '#')
        {

            struct js_value key = value(JS_STRING, js->nodes[node->a].value);
            struct js_value right = evaluate(js, node->b, scope);

            return combine(js, node->op, &key, &right);

        }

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

                if (ispromise(js, &a) || isthenable(js, &a))
                    return awaitvalue(js, &a);

            }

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

            if (js->nodes[node->a].type == NODE_MEMBER || js->nodes[node->a].type == NODE_INDEX)
            {

                unsigned int name;

                a = evaluate(js, js->nodes[node->a].a, scope);
                name = propertyname(js, node->a, scope);

                if (a.type == JS_OBJECT && !js->throwing)
                    deleteproperty(js, &a, name);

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

    while (((js->objects[scope].kind == KIND_SCOPE && js->objects[scope].data == 1) || js->objects[scope].kind == KIND_WITH) && js->objects[scope].parent)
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

        for (i = 0; i < cstring_length(getstring(js, source.number)); i += unitsize(getstring(js, source.number)[i]))
        {

            item = value(JS_STRING, addstring(js, getstring(js, source.number) + i, unitsize(getstring(js, source.number)[i])));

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

    for (i = 0; i < lengthof(js, &keys); i++)
    {

        item = itemat(js, &keys, i);

        if (!isproxy(js, &source) && !findproperty(js, source.number, item.number))
            continue;

        inner = (islexical(js, node->a)) ? blockscope(js, scope) : scope;

        bindloop(js, node, inner, &item);

        if (!loopstep(js, (unsigned int)node->value, inner, completion, label))
            return;

    }

    if (!isproxy(js, &source))
    {

        struct js_value chain = value(JS_OBJECT, prototypeof(js, &source));
        unsigned int depth;

        for (depth = 0; chain.number && depth < CHAINDEPTH; depth++)
        {

            keys = keysof(js, chain.number, 0);

            for (i = 0; i < lengthof(js, &keys); i++)
            {

                struct js_value below = value(JS_OBJECT, source.number);
                unsigned int shadowed = 0;

                item = itemat(js, &keys, i);

                while (below.number && below.number != chain.number && !shadowed)
                {

                    shadowed = findproperty(js, below.number, item.number) != 0;
                    below.number = prototypeof(js, &below);

                }

                if (shadowed || !findproperty(js, chain.number, item.number))
                    continue;

                inner = (islexical(js, node->a)) ? blockscope(js, scope) : scope;

                bindloop(js, node, inner, &item);

                if (!loopstep(js, (unsigned int)node->value, inner, completion, label))
                    return;

            }

            chain.number = prototypeof(js, &chain);

        }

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

    if (completion->type == COMPLETION_BREAK && !completion->label)
        completion->type = COMPLETION_NORMAL;

}

static void executeloop(struct js_engine *js, struct js_node *node, unsigned int scope, struct completion *completion)
{

    unsigned int label = js->label;
    unsigned int first = 1;
    struct js_value result;

    js->label = 0;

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

            if (!node->op && !js->nodes[child].a && !js->nodes[child].c)
                continue;

            result = evaluate(js, js->nodes[child].a, scope);

            bindpattern(js, (node->op) ? scope : functionscope(js, scope), child, &result);

        }

        break;

    case NODE_RETURN:
        completion->value = evaluate(js, node->a, scope);

        if (!js->throwing)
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

    case NODE_WITH:
        result = evaluate(js, node->a, scope);

        if (js->throwing)
            break;

        if (result.type != JS_OBJECT)
        {

            throwerror(js, NATIVE_TYPEERROR, "Cannot convert undefined or null to object");

            break;

        }

        {

            unsigned int inner = newobject(js, KIND_WITH, scope, result.number);

            if (!inner)
            {

                throwerror(js, NATIVE_TYPEERROR, "Out of objects");

                break;

            }

            execute(js, node->b, inner, completion);

        }

        break;

    case NODE_WHILE:
    case NODE_DO:
    case NODE_FOR:
        executeloop(js, node, scope, completion);

        break;

    case NODE_TRY:
        execute(js, node->a, scope, completion);

        if (js->suspended)
            break;

        if (js->throwing && node->b && !js->generatorstop)
        {

            struct js_value thrown;

            thrown = copyvalue(&js->thrown);

            js->throwing = 0;

            if (node->value)
                declare(js, scope, node->value, &thrown);

            execute(js, node->b, scope, completion);

        }

        if (node->c)
        {

            unsigned int throwing = js->throwing;
            unsigned int type = completion->type;
            unsigned int label = completion->label;
            struct js_value pending = copyvalue(&completion->value);
            struct js_value thrown = copyvalue(&js->thrown);

            js->throwing = 0;
            completion->type = COMPLETION_NORMAL;

            execute(js, node->c, scope, completion);

            if (completion->type == COMPLETION_NORMAL && !js->throwing)
            {

                completion->type = type;
                completion->label = label;
                completion->value.type = pending.type;
                completion->value.number = pending.number;
                completion->value.real = pending.real;

                if (throwing)
                {

                    js->throwing = 1;
                    js->thrown.type = thrown.type;
                    js->thrown.number = thrown.number;
                    js->thrown.real = thrown.real;

                }

            }

        }

        break;

    case NODE_THROW:
        result = evaluate(js, node->a, scope);

        if (!js->throwing)
        {

            js->throwing = 1;

            js->thrown = copyvalue(&result);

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
        {

            unsigned int type = js->nodes[node->a].type;

            js->label = (type == NODE_FOR || type == NODE_WHILE || type == NODE_DO || type == NODE_FOREACH || type == NODE_SWITCH) ? (unsigned int)node->value + 1 : 0;

        }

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

    if (js->objects[object].kind == KIND_NATIVE && !findproperty(js, object, internstring(js, "name")))
    {

        struct js_value named = value(JS_STRING, internstring(js, name));

        putproperty(js, object, internstring(js, "name"), &named);

    }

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

    for (i = 0; i < TIMINGS; i++)
        putproperty(js, timing.number, internstring(js, timings[i]), &start);

}

static void adderrors(struct js_engine *js)
{

    unsigned int base = 0;
    unsigned int i;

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

    unsigned int css;
    unsigned int i;

    js->document = document;
    js->nodecount = 1;
    js->objectcount = 1;
    js->propertycount = 1;
    js->builtinproperties = 0;
    js->newtarget = 0;
    js->evalscope = 0;
    js->focusnode = 0;
    js->stringcount = 0;
    js->interncount = 0;
    js->listenercount = 0;
    js->now = unixtime * 1000.0;
    js->canvasopcount = 0;
    js->realcount = 0;
    js->measure = 0;
    js->viewwidth = 0;
    js->viewheight = 0;
    js->scrolly = 0;
    js->scrollrequest = 0;
    js->computed = 0;

    buffer_clear(js->interns, sizeof (js->interns));
    buffer_clear(js->hidden, sizeof (js->hidden));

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
    js->timerid = 0;
    js->intimer = 0;
    js->observationcount = 0;
    js->customs = 0;
    js->customcount = 0;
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

        putproperty(js, js->documentobject, internstring(js, "cookie"), &empty);
        putproperty(js, js->documentobject, internstring(js, "referrer"), &empty);

    }

    addglobal(js, "sessionStorage", newobject(js, KIND_STORAGE, 0, 0));

    {

        struct js_value none = value(JS_NULL, 0);
        struct js_value visible = stringvalue(js, "visible");
        struct js_value no = value(JS_BOOLEAN, 0);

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
    addglobal(js, "requestAnimationFrame", js->natives[NATIVE_ANIMATIONFRAME]);
    addglobal(js, "Math", newobject(js, KIND_PLAIN, 0, 0));

    for (i = 0; i < MATHFUNCTIONS; i++)
        addmethod(js, "Math", mathfunctions[i], NATIVE_MATH + i);

    for (i = 0; i < MATHEXTRAS; i++)
        addmethod(js, "Math", mathextras[i], NATIVE_MATHEXTRA + i);

    for (i = 0; i < MATHCONSTANTS; i++)
        addconstant(js, "Math", mathconstants[i].name, mathconstants[i].value);

    addglobal(js, "setInterval", js->natives[NATIVE_SETINTERVAL]);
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
    addmethod(js, "Number", "isSafeInteger", NATIVE_ISSAFEINTEGER);

    for (i = 0; i < NUMBERCONSTANTS; i++)
        addconstant(js, "Number", numberconstants[i].name, numberconstants[i].value);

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
    js->symbolcount = 0;
    addglobal(js, "String", js->natives[NATIVE_STRING]);
    addglobal(js, "Boolean", js->natives[NATIVE_BOOLEAN]);
    adderrors(js);
    addglobal(js, "Array", js->natives[NATIVE_ARRAY]);
    addglobal(js, "Object", js->natives[NATIVE_OBJECT]);
    addglobal(js, "Date", js->natives[NATIVE_DATE]);
    addglobal(js, "RegExp", js->natives[NATIVE_REGEXP]);
    addglobal(js, "DOMParser", js->natives[NATIVE_DOMPARSER]);

    {

        struct js_value implementation = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
        struct js_value filter = objectvalue(newobject(js, KIND_PLAIN, 0, 0));

        for (i = 0; i < PROTOTYPED; i++)
        {

            struct js_value prototype = objectvalue(newobject(js, KIND_PLAIN, 0, 0));
            struct js_value constructor = objectvalue(js->natives[prototyped[i]]);

            if (!findproperty(js, constructor.number, internstring(js, "prototype")))
            {

                putproperty(js, constructor.number, internstring(js, "prototype"), &prototype);
                putproperty(js, prototype.number, internstring(js, "constructor"), &constructor);

            }

        }

        addnative(js, implementation.number, "createHTMLDocument", NATIVE_CREATEHTMLDOCUMENT);
        putproperty(js, js->documentobject, internstring(js, "implementation"), &implementation);
        addglobal(js, "NodeFilter", filter.number);
        addconstant(js, "NodeFilter", "FILTER_ACCEPT", 1);
        addconstant(js, "NodeFilter", "FILTER_REJECT", 2);
        addconstant(js, "NodeFilter", "FILTER_SKIP", 3);
        addconstant(js, "NodeFilter", "SHOW_ALL", 4294967295.0);
        addconstant(js, "NodeFilter", "SHOW_ELEMENT", 1);
        addconstant(js, "NodeFilter", "SHOW_ATTRIBUTE", 2);
        addconstant(js, "NodeFilter", "SHOW_TEXT", 4);
        addconstant(js, "NodeFilter", "SHOW_CDATA_SECTION", 8);
        addconstant(js, "NodeFilter", "SHOW_PROCESSING_INSTRUCTION", 64);
        addconstant(js, "NodeFilter", "SHOW_COMMENT", 128);
        addconstant(js, "NodeFilter", "SHOW_DOCUMENT", 256);
        addconstant(js, "NodeFilter", "SHOW_DOCUMENT_FRAGMENT", 1024);

    }
    addglobal(js, "Map", js->natives[NATIVE_NEWMAP]);
    addglobal(js, "URL", js->natives[NATIVE_NEWURL]);
    addnative(js, js->natives[NATIVE_NEWURL], "canParse", NATIVE_URLCANPARSE);
    addnative(js, js->natives[NATIVE_NEWURL], "parse", NATIVE_URLPARSE);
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
    addglobal(js, "Option", js->natives[NATIVE_OPTION]);
    addglobal(js, "alert", js->natives[NATIVE_NOOP]);
    addglobal(js, "print", js->natives[NATIVE_NOOP]);
    addglobal(js, "close", js->natives[NATIVE_NOOP]);
    addglobal(js, "confirm", js->natives[NATIVE_FALSE]);
    addglobal(js, "prompt", js->natives[NATIVE_PROMPT]);
    addglobal(js, "open", js->natives[NATIVE_PROMPT]);
    addglobal(js, "getSelection", js->natives[NATIVE_GETSELECTION]);
    addglobal(js, "@@import", js->natives[NATIVE_IMPORT]);
    addglobal(js, "reportError", js->natives[NATIVE_NOOP]);
    addglobal(js, "XMLHttpRequest", js->natives[NATIVE_XHR]);
    addglobal(js, "AbortController", js->natives[NATIVE_ABORTCONTROLLER]);
    addglobal(js, "MessageChannel", js->natives[NATIVE_MESSAGECHANNEL]);
    addglobal(js, "Headers", js->natives[NATIVE_HEADERS]);
    addglobal(js, "Response", js->natives[NATIVE_RESPONSE]);
    addglobal(js, "Request", js->natives[NATIVE_REQUEST]);
    addnative(js, js->natives[NATIVE_RESPONSE], "json", NATIVE_RESPONSESTATIC);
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
    addmethod(js, "performance", "getEntriesByType", NATIVE_NORECORDS);
    addmethod(js, "performance", "getEntriesByName", NATIVE_NORECORDS);
    addmethod(js, "performance", "getEntries", NATIVE_NORECORDS);
    addmethod(js, "performance", "clearMarks", NATIVE_NOOP);
    addmethod(js, "performance", "clearMeasures", NATIVE_NOOP);
    addconstant(js, "performance", "timeOrigin", unixtime * 1000.0);
    addtiming(js);
    addglobal(js, "crypto", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "crypto", "getRandomValues", NATIVE_RANDOMVALUES);
    addmethod(js, "crypto", "randomUUID", NATIVE_RANDOMUUID);
    addglobal(js, "history", newobject(js, KIND_PLAIN, 0, 0));
    addglobal(js, "speechSynthesis", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "speechSynthesis", "speak", NATIVE_NOOP);
    addmethod(js, "speechSynthesis", "cancel", NATIVE_NOOP);
    addmethod(js, "speechSynthesis", "pause", NATIVE_NOOP);
    addmethod(js, "speechSynthesis", "resume", NATIVE_NOOP);
    addmethod(js, "speechSynthesis", "getVoices", NATIVE_NORECORDS);
    addmethod(js, "speechSynthesis", "addEventListener", NATIVE_XHRLISTEN);
    addmethod(js, "speechSynthesis", "removeEventListener", NATIVE_NOOP);
    addglobal(js, "SpeechSynthesisUtterance", js->natives[NATIVE_UTTERANCE]);
    addglobal(js, "WeakRef", js->natives[NATIVE_WEAKREF]);
    addglobal(js, "DataView", js->natives[NATIVE_DATAVIEW]);
    addglobal(js, "Blob", js->natives[NATIVE_BLOB]);
    addglobal(js, "File", js->natives[NATIVE_FILE]);
    addglobal(js, "FileReader", js->natives[NATIVE_FILEREADER]);
    addnative(js, js->natives[NATIVE_NEWURL], "createObjectURL", NATIVE_CREATEOBJECTURL);
    addnative(js, js->natives[NATIVE_NEWURL], "revokeObjectURL", NATIVE_REVOKEOBJECTURL);

    {

        struct js_value file = value(JS_OBJECT, js->natives[NATIVE_FILE]);
        struct js_value prototype = getproperty(js, &file, internstring(js, "prototype"));

        if (prototype.type == JS_OBJECT)
            js->objects[prototype.number].parent = blobprototype(js);

    }
    addglobal(js, "FinalizationRegistry", js->natives[NATIVE_FINALIZATION]);
    addmethod(js, "history", "pushState", NATIVE_HISTORYPUSH);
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
    addmethod(js, "Intl", "ListFormat", NATIVE_LISTFORMAT);
    addmethod(js, "Intl", "Segmenter", NATIVE_SEGMENTER);
    addmethod(js, "Intl", "DisplayNames", NATIVE_DISPLAYNAMES);
    addmethod(js, "Intl", "getCanonicalLocales", NATIVE_CANONICALLOCALES);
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
    addglobal(js, "ResizeObserver", js->natives[NATIVE_RESIZEOBSERVER]);
    addglobal(js, "IntersectionObserver", js->natives[NATIVE_INTERSECTIONOBSERVER]);
    addmethod(js, "Promise", "resolve", NATIVE_PROMISERESOLVE);
    addmethod(js, "Promise", "reject", NATIVE_PROMISEREJECT);
    addmethod(js, "Promise", "withResolvers", NATIVE_WITHRESOLVERS);
    addmethod(js, "Promise", "all", NATIVE_PROMISEALL);
    addmethod(js, "Promise", "allSettled", NATIVE_PROMISEALLSETTLED);
    addmethod(js, "Promise", "race", NATIVE_PROMISERACE);
    addmethod(js, "Promise", "any", NATIVE_PROMISEANY);

    {

        struct js_value zero = value(JS_NUMBER, 0);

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

    for (i = 0; i < EVENTNAMES; i++)
        addglobal(js, eventnames[i], js->natives[NATIVE_EVENT]);
    addglobal(js, "getComputedStyle", js->natives[NATIVE_COMPUTEDSTYLE]);

    css = newobject(js, KIND_PLAIN, 0, 0);

    if (css)
    {

        addnative(js, css, "supports", NATIVE_CSSSUPPORTS);
        addnative(js, css, "escape", NATIVE_CSSESCAPE);
        addglobal(js, "CSS", css);

    }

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

    addglobal(js, "Document", js->natives[NATIVE_DOCUMENTTYPE]);
    addglobal(js, "HTMLDocument", js->natives[NATIVE_DOCUMENTTYPE]);

    for (i = 0; i < NODETYPES; i++)
    {

        struct js_value type = value(JS_NUMBER, parseinteger(nodetypes[i][1]));

        putproperty(js, js->natives[NATIVE_ELEMENT], internstring(js, nodetypes[i][0]), &type);

    }

    addglobal(js, "Set", js->natives[NATIVE_NEWSET]);
    addglobal(js, "WeakMap", js->natives[NATIVE_NEWWEAKMAP]);
    addglobal(js, "WeakSet", js->natives[NATIVE_NEWWEAKSET]);
    addglobal(js, "navigator", newobject(js, KIND_PLAIN, 0, 0));
    addglobal(js, "location", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "location", "assign", NATIVE_NAVIGATE);
    addmethod(js, "location", "replace", NATIVE_NAVIGATE);
    addmethod(js, "location", "reload", NATIVE_RELOAD);
    addmethod(js, "location", "toString", NATIVE_URLHREF);
    addglobal(js, "Function", js->natives[NATIVE_FUNCTION]);
    addglobal(js, "eval", js->natives[NATIVE_EVAL]);
    addglobal(js, "@@awaitlist", js->natives[NATIVE_ASYNCDRAIN]);
    addglobal(js, "NodeList", js->natives[NATIVE_ARRAY]);
    addglobal(js, "HTMLCollection", js->natives[NATIVE_ARRAY]);
    addglobal(js, "JSON", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "String", "fromCharCode", NATIVE_FROMCHARCODE);
    addmethod(js, "Array", "isArray", NATIVE_ISARRAY);
    addmethod(js, "Array", "from", NATIVE_ARRAYFROM);
    addmethod(js, "Object", "keys", NATIVE_KEYS);
    addmethod(js, "Object", "values", NATIVE_VALUES);
    addmethod(js, "Object", "entries", NATIVE_ENTRIES);
    addmethod(js, "Object", "getOwnPropertyNames", NATIVE_OWNNAMES);
    addmethod(js, "Object", "getOwnPropertySymbols", NATIVE_OWNSYMBOLS);
    addmethod(js, "Object", "isFrozen", NATIVE_ISFROZEN);
    addmethod(js, "Object", "isSealed", NATIVE_ISSEALED);
    addmethod(js, "Object", "seal", NATIVE_SEAL);
    addmethod(js, "Object", "preventExtensions", NATIVE_PREVENTEXTENSIONS);
    addmethod(js, "Object", "getPrototypeOf", NATIVE_GETPROTOTYPE);
    addmethod(js, "Object", "setPrototypeOf", NATIVE_SETPROTOTYPE);
    addmethod(js, "Number", "parseInt", NATIVE_PARSEINT);
    addmethod(js, "Number", "parseFloat", NATIVE_PARSEINT);
    addmethod(js, "Object", "assign", NATIVE_ASSIGN);
    addmethod(js, "Object", "create", NATIVE_CREATE);
    addmethod(js, "Object", "freeze", NATIVE_FREEZE);
    addmethod(js, "Object", "defineProperty", NATIVE_DEFINEPROPERTY);
    addmethod(js, "Object", "getOwnPropertyDescriptor", NATIVE_GETOWNDESCRIPTOR);
    addmethod(js, "Object", "hasOwn", NATIVE_HASOWN);
    addmethod(js, "Object", "fromEntries", NATIVE_FROMENTRIES);
    addmethod(js, "Object", "groupBy", NATIVE_GROUPBY);
    addmethod(js, "Map", "groupBy", NATIVE_MAPGROUPBY);
    addmethod(js, "Object", "isExtensible", NATIVE_ISEXTENSIBLE);
    addglobal(js, "Proxy", js->natives[NATIVE_PROXY]);
    addglobal(js, "Reflect", newobject(js, KIND_PLAIN, 0, 0));
    addmethod(js, "Reflect", "get", NATIVE_REFLECTGET);
    addmethod(js, "Reflect", "set", NATIVE_REFLECTSET);
    addmethod(js, "Reflect", "has", NATIVE_REFLECTHAS);
    addmethod(js, "Reflect", "deleteProperty", NATIVE_REFLECTDELETE);
    addmethod(js, "Reflect", "ownKeys", NATIVE_REFLECTOWNKEYS);
    addmethod(js, "Reflect", "apply", NATIVE_REFLECTAPPLY);
    addmethod(js, "Reflect", "construct", NATIVE_REFLECTCONSTRUCT);
    addmethod(js, "Reflect", "getPrototypeOf", NATIVE_GETPROTOTYPE);
    addmethod(js, "Reflect", "setPrototypeOf", NATIVE_SETPROTOTYPE);
    addmethod(js, "Reflect", "defineProperty", NATIVE_DEFINEPROPERTY);
    addmethod(js, "Reflect", "getOwnPropertyDescriptor", NATIVE_GETOWNDESCRIPTOR);
    addmethod(js, "Reflect", "isExtensible", NATIVE_ISEXTENSIBLE);
    addmethod(js, "Reflect", "preventExtensions", NATIVE_REFLECTTRUE);
    addmethod(js, "Object", "is", NATIVE_OBJECTIS);
    addmethod(js, "String", "raw", NATIVE_STRINGRAW);
    addmethod(js, "Proxy", "revocable", NATIVE_REVOCABLE);
    addmethod(js, "Error", "captureStackTrace", NATIVE_CAPTURESTACK);
    addglobal(js, "BigInt", js->natives[NATIVE_BIGINT]);
    addmethod(js, "BigInt", "asUintN", NATIVE_BIGINTN);
    addmethod(js, "BigInt", "asIntN", NATIVE_BIGINTSIGNED);
    addglobal(js, "XPathEvaluator", js->natives[NATIVE_XPATHEVALUATOR]);
    addnative(js, js->documentobject, "evaluate", NATIVE_XPATHEVALUATE);
    addglobal(js, "ArrayBuffer", js->natives[NATIVE_ARRAYBUFFER]);
    addmethod(js, "ArrayBuffer", "isView", NATIVE_ISVIEW);

    {

        struct js_value prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
        struct js_value constructor = value(JS_OBJECT, js->natives[NATIVE_ARRAYBUFFER]);

        js->arraybuffer = prototype.number;

        putproperty(js, js->natives[NATIVE_ARRAYBUFFER], internstring(js, "prototype"), &prototype);
        putproperty(js, prototype.number, internstring(js, "constructor"), &constructor);

        for (i = 0; i < JS_TYPEDS; i++)
        {

            struct js_value size = value(JS_NUMBER, typedsizes[i]);

            prototype = value(JS_OBJECT, newobject(js, KIND_PLAIN, 0, 0));
            constructor = value(JS_OBJECT, js->natives[NATIVE_TYPED + i]);
            js->typed[i] = prototype.number;

            addglobal(js, typednames[i], js->natives[NATIVE_TYPED + i]);
            putproperty(js, constructor.number, internstring(js, "prototype"), &prototype);
            putproperty(js, constructor.number, internstring(js, "BYTES_PER_ELEMENT"), &size);
            putproperty(js, prototype.number, internstring(js, "BYTES_PER_ELEMENT"), &size);
            putproperty(js, prototype.number, internstring(js, "constructor"), &constructor);
            addnative(js, prototype.number, "set", NATIVE_TYPEDSET);
            addnative(js, prototype.number, "subarray", NATIVE_SUBARRAY);

        }

    }

    addmethod(js, "Object", "getOwnPropertyDescriptors", NATIVE_OWNDESCRIPTORS);
    addmethod(js, "Array", "of", NATIVE_ARRAYOF);
    addmethod(js, "String", "fromCodePoint", NATIVE_FROMCODEPOINT);
    addmethod(js, "Object", "defineProperties", NATIVE_DEFINEPROPERTIES);
    addmethod(js, "Symbol", "for", NATIVE_SYMBOLFOR);
    addmethod(js, "Symbol", "keyFor", NATIVE_SYMBOLKEYFOR);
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
        addnative(js, prototype.number, "toExponential", NATIVE_TOEXPONENTIAL);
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
        addnative(js, prototype.number, "toString", NATIVE_TOSTRING);
        addnative(js, prototype.number, "call", NATIVE_CALL);
        addnative(js, prototype.number, "apply", NATIVE_APPLY);
        addnative(js, prototype.number, "bind", NATIVE_BIND);
        addnative(js, prototype.number, "constructor", NATIVE_FUNCTION);

        {

            struct js_value asynchronous = objectvalue(newobject(js, KIND_PLAIN, prototype.number, 0));

            if (asynchronous.number)
            {

                putproperty(js, js->natives[NATIVE_ASYNCFUNCTION], internstring(js, "prototype"), &asynchronous);
                addnative(js, asynchronous.number, "constructor", NATIVE_ASYNCFUNCTION);

            }

        }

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

            struct js_value yes = value(JS_BOOLEAN, 1);
            struct js_value cores = value(JS_NUMBER, 4);
            struct js_value memory = value(JS_NUMBER, 8);
            struct js_value zero = value(JS_NUMBER, 0);

            putproperty(js, navigator->value.number, internstring(js, "webdriver"), &no);
            putproperty(js, navigator->value.number, internstring(js, "onLine"), &yes);
            putproperty(js, navigator->value.number, internstring(js, "hardwareConcurrency"), &cores);
            putproperty(js, navigator->value.number, internstring(js, "deviceMemory"), &memory);
            putproperty(js, navigator->value.number, internstring(js, "maxTouchPoints"), &zero);
            addnative(js, navigator->value.number, "sendBeacon", NATIVE_YES);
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

        for (i = 0; i < DOMACCESSORS; i++)
        {

            struct js_value getter = objectvalue(newobject(js, KIND_NATIVE, 0, NATIVE_DOMGETTER));
            struct js_value field = stringvalue(js, domaccessors[i]);

            if (!getter.number)
                break;

            putproperty(js, getter.number, internstring(js, "@@name"), &field);
            putaccessor(js, prototype.number, internstring(js, domaccessors[i]), ACCESSOR_GET, &getter);

        }

        addnative(js, prototype.number, "cloneNode", NATIVE_CLONENODE);
        addnative(js, prototype.number, "remove", NATIVE_REMOVE);
        addnative(js, prototype.number, "appendChild", NATIVE_APPEND);
        addnative(js, prototype.number, "removeChild", NATIVE_REMOVECHILD);
        addnative(js, prototype.number, "insertBefore", NATIVE_INSERTBEFORE);
        addnative(js, prototype.number, "getAttribute", NATIVE_GETATTRIBUTE);
        addnative(js, prototype.number, "setAttribute", NATIVE_SETATTRIBUTE);
        addnative(js, prototype.number, "removeAttribute", NATIVE_REMOVEATTRIBUTE);
        addnative(js, prototype.number, "hasAttribute", NATIVE_HASATTRIBUTE);
        addnative(js, prototype.number, "getAttributeNode", NATIVE_GETATTRIBUTENODE);
        addnative(js, prototype.number, "removeAttributeNode", NATIVE_REMOVEATTRIBUTENODE);
        addnative(js, prototype.number, "setAttributeNode", NATIVE_SETATTRIBUTENODE);
        addnative(js, prototype.number, "addEventListener", NATIVE_ADDEVENTLISTENER);
        addnative(js, prototype.number, "removeEventListener", NATIVE_REMOVEEVENTLISTENER);
        addnative(js, prototype.number, "dispatchEvent", NATIVE_DISPATCHEVENT);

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
        addnative(js, prototype.number, "constructor", NATIVE_OBJECT);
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

    for (i = 0; i < BUILTINS; i++)
    {

        struct js_property *prototype = findproperty(js, js->natives[builtins[i]], internstring(js, "prototype"));
        struct js_value constructor = objectvalue(js->natives[builtins[i]]);

        if (prototype && prototype->value.type == JS_OBJECT && !findproperty(js, prototype->value.number, internstring(js, "constructor")))
            putproperty(js, prototype->value.number, internstring(js, "constructor"), &constructor);

    }

    {

        struct js_property *root = findproperty(js, js->natives[NATIVE_OBJECT], internstring(js, "prototype"));

        for (i = 0; root && root->value.type == JS_OBJECT && i < JS_NATIVES; i++)
        {

            struct js_property *prototype = findproperty(js, js->natives[i], internstring(js, "prototype"));

            if (i == NATIVE_OBJECT || !prototype || prototype->value.type != JS_OBJECT || prototype->value.number == root->value.number)
                continue;

            if (js->objects[prototype->value.number].kind == KIND_PLAIN && !js->objects[prototype->value.number].parent)
                js->objects[prototype->value.number].parent = root->value.number;

        }

    }

    for (i = 0; i < NODEINTERFACES; i++)
    {

        struct js_value constructor = objectvalue(newobject(js, KIND_NATIVE, 0, NATIVE_ELEMENT));
        struct js_value tag = stringvalue(js, nodeinterfaces[i][1]);
        struct js_property *prototype = findproperty(js, js->natives[NATIVE_ELEMENT], internstring(js, "prototype"));
        unsigned int j;

        if (!constructor.number)
            break;

        putproperty(js, constructor.number, internstring(js, "@@tag"), &tag);

        if (prototype)
            putproperty(js, constructor.number, internstring(js, "prototype"), &prototype->value);

        for (j = 0; j < NODETYPES; j++)
        {

            struct js_value type = value(JS_NUMBER, parseinteger(nodetypes[j][1]));

            putproperty(js, constructor.number, internstring(js, nodetypes[j][0]), &type);

        }

        addglobal(js, nodeinterfaces[i][0], constructor.number);

    }

    js->builtinproperties = js->propertycount;

}

void js_setloader(struct js_engine *js, void (*load)(struct js_request *request, struct js_response *response))
{

    js->load = load;

}

void js_setview(struct js_engine *js, unsigned int width, unsigned int height, void (*measure)(unsigned int node, struct js_rect *rect), unsigned int (*computed)(unsigned int node, char *property, char *out, unsigned int size))
{

    unsigned int i;

    js->measure = measure;
    js->computed = computed;
    js->viewwidth = width;
    js->viewheight = height;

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

static unsigned int parsesource(struct js_engine *js, unsigned int text, unsigned int expression)
{

    struct parser parser;
    unsigned int nodes = js->nodecount;
    unsigned int reals = js->realcount;
    unsigned int node;

    parser.js = js;
    parser.source = getstring(js, text);
    parser.count = cstring_length(parser.source);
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

    node = (expression) ? parseexpression(&parser) : parselist(&parser, 0);

    if (parser.failed || parser.token.type != TOKEN_END || !node)
    {

        js->nodecount = nodes;
        js->realcount = reals;

        return 0;

    }

    return node;

}

static unsigned int compilefunction(struct js_engine *js, struct call *call, char *prefix)
{

    unsigned int text = internstring(js, prefix);
    unsigned int node;
    struct js_value made;
    unsigned int i;

    for (i = 0; i + 1 < call->count; i++)
    {

        if (i)
            text = concat(js, text, internstring(js, ","));

        text = concat(js, text, tostring(js, &call->arguments[i]));

    }

    text = concat(js, text, internstring(js, "\n) {\n"));

    if (call->count)
        text = concat(js, text, tostring(js, &call->arguments[call->count - 1]));

    text = concat(js, text, internstring(js, "\n})"));
    node = parsesource(js, text, 1);

    if (!node)
    {

        throwerror(js, NATIVE_SYNTAXERROR, "Invalid function body");

        return 0;

    }

    made = evaluate(js, node, js->global);

    return (made.type == JS_OBJECT) ? (unsigned int)made.number : 0;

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

    if (js->throwing && !js->suspended)
        js->errors++;

    js->throwing = 0;
    js->suspended = 0;

}

static struct js_value newbinding(struct js_engine *js, unsigned int owner, unsigned int name)
{

    return value(JS_OBJECT, newobject(js, KIND_BINDING, owner, name));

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

    js->load(&request, &response);

    if (!response.count || response.status < 200 || response.status > 299)
    {

        throwerror(js, NATIVE_TYPEERROR, "Module could not be loaded");

        return 0;

    }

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

    for (index = js->objects[imports.number].property; index; index = js->properties[index].next)
    {

        if (!findproperty(js, js->importmap, js->properties[index].name))
            putproperty(js, js->importmap, js->properties[index].name, &js->properties[index].value);

    }

}

void js_run(struct js_engine *js, char *source, unsigned int count)
{

    unsigned int start = 0;

    while (start < count && isspace(source[start]))
        start++;

    if (start + 9 <= count && buffer_match(source + start, "<![CDATA[", 9))
    {

        source += start + 9;
        count -= start + 9;

        while (count && isspace(source[count - 1]))
            count--;

        if (count >= 3 && buffer_match(source + count - 3, "]]>", 3))
            count -= 3;

    }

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

    if (!isfunction(js, function))
    {

        struct js_value method = getproperty(js, function, internstring(js, "handleEvent"));

        if (!isfunction(js, &method))
            return 0;

        initcall(&call, &method, function);

    }

    else
    {

        initcall(&call, function, current);

    }

    call.arguments[0] = copyvalue(event);

    call.count = 1;
    js->throwing = 0;
    result = callfunction(js, &call);

    if (js->throwing)
        js->errors++;

    js->throwing = 0;

    if (result.type == JS_BOOLEAN && !result.number)
    {

        struct js_value yes = value(JS_BOOLEAN, 1);

        putproperty(js, event->number, internstring(js, "defaultPrevented"), &yes);

    }

    return 1;

}

static unsigned int dispatch(struct js_engine *js, unsigned int node, struct js_value *event, unsigned int name, unsigned int phase)
{

    unsigned int count = js->listenercount;
    unsigned int handled = 0;
    struct js_value current = (node && node != JS_MEDIA) ? nodevalue(js, node) : value(JS_OBJECT, js->documentobject);
    struct js_value target = getproperty(js, event, internstring(js, "target"));
    struct js_value stage = value(JS_NUMBER, phase);
    struct js_value handler;
    struct js_value stopped;
    unsigned int pass;
    unsigned int i;

    putproperty(js, event->number, internstring(js, "currentTarget"), &current);
    putproperty(js, event->number, internstring(js, "eventPhase"), &stage);

    for (pass = 0; pass < 2; pass++)
    {

        if ((pass == 0 && phase == PHASE_BUBBLE) || (pass == 1 && phase == PHASE_CAPTURE))
            continue;

        for (i = 0; i < count; i++)
        {

            struct js_listener *listener = &js->listeners[i];
            struct js_value function = value(JS_OBJECT, listener->function);

            if (listener->node != node || listener->type != name || !listener->function || ((listener->flags & LISTEN_CAPTURE) != 0) != (pass == 0))
                continue;

            if (listener->signal && isaborted(js, listener->signal))
            {

                listener->function = 0;
                listener->type = 0;

                continue;

            }

            if (listener->flags & LISTEN_ONCE)
            {

                listener->function = 0;
                listener->type = 0;

            }

            if (!callhandler(js, &function, &current, event))
                continue;

            handled++;
            stopped = getproperty(js, event, internstring(js, "@@immediate"));

            if (truthy(js, &stopped))
                return handled;

        }

    }

    if (node == JS_MEDIA || phase == PHASE_CAPTURE)
        return handled;

    handler = findhandler(js, node, name, target.type == JS_OBJECT && (unsigned int)target.number == js->documentobject);

    if (isfunction(js, &handler) && callhandler(js, &handler, &current, event))
        handled++;

    return handled;

}

static unsigned int haltedevent(struct js_engine *js, struct js_value *event)
{

    struct js_value stopped = getproperty(js, event, internstring(js, "cancelBubble"));

    return truthy(js, &stopped);

}

static unsigned int bubble(struct js_engine *js, unsigned int target, unsigned int name, struct js_value *given)
{

    struct js_value event;
    struct js_value targetvalue = (target && target != JS_MEDIA) ? nodevalue(js, target) : value(JS_OBJECT, js->documentobject);
    struct js_value bubbles;
    unsigned int path[BUBBLEDEPTH];
    unsigned int depth = 0;
    unsigned int handled = 0;
    unsigned int connected;
    unsigned int node;
    unsigned int k;

    if (given)
        event = copyvalue(given);
    else
        event = newevent(js, name);

    if (event.type != JS_OBJECT || !event.number)
        return 0;

    putproperty(js, event.number, internstring(js, "target"), &targetvalue);

    if (!target || target == JS_MEDIA)
        return dispatch(js, target, &event, name, PHASE_TARGET);

    bubbles = getproperty(js, &event, internstring(js, "bubbles"));

    for (node = target; node && depth < BUBBLEDEPTH; node = js->document->nodes[node].parent)
        path[depth++] = node;

    connected = path[depth - 1] == js->document->html;

    if (connected)
        handled += dispatch(js, 0, &event, name, PHASE_CAPTURE);

    for (k = depth; k > 1 && !haltedevent(js, &event); k--)
        handled += dispatch(js, path[k - 1], &event, name, PHASE_CAPTURE);

    if (haltedevent(js, &event))
        return handled;

    handled += dispatch(js, target, &event, name, PHASE_TARGET);

    if (!truthy(js, &bubbles))
        return handled;

    for (k = 1; k < depth && !haltedevent(js, &event); k++)
        handled += dispatch(js, path[k], &event, name, PHASE_BUBBLE);

    if (haltedevent(js, &event) || !connected)
        return handled;

    return handled + dispatch(js, 0, &event, name, PHASE_BUBBLE);

}

void js_dispatch(struct js_engine *js, unsigned int node, char *type)
{

    struct js_value event = newevent(js, internstring(js, type));
    struct js_value no = value(JS_BOOLEAN, 0);

    js->steps = 0;

    if (event.number)
        putproperty(js, event.number, internstring(js, "bubbles"), &no);

    bubble(js, node, internstring(js, type), (event.number) ? &event : 0);
    runjobs(js);

}

void js_setscroll(struct js_engine *js, int y, unsigned int notify)
{

    struct js_value position = value(JS_NUMBER, y);

    if (y == js->scrolly)
        return;

    js->scrolly = y;

    putproperty(js, js->global, internstring(js, "scrollY"), &position);
    putproperty(js, js->global, internstring(js, "pageYOffset"), &position);

    if (notify)
        js_dispatch(js, 0, "scroll");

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

void js_navigation(struct js_engine *js, struct js_request *request)
{

    struct js_property *location = findproperty(js, js->global, internstring(js, "location"));
    struct js_value href;

    request->url = 0;
    request->method = "GET";
    request->body = "";
    request->count = 0;
    request->type = "";

    if (!location)
        return;

    if (location->value.type == JS_STRING)
    {

        request->url = getstring(js, location->value.number);

        return;

    }

    if (location->value.type != JS_OBJECT)
        return;

    href = getproperty(js, &location->value, internstring(js, "href"));

    if (!(href.type == JS_STRING && (href.number != js->locationhref || js->reload || (js->posturl && (unsigned int)href.number == js->posturl))))
        return;

    request->url = getstring(js, href.number);

    if (js->posturl && (unsigned int)href.number == js->posturl)
    {

        request->method = "POST";
        request->body = getstring(js, js->postbody);
        request->count = cstring_length(request->body);
        request->type = "application/x-www-form-urlencoded";

    }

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

    putproperty(js, navigator->value.number, internstring(js, "userAgent"), &text);
    putproperty(js, navigator->value.number, internstring(js, "cookieEnabled"), &enabled);

}

char *js_getcookie(struct js_engine *js)
{

    return (js->cookielines) ? getstring(js, js->cookielines) : 0;

}
