#pragma once

#include "port.h"

#define STACK_START 0x100
#define SENTINEL_ADDR 0x5ff5

#define NIL_OP {NOP, NONE}


typedef enum{
    NEGATIVE    = 1 << 7,
    OVERFLW     = 1 << 6,
    BREAK       = 1 << 4,
    DECIMAL_    = 1 << 3,
    INTERRUPT   = 1 << 2,
    ZERO        = 1 << 1,
    CARRY       = 1
} ProcessorFlag;

typedef enum {
    ADC = 0x00,
    AND,
    BIT,
    CMP,
    CPX,
    CPY,
    EOR,
    LDA,
    LDX,
    LDY,
    ORA,
    SBC,

    ASL = 0x10,
    DEC,
    INC,
    LSR,
    ROL,
    ROR,

    STA = 0x18,
    STX,
    STY,

    BCC = 0x20,
    BCS,
    BEQ,
    BMI,
    BNE,
    BPL,
    BVC,
    BVS,

    CLC = 0x28,
    CLD,
    CLI,
    CLV,
    SEC,
    SED,
    SEI,

    DEX = 0x30,
    DEY,
    INX,
    INY,

    PHA = 0x38,
    PHP,
    PLA,
    PLP,

    TAX = 0x40,
    TAY,
    TSX,
    TXA,
    TXS,
    TYA,

    BRK = 0x48,
    JMP,
    JSR,
    NOP,
    RTI,
    RTS,

    ALR = 0x80,
    ANC,
    ANE,
    ARR,
    AXS,
    LAX,
    LAS,
    SAX,
    SHA,
    SHS,
    SHX,
    SHY,

    DCP,
    ISB,
    RLA,
    RRA,
    SLO,
    SRE,

    SKB,
    IGN,

} Opcode;

typedef enum{
    NONE,
    IMPL,
    SPEC,
    ACC,
    REL,
    IMT,
    ZPG,
    ZPG_X,
    ZPG_Y,
    ABS,
    ABS_X,
    ABS_Y,
    IND,
    IND_IDX,
    IDX_IND,
} AddressMode;


typedef struct {
    Opcode opcode;
    AddressMode mode;
} Instruction;


