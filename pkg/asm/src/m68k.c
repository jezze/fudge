#include <fudge.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"
#include "template.h"
#include "directive.h"
#include "m68k.h"

#define TEMPLATES                       434
#define CONTROLS                        19
#define CACHES                          3
#define EAS                             2
#define NAMESIZE                        7
#define FARWORDS                        4096
#define WORD_LOWEST                     -32767
#define WORD_HIGHEST                    32766
#define ALIGNED                         3
#define SIZES                           7
#define S_B                             0x0001
#define S_W                             0x0002
#define S_L                             0x0004
#define S_S                             0x0008
#define S_D                             0x0010
#define S_X                             0x0020
#define S_WL                            (S_W | S_L)
#define S_BWL                           (S_B | S_W | S_L)
#define S_FPU                           (S_B | S_W | S_L | S_S | S_D | S_X)
#define S_MASK                          0x003F
#define F_STANDARD                      0x0040
#define F_ADDRESS                       0x0080
#define F_MOVE                          0x0100
#define F_SIGN                          0x0200
#define F_LIST                          0x0400
#define F_BRANCH                        0x0800
#define F_FBRANCH                       0x1000
#define F_CAS                           0x2000
#define F_FORMAT                        0x4000
#define F_EXT                           0x8000
#define F_SIZED                         0x10000
#define KIND_DATA                       0
#define KIND_ADDRESS                    1
#define KIND_INDIRECT                   2
#define KIND_INCREMENT                  3
#define KIND_DECREMENT                  4
#define KIND_DISPLACED                  5
#define KIND_INDEXED                    6
#define KIND_SHORT                      7
#define KIND_LONG                       8
#define KIND_PCDISPLACED                9
#define KIND_PCINDEXED                  10
#define KIND_IMMEDIATE                  11
#define KIND_NONE                       12
#define EA_ANY                          0x0FFF
#define EA_DATA                         0x0FFD
#define EA_READABLE                     0x07FD
#define EA_ALTERABLE                    0x01FF
#define EA_DATAALTERABLE                0x01FD
#define EA_MEMORY                       0x01FC
#define EA_CONTROL                      0x07E4
#define EA_SAVE                         0x01F4
#define EA_RESTORE                      0x07EC
#define EA_PC                           0x0600
#define REG_ADDRESS                     8
#define REG_PC                          16
#define REG_FLOAT                       24
#define REG_NONE                        32
#define REG_CONTROL                     0x1000
#define REG_FLOATCONTROL                0x2000
#define REG_CCR                         0x4000
#define REG_SR                          0x4001
#define REG_USP                         0x0800
#define INSN_BRA                        0x6000
#define INSN_NOP                        0x4E71
#define RELOC_32                        1
#define RELOC_16                        2
#define RELOC_8                         3
#define RELOC_PC32                      4
#define RELOC_PC16                      5
#define RELOC_PC8                       6

struct named
{

    char *name;
    unsigned int value;

};

struct ea
{

    unsigned int kind;
    unsigned int reg;
    unsigned int index;
    unsigned int islong;
    unsigned int scale;
    unsigned int allowed;
    struct expr expr;

};

struct farword
{

    unsigned int section;
    unsigned int symbol;
    struct expr target;

};

struct instruction
{

    unsigned int insn;
    unsigned int ext;
    unsigned int size;
    unsigned int immediatesize;
    unsigned int list;
    unsigned int isreversible;
    unsigned int hastarget;
    unsigned int isdestination;
    unsigned int neas;
    struct expr immediate;
    struct ea eas[EAS];

};

