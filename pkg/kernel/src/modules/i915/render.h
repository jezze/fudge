#define RENDER_PCIID                    0x80001000
#define RENDER_DEVICE                   0x9A00
#define RENDER_DEVICEMASK               0xFF00
#define RENDER_ENGINES                  2
#define RENDER_TIMEOUT                  100000
#define RENDER_RESETS                   2
#define RENDER_BLOCKPAGES               32
#define RENDER_BLOCKSIZE                (RENDER_BLOCKPAGES * I915_PAGESIZE)
#define RENDER_SIZE                     (RENDER_ENGINES * RENDER_BLOCKSIZE)
#define RENDER_STATUS                   0x0000
#define RENDER_RING                     0x1000
#define RENDER_DIRECTORY                0x2000
#define RENDER_RESULT                   0x3000
#define RENDER_CONTEXT                  0x4000
#define RENDER_CONTEXTSTATE             0x5000
#define RENDER_VALUE                    0xF00D0001
#define RENDER_GDRST                    0x941C
#define RENDER_GDRST_RENDER             (1 << 1)
#define RENDER_GDRST_BLITTER            (1 << 2)
#define RENDER_MOCS                     0x4000
#define RENDER_MOCS_UNCACHED            3
#define RENDER_MOCS_UNCACHEDVALUE       0x05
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
#define RENDER_ENGINE_ACTIVE            0x074
#define RENDER_ENGINE_STATUSPAGE        0x080
#define RENDER_ENGINE_IRQMASK           0x098
#define RENDER_ENGINE_MIMODE            0x09C
#define RENDER_ENGINE_MIMODESTOP        (1 << 8)
#define RENDER_ENGINE_MIMODEIDLE        (1 << 9)
#define RENDER_ENGINE_ERROR             0x0B0
#define RENDER_ENGINE_CACHE             0x0C4
#define RENDER_ENGINE_CACHEMASK         0x3FFF0000
#define RENDER_ENGINE_RESET             0x0D0
#define RENDER_ENGINE_RESETREQUEST      (1 << 0)
#define RENDER_ENGINE_RESETREADY        (1 << 1)
#define RENDER_ENGINE_EXECSTATUS        0x234
#define RENDER_ENGINE_CONTEXTCONTROL    0x244
#define RENDER_ENGINE_DIRECTORYLOW      0x270
#define RENDER_ENGINE_DIRECTORYHIGH     0x274
#define RENDER_ENGINE_MODE              0x29C
#define RENDER_ENGINE_MODENOLEGACY      (1 << 3)
#define RENDER_ENGINE_TIMESTAMP         0x358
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
#define RENDER_CMD_LOADPOSTED           (1 << 12)
#define RENDER_CMD_LOADENGINE           (1 << 19)
#define RENDER_LAYOUT_LOAD              0x8000
#define RENDER_LAYOUT_LOADPOSTED        0x9000
#define RENDER_LAYOUT_SKIP              0xC000
#define RENDER_LAYOUT_TYPE              0xF000
#define RENDER_LAYOUT_COUNT             0x00FF
#define RENDER_LAYOUT_BLITTER           26
#define RENDER_LAYOUT_RENDER            86