static const Instruction instructionLookup[256] =
{
{BRK, SPEC},{ORA, IDX_IND}, NIL_OP,     {SLO, IDX_IND}, {NOP, ZPG},   {ORA, ZPG},   {ASL, ZPG},   {SLO, ZPG},   {PHP, SPEC}, {ORA, IMT},   {ASL, ACC},  {ANC, IMT},   {NOP, ABS},   {ORA, ABS},   {ASL, ABS},   {SLO, ABS},
{BPL, REL}, {ORA, IND_IDX}, NIL_OP,     {SLO, IND_IDX}, {NOP, ZPG_X}, {ORA, ZPG_X}, {ASL, ZPG_X}, {SLO, ZPG_X}, {CLC, IMPL}, {ORA, ABS_Y}, {NOP, IMPL}, {SLO, ABS_Y}, {NOP, ABS_X}, {ORA, ABS_X}, {ASL, ABS_X}, {SLO, ABS_X},
{JSR, SPEC},{AND, IDX_IND}, NIL_OP,     {RLA, IDX_IND}, {BIT, ZPG},   {AND, ZPG},   {ROL, ZPG},   {RLA, ZPG},   {PLP, SPEC}, {AND, IMT},   {ROL, ACC},  {ANC, IMT},   {BIT, ABS},   {AND, ABS},   {ROL, ABS},   {RLA, ABS},
{BMI, REL}, {AND, IND_IDX}, NIL_OP,     {RLA, IND_IDX}, {NOP, ZPG_X}, {AND, ZPG_X}, {ROL, ZPG_X}, {RLA, ZPG_X}, {SEC, IMPL}, {AND, ABS_Y}, {NOP, IMPL}, {RLA, ABS_Y}, {NOP, ABS_X}, {AND, ABS_X}, {ROL, ABS_X}, {RLA, ABS_X},
{RTI, SPEC},{EOR, IDX_IND}, NIL_OP,     {SRE, IDX_IND}, {NOP, ZPG},   {EOR, ZPG},   {LSR, ZPG},   {SRE, ZPG},   {PHA, SPEC}, {EOR, IMT},   {LSR, ACC},  {ALR, IMT},   {JMP, ABS},   {EOR, ABS},   {LSR, ABS},   {SRE, ABS},
{BVC, REL}, {EOR, IND_IDX}, NIL_OP,     {SRE, IND_IDX}, {NOP, ZPG_X}, {EOR, ZPG_X}, {LSR, ZPG_X}, {SRE, ZPG_X}, {CLI, IMPL}, {EOR, ABS_Y}, {NOP, IMPL}, {SRE, ABS_Y}, {NOP, ABS_X}, {EOR, ABS_X}, {LSR, ABS_X}, {SRE, ABS_X},
{RTS, SPEC},{ADC, IDX_IND}, NIL_OP,     {RRA, IDX_IND}, {NOP, ZPG},   {ADC, ZPG},   {ROR, ZPG},   {RRA, ZPG},   {PLA, SPEC}, {ADC, IMT},   {ROR, ACC},  {ARR, IMT},   {JMP, IND},   {ADC, ABS},   {ROR, ABS},   {RRA, ABS},
{BVS, REL}, {ADC, IND_IDX}, NIL_OP,     {RRA, IND_IDX}, {NOP, ZPG_X}, {ADC, ZPG_X}, {ROR, ZPG_X}, {RRA, ZPG_X}, {SEI, IMPL}, {ADC, ABS_Y}, {NOP, IMPL}, {RRA, ABS_Y}, {NOP, ABS_X}, {ADC, ABS_X}, {ROR, ABS_X}, {RRA, ABS_X},
{NOP, IMT}, {STA, IDX_IND}, {NOP, IMT}, {SAX, IDX_IND}, {STY, ZPG},   {STA, ZPG},   {STX, ZPG},   {SAX, ZPG},   {DEY, IMPL}, {NOP, IMT},   {TXA, IMPL}, {ANE, IMT},   {STY, ABS},   {STA, ABS},   {STX, ABS},   {SAX, ABS},
{BCC, REL}, {STA, IND_IDX}, NIL_OP,     {SHA, IND_IDX}, {STY, ZPG_X}, {STA, ZPG_X}, {STX, ZPG_Y}, {SAX, ZPG_Y}, {TYA, IMPL}, {STA, ABS_Y}, {TXS, IMPL}, {SHS, ABS_Y}, {SHY, ABS_X}, {STA, ABS_X}, {SHX, ABS_Y}, {SHA, ABS_Y},
{LDY, IMT}, {LDA, IDX_IND}, {LDX, IMT}, {LAX, IDX_IND}, {LDY, ZPG},   {LDA, ZPG},   {LDX, ZPG},   {LAX, ZPG},   {TAY, IMPL}, {LDA, IMT},   {TAX, IMPL}, {LAX, IMT},   {LDY, ABS},   {LDA, ABS},   {LDX, ABS},   {LAX, ABS},
{BCS, REL}, {LDA, IND_IDX}, NIL_OP,     {LAX, IND_IDX}, {LDY, ZPG_X}, {LDA, ZPG_X}, {LDX, ZPG_Y}, {LAX, ZPG_Y}, {CLV, IMPL}, {LDA, ABS_Y}, {TSX, IMPL}, {LAS, ABS_Y}, {LDY, ABS_X}, {LDA, ABS_X}, {LDX, ABS_Y}, {LAX, ABS_Y},
{CPY, IMT}, {CMP, IDX_IND}, {NOP, IMT}, {DCP, IDX_IND}, {CPY, ZPG},   {CMP, ZPG},   {DEC, ZPG},   {DCP, ZPG},   {INY, IMPL}, {CMP, IMT},   {DEX, IMPL}, {AXS, IMT},   {CPY, ABS},   {CMP, ABS},   {DEC, ABS},   {DCP, ABS},
{BNE, REL}, {CMP, IND_IDX}, NIL_OP,     {DCP, IND_IDX}, {NOP, ZPG_X}, {CMP, ZPG_X}, {DEC, ZPG_X}, {DCP, ZPG_X}, {CLD, IMPL}, {CMP, ABS_Y}, {NOP, IMPL}, {DCP, ABS_Y}, {NOP, ABS_X}, {CMP, ABS_X}, {DEC, ABS_X}, {DCP, ABS_X},
{CPX, IMT}, {SBC, IDX_IND}, {NOP, IMT}, {ISB, IDX_IND}, {CPX, ZPG},   {SBC, ZPG},   {INC, ZPG},   {ISB, ZPG},   {INX, IMPL}, {SBC, IMT},   NIL_OP,      {SBC, IMT},   {CPX, ABS},   {SBC, ABS},   {INC, ABS},   {ISB, ABS},
{BEQ, REL}, {SBC, IND_IDX}, NIL_OP,     {ISB, IND_IDX}, {NOP, ZPG_X}, {SBC, ZPG_X}, {INC, ZPG_X}, {ISB, ZPG_X}, {SED, IMPL}, {SBC, ABS_Y}, {NOP, IMPL}, {ISB, ABS_Y}, {NOP, ABS_X}, {SBC, ABS_X}, {INC, ABS_X}, {ISB, ABS_X}
};