static struct template templates[TEMPLATES] = {
    {"add", "Q,%", 0x00005000, S_BWL | F_STANDARD},
    {"add", "*,A", 0x0000D0C0, S_WL | F_ADDRESS},
    {"add", "#,$", 0x00000600, S_BWL | F_STANDARD},
    {"add", "*,D", 0x0000D000, S_BWL | F_STANDARD},
    {"add", "D,~", 0x0000D100, S_BWL | F_STANDARD},
    {"adda", "*,A", 0x0000D0C0, S_WL | F_ADDRESS},
    {"addi", "#,$", 0x00000600, S_BWL | F_STANDARD},
    {"addq", "Q,%", 0x00005000, S_BWL | F_STANDARD},
    {"addx", "d,D", 0x0000D100, S_BWL | F_STANDARD},
    {"addx", "-,_", 0x0000D108, S_BWL | F_STANDARD},
    {"sub", "Q,%", 0x00005100, S_BWL | F_STANDARD},
    {"sub", "*,A", 0x000090C0, S_WL | F_ADDRESS},
    {"sub", "#,$", 0x00000400, S_BWL | F_STANDARD},
    {"sub", "*,D", 0x00009000, S_BWL | F_STANDARD},
    {"sub", "D,~", 0x00009100, S_BWL | F_STANDARD},
    {"suba", "*,A", 0x000090C0, S_WL | F_ADDRESS},
    {"subi", "#,$", 0x00000400, S_BWL | F_STANDARD},
    {"subq", "Q,%", 0x00005100, S_BWL | F_STANDARD},
    {"subx", "d,D", 0x00009100, S_BWL | F_STANDARD},
    {"subx", "-,_", 0x00009108, S_BWL | F_STANDARD},
    {"and", "#,$", 0x00000200, S_BWL | F_STANDARD},
    {"and", "#,c", 0x0000023C, S_B},
    {"and", "#,s", 0x0000027C, S_W},
    {"and", ";,D", 0x0000C000, S_BWL | F_STANDARD},
    {"and", "D,~", 0x0000C100, S_BWL | F_STANDARD},
    {"andi", "#,$", 0x00000200, S_BWL | F_STANDARD},
    {"andi", "#,c", 0x0000023C, S_B},
    {"andi", "#,s", 0x0000027C, S_W},
    {"or", "#,$", 0x00000000, S_BWL | F_STANDARD},
    {"or", "#,c", 0x0000003C, S_B},
    {"or", "#,s", 0x0000007C, S_W},
    {"or", ";,D", 0x00008000, S_BWL | F_STANDARD},
    {"or", "D,~", 0x00008100, S_BWL | F_STANDARD},
    {"ori", "#,$", 0x00000000, S_BWL | F_STANDARD},
    {"ori", "#,c", 0x0000003C, S_B},
    {"ori", "#,s", 0x0000007C, S_W},
    {"eor", "#,$", 0x00000A00, S_BWL | F_STANDARD},
    {"eor", "D,$", 0x0000B100, S_BWL | F_STANDARD},
    {"eori", "#,$", 0x00000A00, S_BWL | F_STANDARD},
    {"eori", "#,c", 0x00000A3C, S_B},
    {"eori", "#,s", 0x00000A7C, S_W},
    {"cmp", "*,A", 0x0000B0C0, S_WL | F_ADDRESS},
    {"cmp", "#,@", 0x00000C00, S_BWL | F_STANDARD},
    {"cmp", "+,=", 0x0000B108, S_BWL | F_STANDARD},
    {"cmp", "*,D", 0x0000B000, S_BWL | F_STANDARD},
    {"cmpa", "*,A", 0x0000B0C0, S_WL | F_ADDRESS},
    {"cmpi", "#,@", 0x00000C00, S_BWL | F_STANDARD},
    {"cmpm", "+,=", 0x0000B108, S_BWL | F_STANDARD},
    {"move", "*,A", 0x00000040, S_WL | F_MOVE},
    {"move", "M,D", 0x00007000, S_L | F_SIZED},
    {"move", "*,>", 0x00000000, S_BWL | F_MOVE},
    {"move", "s,$", 0x000040C0, S_W},
    {"move", "c,$", 0x000042C0, S_W},
    {"move", ";,c", 0x000044C0, S_W},
    {"move", ";,s", 0x000046C0, S_W},
    {"move", "u,a", 0x00004E68, S_L},
    {"move", "a,u", 0x00004E60, S_L},
    {"mov", "*,A", 0x00000040, S_WL | F_MOVE},
    {"mov", "M,D", 0x00007000, S_L | F_SIZED},
    {"mov", "*,>", 0x00000000, S_BWL | F_MOVE},
    {"mov", "s,$", 0x000040C0, S_W},
    {"mov", "c,$", 0x000042C0, S_W},
    {"mov", ";,c", 0x000044C0, S_W},
    {"mov", ";,s", 0x000046C0, S_W},
    {"mov", "u,a", 0x00004E68, S_L},
    {"mov", "a,u", 0x00004E60, S_L},
    {"movea", "*,A", 0x00000040, S_WL | F_MOVE},
    {"moveq", "M,D", 0x00007000, S_L},
    {"movem", "L,&", 0x00004880, S_WL | F_SIGN | F_LIST},
    {"movem", "?,L", 0x00004C80, S_WL | F_SIGN | F_LIST},
    {"movec", "C,g", 0x00004E7A, S_L | F_EXT},
    {"movec", "g,C", 0x00004E7B, S_L | F_EXT},
    {"lea", "!,A", 0x000041C0, S_L},
    {"pea", "!", 0x00004840, S_L},
    {"clr", "$", 0x00004200, S_BWL | F_STANDARD},
    {"neg", "$", 0x00004400, S_BWL | F_STANDARD},
    {"negx", "$", 0x00004000, S_BWL | F_STANDARD},
    {"not", "$", 0x00004600, S_BWL | F_STANDARD},
    {"tst", "*", 0x00004A00, S_BWL | F_STANDARD},
    {"ext", "d", 0x00004880, S_WL | F_SIGN},
    {"extb", "d", 0x000049C0, S_L},
    {"swap", "d", 0x00004840, S_W},
    {"tas", "$", 0x00004AC0, S_B},
    {"mulu", ";,D", 0x0000C0C0, S_W},
    {"mulu", ";,p", 0x00004C00, S_L | F_EXT},
    {"muls", ";,D", 0x0000C1C0, S_W},
    {"muls", ";,p", 0x08004C00, S_L | F_EXT},
    {"divu", ";,D", 0x000080C0, S_W},
    {"divu", ";,r", 0x00004C40, S_L | F_EXT},
    {"divs", ";,D", 0x000081C0, S_W},
    {"divs", ";,r", 0x08004C40, S_L | F_EXT},
    {"divul", ";,R", 0x00004C40, S_L | F_SIZED | F_EXT},
    {"divsl", ";,R", 0x08004C40, S_L | F_SIZED | F_EXT},
    {"asr", "Q,d", 0x0000E000, S_BWL | F_STANDARD},
    {"asr", "D,d", 0x0000E020, S_BWL | F_STANDARD},
    {"asr", "~", 0x0000E0C0, S_W},
    {"asl", "Q,d", 0x0000E100, S_BWL | F_STANDARD},
    {"asl", "D,d", 0x0000E120, S_BWL | F_STANDARD},
    {"asl", "~", 0x0000E1C0, S_W},
    {"lsr", "Q,d", 0x0000E008, S_BWL | F_STANDARD},
    {"lsr", "D,d", 0x0000E028, S_BWL | F_STANDARD},
    {"lsr", "~", 0x0000E2C0, S_W},
    {"lsl", "Q,d", 0x0000E108, S_BWL | F_STANDARD},
    {"lsl", "D,d", 0x0000E128, S_BWL | F_STANDARD},
    {"lsl", "~", 0x0000E3C0, S_W},
    {"roxr", "Q,d", 0x0000E010, S_BWL | F_STANDARD},
    {"roxr", "D,d", 0x0000E030, S_BWL | F_STANDARD},
    {"roxr", "~", 0x0000E4C0, S_W},
    {"roxl", "Q,d", 0x0000E110, S_BWL | F_STANDARD},
    {"roxl", "D,d", 0x0000E130, S_BWL | F_STANDARD},
    {"roxl", "~", 0x0000E5C0, S_W},
    {"ror", "Q,d", 0x0000E018, S_BWL | F_STANDARD},
    {"ror", "D,d", 0x0000E038, S_BWL | F_STANDARD},
    {"ror", "~", 0x0000E6C0, S_W},
    {"rol", "Q,d", 0x0000E118, S_BWL | F_STANDARD},
    {"rol", "D,d", 0x0000E138, S_BWL | F_STANDARD},
    {"rol", "~", 0x0000E7C0, S_W},
    {"btst", "D,@", 0x00000100, S_B | S_L},
    {"btst", "B,@", 0x00000800, S_B | S_L},
    {"bchg", "D,$", 0x00000140, S_B | S_L},
    {"bchg", "B,$", 0x00000840, S_B | S_L},
    {"bclr", "D,$", 0x00000180, S_B | S_L},
    {"bclr", "B,$", 0x00000880, S_B | S_L},
    {"bset", "D,$", 0x000001C0, S_B | S_L},
    {"bset", "B,$", 0x000008C0, S_B | S_L},
    {"st", "$", 0x000050C0, S_B},
    {"dbt", "d,w", 0x000050C8, S_W},
    {"sf", "$", 0x000051C0, S_B},
    {"dbf", "d,w", 0x000051C8, S_W},
    {"shi", "$", 0x000052C0, S_B},
    {"dbhi", "d,w", 0x000052C8, S_W},
    {"bhi", "b", 0x00006200, S_BWL | F_BRANCH},
    {"jhi", "b", 0x00006200, S_BWL | F_BRANCH},
    {"sls", "$", 0x000053C0, S_B},
    {"dbls", "d,w", 0x000053C8, S_W},
    {"bls", "b", 0x00006300, S_BWL | F_BRANCH},
    {"jls", "b", 0x00006300, S_BWL | F_BRANCH},
    {"scc", "$", 0x000054C0, S_B},
    {"dbcc", "d,w", 0x000054C8, S_W},
    {"bcc", "b", 0x00006400, S_BWL | F_BRANCH},
    {"jcc", "b", 0x00006400, S_BWL | F_BRANCH},
    {"scs", "$", 0x000055C0, S_B},
    {"dbcs", "d,w", 0x000055C8, S_W},
    {"bcs", "b", 0x00006500, S_BWL | F_BRANCH},
    {"jcs", "b", 0x00006500, S_BWL | F_BRANCH},
    {"sne", "$", 0x000056C0, S_B},
    {"dbne", "d,w", 0x000056C8, S_W},
    {"bne", "b", 0x00006600, S_BWL | F_BRANCH},
    {"jne", "b", 0x00006600, S_BWL | F_BRANCH},
    {"seq", "$", 0x000057C0, S_B},
    {"dbeq", "d,w", 0x000057C8, S_W},
    {"beq", "b", 0x00006700, S_BWL | F_BRANCH},
    {"jeq", "b", 0x00006700, S_BWL | F_BRANCH},
    {"svc", "$", 0x000058C0, S_B},
    {"dbvc", "d,w", 0x000058C8, S_W},
    {"bvc", "b", 0x00006800, S_BWL | F_BRANCH},
    {"jvc", "b", 0x00006800, S_BWL | F_BRANCH},
    {"svs", "$", 0x000059C0, S_B},
    {"dbvs", "d,w", 0x000059C8, S_W},
    {"bvs", "b", 0x00006900, S_BWL | F_BRANCH},
    {"jvs", "b", 0x00006900, S_BWL | F_BRANCH},
    {"spl", "$", 0x00005AC0, S_B},
    {"dbpl", "d,w", 0x00005AC8, S_W},
    {"bpl", "b", 0x00006A00, S_BWL | F_BRANCH},
    {"jpl", "b", 0x00006A00, S_BWL | F_BRANCH},
    {"smi", "$", 0x00005BC0, S_B},
    {"dbmi", "d,w", 0x00005BC8, S_W},
    {"bmi", "b", 0x00006B00, S_BWL | F_BRANCH},
    {"jmi", "b", 0x00006B00, S_BWL | F_BRANCH},
    {"sge", "$", 0x00005CC0, S_B},
    {"dbge", "d,w", 0x00005CC8, S_W},
    {"bge", "b", 0x00006C00, S_BWL | F_BRANCH},
    {"jge", "b", 0x00006C00, S_BWL | F_BRANCH},
    {"slt", "$", 0x00005DC0, S_B},
    {"dblt", "d,w", 0x00005DC8, S_W},
    {"blt", "b", 0x00006D00, S_BWL | F_BRANCH},
    {"jlt", "b", 0x00006D00, S_BWL | F_BRANCH},
    {"sgt", "$", 0x00005EC0, S_B},
    {"dbgt", "d,w", 0x00005EC8, S_W},
    {"bgt", "b", 0x00006E00, S_BWL | F_BRANCH},
    {"jgt", "b", 0x00006E00, S_BWL | F_BRANCH},
    {"sle", "$", 0x00005FC0, S_B},
    {"dble", "d,w", 0x00005FC8, S_W},
    {"ble", "b", 0x00006F00, S_BWL | F_BRANCH},
    {"jle", "b", 0x00006F00, S_BWL | F_BRANCH},
    {"dbra", "d,w", 0x000051C8, S_W},
    {"bra", "b", 0x00006000, S_BWL | F_BRANCH},
    {"jra", "b", 0x00006000, S_BWL | F_BRANCH},
    {"bsr", "b", 0x00006100, S_BWL | F_BRANCH},
    {"jbsr", "b", 0x00006100, S_BWL | F_BRANCH},
    {"jmp", "!", 0x00004EC0, 0},
    {"jsr", "!", 0x00004E80, 0},
    {"link", "a,V", 0x00004E50, S_W},
    {"link", "a,#", 0x00004808, S_L},
    {"unlk", "a", 0x00004E58, 0},
    {"rts", "", 0x00004E75, 0},
    {"rte", "", 0x00004E73, 0},
    {"rtr", "", 0x00004E77, 0},
    {"nop", "", 0x00004E71, 0},
    {"reset", "", 0x00004E70, 0},
    {"trapv", "", 0x00004E76, 0},
    {"illegal", "", 0x00004AFC, 0},
    {"pflusha", "", 0x0000F518, 0},
    {"pflushan", "", 0x0000F510, 0},
    {"rtd", "W", 0x00004E74, 0},
    {"stop", "W", 0x00004E72, 0},
    {"trap", "4", 0x00004E40, 0},
    {"bftst", "@z", 0x0000E8C0, F_EXT},
    {"bfextu", "@z,X", 0x0000E9C0, F_EXT},
    {"bfchg", "$z", 0x0000EAC0, F_EXT},
    {"bfexts", "@z,X", 0x0000EBC0, F_EXT},
    {"bfclr", "$z", 0x0000ECC0, F_EXT},
    {"bfffo", "@z,X", 0x0000EDC0, F_EXT},
    {"bfset", "$z", 0x0000EEC0, F_EXT},
    {"bfins", "X,$z", 0x0000EFC0, F_EXT},
    {"cas", "1,2,~", 0x000008C0, S_BWL | F_CAS | F_EXT},
    {"exg", "D,d", 0x0000C140, S_L},
    {"exg", "A,a", 0x0000C148, S_L},
    {"exg", "D,a", 0x0000C188, S_L},
    {"cinva", "k", 0x0000F418, 0},
    {"cpusha", "k", 0x0000F438, 0},
    {"cinvl", "k,(a)", 0x0000F408, 0},
    {"cinvp", "k,(a)", 0x0000F410, 0},
    {"cpushl", "k,(a)", 0x0000F428, 0},
    {"cpushp", "k,(a)", 0x0000F430, 0},
    {"pflush", "(a)", 0x0000F508, 0},
    {"pflushn", "(a)", 0x0000F500, 0},
    {"ptestr", "(a)", 0x0000F568, 0},
    {"ptestw", "(a)", 0x0000F548, 0},
    {"fsave", "<", 0x0000F300, 0},
    {"frestore", "?", 0x0000F340, 0},
    {"fnop", "", 0x0000F280, F_EXT},
    {"fmove", "f,F", 0x0000F200, S_X | F_EXT},
    {"fmove", ";,F", 0x4000F200, S_FPU | F_FORMAT | F_EXT},
    {"fmove", "F,$", 0x6000F200, S_FPU | F_FORMAT | F_EXT},
    {"fmove", "K,%", 0xA000F200, S_L | F_EXT},
    {"fmove", "*,K", 0x8000F200, S_L | F_EXT},
    {"fsmove", "f,F", 0x0040F200, S_X | F_EXT},
    {"fsmove", ";,F", 0x4040F200, S_FPU | F_FORMAT | F_EXT},
    {"fdmove", "f,F", 0x0044F200, S_X | F_EXT},
    {"fdmove", ";,F", 0x4044F200, S_FPU | F_FORMAT | F_EXT},
    {"fsqrt", "f,F", 0x0004F200, S_X | F_EXT},
    {"fsqrt", ";,F", 0x4004F200, S_FPU | F_FORMAT | F_EXT},
    {"fsqrt", "G", 0x0004F200, S_X | F_EXT},
    {"fssqrt", "f,F", 0x0041F200, S_X | F_EXT},
    {"fssqrt", ";,F", 0x4041F200, S_FPU | F_FORMAT | F_EXT},
    {"fssqrt", "G", 0x0041F200, S_X | F_EXT},
    {"fdsqrt", "f,F", 0x0045F200, S_X | F_EXT},
    {"fdsqrt", ";,F", 0x4045F200, S_FPU | F_FORMAT | F_EXT},
    {"fdsqrt", "G", 0x0045F200, S_X | F_EXT},
    {"fabs", "f,F", 0x0018F200, S_X | F_EXT},
    {"fabs", ";,F", 0x4018F200, S_FPU | F_FORMAT | F_EXT},
    {"fabs", "G", 0x0018F200, S_X | F_EXT},
    {"fsabs", "f,F", 0x0058F200, S_X | F_EXT},
    {"fsabs", ";,F", 0x4058F200, S_FPU | F_FORMAT | F_EXT},
    {"fsabs", "G", 0x0058F200, S_X | F_EXT},
    {"fdabs", "f,F", 0x005CF200, S_X | F_EXT},
    {"fdabs", ";,F", 0x405CF200, S_FPU | F_FORMAT | F_EXT},
    {"fdabs", "G", 0x005CF200, S_X | F_EXT},
    {"fneg", "f,F", 0x001AF200, S_X | F_EXT},
    {"fneg", ";,F", 0x401AF200, S_FPU | F_FORMAT | F_EXT},
    {"fneg", "G", 0x001AF200, S_X | F_EXT},
    {"fsneg", "f,F", 0x005AF200, S_X | F_EXT},
    {"fsneg", ";,F", 0x405AF200, S_FPU | F_FORMAT | F_EXT},
    {"fsneg", "G", 0x005AF200, S_X | F_EXT},
    {"fdneg", "f,F", 0x005EF200, S_X | F_EXT},
    {"fdneg", ";,F", 0x405EF200, S_FPU | F_FORMAT | F_EXT},
    {"fdneg", "G", 0x005EF200, S_X | F_EXT},
    {"fint", "f,F", 0x0001F200, S_X | F_EXT},
    {"fint", ";,F", 0x4001F200, S_FPU | F_FORMAT | F_EXT},
    {"fint", "G", 0x0001F200, S_X | F_EXT},
    {"fintrz", "f,F", 0x0003F200, S_X | F_EXT},
    {"fintrz", ";,F", 0x4003F200, S_FPU | F_FORMAT | F_EXT},
    {"fintrz", "G", 0x0003F200, S_X | F_EXT},
    {"fdiv", "f,F", 0x0020F200, S_X | F_EXT},
    {"fdiv", ";,F", 0x4020F200, S_FPU | F_FORMAT | F_EXT},
    {"fsdiv", "f,F", 0x0060F200, S_X | F_EXT},
    {"fsdiv", ";,F", 0x4060F200, S_FPU | F_FORMAT | F_EXT},
    {"fddiv", "f,F", 0x0064F200, S_X | F_EXT},
    {"fddiv", ";,F", 0x4064F200, S_FPU | F_FORMAT | F_EXT},
    {"fadd", "f,F", 0x0022F200, S_X | F_EXT},
    {"fadd", ";,F", 0x4022F200, S_FPU | F_FORMAT | F_EXT},
    {"fsadd", "f,F", 0x0062F200, S_X | F_EXT},
    {"fsadd", ";,F", 0x4062F200, S_FPU | F_FORMAT | F_EXT},
    {"fdadd", "f,F", 0x0066F200, S_X | F_EXT},
    {"fdadd", ";,F", 0x4066F200, S_FPU | F_FORMAT | F_EXT},
    {"fmul", "f,F", 0x0023F200, S_X | F_EXT},
    {"fmul", ";,F", 0x4023F200, S_FPU | F_FORMAT | F_EXT},
    {"fsmul", "f,F", 0x0063F200, S_X | F_EXT},
    {"fsmul", ";,F", 0x4063F200, S_FPU | F_FORMAT | F_EXT},
    {"fdmul", "f,F", 0x0067F200, S_X | F_EXT},
    {"fdmul", ";,F", 0x4067F200, S_FPU | F_FORMAT | F_EXT},
    {"fsub", "f,F", 0x0028F200, S_X | F_EXT},
    {"fsub", ";,F", 0x4028F200, S_FPU | F_FORMAT | F_EXT},
    {"fssub", "f,F", 0x0068F200, S_X | F_EXT},
    {"fssub", ";,F", 0x4068F200, S_FPU | F_FORMAT | F_EXT},
    {"fdsub", "f,F", 0x006CF200, S_X | F_EXT},
    {"fdsub", ";,F", 0x406CF200, S_FPU | F_FORMAT | F_EXT},
    {"fcmp", "f,F", 0x0038F200, S_X | F_EXT},
    {"fcmp", ";,F", 0x4038F200, S_FPU | F_FORMAT | F_EXT},
    {"ftst", "f", 0x003AF200, S_X | F_EXT},
    {"ftst", ";", 0x403AF200, S_FPU | F_FORMAT | F_EXT},
    {"fmovem", "K,%", 0xA000F200, S_L | F_EXT},
    {"fmovem", "*,K", 0x8000F200, S_L | F_EXT},
    {"fmovem", "l,&", 0xE000F200, S_X | F_LIST | F_EXT},
    {"fmovem", "?,l", 0xC000F200, S_X | F_LIST | F_EXT},
    {"fbf", "b", 0x0000F280, S_WL | F_FBRANCH},
    {"fjf", "b", 0x0000F280, S_WL | F_FBRANCH},
    {"fsf", "$", 0x0000F240, S_B | F_EXT},
    {"fdbf", "d,w", 0x0000F248, S_W | F_EXT},
    {"fbeq", "b", 0x0000F281, S_WL | F_FBRANCH},
    {"fjeq", "b", 0x0000F281, S_WL | F_FBRANCH},
    {"fseq", "$", 0x0001F240, S_B | F_EXT},
    {"fdbeq", "d,w", 0x0001F248, S_W | F_EXT},
    {"fbogt", "b", 0x0000F282, S_WL | F_FBRANCH},
    {"fjogt", "b", 0x0000F282, S_WL | F_FBRANCH},
    {"fsogt", "$", 0x0002F240, S_B | F_EXT},
    {"fdbogt", "d,w", 0x0002F248, S_W | F_EXT},
    {"fboge", "b", 0x0000F283, S_WL | F_FBRANCH},
    {"fjoge", "b", 0x0000F283, S_WL | F_FBRANCH},
    {"fsoge", "$", 0x0003F240, S_B | F_EXT},
    {"fdboge", "d,w", 0x0003F248, S_W | F_EXT},
    {"fbolt", "b", 0x0000F284, S_WL | F_FBRANCH},
    {"fjolt", "b", 0x0000F284, S_WL | F_FBRANCH},
    {"fsolt", "$", 0x0004F240, S_B | F_EXT},
    {"fdbolt", "d,w", 0x0004F248, S_W | F_EXT},
    {"fbole", "b", 0x0000F285, S_WL | F_FBRANCH},
    {"fjole", "b", 0x0000F285, S_WL | F_FBRANCH},
    {"fsole", "$", 0x0005F240, S_B | F_EXT},
    {"fdbole", "d,w", 0x0005F248, S_W | F_EXT},
    {"fbogl", "b", 0x0000F286, S_WL | F_FBRANCH},
    {"fjogl", "b", 0x0000F286, S_WL | F_FBRANCH},
    {"fsogl", "$", 0x0006F240, S_B | F_EXT},
    {"fdbogl", "d,w", 0x0006F248, S_W | F_EXT},
    {"fbor", "b", 0x0000F287, S_WL | F_FBRANCH},
    {"fjor", "b", 0x0000F287, S_WL | F_FBRANCH},
    {"fsor", "$", 0x0007F240, S_B | F_EXT},
    {"fdbor", "d,w", 0x0007F248, S_W | F_EXT},
    {"fbun", "b", 0x0000F288, S_WL | F_FBRANCH},
    {"fjun", "b", 0x0000F288, S_WL | F_FBRANCH},
    {"fsun", "$", 0x0008F240, S_B | F_EXT},
    {"fdbun", "d,w", 0x0008F248, S_W | F_EXT},
    {"fbueq", "b", 0x0000F289, S_WL | F_FBRANCH},
    {"fjueq", "b", 0x0000F289, S_WL | F_FBRANCH},
    {"fsueq", "$", 0x0009F240, S_B | F_EXT},
    {"fdbueq", "d,w", 0x0009F248, S_W | F_EXT},
    {"fbugt", "b", 0x0000F28A, S_WL | F_FBRANCH},
    {"fjugt", "b", 0x0000F28A, S_WL | F_FBRANCH},
    {"fsugt", "$", 0x000AF240, S_B | F_EXT},
    {"fdbugt", "d,w", 0x000AF248, S_W | F_EXT},
    {"fbuge", "b", 0x0000F28B, S_WL | F_FBRANCH},
    {"fjuge", "b", 0x0000F28B, S_WL | F_FBRANCH},
    {"fsuge", "$", 0x000BF240, S_B | F_EXT},
    {"fdbuge", "d,w", 0x000BF248, S_W | F_EXT},
    {"fbult", "b", 0x0000F28C, S_WL | F_FBRANCH},
    {"fjult", "b", 0x0000F28C, S_WL | F_FBRANCH},
    {"fsult", "$", 0x000CF240, S_B | F_EXT},
    {"fdbult", "d,w", 0x000CF248, S_W | F_EXT},
    {"fbule", "b", 0x0000F28D, S_WL | F_FBRANCH},
    {"fjule", "b", 0x0000F28D, S_WL | F_FBRANCH},
    {"fsule", "$", 0x000DF240, S_B | F_EXT},
    {"fdbule", "d,w", 0x000DF248, S_W | F_EXT},
    {"fbne", "b", 0x0000F28E, S_WL | F_FBRANCH},
    {"fjne", "b", 0x0000F28E, S_WL | F_FBRANCH},
    {"fsne", "$", 0x000EF240, S_B | F_EXT},
    {"fdbne", "d,w", 0x000EF248, S_W | F_EXT},
    {"fbt", "b", 0x0000F28F, S_WL | F_FBRANCH},
    {"fjt", "b", 0x0000F28F, S_WL | F_FBRANCH},
    {"fst", "$", 0x000FF240, S_B | F_EXT},
    {"fdbt", "d,w", 0x000FF248, S_W | F_EXT},
    {"fbsf", "b", 0x0000F290, S_WL | F_FBRANCH},
    {"fjsf", "b", 0x0000F290, S_WL | F_FBRANCH},
    {"fssf", "$", 0x0010F240, S_B | F_EXT},
    {"fdbsf", "d,w", 0x0010F248, S_W | F_EXT},
    {"fbseq", "b", 0x0000F291, S_WL | F_FBRANCH},
    {"fjseq", "b", 0x0000F291, S_WL | F_FBRANCH},
    {"fsseq", "$", 0x0011F240, S_B | F_EXT},
    {"fdbseq", "d,w", 0x0011F248, S_W | F_EXT},
    {"fbgt", "b", 0x0000F292, S_WL | F_FBRANCH},
    {"fjgt", "b", 0x0000F292, S_WL | F_FBRANCH},
    {"fsgt", "$", 0x0012F240, S_B | F_EXT},
    {"fdbgt", "d,w", 0x0012F248, S_W | F_EXT},
    {"fbge", "b", 0x0000F293, S_WL | F_FBRANCH},
    {"fjge", "b", 0x0000F293, S_WL | F_FBRANCH},
    {"fsge", "$", 0x0013F240, S_B | F_EXT},
    {"fdbge", "d,w", 0x0013F248, S_W | F_EXT},
    {"fblt", "b", 0x0000F294, S_WL | F_FBRANCH},
    {"fjlt", "b", 0x0000F294, S_WL | F_FBRANCH},
    {"fslt", "$", 0x0014F240, S_B | F_EXT},
    {"fdblt", "d,w", 0x0014F248, S_W | F_EXT},
    {"fble", "b", 0x0000F295, S_WL | F_FBRANCH},
    {"fjle", "b", 0x0000F295, S_WL | F_FBRANCH},
    {"fsle", "$", 0x0015F240, S_B | F_EXT},
    {"fdble", "d,w", 0x0015F248, S_W | F_EXT},
    {"fbgl", "b", 0x0000F296, S_WL | F_FBRANCH},
    {"fjgl", "b", 0x0000F296, S_WL | F_FBRANCH},
    {"fsgl", "$", 0x0016F240, S_B | F_EXT},
    {"fdbgl", "d,w", 0x0016F248, S_W | F_EXT},
    {"fbgle", "b", 0x0000F297, S_WL | F_FBRANCH},
    {"fjgle", "b", 0x0000F297, S_WL | F_FBRANCH},
    {"fsgle", "$", 0x0017F240, S_B | F_EXT},
    {"fdbgle", "d,w", 0x0017F248, S_W | F_EXT},
    {"fbngle", "b", 0x0000F298, S_WL | F_FBRANCH},
    {"fjngle", "b", 0x0000F298, S_WL | F_FBRANCH},
    {"fsngle", "$", 0x0018F240, S_B | F_EXT},
    {"fdbngle", "d,w", 0x0018F248, S_W | F_EXT},
    {"fbngl", "b", 0x0000F299, S_WL | F_FBRANCH},
    {"fjngl", "b", 0x0000F299, S_WL | F_FBRANCH},
    {"fsngl", "$", 0x0019F240, S_B | F_EXT},
    {"fdbngl", "d,w", 0x0019F248, S_W | F_EXT},
    {"fbnle", "b", 0x0000F29A, S_WL | F_FBRANCH},
    {"fjnle", "b", 0x0000F29A, S_WL | F_FBRANCH},
    {"fsnle", "$", 0x001AF240, S_B | F_EXT},
    {"fdbnle", "d,w", 0x001AF248, S_W | F_EXT},
    {"fbnlt", "b", 0x0000F29B, S_WL | F_FBRANCH},
    {"fjnlt", "b", 0x0000F29B, S_WL | F_FBRANCH},
    {"fsnlt", "$", 0x001BF240, S_B | F_EXT},
    {"fdbnlt", "d,w", 0x001BF248, S_W | F_EXT},
    {"fbnge", "b", 0x0000F29C, S_WL | F_FBRANCH},
    {"fjnge", "b", 0x0000F29C, S_WL | F_FBRANCH},
    {"fsnge", "$", 0x001CF240, S_B | F_EXT},
    {"fdbnge", "d,w", 0x001CF248, S_W | F_EXT},
    {"fbngt", "b", 0x0000F29D, S_WL | F_FBRANCH},
    {"fjngt", "b", 0x0000F29D, S_WL | F_FBRANCH},
    {"fsngt", "$", 0x001DF240, S_B | F_EXT},
    {"fdbngt", "d,w", 0x001DF248, S_W | F_EXT},
    {"fbsne", "b", 0x0000F29E, S_WL | F_FBRANCH},
    {"fjsne", "b", 0x0000F29E, S_WL | F_FBRANCH},
    {"fssne", "$", 0x001EF240, S_B | F_EXT},
    {"fdbsne", "d,w", 0x001EF248, S_W | F_EXT},
    {"fbst", "b", 0x0000F29F, S_WL | F_FBRANCH},
    {"fjst", "b", 0x0000F29F, S_WL | F_FBRANCH},
    {"fsst", "$", 0x001FF240, S_B | F_EXT},
    {"fdbst", "d,w", 0x001FF248, S_W | F_EXT}
};

