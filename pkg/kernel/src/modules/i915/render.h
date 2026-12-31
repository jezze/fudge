#define RENDER_TIMEOUT                  100000
#define RENDER_BUSYTIMEOUT              2000
#define RENDER_BUSYFRAMES               500
#define RENDER_STOPTIMEOUT              1000
#define RENDER_RESETS                   2
#define RENDER_STATUS                   0x00000
#define RENDER_RING                     0x01000
#define RENDER_DIRECTORY                0x02000
#define RENDER_RESULT                   0x03000
#define RENDER_SCRATCH                  0x03010
#define RENDER_CONTEXT                  0x04000
#define RENDER_CONTEXTSTATE             0x05000
#define RENDER_UPPER                    0x20000
#define RENDER_UPPERENTRY               1
#define RENDER_MIDDLE                   0x21000
#define RENDER_HEAP                     0x22000
#define RENDER_HEAPSIZE                 0x4000
#define RENDER_TABLES                   0x26000
#define RENDER_TABLECOUNT               64
#define RENDER_TABLEENTRIES             512
#define RENDER_RESOURCETABLES           32
#define RENDER_SIZE                     (RENDER_TABLES + RENDER_TABLECOUNT * I915_PAGESIZE)
#define RENDER_BUFFERS                  3
#define RENDER_COMMANDS                 0
#define RENDER_COMMANDSADDRESS          0x40000000
#define RENDER_TILEWIDTH                128
#define RENDER_TILEHEIGHT               32
#define RENDER_TABLE_FLAGS              0x03
#define RENDER_PAGE_FLAGS               0x1B
#define RENDER_SETTINGS                 12
#define RENDER_FIXES                    6
#define RENDER_RINGCOMMANDS             (18 + RENDER_SETTINGS * 2)
#define RENDER_LAYOUT_ENTRIES           86
#define RENDER_ENGINE                   0x02000
#define RENDER_GDRST                    0x941C
#define RENDER_GDRST_RENDER             (1 << 1)
#define RENDER_MOCS                     0x4000
#define RENDER_MOCS_COUNT               64
#define RENDER_MOCS_UNCACHED            3
#define RENDER_MOCS_UNCACHEDVALUE       0x05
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
#define RENDER_CLOCK                    0xA008
#define RENDER_CLOCK_SHIFT              23
#define RENDER_CLOCKCONTROL             0xA024
#define RENDER_CLOCKCONTROL_ENABLE      0x0592
#define RENDER_CLOCKLIMITS              0x145998
#define RENDER_CLOCKLIMITS_MAX          0xFF
#define RENDER_CLOCKLIMITS_SCALE        3
#define RENDER_WAKE                     (1 << 0)
#define RENDER_WAKE_RENDER              0xA278
#define RENDER_WAKE_RENDERACK           0x0D84
#define RENDER_WAKE_GT                  0xA188
#define RENDER_WAKE_GTACK               0x130044
#define RENDER_MASKED(x)                (((x) << 16) | (x))
#define RENDER_ENGINE_TAIL              (RENDER_ENGINE + 0x030)
#define RENDER_ENGINE_HEAD              (RENDER_ENGINE + 0x034)
#define RENDER_ENGINE_START             (RENDER_ENGINE + 0x038)
#define RENDER_ENGINE_CONTROL           (RENDER_ENGINE + 0x03C)
#define RENDER_ENGINE_CONTROLVALID      (1 << 0)
#define RENDER_ENGINE_HEADER            (RENDER_ENGINE + 0x068)
#define RENDER_ENGINE_DONE              (RENDER_ENGINE + 0x06C)
#define RENDER_ENGINE_ACTIVE            (RENDER_ENGINE + 0x074)
#define RENDER_ENGINE_STATUSPAGE        (RENDER_ENGINE + 0x080)
#define RENDER_ENGINE_IRQMASK           (RENDER_ENGINE + 0x098)
#define RENDER_ENGINE_MIMODE            (RENDER_ENGINE + 0x09C)
#define RENDER_ENGINE_MIMODESTOP        (1 << 8)
#define RENDER_ENGINE_MIMODEIDLE        (1 << 9)
#define RENDER_ENGINE_ERROR             (RENDER_ENGINE + 0x0B0)
#define RENDER_ENGINE_CACHE             (RENDER_ENGINE + 0x0C4)
#define RENDER_ENGINE_CACHEMASK         0x3FFF0000
#define RENDER_ENGINE_POWER             (RENDER_ENGINE + 0x0C8)
#define RENDER_ENGINE_POWERONESLICE     0x80041000
#define RENDER_ENGINE_RESET             (RENDER_ENGINE + 0x0D0)
#define RENDER_ENGINE_RESETREQUEST      (1 << 0)
#define RENDER_ENGINE_RESETREADY        (1 << 1)
#define RENDER_ENGINE_EXECSTATUS        (RENDER_ENGINE + 0x234)
#define RENDER_ENGINE_CONTEXTCONTROL    (RENDER_ENGINE + 0x244)
#define RENDER_ENGINE_DIRECTORYLOW      (RENDER_ENGINE + 0x270)
#define RENDER_ENGINE_MODE              (RENDER_ENGINE + 0x29C)
#define RENDER_ENGINE_MODENOLEGACY      (1 << 3)
#define RENDER_ENGINE_QUEUE             (RENDER_ENGINE + 0x510)
#define RENDER_ENGINE_QUEUECONTROL      (RENDER_ENGINE + 0x550)
#define RENDER_ENGINE_QUEUELOAD         (1 << 0)
#define RENDER_CONTEXT_NORESTORE        (1 << 0)
#define RENDER_CONTEXT_NOSYNCSWITCH     (1 << 3)
#define RENDER_DESCRIPTOR_VALID         (1 << 0)
#define RENDER_DESCRIPTOR_LEGACY64      (3 << 3)
#define RENDER_DESCRIPTOR_PRIVILEGE     (1 << 8)
#define RENDER_DESCRIPTOR_ID            (1 << 5)
#define RENDER_CMD_END                  0x05000001
#define RENDER_CMD_LOADREGISTERS        0x11000000
#define RENDER_CMD_LOADPOSTED           (1 << 12)
#define RENDER_CMD_LOADENGINE           (1 << 19)
#define RENDER_CMD_BATCH                0x18800101
#define RENDER_CMD_PIPE                 0x7A000204
#define RENDER_CMD_PIPEINVALIDATE       0x20144C1C
#define RENDER_CMD_PIPEFLUSH            0x111070A1
#define RENDER_CMD_PIPEGLOBAL           (1 << 24)
#define RENDER_LAYOUT_LOAD              0x8000
#define RENDER_LAYOUT_LOADPOSTED        0x9000
#define RENDER_LAYOUT_SKIP              0xC000
#define RENDER_LAYOUT_TYPE              0xF000
#define RENDER_LAYOUT_COUNT             0x00FF
#define RENDER_LAYOUT_RENDER            86
#define RENDER_CMD_DRAW                 0x7B000005

unsigned int render_createresource(struct message_videoresource *videoresource);
unsigned int render_submit(unsigned int count, void *data);
void render_disable(void);
void render_init(unsigned int id, unsigned long address, unsigned int skip);