struct Emulator;
struct Memory;
struct PPU;
struct APU;

typedef enum {
    NOI               = 0,
    NMI               = 1 << 0,
    RSI               = 1 << 1,
    BRK_I             = 1 << 2,
    IRQ               = ~0b111,
    APU_FRAME_IRQ     = 1 << 3,
    APU_DMC_IRQ       = 1 << 4,
    MAPPER_IRQ        = 1 << 5
} Interrupt;

enum{
    DMA_OCCURRED      = 1 << 4,
};

typedef enum {
    CPU_WAIT          = 0,
    CPU_WAIT_IRQ      = 1,
    CPU_EXEC          = 1 << 1,
    CPU_SR            = 1 << 2,
    CPU_NMI_SR        = 1 << 3,
    CPU_ISR           = 1 << 4,
    CPU_EXEC_ANY      = 0b11110,
    CPU_SR_ANY        = 0b01100,
} CPUMode;

typedef enum DMA_Phase {
    DMA_CLEAR = 0,
    DMA_HALTING,
    DMA_DUMMY,
    DMA_ALIGNING,
    DMA_READ,
    DMA_WRITE,
}DMA_Phase;

typedef enum DMA_type {
    DMA_OAM,
    DMA_DMC,
} DMA_Type;

typedef struct DMA {
    uint8_t* dst;
    uint16_t src_address;
    uint16_t length;
    uint16_t index;
    uint16_t offset;
    uint8_t buffer;
    uint8_t abort;
    DMA_Phase phase;
    DMA_Type type;
} DMA;

typedef struct c6502{
    size_t t_cycles;
    uint16_t pc;
    uint16_t address;
    uint16_t raw_address;
    uint16_t sub_address;
    uint8_t sr_started;
    uint8_t ac;
    uint8_t x;
    uint8_t y;
    uint8_t sr;
    uint8_t sp;
    uint8_t ibus;
    uint8_t mode;
    uint8_t state;
    uint8_t interrupt;
    uint8_t polled_interrupt;
    uint8_t NMI_line;
    const Instruction* instruction;

    DMA oam;
    DMA dmc;
    struct Emulator* emulator;
    struct Memory* memory;
    struct PPU* ppu;
    struct APU* apu;
    void (*NMI_hook)(struct c6502*, int);
} c6502;

void init_cpu(struct Emulator* emulator);
void reset_cpu(c6502* ctx);
void execute(c6502* ctx);
void interrupt(c6502* ctx, Interrupt code);
void interrupt_clear(c6502* ctx, Interrupt code);
void schedule_dma(c6502* ctx, DMA_Type type, uint16_t src, uint8_t* dst, uint16_t len, uint16_t offset);
uint8_t run_cpu_subroutine(c6502* ctx, uint16_t address);
void set_cpu_mode(c6502* ctx, CPUMode mode);