static struct named controls[CONTROLS] = {
    {"sfc", 0x000},
    {"dfc", 0x001},
    {"cacr", 0x002},
    {"tc", 0x003},
    {"itt0", 0x004},
    {"itt1", 0x005},
    {"dtt0", 0x006},
    {"dtt1", 0x007},
    {"buscr", 0x008},
    {"usp", REG_USP},
    {"vbr", 0x801},
    {"caar", 0x802},
    {"msp", 0x803},
    {"isp", 0x804},
    {"mmusr", 0x805},
    {"urp", 0x806},
    {"srp", 0x807},
    {"pcr", 0x808},
    {"psr", 0x805}
};

static struct named caches[CACHES] = {
    {"dc", 1},
    {"ic", 2},
    {"bc", 3}
};

static char sizechars[SIZES] = {'b', 'w', 'l', 's', 'd', 'x', '\0'};
static struct instruction instruction;
static struct farword farwords[FARWORDS];
static unsigned int nfarwords;

static unsigned int resolvename(struct line *line, struct token token)
{

    char *text = line_text(line, token);
    unsigned int i;

    if (token.length == 2 && text[1] >= '0' && text[1] <= '7')
    {

        if (text[0] == 'd')
            return text[1] - '0';

        if (text[0] == 'a')
            return REG_ADDRESS + text[1] - '0';

    }

    if (token.length == 3 && buffer_match(text, "fp", 2) && text[2] >= '0' && text[2] <= '7')
        return REG_FLOAT + text[2] - '0';

    if (line_match(line, token, "sp"))
        return REG_ADDRESS + 7;

    if (line_match(line, token, "fp"))
        return REG_ADDRESS + 6;

    if (line_match(line, token, "pc"))
        return REG_PC;

    if (line_match(line, token, "ccr") || line_match(line, token, "cc"))
        return REG_CCR;

    if (line_match(line, token, "sr"))
        return REG_SR;

    if (line_match(line, token, "fpcr"))
        return REG_FLOATCONTROL | 4;

    if (line_match(line, token, "fpsr"))
        return REG_FLOATCONTROL | 2;

    if (line_match(line, token, "fpiar") || line_match(line, token, "fpi"))
        return REG_FLOATCONTROL | 1;

    for (i = 0; i < CONTROLS; i++)
    {

        if (line_match(line, token, controls[i].name))
            return REG_CONTROL | controls[i].value;

    }

    return REG_NONE;

}

