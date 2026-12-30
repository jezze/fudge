#define RENDER_PCIID                    0x80001000
#define RENDER_DEVICE                   0x9A00
#define RENDER_DEVICEMASK               0xFF00
#define RENDER_ENGINES                  2
#define RENDER_TIMEOUT                  100000
#define RENDER_RESETS                   2
#define RENDER_BLOCKPAGES               32
#define RENDER_BLOCKSIZE                (RENDER_BLOCKPAGES * I915_PAGESIZE)
#define RENDER_TABLES                   (RENDER_ENGINES * RENDER_BLOCKSIZE)
#define RENDER_TABLES_MIDDLE            (RENDER_TABLES + 0x1000)
#define RENDER_TABLES_LOW               (RENDER_TABLES + 0x2000)
#define RENDER_TABLES_LOWCOUNT          20
#define RENDER_TABLES_ENTRIES           512
#define RENDER_TABLES_HEAP              (RENDER_TABLES_LOW + RENDER_TABLES_LOWCOUNT * I915_PAGESIZE)
#define RENDER_HEAP                     (RENDER_TABLES_HEAP + 0x1000)
#define RENDER_HEAPPAGES                4
#define RENDER_DEPTH                    (RENDER_HEAP + RENDER_HEAPPAGES * I915_PAGESIZE)
#define RENDER_DEPTHPAGES               144
#define RENDER_DEPTHSIZE                (RENDER_DEPTHPAGES * I915_PAGESIZE)
#define RENDER_SIZE                     (RENDER_DEPTH + RENDER_DEPTHSIZE)
#define RENDER_HEAPADDRESS              0x44000000
#define RENDER_HEAPENTRY                32
#define RENDER_DEPTHENTRY               16
#define RENDER_DEPTHADDRESS             (RENDER_HEAPADDRESS + RENDER_DEPTHENTRY * I915_PAGESIZE)
#define RENDER_HEAP_BATCH               0x0000
#define RENDER_HEAP_SHADER8             0x1000
#define RENDER_HEAP_SHADER16            0x1080
#define RENDER_HEAP_BLEND               0x2000
#define RENDER_HEAP_COLORCALC           0x2080
#define RENDER_HEAP_VIEWPORT            0x20C0
#define RENDER_HEAP_SURFACE             0x2100
#define RENDER_HEAP_BINDINGS            0x2200
#define RENDER_HEAP_BINDINGSFIELD       (RENDER_HEAP_BINDINGS >> 3)
#define RENDER_HEAP_SCRATCH             0x2300
#define RENDER_HEAP_VERTICES            0x3000
#define RENDER_SCREEN                   0x40000000
#define RENDER_SCREEN_ENTRY             1
#define RENDER_TABLE_FLAGS              0x03
#define RENDER_PAGE_FLAGS               0x1B
#define RENDER_STATUS                   0x0000
#define RENDER_RING                     0x1000
#define RENDER_DIRECTORY                0x2000
#define RENDER_RESULT                   0x3000
#define RENDER_CONTEXT                  0x4000
#define RENDER_CONTEXTSTATE             0x5000
#define RENDER_SCRATCH                  0x3010
#define RENDER_VALUE                    0xF00D0001
#define RENDER_VALUE_FILL               0xF11D0001
#define RENDER_VALUE_CUBE               0x3D3D0001
#define RENDER_COLOR                    0x00102040
#define RENDER_COLORMASK                0x00FFFFFF
#define RENDER_COLORMARGIN              2
#define RENDER_STRIDEMASK               0x0FFF
#define RENDER_NUMBERCOMMANDS           8
#define RENDER_FILLCOMMANDS             18
#define RENDER_SETTINGS                 12
#define RENDER_FIXES                    6
#define RENDER_CUBECOMMANDS             (18 + RENDER_SETTINGS * 2)
#define RENDER_CORNERS                  8
#define RENDER_FACES                    6
#define RENDER_FACESVISIBLE             3
#define RENDER_FACECORNERS              4
#define RENDER_FACEVERTICES             6
#define RENDER_VERTICES                 (RENDER_FACES * RENDER_FACEVERTICES)
#define RENDER_VERTEXWORDS              8
#define RENDER_BLENDTARGETS             8
#define RENDER_VIEWPORTS                4
#define RENDER_FLOAT_ONE                0x3F800000
#define RENDER_FLOAT_FRACTION           (10 << 23)
#define RENDER_AREASIZE                 384
#define RENDER_AREAMARGIN               32
#define RENDER_AREAALIGN                16
#define RENDER_AREAFIELD                (((RENDER_AREASIZE - 1) << 17) | ((RENDER_AREASIZE - 1) << 1))
#define RENDER_GDRST                    0x941C
#define RENDER_GDRST_RENDER             (1 << 1)
#define RENDER_GDRST_BLITTER            (1 << 2)
#define RENDER_MOCS                     0x4000
#define RENDER_MOCS_COUNT               64
#define RENDER_MOCS_UNCACHED            3
#define RENDER_MOCS_UNCACHEDVALUE       0x05
#define RENDER_MOCS_FIELD               (RENDER_MOCS_UNCACHED << 1)
#define RENDER_L3MOCS                   0xB020
#define RENDER_L3MOCS_COUNT             32
#define RENDER_L3MOCS_UNCACHEDPAIR      0x00100010
#define RENDER_L3ALLOC                  0xB134
#define RENDER_L3ALLOC_VALUE            0xB0000040
#define RENDER_GTMODE                   0x7008
#define RENDER_CHICKEN_SLICE1           0x7010
#define RENDER_CHICKEN_DEPTH            0x7018
#define RENDER_CHICKEN_SLICE3           0x7304
#define RENDER_CHICKEN_CACHE            0x20D8
#define RENDER_CHICKEN_SLICE4           0x7300
#define RENDER_CHICKEN_ROW2             0xE4F4
#define RENDER_CHICKEN_ROW4             0xE48C
#define RENDER_CHICKEN_RATIO            0x9550
#define RENDER_CHICKEN_RATIOOFF         (1 << 9)
#define RENDER_CLOCKGATE                0x9424
#define RENDER_CLOCKGATE_RENDER         (1 << 1)
#define RENDER_DEBUGMODE                0x20EC
#define RENDER_SAMPLERMODE              0xE18C
#define RENDER_PREEMPTMODE              0x20E0
#define RENDER_POWERMESSAGES            0x2050
#define RENDER_THREADMODE               0x20A0
#define RENDER_THREADMODE_NOGATE        (1 << 19)
#define RENDER_FFMODE2                  0x6604
#define RENDER_FFMODE2_TIMERS           0xE004E000
#define RENDER_SLICEDONE                0x7100
#define RENDER_SLICEDONE2               0x7104
#define RENDER_SLICEDONE3               0x7108
#define RENDER_ROWDONE                  0xE164
#define RENDER_COUNT_VERTICES           0x2310
#define RENDER_COUNT_CLIPPER            0x2338
#define RENDER_COUNT_CLIPPED            0x2340
#define RENDER_COUNT_PIXELS             0x2348
#define RENDER_PAGETYPE                 0x4800
#define RENDER_PAGETYPE_UNCACHED        3
#define RENDER_FAULTLOW                 0xCEB8
#define RENDER_FAULTHIGH                0xCEBC
#define RENDER_FAULT                    0xCEC4
#define RENDER_WAKE                     (1 << 0)
#define RENDER_WAKE_RENDER              0xA278
#define RENDER_WAKE_RENDERACK           0x0D84
#define RENDER_WAKE_BLITTER             0xA188
#define RENDER_WAKE_BLITTERACK          0x130044
#define RENDER_MASKED(x)                (((x) << 16) | (x))
#define RENDER_ENGINE_TAIL              0x030
#define RENDER_ENGINE_HEAD              0x034
#define RENDER_ENGINE_START             0x038
#define RENDER_ENGINE_CONTROL           0x03C
#define RENDER_ENGINE_CONTROLVALID      (1 << 0)
#define RENDER_ENGINE_HEADER            0x068
#define RENDER_ENGINE_DONE              0x06C
#define RENDER_ENGINE_ACTIVE            0x074
#define RENDER_ENGINE_STATUSPAGE        0x080
#define RENDER_ENGINE_IRQMASK           0x098
#define RENDER_ENGINE_MIMODE            0x09C
#define RENDER_ENGINE_MIMODESTOP        (1 << 8)
#define RENDER_ENGINE_MIMODEIDLE        (1 << 9)
#define RENDER_ENGINE_ERROR             0x0B0
#define RENDER_ENGINE_CACHE             0x0C4
#define RENDER_ENGINE_CACHEMASK         0x3FFF0000
#define RENDER_ENGINE_POWER             0x0C8
#define RENDER_ENGINE_POWERONESLICE     0x80041000
#define RENDER_ENGINE_RESET             0x0D0
#define RENDER_ENGINE_RESETREQUEST      (1 << 0)
#define RENDER_ENGINE_RESETREADY        (1 << 1)
#define RENDER_ENGINE_BLITCACHE         0x204
#define RENDER_ENGINE_EXECSTATUS        0x234
#define RENDER_ENGINE_CONTEXTCONTROL    0x244
#define RENDER_ENGINE_DIRECTORYLOW      0x270
#define RENDER_ENGINE_DIRECTORYHIGH     0x274
#define RENDER_ENGINE_MODE              0x29C
#define RENDER_ENGINE_MODENOLEGACY      (1 << 3)
#define RENDER_ENGINE_QUEUE             0x510
#define RENDER_ENGINE_QUEUECONTROL      0x550
#define RENDER_ENGINE_QUEUELOAD         (1 << 0)
#define RENDER_ENGINE_GENERAL0          0x600
#define RENDER_CONTEXT_NORESTORE        (1 << 0)
#define RENDER_CONTEXT_NOSYNCSWITCH     (1 << 3)
#define RENDER_DESCRIPTOR_VALID         (1 << 0)
#define RENDER_DESCRIPTOR_LEGACY64      (3 << 3)
#define RENDER_DESCRIPTOR_PRIVILEGE     (1 << 8)
#define RENDER_DESCRIPTOR_ID            (1 << 5)
#define RENDER_DESCRIPTOR_CLASS         29
#define RENDER_CMD_END                  0x05000001
#define RENDER_CMD_STORE                0x10400002
#define RENDER_CMD_LOADREGISTERS        0x11000000
#define RENDER_CMD_FLUSH                0x13004002
#define RENDER_CMD_FLUSHTABLES          (1 << 18)
#define RENDER_CMD_FLUSHGLOBAL          (1 << 2)
#define RENDER_CMD_FILL                 0x54300005
#define RENDER_CMD_FILL32BIT            (3 << 24)
#define RENDER_CMD_FILLCOPY             (0xF0 << 16)
#define RENDER_CMD_LOADPOSTED           (1 << 12)
#define RENDER_CMD_LOADENGINE           (1 << 19)
#define RENDER_CMD_BATCH                0x18800101
#define RENDER_CMD_BATCHEND             0x05000000
#define RENDER_CMD_PIPE                 0x7A000204
#define RENDER_CMD_PIPEPLAIN            0x7A000004
#define RENDER_CMD_PIPEWRITE            0x00004000
#define RENDER_CMD_PIPEINVALIDATE       0x20144C1C
#define RENDER_CMD_PIPEWAIT             0x00100002
#define RENDER_CMD_PIPEFLUSH            0x111070A1
#define RENDER_CMD_PIPEGLOBAL           (1 << 24)
#define RENDER_CMD_SELECT3D             0x69041310
#define RENDER_CMD_BASEADDRESS          0x61010014
#define RENDER_3D_CLEARPARAMS           0x78040001
#define RENDER_3D_DEPTHBUFFER           0x78050006
#define RENDER_3D_STENCILBUFFER         0x78060006
#define RENDER_3D_DEPTHHIERARCHY        0x78070003
#define RENDER_3D_VERTEXBUFFERS         0x78080003
#define RENDER_3D_VERTEXELEMENTS        0x78090005
#define RENDER_3D_MULTISAMPLE           0x780D0000
#define RENDER_3D_COLORCALC             0x780E0000
#define RENDER_3D_VERTEXSHADER          0x78100007
#define RENDER_3D_GEOMETRYSHADER        0x78110008
#define RENDER_3D_CLIP                  0x78120002
#define RENDER_3D_SETUP                 0x78130002
#define RENDER_3D_WINDOW                0x78140000
#define RENDER_3D_SAMPLEMASK            0x78180000
#define RENDER_3D_HULLSHADER            0x781B0007
#define RENDER_3D_TESSELLATE            0x781C0003
#define RENDER_3D_DOMAINSHADER          0x781D0009
#define RENDER_3D_STREAMOUT             0x781E0003
#define RENDER_3D_SETUPOUTPUT           0x781F0004
#define RENDER_3D_PIXELSHADER           0x7820000A
#define RENDER_3D_VIEWPORT              0x78230000
#define RENDER_3D_BLEND                 0x78240000
#define RENDER_3D_BINDINGSVERTEX        0x78260000
#define RENDER_3D_BINDINGSHULL          0x78270000
#define RENDER_3D_BINDINGSDOMAIN        0x78280000
#define RENDER_3D_BINDINGSGEOMETRY      0x78290000
#define RENDER_3D_BINDINGSPIXEL         0x782A0000
#define RENDER_3D_INSTANCING            0x78490001
#define RENDER_3D_SYSTEMVALUES          0x784A0000
#define RENDER_3D_TOPOLOGY              0x784B0000
#define RENDER_3D_CHROMAKEY             0x784C0000
#define RENDER_3D_PIXELBLEND            0x784D0000
#define RENDER_3D_DEPTHSTENCIL          0x784E0002
#define RENDER_3D_PIXELEXTRA            0x784F0000
#define RENDER_3D_RASTER                0x78500003
#define RENDER_3D_DEPTHOPERATION        0x78520003
#define RENDER_3D_SYSTEMVALUES2         0x78560001
#define RENDER_3D_URBVERTEX             0x78580001
#define RENDER_3D_URBHULL               0x78590001
#define RENDER_3D_URBDOMAIN             0x785A0001
#define RENDER_3D_URBGEOMETRY           0x785B0001
#define RENDER_3D_REPLICATION           0x786C0004
#define RENDER_3D_CONSTANTS             0x786D1F00
#define RENDER_3D_DEPTHBOUNDS           0x78710002
#define RENDER_3D_VERTEXSTATISTICS      0x680B0000
#define RENDER_3D_RECTANGLE             0x79000002
#define RENDER_3D_LINES                 0x790A0001
#define RENDER_3D_PUSHVERTEX            0x79120000
#define RENDER_3D_PUSHHULL              0x79130000
#define RENDER_3D_PUSHDOMAIN            0x79140000
#define RENDER_3D_PUSHGEOMETRY          0x79150000
#define RENDER_3D_PUSHPIXEL             0x79160000
#define RENDER_3D_BINDINGPOOL           0x79190002
#define RENDER_3D_SAMPLEPATTERN         0x791C0007
#define RENDER_3D_MODE                  0x791E0000
#define RENDER_3D_SLICEHASH             0x791F000C
#define RENDER_3D_DRAW                  0x7B000005
#define RENDER_3D_TRIANGLES             4
#define RENDER_3D_SIZEALL               0xFFFFF001
#define RENDER_3D_BASE                  (RENDER_HEAPADDRESS | (RENDER_MOCS_FIELD << 4) | 1)
#define RENDER_3D_BASEZERO              ((RENDER_MOCS_FIELD << 4) | 1)
#define RENDER_LAYOUT_LOAD              0x8000
#define RENDER_LAYOUT_LOADPOSTED        0x9000
#define RENDER_LAYOUT_SKIP              0xC000
#define RENDER_LAYOUT_TYPE              0xF000
#define RENDER_LAYOUT_COUNT             0x00FF
#define RENDER_LAYOUT_BLITTER           26
#define RENDER_LAYOUT_RENDER            86