static unsigned int parseregister(struct line *line)
{

    return (line_accept(line, '%')) ? resolvename(line, line_ident(line)) : REG_NONE;

}

static unsigned int placeregister(struct line *line, unsigned int first, unsigned int shift)
{

    unsigned int reg = parseregister(line);

    instruction.insn |= (reg & 7) << shift;

    return reg >= first && reg < first + 8;

}

static unsigned int placeextended(struct line *line, unsigned int first, unsigned int shift)
{

    unsigned int reg = parseregister(line);

    instruction.ext |= (reg & 7) << shift;

    return reg >= first && reg < first + 8;

}

static unsigned int parsememory(struct line *line, unsigned int before, unsigned int shift)
{

    if ((before && !line_accept(line, '-')) || !line_accept(line, '(') || !placeregister(line, REG_ADDRESS, shift) || !line_accept(line, ')'))
        return 0;

    return before || line_accept(line, '+');

}

static unsigned int parseconstant(struct line *line, unsigned int lowest, unsigned int highest)
{

    if (line_accept(line, '#'))
    {

        instruction.immediate = expr_parse(line);

        expr_reduce(&instruction.immediate);

        if (expr_isplain(&instruction.immediate))
        {

            struct num value = num_extend(instruction.immediate.value, 32);

            return !num_less(value, num_makesigned((int)lowest)) && !num_less(num_makesigned((int)highest), value);

        }

    }

    return 0;

}

static unsigned int parseimmediate(struct line *line, unsigned int size)
{

    if (line_accept(line, '#'))
    {

        instruction.immediate = expr_parse(line);
        instruction.immediatesize = size;

        return 1;

    }

    return 0;

}

static unsigned int sizebytes(unsigned int size)
{

    switch (size)
    {

    case S_B:
        return 1;

    case S_W:
        return 2;

    case S_D:
        return 8;

    case S_X:
        return 12;

    }

    return 4;

}

static void setindex(struct ea *ea, unsigned int reg, unsigned int islong, unsigned int scale)
{

    ea->index = reg;
    ea->islong = islong;
    ea->scale = scale;

}

static unsigned int parsescale(struct line *line)
{

    switch (expr_parseconstant(line).value.low)
    {

    case 1:
        return 0;

    case 2:
        return 1;

    case 4:
        return 2;

    case 8:
        return 3;

    }

    core_error("Invalid scale");

    return 0;

}

static unsigned int parsepart(struct ea *ea, struct line *line)
{

    struct token token = line_ident(line);
    unsigned int islong = 1;
    unsigned int sized = 0;
    unsigned int scale = 0;
    unsigned int reg;

    if (token.length > 2 && line->data[token.start + token.length - 2] == '.')
    {

        islong = line->data[token.start + token.length - 1] == 'l';
        token.length -= 2;
        sized = 1;

    }

    else if (line_accept(line, ':'))
    {

        islong = line_match(line, line_ident(line), "l");
        sized = 1;

    }

    if (line_accept(line, '*') || line_accept(line, ':'))
    {

        scale = parsescale(line);
        sized = 1;

    }

    reg = resolvename(line, token);

    if (reg > REG_PC)
        return 0;

    if (!sized && reg >= REG_ADDRESS && ea->reg == REG_NONE)
    {

        ea->reg = reg;

    }

    else
    {

        if (ea->index != REG_NONE || reg == REG_PC)
            return 0;

        setindex(ea, reg, islong, scale);

    }

    return 1;

}

static unsigned int parseparts(struct ea *ea, struct line *line)
{

    do
    {

        if (line_accept(line, '%'))
        {

            if (!parsepart(ea, line))
                return 0;

        }

        else
        {

            ea->expr = expr_parse(line);

        }

    } while (line_accept(line, ','));

    return line_accept(line, ')');

}

static unsigned int isgroup(struct line *line)
{

    unsigned int depth = 0;
    unsigned int i;

    line_skipspace(line);

    if (line_peek(line) != '(')
        return 0;

    for (i = 1; line_peekat(line, i) == ' '; i++);

    if (line_peekat(line, i) == '%')
        return 1;

    for (; line_peekat(line, i) && (depth || line_peekat(line, i) != ')'); i++)
    {

        if (line_peekat(line, i) == '(')
            depth++;
        else if (line_peekat(line, i) == ')')
            depth--;
        else if (line_peekat(line, i) == ',' && !depth)
            return 1;

    }

    return 0;

}

static void parseaddress(struct ea *ea, struct line *line)
{

    unsigned int end = line->end;
    unsigned int suffix = 0;
    unsigned int i;

    for (i = line->offset; i < end && (line_isident((unsigned char)line->data[i]) || line->data[i] == '-'); i++);

    if (i > line->offset + 2 && line->data[i - 2] == '.' && (line->data[i - 1] == 'w' || line->data[i - 1] == 'l'))
    {

        suffix = (unsigned char)line->data[i - 1];
        line->end = i - 2;

    }

    ea->expr = expr_parse(line);

    if (suffix)
    {

        line->offset = i;
        line->end = end;

    }

    if (suffix == 'w')
        ea->kind = KIND_SHORT;
    else if (suffix == 'l')
        ea->kind = KIND_LONG;

}

static void choosekind(struct ea *ea)
{

    unsigned int isshort;

    expr_reduce(&ea->expr);

    isshort = expr_isconstant(&ea->expr) && num_fits(num_extend(ea->expr.value, 32), 16);

    if (ea->kind != KIND_NONE)
        return;

    if (ea->index != REG_NONE)
        ea->kind = (ea->reg == REG_PC) ? KIND_PCINDEXED : KIND_INDEXED;
    else if (ea->reg == REG_PC)
        ea->kind = KIND_PCDISPLACED;
    else if (ea->reg == REG_NONE)
        ea->kind = (isshort) ? KIND_SHORT : KIND_LONG;
    else if (isshort)
        ea->kind = (num_iszero(ea->expr.value)) ? KIND_INDIRECT : KIND_DISPLACED;
    else
        ea->kind = KIND_INDEXED;

}

static unsigned int parsemit(struct ea *ea, struct line *line, unsigned int reg)
{

    ea->reg = reg;

    if (line_accept(line, '('))
        return parseparts(ea, line);

    if (line_accept(line, '+'))
        ea->kind = KIND_INCREMENT;
    else if (line_accept(line, '-'))
        ea->kind = KIND_DECREMENT;
    else
        ea->kind = KIND_INDIRECT;

    return 1;

}

static unsigned int parseindirect(struct ea *ea, struct line *line)
{

    line_accept(line, '(');

    if (!parseparts(ea, line))
        return 0;

    if (ea->reg < REG_PC && ea->index == REG_NONE && line_accept(line, '+'))
        ea->kind = KIND_INCREMENT;

    return 1;

}

static unsigned int parseany(struct ea *ea, struct line *line)
{

    line_skipspace(line);

    if (line_peek(line) == '%')
    {

        unsigned int reg = parseregister(line);

        if (reg >= REG_ADDRESS && reg <= REG_PC && line_accept(line, '@'))
            return parsemit(ea, line, reg);

        ea->kind = (reg < REG_ADDRESS) ? KIND_DATA : KIND_ADDRESS;
        ea->reg = reg;

        return reg < REG_PC;

    }

    if (line_accept(line, '#'))
    {

        ea->kind = KIND_IMMEDIATE;
        ea->expr = expr_parse(line);

        return 1;

    }

    if (line_peek(line) == '-' && line_peekat(line, 1) == '(')
    {

        unsigned int saved = line->offset;

        line->offset++;

        if (isgroup(line) && parseindirect(ea, line) && ea->reg < REG_PC && ea->index == REG_NONE)
        {

            ea->kind = KIND_DECREMENT;

            return 1;

        }

        line->offset = saved;

    }

    if (isgroup(line))
        return parseindirect(ea, line);

    if (line_atend(line))
        return 0;

    parseaddress(ea, line);

    return !isgroup(line) || parseindirect(ea, line);

}

static unsigned int parseea(struct line *line, unsigned int allowed)
{

    struct ea *ea = &instruction.eas[instruction.neas++];

    ea->kind = KIND_NONE;
    ea->reg = REG_NONE;
    ea->allowed = allowed;
    ea->expr = expr_make(num_make(0));

    setindex(ea, REG_NONE, 0, 0);

    if (parseany(ea, line))
    {

        choosekind(ea);

        return ((allowed >> ea->kind) & 1) && (ea->kind != KIND_ADDRESS || instruction.size != S_B);

    }

    return 0;

}

static unsigned int parsedestination(struct line *line)
{

    instruction.isdestination = 1;

    return parseea(line, EA_DATAALTERABLE);

}

static unsigned int parsepair(struct line *line, unsigned int type)
{

    unsigned int high = parseregister(line);

    if (high < REG_ADDRESS)
    {

        unsigned int low = high;

        if (line_accept(line, ':'))
        {

            low = parseregister(line);

            if (type != 'R')
                instruction.ext |= 0x400;

        }

        else if (type == 'p')
        {

            high = 0;

        }

        instruction.ext |= ((low & 7) << 12) | high;

        return low < REG_ADDRESS;

    }

    return 0;

}

static unsigned int parserange(struct line *line, unsigned int first, unsigned int count)
{

    unsigned int mask = 0;

    do
    {

        unsigned int start = parseregister(line);
        unsigned int end = (line_accept(line, '-')) ? parseregister(line) : start;

        if (start < first || end < start || end >= first + count)
            return 0;

        for (; start <= end; start++)
            mask |= 1 << (start - first);

    } while (line_accept(line, '/'));

    return mask;

}

static unsigned int reverse(unsigned int mask, unsigned int count)
{

    unsigned int reversed = 0;
    unsigned int i;

    for (i = 0; i < count; i++)
        reversed |= ((mask >> i) & 1) << (count - 1 - i);

    return reversed;

}

static unsigned int parselist(struct line *line, unsigned int first, unsigned int count)
{

    instruction.isreversible = !line_accept(line, '#');
    instruction.list = (instruction.isreversible) ? parserange(line, first, count) : expr_parseconstant(line).value.low & 0xFFFF;

    if (instruction.isreversible && count == 8)
        instruction.list = reverse(instruction.list, count);

    return !instruction.isreversible || instruction.list;

}

static unsigned int parsefloatcontrols(struct line *line)
{

    unsigned int mask = 0;

    do
    {

        unsigned int reg = parseregister(line);

        if (!(reg & REG_FLOATCONTROL))
            return 0;

        mask |= reg & 7;

    } while (line_accept(line, '/'));

    instruction.ext |= mask << 10;

    return 1;

}

static unsigned int parsebits(struct line *line, unsigned int shift)
{

    line_accept(line, '#');
    line_skipspace(line);

    if (line_peek(line) == '%')
    {

        instruction.ext |= 0x20 << shift;

        return placeextended(line, 0, shift);

    }

    instruction.ext |= (expr_parseconstant(line).value.low & 31) << shift;

    return 1;

}

static unsigned int parsefield(struct line *line)
{

    return line_accept(line, '{') && parsebits(line, 6) && line_accept(line, ':') && parsebits(line, 0) && line_accept(line, '}');

}

static unsigned int parsecontrol(struct line *line)
{

    unsigned int reg = parseregister(line);

    instruction.ext |= reg & 0xFFF;

    return reg & REG_CONTROL;

}

static unsigned int parsecache(struct line *line)
{

    struct token token;
    unsigned int i;

    if (line_accept(line, '%'))
    {

        token = line_ident(line);

        for (i = 0; i < CACHES && !line_match(line, token, caches[i].name); i++);

        if (i < CACHES)
            instruction.insn |= caches[i].value << 6;

        return i < CACHES;

    }

    return 0;

}

static unsigned int parsequick(struct line *line, unsigned int type)
{

    unsigned int value;

    if (!parseconstant(line, (type == 'Q') ? 1 : ((type == 'M') ? -128 : 0), (type == 'Q') ? 8 : ((type == 'M') ? 127 : 15)))
        return 0;

    value = instruction.immediate.value.low;
    instruction.insn |= (type == 'Q') ? (value & 7) << 9 : value & 0xFF;

    return 1;

}

static unsigned int parsetarget(struct line *line, unsigned int isword)
{

    if (!line_atend(line))
    {

        instruction.immediate = expr_parse(line);
        instruction.hastarget = isword;

        expr_reduce(&instruction.immediate);

        return 1;

    }

    return 0;

}

static unsigned int parseoperand(struct line *line, unsigned int type)
{

    unsigned int reg;

    switch (type)
    {

    case '*':
        return parseea(line, EA_ANY);

    case ';':
        return parseea(line, EA_DATA);

    case '@':
        return parseea(line, EA_READABLE);

    case '%':
        return parseea(line, EA_ALTERABLE);

    case '$':
        return parseea(line, EA_DATAALTERABLE);

    case '>':
        return parsedestination(line);

    case '~':
        return parseea(line, EA_MEMORY);

    case '!':
        return parseea(line, EA_CONTROL);

    case '&':
    case '<':
        return parseea(line, EA_SAVE);

    case '?':
        return parseea(line, EA_RESTORE);

    case 'D':
        return placeregister(line, 0, 9);

    case 'd':
        return placeregister(line, 0, 0);

    case 'A':
        return placeregister(line, REG_ADDRESS, 9);

    case 'a':
        return placeregister(line, REG_ADDRESS, 0);

    case '-':
        return parsememory(line, 1, 0);

    case '_':
        return parsememory(line, 1, 9);

    case '+':
        return parsememory(line, 0, 0);

    case '=':
        return parsememory(line, 0, 9);

    case 'X':
        return placeextended(line, 0, 12);

    case '1':
        return placeextended(line, 0, 0);

    case '2':
        return placeextended(line, 0, 6);

    case 'F':
        return placeextended(line, REG_FLOAT, 7);

    case 'f':
        return placeextended(line, REG_FLOAT, 10);

    case 'G':
        reg = parseregister(line);
        instruction.ext |= ((reg & 7) << 10) | ((reg & 7) << 7);

        return reg >= REG_FLOAT && reg < REG_NONE;

    case 'g':
        reg = parseregister(line);
        instruction.ext |= (reg & 15) << 12;

        return reg < REG_PC;

    case 'c':
        return parseregister(line) == REG_CCR;

    case 's':
        return parseregister(line) == REG_SR;

    case 'u':
        return parseregister(line) == (REG_CONTROL | REG_USP);

    case 'C':
        return parsecontrol(line);

    case 'K':
        return parsefloatcontrols(line);

    case 'L':
        return parselist(line, 0, 16);

    case 'l':
        return parselist(line, REG_FLOAT, 8);

    case '#':
        return parseimmediate(line, sizebytes(instruction.size));

    case 'B':
        return parseimmediate(line, 1);

    case 'W':
        return parseimmediate(line, 2);

    case 'V':
        return parseimmediate(line, 2) && (!expr_isplain(&instruction.immediate) || num_fits(num_extend(instruction.immediate.value, 32), 16));

    case 'Q':
    case 'M':
    case '4':
        return parsequick(line, type);

    case 'p':
    case 'r':
    case 'R':
        return parsepair(line, type);

    case 'z':
        return parsefield(line);

    case 'k':
        return parsecache(line);

    case 'b':
        return parsetarget(line, 0);

    case 'w':
        return parsetarget(line, 1);

    }

    return line_accept(line, type);

}

static unsigned int choosesize(struct template *template, unsigned int size)
{

    unsigned int sizes = template->flags & S_MASK;

    if (size)
        return sizes & size;

    if (template->flags & F_FORMAT)
        return S_X;

    return (sizes & S_W) ? S_W : sizes & -sizes;

}

static unsigned int parse(struct line *line, struct template *template, unsigned int size)
{

    unsigned int i;

    instruction.insn = template->match & 0xFFFF;
    instruction.ext = template->match >> 16;
    instruction.size = choosesize(template, size);
    instruction.immediatesize = 0;
    instruction.hastarget = 0;
    instruction.isdestination = 0;
    instruction.neas = 0;

    if ((size && !instruction.size) || (!size && (template->flags & F_SIZED)))
        return 0;

    for (i = 0; template->args[i]; i++)
    {

        if (!parseoperand(line, template->args[i]))
            return 0;

    }

    return line_atend(line);

}

static void emit(unsigned int word)
{

    section_emitnum(num_make(word & 0xFFFF), 2);

}

static unsigned int isdefined(unsigned int index)
{

    return symbol_get(index)->pass == core_pass();

}

static void emitfarjumps(void)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = nfarwords; i; i--)
    {

        struct farword *farword = &farwords[i - 1];

        if (farword->section == section_current() && !isdefined(farword->symbol))
        {

            core_define(farword->symbol, section_current(), num_make(section_offset() + 4 + count * 6), 0);

            count++;

        }

    }

    emit(INSN_BRA);
    emit(2 + count * 6);

    for (i = nfarwords; i; i--)
    {

        struct farword *farword = &farwords[i - 1];

        if (farword->section == section_current() && symbol_get(farword->symbol)->value.low == section_offset())
        {

            emit(INSN_BRA | 0xFF);
            section_emitexpr(&farword->target, 4, CORE_RELOC_BRANCH);

        }

    }

    nfarwords = 0;

}

static void label(void)
{

    if (nfarwords)
        emitfarjumps();

}

static unsigned int issame(struct expr *a, struct expr *b)
{

    return num_equal(num_add(symbol_get(a->add)->value, a->value), num_add(symbol_get(b->add)->value, b->value));

}

static unsigned int addfarword(struct expr *target)
{

    struct farword *farword = &farwords[nfarwords];
    unsigned int i;

    if (nfarwords == FARWORDS)
    {

        core_error("Too many far words");

        return 0;

    }

    for (i = 0; i < nfarwords && !issame(&farwords[i].target, target); i++);

    farword->section = section_current();
    farword->symbol = (i < nfarwords) ? farwords[i].symbol : symbol_numericdefine("farword", NAMESIZE, core_pass());

    buffer_copy(&farword->target, target, sizeof (struct expr));

    nfarwords++;

    return farword->symbol;

}

static unsigned int isfar(struct expr *target, unsigned int base)
{

    unsigned int index = core_relaxnext();

    if (core_pass() > 2 && !core_relaxislong(index) && !section_isnear(target, base, WORD_LOWEST, WORD_HIGHEST))
        core_relaxsetlong(index);

    return core_relaxislong(index);

}

static unsigned int istable(struct expr *target, unsigned int base)
{

    struct symbol *symbol = symbol_get(base);

    if (!base || !(section_get(section_current())->flags & SECTION_FLAG_EXEC))
        return 0;

    return section_islocal(target) && (symbol->flags & SYMBOL_FLAG_DEFINED) && symbol->section == section_current();

}

static void word(struct expr *expr)
{

    struct expr target;

    buffer_copy(&target, expr, sizeof (struct expr));

    target.sub = 0;

    if (istable(&target, expr->sub) && isfar(&target, symbol_get(expr->sub)->value.low))
    {

        expr->add = addfarword(&target);
        expr->value = num_make(0);

    }

    section_emitexpr(expr, 2, CORE_RELOC_ABSOLUTE);

}

static void words(struct line *line)
{

    section_setnormal(0);

    do
    {

        struct expr expr;

        section_setdot();

        expr = expr_parse(line);

        word(&expr);

    } while (line_accept(line, ','));

    directive_checkend(line);

}

static void emitimmediate(struct expr *expr, unsigned int size)
{

    if (size == 12)
        core_errorlate("Extended precision immediates are not supported");

    if (size < 4 && expr_isconstant(expr) && !num_fits(num_extend(expr->value, 32), size * 8) && !num_fitsu(num_truncate(expr->value, 32), size * 8))
        core_errorlate("Immediate out of range");

    if (size == 1)
    {

        if (!expr_isconstant(expr))
            section_emitbyte(0);
        else
            size = 2;

    }

    section_emitexpr(expr, size, CORE_RELOC_ABSOLUTE);

}

static unsigned int isfixed(struct expr *expr)
{

    return section_islocal(expr) && !symbol_isexternal(expr->add);

}

static unsigned int targetsize(struct expr *expr, unsigned int address, unsigned int smallest)
{

    unsigned int first = core_relaxnext();
    unsigned int second = core_relaxnext();

    if (core_pass() <= 2)
    {

        if (isfixed(expr))
            return smallest;

        if (core_pass() == 2)
        {

            core_relaxsetlong(first);
            core_relaxsetlong(second);

        }

        return 4;

    }

    if (!core_relaxislong(first))
    {

        if (smallest == 1 && isfixed(expr) && section_isnear(expr, address, -128, 127))
            return 1;

        core_relaxsetlong(first);

        if (smallest == 1)
            section_setstretch(section_stretch() + 2);

    }

    if (!core_relaxislong(second))
    {

        if (isfixed(expr) && section_isnear(expr, address, -32768, 32767))
            return 2;

        core_relaxsetlong(second);
        section_setstretch(section_stretch() + 2);

    }

    return 4;

}

static unsigned int distance(struct expr *expr, unsigned int address)
{

    return num_sub(num_add(symbol_get(expr->add)->value, expr->value), num_make(address)).low;

}

static void emitrelative(struct expr *expr, unsigned int size)
{

    if (size == 2 && section_islocal(expr) && distance(expr, section_offset()) + 0x8000 > 0xFFFF)
        core_errorlate("Address out of range");

    section_emitexpr(expr, size, CORE_RELOC_BRANCH);

}

static unsigned int briefindex(struct ea *ea)
{

    return (ea->index == REG_NONE) ? 0 : (ea->index << 12) | (ea->islong << 11) | (ea->scale << 9);

}

static void emitfull(struct ea *ea, unsigned int size, unsigned int ispc)
{

    unsigned int word = 0x100 | briefindex(ea) | ((size == 4) ? 0x30 : 0x20);

    if (ea->reg == REG_NONE)
        word |= 0x80;

    if (ea->index == REG_NONE)
        word |= 0x40;

    emit(word);

    if (ispc && !expr_isconstant(&ea->expr))
        ea->expr.value = num_add(ea->expr.value, num_make(2));
    else
        ispc = 0;

    section_emitexpr(&ea->expr, size, (ispc) ? CORE_RELOC_BRANCH : CORE_RELOC_ABSOLUTE);

}

static void emitindexed(struct ea *ea)
{

    if (ea->reg != REG_NONE && ea->index != REG_NONE && expr_isconstant(&ea->expr) && num_fits(num_extend(ea->expr.value, 32), 8))
        emit(briefindex(ea) | (ea->expr.value.low & 0xFF));
    else
        emitfull(ea, (expr_isconstant(&ea->expr) && num_fits(num_extend(ea->expr.value, 32), 16)) ? 2 : 4, 0);

}

static void emitpcindexed(struct ea *ea)
{

    unsigned int address = section_offset();
    unsigned int size;

    if (expr_isconstant(&ea->expr))
    {

        emitindexed(ea);

        return;

    }

    size = targetsize(&ea->expr, address, 1);

    if (size == 1)
        emit(briefindex(ea) | (distance(&ea->expr, address) & 0xFF));
    else
        emitfull(ea, size, 1);

}

static void emitea(struct ea *ea)
{

    switch (ea->kind)
    {

    case KIND_DISPLACED:
    case KIND_SHORT:
        section_emitexpr(&ea->expr, 2, CORE_RELOC_ABSOLUTE);

        break;

    case KIND_LONG:
        section_emitexpr(&ea->expr, 4, CORE_RELOC_ABSOLUTE);

        break;

    case KIND_PCDISPLACED:
        if (expr_isconstant(&ea->expr))
            section_emitexpr(&ea->expr, 2, CORE_RELOC_ABSOLUTE);
        else
            emitrelative(&ea->expr, 2);

        break;

    case KIND_INDEXED:
        emitindexed(ea);

        break;

    case KIND_PCINDEXED:
        emitpcindexed(ea);

        break;

    case KIND_IMMEDIATE:
        emitimmediate(&ea->expr, sizebytes(instruction.size));

        break;

    }

}

static unsigned int eafield(struct ea *ea)
{

    switch (ea->kind)
    {

    case KIND_SHORT:
        return 0x38;

    case KIND_LONG:
        return 0x39;

    case KIND_PCDISPLACED:
        return 0x3A;

    case KIND_PCINDEXED:
        return 0x3B;

    case KIND_IMMEDIATE:
        return 0x3C;

    }

    return (ea->kind << 3) | ((ea->reg == REG_NONE) ? 0 : ea->reg & 7);

}

static void relaxea(struct ea *ea, unsigned int address)
{

    if (ea->kind == KIND_LONG && (ea->allowed & EA_PC) && !expr_isconstant(&ea->expr) && targetsize(&ea->expr, address, 2) == 2)
        ea->kind = KIND_PCDISPLACED;

}

static unsigned int encodesize(unsigned int flags)
{

    unsigned int size = instruction.size;

    if (flags & F_STANDARD)
        return (size == S_B) ? 0 : ((size == S_W) ? 0x40 : 0x80);

    if (flags & F_ADDRESS)
        return (size == S_L) ? 0x100 : 0;

    if (flags & F_MOVE)
        return (size == S_B) ? 0x1000 : ((size == S_W) ? 0x3000 : 0x2000);

    if (flags & F_SIGN)
        return (size == S_L) ? 0x40 : 0;

    if (flags & F_CAS)
        return (size == S_B) ? 0x200 : ((size == S_W) ? 0x400 : 0x600);

    return 0;

}

static unsigned int encodeformat(void)
{

    switch (instruction.size)
    {

    case S_S:
        return 1;

    case S_X:
        return 2;

    case S_W:
        return 4;

    case S_D:
        return 5;

    case S_B:
        return 6;

    }

    return 0;

}

static void encodebranch(unsigned int isfloat, unsigned int size)
{

    struct expr *expr = &instruction.immediate;
    unsigned int address = section_offset() + 2;
    unsigned int bytes = (size) ? sizebytes(size) : targetsize(expr, address, (isfloat) ? 2 : 1);

    if (bytes == 1)
    {

        unsigned int offset = distance(expr, address);

        if (!section_islocal(expr) || !offset || offset + 128 > 255)
            core_errorlate("Branch out of range");

        emit(instruction.insn | (offset & 0xFF));

    }

    else
    {

        if (isfloat)
            emit(instruction.insn | ((bytes == 4) ? 0x40 : 0));
        else
            emit(instruction.insn | ((bytes == 4) ? 0xFF : 0));

        emitrelative(expr, bytes);

    }

}

static void encodelist(unsigned int isfloat)
{

    unsigned int isdecrement = instruction.eas[0].kind == KIND_DECREMENT;
    unsigned int mask = instruction.list;

    if (isdecrement && instruction.isreversible)
        mask = reverse(mask, (isfloat) ? 8 : 16);

    instruction.ext |= (isfloat && !isdecrement) ? 0x1000 | mask : mask;

}

static void encode(struct template *template)
{

    unsigned int flags = template->flags;
    unsigned int hasext = flags & (F_EXT | F_LIST);
    unsigned int i;

    instruction.insn |= encodesize(flags);

    if (flags & F_LIST)
        encodelist(flags & F_EXT);

    if (flags & F_FORMAT)
        instruction.ext |= encodeformat() << 10;

    if (instruction.neas)
        relaxea(&instruction.eas[0], section_offset() + ((hasext) ? 4 : 2));

    for (i = 0; i < instruction.neas; i++)
    {

        unsigned int field = eafield(&instruction.eas[i]);

        instruction.insn |= (i && instruction.isdestination) ? ((field & 7) << 9) | ((field & 0x38) << 3) : field;

    }

    emit(instruction.insn);

    if (hasext)
        emit(instruction.ext);

    if (instruction.immediatesize)
        emitimmediate(&instruction.immediate, instruction.immediatesize);

    for (i = 0; i < instruction.neas; i++)
        emitea(&instruction.eas[i]);

    if (instruction.hastarget)
        emitrelative(&instruction.immediate, 2);

}

static unsigned int findsize(unsigned int c)
{

    unsigned int i;

    for (i = 0; sizechars[i] && (unsigned char)sizechars[i] != c; i++);

    return (sizechars[i]) ? 1 << i : 0;

}

static void assemble(struct line *line, struct token name)
{

    struct template *template;
    unsigned int start = line->offset;
    unsigned int length = name.length;
    unsigned int size = 0;

    if (length > 2 && line->data[name.start + length - 2] == '.')
    {

        size = findsize((unsigned char)line->data[name.start + length - 1]);
        length -= 2;

    }

    template = template_find(line_text(line, name), length);

    while (template && !parse(line, template, size))
    {

        line->offset = start;
        template = template_next(template);

    }

    if (template)
    {

        label();

        if (template->flags & (F_BRANCH | F_FBRANCH))
            encodebranch(template->flags & F_FBRANCH, size);
        else
            encode(template);

        section_setnormal(1);

    }

    else
    {

        core_errortoken("Invalid instruction: ", line, name);

    }

}

static void start(void)
{

    unsigned int i;

    template_setup(templates, TEMPLATES);

    nfarwords = 0;

    for (i = 1; i <= ALIGNED; i++)
        section_get(i)->align = (section_get(i)->align < 4) ? 4 : section_get(i)->align;

}

static unsigned int directive(struct line *line, struct token name)
{

    if (line_match(line, name, ".word"))
        words(line);
    else
        return 0;

    return 1;

}

static void padding(unsigned int count, unsigned int normal)
{

    section_fill(count % 2, 0);

    for (count = count / 2; count; count--)
        emit(INSN_NOP);

}

static unsigned int reloctype(unsigned int kind, unsigned int size, unsigned int modifier, unsigned int external)
{

    switch (kind)
    {

    case CORE_RELOC_ABSOLUTE:
        return (size == 4) ? RELOC_32 : ((size == 2) ? RELOC_16 : ((size == 1) ? RELOC_8 : 0));

    case CORE_RELOC_PCREL:
    case CORE_RELOC_BRANCH:
        return (size == 4) ? RELOC_PC32 : ((size == 2) ? RELOC_PC16 : ((size == 1) ? RELOC_PC8 : 0));

    }

    return 0;

}

static struct arch arch = {"m68k", 4, 0, 0, 1, 1, 0, 2, '|', ';', start, label, label, directive, assemble, padding, reloctype};

struct arch *m68k_arch(void)
{

    return &arch;

}

