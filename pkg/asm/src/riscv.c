#include <fudge.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"
#include "template.h"
#include "riscv.h"

#define TEMPLATES                       339
#define CSRS                            41
#define REGISTERS                       32
#define ROUNDINGS                       6
#define MODIFIERS                       4
#define F_64                            0x01
#define F_LI                            0x02
#define F_ADDRESS                       0x04
#define F_STORE                         0x08
#define F_CALL                          0x10
#define F_TAIL                          0x20
#define F_EXACT                         0x40
#define REG_NONE                        32
#define REG_FP                          8
#define SHIFT_RD                        7
#define SHIFT_RS1                       15
#define SHIFT_RS2                       20
#define SHIFT_RS3                       27
#define SHIFT_IMM                       20
#define INSN_NOP                        0x00000013
#define INSN_ADDI                       0x00000013
#define INSN_ADDIW                      0x0000001B
#define INSN_SLLI                       0x00001013
#define INSN_LUI                        0x00000037
#define INSN_AUIPC                      0x00000017
#define INSN_JALR                       0x00000067
#define INSN_JAL                        0x0000006F
#define INSN_INVERT                     0x00001000
#define ROUNDING_DYNAMIC                7
#define RELOC_32                        1
#define RELOC_64                        2
#define RELOC_BRANCH                    16
#define RELOC_JAL                       17
#define RELOC_CALL                      19
#define RELOC_PCRELHI20                 23
#define RELOC_PCRELLO12I                24
#define RELOC_PCRELLO12S                25
#define RELOC_HI20                      26
#define RELOC_LO12I                     27
#define RELOC_LO12S                     28
#define RELOC_ADD8                      33
#define RELOC_ADD16                     34
#define RELOC_ADD32                     35
#define RELOC_ADD64                     36
#define RELOC_SUB8                      37
#define RELOC_SUB16                     38
#define RELOC_SUB32                     39
#define RELOC_SUB64                     40
#define RELOC_NONE                      0
#define FIELD_NONE                      0
#define FIELD_LOAD                      1
#define FIELD_STORE                     2
#define FIELD_UPPER                     3
#define FIELD_BRANCH                    4
#define FIELD_JUMP                      5
#define FIELD_SYMBOL                    6
#define LABELSIZE                       5
#define BRANCH_LOWEST                   -4096
#define BRANCH_HIGHEST                  4094

struct csr
{

    char *name;
    unsigned int number;

};

struct modifier
{

    char *name;
    unsigned int upper;
    unsigned int load;
    unsigned int store;

};

struct instruction
{

    unsigned int insn;
    unsigned int field;
    unsigned int modifier;
    struct expr expr;

};

static struct template templates[TEMPLATES] = {
    {"add", "d,s,t", 0x00000033, 0},
    {"add", "d,s,j", 0x00000013, 0},
    {"sub", "d,s,t", 0x40000033, 0},
    {"sll", "d,s,t", 0x00001033, 0},
    {"sll", "d,s,>", 0x00001013, 0},
    {"slt", "d,s,t", 0x00002033, 0},
    {"slt", "d,s,j", 0x00002013, 0},
    {"sltu", "d,s,t", 0x00003033, 0},
    {"sltu", "d,s,j", 0x00003013, 0},
    {"xor", "d,s,t", 0x00004033, 0},
    {"xor", "d,s,j", 0x00004013, 0},
    {"srl", "d,s,t", 0x00005033, 0},
    {"srl", "d,s,>", 0x00005013, 0},
    {"sra", "d,s,t", 0x40005033, 0},
    {"sra", "d,s,>", 0x40005013, 0},
    {"or", "d,s,t", 0x00006033, 0},
    {"or", "d,s,j", 0x00006013, 0},
    {"and", "d,s,t", 0x00007033, 0},
    {"and", "d,s,j", 0x00007013, 0},
    {"addi", "d,s,j", 0x00000013, 0},
    {"slti", "d,s,j", 0x00002013, 0},
    {"sltiu", "d,s,j", 0x00003013, 0},
    {"xori", "d,s,j", 0x00004013, 0},
    {"ori", "d,s,j", 0x00006013, 0},
    {"andi", "d,s,j", 0x00007013, 0},
    {"slli", "d,s,>", 0x00001013, 0},
    {"srli", "d,s,>", 0x00005013, 0},
    {"srai", "d,s,>", 0x40005013, 0},
    {"addw", "d,s,t", 0x0000003B, F_64},
    {"addw", "d,s,j", 0x0000001B, F_64},
    {"subw", "d,s,t", 0x4000003B, F_64},
    {"sllw", "d,s,t", 0x0000103B, F_64},
    {"sllw", "d,s,<", 0x0000101B, F_64},
    {"srlw", "d,s,t", 0x0000503B, F_64},
    {"srlw", "d,s,<", 0x0000501B, F_64},
    {"sraw", "d,s,t", 0x4000503B, F_64},
    {"sraw", "d,s,<", 0x4000501B, F_64},
    {"addiw", "d,s,j", 0x0000001B, F_64},
    {"slliw", "d,s,<", 0x0000101B, F_64},
    {"srliw", "d,s,<", 0x0000501B, F_64},
    {"sraiw", "d,s,<", 0x4000501B, F_64},
    {"mul", "d,s,t", 0x02000033, 0},
    {"mulh", "d,s,t", 0x02001033, 0},
    {"mulhsu", "d,s,t", 0x02002033, 0},
    {"mulhu", "d,s,t", 0x02003033, 0},
    {"div", "d,s,t", 0x02004033, 0},
    {"divu", "d,s,t", 0x02005033, 0},
    {"rem", "d,s,t", 0x02006033, 0},
    {"remu", "d,s,t", 0x02007033, 0},
    {"mulw", "d,s,t", 0x0200003B, F_64},
    {"divw", "d,s,t", 0x0200403B, F_64},
    {"divuw", "d,s,t", 0x0200503B, F_64},
    {"remw", "d,s,t", 0x0200603B, F_64},
    {"remuw", "d,s,t", 0x0200703B, F_64},
    {"nop", "", 0x00000013, 0},
    {"mv", "d,s", 0x00000013, 0},
    {"not", "d,s", 0xFFF04013, 0},
    {"neg", "d,t", 0x40000033, 0},
    {"negw", "d,t", 0x4000003B, F_64},
    {"sext.w", "d,s", 0x0000001B, F_64},
    {"zext.b", "d,s", 0x0FF07013, 0},
    {"seqz", "d,s", 0x00103013, 0},
    {"snez", "d,t", 0x00003033, 0},
    {"sltz", "d,s", 0x00002033, 0},
    {"sgtz", "d,t", 0x00002033, 0},
    {"sgt", "d,t,s", 0x00002033, 0},
    {"sgtu", "d,t,s", 0x00003033, 0},
    {"move", "d,s", 0x00000013, 0},
    {"li", "d,I", 0x00000000, F_LI},
    {"lui", "d,u", 0x00000037, 0},
    {"auipc", "d,u", 0x00000017, 0},
    {"la", "d,A", 0x00000013, F_ADDRESS},
    {"lla", "d,A", 0x00000013, F_ADDRESS},
    {"lb", "d,o(s)", 0x00000003, 0},
    {"lb", "d,A", 0x00000003, F_ADDRESS},
    {"lh", "d,o(s)", 0x00001003, 0},
    {"lh", "d,A", 0x00001003, F_ADDRESS},
    {"lw", "d,o(s)", 0x00002003, 0},
    {"lw", "d,A", 0x00002003, F_ADDRESS},
    {"ld", "d,o(s)", 0x00003003, F_64},
    {"ld", "d,A", 0x00003003, F_64 | F_ADDRESS},
    {"lbu", "d,o(s)", 0x00004003, 0},
    {"lbu", "d,A", 0x00004003, F_ADDRESS},
    {"lhu", "d,o(s)", 0x00005003, 0},
    {"lhu", "d,A", 0x00005003, F_ADDRESS},
    {"lwu", "d,o(s)", 0x00006003, F_64},
    {"lwu", "d,A", 0x00006003, F_64 | F_ADDRESS},
    {"sb", "t,q(s)", 0x00000023, 0},
    {"sb", "t,A,s", 0x00000023, F_ADDRESS | F_STORE},
    {"sh", "t,q(s)", 0x00001023, 0},
    {"sh", "t,A,s", 0x00001023, F_ADDRESS | F_STORE},
    {"sw", "t,q(s)", 0x00002023, 0},
    {"sw", "t,A,s", 0x00002023, F_ADDRESS | F_STORE},
    {"sd", "t,q(s)", 0x00003023, F_64},
    {"sd", "t,A,s", 0x00003023, F_64 | F_ADDRESS | F_STORE},
    {"flw", "D,o(s)", 0x00002007, 0},
    {"flw", "D,A,s", 0x00002007, F_ADDRESS},
    {"fld", "D,o(s)", 0x00003007, 0},
    {"fld", "D,A,s", 0x00003007, F_ADDRESS},
    {"fsw", "T,q(s)", 0x00002027, 0},
    {"fsw", "T,A,s", 0x00002027, F_ADDRESS | F_STORE},
    {"fsd", "T,q(s)", 0x00003027, 0},
    {"fsd", "T,A,s", 0x00003027, F_ADDRESS | F_STORE},
    {"beq", "s,t,p", 0x00000063, 0},
    {"bne", "s,t,p", 0x00001063, 0},
    {"blt", "s,t,p", 0x00004063, 0},
    {"bge", "s,t,p", 0x00005063, 0},
    {"bltu", "s,t,p", 0x00006063, 0},
    {"bgeu", "s,t,p", 0x00007063, 0},
    {"bgt", "t,s,p", 0x00004063, 0},
    {"ble", "t,s,p", 0x00005063, 0},
    {"bgtu", "t,s,p", 0x00006063, 0},
    {"bleu", "t,s,p", 0x00007063, 0},
    {"beqz", "s,p", 0x00000063, 0},
    {"bnez", "s,p", 0x00001063, 0},
    {"bltz", "s,p", 0x00004063, 0},
    {"bgez", "s,p", 0x00005063, 0},
    {"blez", "t,p", 0x00005063, 0},
    {"bgtz", "t,p", 0x00004063, 0},
    {"j", "a", 0x0000006F, 0},
    {"jal", "d,a", 0x0000006F, 0},
    {"jal", "a", 0x000000EF, 0},
    {"jr", "s", 0x00000067, 0},
    {"jr", "o(s)", 0x00000067, 0},
    {"jr", "s,j", 0x00000067, 0},
    {"jalr", "d,s,j", 0x00000067, 0},
    {"jalr", "d,s", 0x00000067, 0},
    {"jalr", "d,o(s)", 0x00000067, 0},
    {"jalr", "s", 0x000000E7, 0},
    {"jalr", "o(s)", 0x000000E7, 0},
    {"ret", "", 0x00008067, 0},
    {"call", "c", 0x00000080, F_CALL},
    {"call", "d,c", 0x00000000, F_CALL},
    {"tail", "c", 0x00000300, F_CALL | F_TAIL},
    {"ecall", "", 0x00000073, 0},
    {"ebreak", "", 0x00100073, 0},
    {"wfi", "", 0x10500073, 0},
    {"sret", "", 0x10200073, 0},
    {"mret", "", 0x30200073, 0},
    {"unimp", "", 0xC0001073, 0},
    {"sfence.vma", "s,t", 0x12000073, 0},
    {"sfence.vma", "s", 0x12000073, 0},
    {"sfence.vma", "", 0x12000073, 0},
    {"fence", "P,Q", 0x0000000F, 0},
    {"fence", "", 0x0FF0000F, 0},
    {"fence.i", "", 0x0000100F, 0},
    {"fence.tso", "", 0x8330000F, 0},
    {"csrrw", "d,E,s", 0x00001073, 0},
    {"csrrw", "d,E,Z", 0x00005073, 0},
    {"csrrwi", "d,E,Z", 0x00005073, 0},
    {"csrrs", "d,E,s", 0x00002073, 0},
    {"csrrs", "d,E,Z", 0x00006073, 0},
    {"csrrsi", "d,E,Z", 0x00006073, 0},
    {"csrrc", "d,E,s", 0x00003073, 0},
    {"csrrc", "d,E,Z", 0x00007073, 0},
    {"csrrci", "d,E,Z", 0x00007073, 0},
    {"csrr", "d,E", 0x00002073, 0},
    {"csrw", "E,s", 0x00001073, 0},
    {"csrw", "E,Z", 0x00005073, 0},
    {"csrwi", "E,Z", 0x00005073, 0},
    {"csrs", "E,s", 0x00002073, 0},
    {"csrs", "E,Z", 0x00006073, 0},
    {"csrsi", "E,Z", 0x00006073, 0},
    {"csrc", "E,s", 0x00003073, 0},
    {"csrc", "E,Z", 0x00007073, 0},
    {"csrci", "E,Z", 0x00007073, 0},
    {"rdcycle", "d", 0xC0002073, 0},
    {"rdtime", "d", 0xC0102073, 0},
    {"rdinstret", "d", 0xC0202073, 0},
    {"rdcycleh", "d", 0xC8002073, 0},
    {"rdtimeh", "d", 0xC8102073, 0},
    {"rdinstreth", "d", 0xC8202073, 0},
    {"frcsr", "d", 0x00302073, 0},
    {"frrm", "d", 0x00202073, 0},
    {"frflags", "d", 0x00102073, 0},
    {"fscsr", "d,s", 0x00301073, 0},
    {"fscsr", "s", 0x00301073, 0},
    {"fsrm", "d,s", 0x00201073, 0},
    {"fsrm", "s", 0x00201073, 0},
    {"fsflags", "d,s", 0x00101073, 0},
    {"fsflags", "s", 0x00101073, 0},
    {"lr.w", "d,z(s)", 0x1000202F, 0},
    {"lr.w.aq", "d,z(s)", 0x1400202F, 0},
    {"lr.w.rl", "d,z(s)", 0x1200202F, 0},
    {"lr.w.aqrl", "d,z(s)", 0x1600202F, 0},
    {"sc.w", "d,t,z(s)", 0x1800202F, 0},
    {"sc.w.aq", "d,t,z(s)", 0x1C00202F, 0},
    {"sc.w.rl", "d,t,z(s)", 0x1A00202F, 0},
    {"sc.w.aqrl", "d,t,z(s)", 0x1E00202F, 0},
    {"amoswap.w", "d,t,z(s)", 0x0800202F, 0},
    {"amoswap.w.aq", "d,t,z(s)", 0x0C00202F, 0},
    {"amoswap.w.rl", "d,t,z(s)", 0x0A00202F, 0},
    {"amoswap.w.aqrl", "d,t,z(s)", 0x0E00202F, 0},
    {"amoadd.w", "d,t,z(s)", 0x0000202F, 0},
    {"amoadd.w.aq", "d,t,z(s)", 0x0400202F, 0},
    {"amoadd.w.rl", "d,t,z(s)", 0x0200202F, 0},
    {"amoadd.w.aqrl", "d,t,z(s)", 0x0600202F, 0},
    {"amoxor.w", "d,t,z(s)", 0x2000202F, 0},
    {"amoxor.w.aq", "d,t,z(s)", 0x2400202F, 0},
    {"amoxor.w.rl", "d,t,z(s)", 0x2200202F, 0},
    {"amoxor.w.aqrl", "d,t,z(s)", 0x2600202F, 0},
    {"amoand.w", "d,t,z(s)", 0x6000202F, 0},
    {"amoand.w.aq", "d,t,z(s)", 0x6400202F, 0},
    {"amoand.w.rl", "d,t,z(s)", 0x6200202F, 0},
    {"amoand.w.aqrl", "d,t,z(s)", 0x6600202F, 0},
    {"amoor.w", "d,t,z(s)", 0x4000202F, 0},
    {"amoor.w.aq", "d,t,z(s)", 0x4400202F, 0},
    {"amoor.w.rl", "d,t,z(s)", 0x4200202F, 0},
    {"amoor.w.aqrl", "d,t,z(s)", 0x4600202F, 0},
    {"amomin.w", "d,t,z(s)", 0x8000202F, 0},
    {"amomin.w.aq", "d,t,z(s)", 0x8400202F, 0},
    {"amomin.w.rl", "d,t,z(s)", 0x8200202F, 0},
    {"amomin.w.aqrl", "d,t,z(s)", 0x8600202F, 0},
    {"amomax.w", "d,t,z(s)", 0xA000202F, 0},
    {"amomax.w.aq", "d,t,z(s)", 0xA400202F, 0},
    {"amomax.w.rl", "d,t,z(s)", 0xA200202F, 0},
    {"amomax.w.aqrl", "d,t,z(s)", 0xA600202F, 0},
    {"amominu.w", "d,t,z(s)", 0xC000202F, 0},
    {"amominu.w.aq", "d,t,z(s)", 0xC400202F, 0},
    {"amominu.w.rl", "d,t,z(s)", 0xC200202F, 0},
    {"amominu.w.aqrl", "d,t,z(s)", 0xC600202F, 0},
    {"amomaxu.w", "d,t,z(s)", 0xE000202F, 0},
    {"amomaxu.w.aq", "d,t,z(s)", 0xE400202F, 0},
    {"amomaxu.w.rl", "d,t,z(s)", 0xE200202F, 0},
    {"amomaxu.w.aqrl", "d,t,z(s)", 0xE600202F, 0},
    {"lr.d", "d,z(s)", 0x1000302F, F_64},
    {"lr.d.aq", "d,z(s)", 0x1400302F, F_64},
    {"lr.d.rl", "d,z(s)", 0x1200302F, F_64},
    {"lr.d.aqrl", "d,z(s)", 0x1600302F, F_64},
    {"sc.d", "d,t,z(s)", 0x1800302F, F_64},
    {"sc.d.aq", "d,t,z(s)", 0x1C00302F, F_64},
    {"sc.d.rl", "d,t,z(s)", 0x1A00302F, F_64},
    {"sc.d.aqrl", "d,t,z(s)", 0x1E00302F, F_64},
    {"amoswap.d", "d,t,z(s)", 0x0800302F, F_64},
    {"amoswap.d.aq", "d,t,z(s)", 0x0C00302F, F_64},
    {"amoswap.d.rl", "d,t,z(s)", 0x0A00302F, F_64},
    {"amoswap.d.aqrl", "d,t,z(s)", 0x0E00302F, F_64},
    {"amoadd.d", "d,t,z(s)", 0x0000302F, F_64},
    {"amoadd.d.aq", "d,t,z(s)", 0x0400302F, F_64},
    {"amoadd.d.rl", "d,t,z(s)", 0x0200302F, F_64},
    {"amoadd.d.aqrl", "d,t,z(s)", 0x0600302F, F_64},
    {"amoxor.d", "d,t,z(s)", 0x2000302F, F_64},
    {"amoxor.d.aq", "d,t,z(s)", 0x2400302F, F_64},
    {"amoxor.d.rl", "d,t,z(s)", 0x2200302F, F_64},
    {"amoxor.d.aqrl", "d,t,z(s)", 0x2600302F, F_64},
    {"amoand.d", "d,t,z(s)", 0x6000302F, F_64},
    {"amoand.d.aq", "d,t,z(s)", 0x6400302F, F_64},
    {"amoand.d.rl", "d,t,z(s)", 0x6200302F, F_64},
    {"amoand.d.aqrl", "d,t,z(s)", 0x6600302F, F_64},
    {"amoor.d", "d,t,z(s)", 0x4000302F, F_64},
    {"amoor.d.aq", "d,t,z(s)", 0x4400302F, F_64},
    {"amoor.d.rl", "d,t,z(s)", 0x4200302F, F_64},
    {"amoor.d.aqrl", "d,t,z(s)", 0x4600302F, F_64},
    {"amomin.d", "d,t,z(s)", 0x8000302F, F_64},
    {"amomin.d.aq", "d,t,z(s)", 0x8400302F, F_64},
    {"amomin.d.rl", "d,t,z(s)", 0x8200302F, F_64},
    {"amomin.d.aqrl", "d,t,z(s)", 0x8600302F, F_64},
    {"amomax.d", "d,t,z(s)", 0xA000302F, F_64},
    {"amomax.d.aq", "d,t,z(s)", 0xA400302F, F_64},
    {"amomax.d.rl", "d,t,z(s)", 0xA200302F, F_64},
    {"amomax.d.aqrl", "d,t,z(s)", 0xA600302F, F_64},
    {"amominu.d", "d,t,z(s)", 0xC000302F, F_64},
    {"amominu.d.aq", "d,t,z(s)", 0xC400302F, F_64},
    {"amominu.d.rl", "d,t,z(s)", 0xC200302F, F_64},
    {"amominu.d.aqrl", "d,t,z(s)", 0xC600302F, F_64},
    {"amomaxu.d", "d,t,z(s)", 0xE000302F, F_64},
    {"amomaxu.d.aq", "d,t,z(s)", 0xE400302F, F_64},
    {"amomaxu.d.rl", "d,t,z(s)", 0xE200302F, F_64},
    {"amomaxu.d.aqrl", "d,t,z(s)", 0xE600302F, F_64},
    {"fadd.s", "D,S,Tm", 0x00000053, 0},
    {"fsub.s", "D,S,Tm", 0x08000053, 0},
    {"fmul.s", "D,S,Tm", 0x10000053, 0},
    {"fdiv.s", "D,S,Tm", 0x18000053, 0},
    {"fsqrt.s", "D,Sm", 0x58000053, 0},
    {"fsgnj.s", "D,S,T", 0x20000053, 0},
    {"fsgnjn.s", "D,S,T", 0x20001053, 0},
    {"fsgnjx.s", "D,S,T", 0x20002053, 0},
    {"fmv.s", "D,U", 0x20000053, 0},
    {"fneg.s", "D,U", 0x20001053, 0},
    {"fabs.s", "D,U", 0x20002053, 0},
    {"fmin.s", "D,S,T", 0x28000053, 0},
    {"fmax.s", "D,S,T", 0x28001053, 0},
    {"fle.s", "d,S,T", 0xA0000053, 0},
    {"flt.s", "d,S,T", 0xA0001053, 0},
    {"feq.s", "d,S,T", 0xA0002053, 0},
    {"fge.s", "d,T,S", 0xA0000053, 0},
    {"fgt.s", "d,T,S", 0xA0001053, 0},
    {"fclass.s", "d,S", 0xE0001053, 0},
    {"fmadd.s", "D,S,T,Rm", 0x00000043, 0},
    {"fmsub.s", "D,S,T,Rm", 0x00000047, 0},
    {"fnmsub.s", "D,S,T,Rm", 0x0000004B, 0},
    {"fnmadd.s", "D,S,T,Rm", 0x0000004F, 0},
    {"fcvt.w.s", "d,Sm", 0xC0000053, 0},
    {"fcvt.s.w", "D,sm", 0xD0000053, 0},
    {"fcvt.wu.s", "d,Sm", 0xC0100053, 0},
    {"fcvt.s.wu", "D,sm", 0xD0100053, 0},
    {"fcvt.l.s", "d,Sm", 0xC0200053, F_64},
    {"fcvt.s.l", "D,sm", 0xD0200053, F_64},
    {"fcvt.lu.s", "d,Sm", 0xC0300053, F_64},
    {"fcvt.s.lu", "D,sm", 0xD0300053, F_64},
    {"fadd.d", "D,S,Tm", 0x02000053, 0},
    {"fsub.d", "D,S,Tm", 0x0A000053, 0},
    {"fmul.d", "D,S,Tm", 0x12000053, 0},
    {"fdiv.d", "D,S,Tm", 0x1A000053, 0},
    {"fsqrt.d", "D,Sm", 0x5A000053, 0},
    {"fsgnj.d", "D,S,T", 0x22000053, 0},
    {"fsgnjn.d", "D,S,T", 0x22001053, 0},
    {"fsgnjx.d", "D,S,T", 0x22002053, 0},
    {"fmv.d", "D,U", 0x22000053, 0},
    {"fneg.d", "D,U", 0x22001053, 0},
    {"fabs.d", "D,U", 0x22002053, 0},
    {"fmin.d", "D,S,T", 0x2A000053, 0},
    {"fmax.d", "D,S,T", 0x2A001053, 0},
    {"fle.d", "d,S,T", 0xA2000053, 0},
    {"flt.d", "d,S,T", 0xA2001053, 0},
    {"feq.d", "d,S,T", 0xA2002053, 0},
    {"fge.d", "d,T,S", 0xA2000053, 0},
    {"fgt.d", "d,T,S", 0xA2001053, 0},
    {"fclass.d", "d,S", 0xE2001053, 0},
    {"fmadd.d", "D,S,T,Rm", 0x02000043, 0},
    {"fmsub.d", "D,S,T,Rm", 0x02000047, 0},
    {"fnmsub.d", "D,S,T,Rm", 0x0200004B, 0},
    {"fnmadd.d", "D,S,T,Rm", 0x0200004F, 0},
    {"fcvt.w.d", "d,Sm", 0xC2000053, 0},
    {"fcvt.d.w", "D,sm", 0xD2000053, F_EXACT},
    {"fcvt.wu.d", "d,Sm", 0xC2100053, 0},
    {"fcvt.d.wu", "D,sm", 0xD2100053, F_EXACT},
    {"fcvt.l.d", "d,Sm", 0xC2200053, F_64},
    {"fcvt.d.l", "D,sm", 0xD2200053, F_64},
    {"fcvt.lu.d", "d,Sm", 0xC2300053, F_64},
    {"fcvt.d.lu", "D,sm", 0xD2300053, F_64},
    {"fcvt.s.d", "D,Sm", 0x40100053, 0},
    {"fcvt.d.s", "D,Sm", 0x42000053, F_EXACT},
    {"fmv.x.w", "d,S", 0xE0000053, 0},
    {"fmv.x.s", "d,S", 0xE0000053, 0},
    {"fmv.w.x", "D,s", 0xF0000053, 0},
    {"fmv.s.x", "D,s", 0xF0000053, 0},
    {"fmv.x.d", "d,S", 0xE2000053, F_64},
    {"fmv.d.x", "D,s", 0xF2000053, F_64}
};

static struct csr csrs[CSRS] = {
    {"fflags", 0x001},
    {"frm", 0x002},
    {"fcsr", 0x003},
    {"sstatus", 0x100},
    {"sie", 0x104},
    {"stvec", 0x105},
    {"scounteren", 0x106},
    {"senvcfg", 0x10A},
    {"sscratch", 0x140},
    {"sepc", 0x141},
    {"scause", 0x142},
    {"stval", 0x143},
    {"sip", 0x144},
    {"stimecmp", 0x14D},
    {"stimecmph", 0x15D},
    {"satp", 0x180},
    {"mstatus", 0x300},
    {"misa", 0x301},
    {"medeleg", 0x302},
    {"mideleg", 0x303},
    {"mie", 0x304},
    {"mtvec", 0x305},
    {"mcounteren", 0x306},
    {"menvcfg", 0x30A},
    {"mscratch", 0x340},
    {"mepc", 0x341},
    {"mcause", 0x342},
    {"mtval", 0x343},
    {"mip", 0x344},
    {"pmpcfg0", 0x3A0},
    {"pmpaddr0", 0x3B0},
    {"cycle", 0xC00},
    {"time", 0xC01},
    {"instret", 0xC02},
    {"cycleh", 0xC80},
    {"timeh", 0xC81},
    {"instreth", 0xC82},
    {"mvendorid", 0xF11},
    {"marchid", 0xF12},
    {"mimpid", 0xF13},
    {"mhartid", 0xF14}
};

static struct modifier modifiers[MODIFIERS] = {
    {"hi", RELOC_HI20, 0, 0},
    {"lo", 0, RELOC_LO12I, RELOC_LO12S},
    {"pcrel_hi", RELOC_PCRELHI20, 0, 0},
    {"pcrel_lo", 0, RELOC_PCRELLO12I, RELOC_PCRELLO12S}
};

static char *integers[REGISTERS] = {
    "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
    "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
    "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
    "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"
};

static char *floats[REGISTERS] = {
    "ft0", "ft1", "ft2", "ft3", "ft4", "ft5", "ft6", "ft7",
    "fs0", "fs1", "fa0", "fa1", "fa2", "fa3", "fa4", "fa5",
    "fa6", "fa7", "fs2", "fs3", "fs4", "fs5", "fs6", "fs7",
    "fs8", "fs9", "fs10", "fs11", "ft8", "ft9", "ft10", "ft11"
};

static char *roundings[ROUNDINGS] = {"rne", "rtz", "rdn", "rup", "rmm", "dyn"};
static struct instruction instruction;

static unsigned int is64(void)
{

    return core_arch()->is64;

}

static void emit(unsigned int insn)
{

    section_emitnum(num_make(insn), 4);

}

static unsigned int numbered(struct line *line, struct token token, unsigned int prefix)
{

    char *text = line_text(line, token);

    if (token.length >= 2 && token.length <= 3 && (unsigned char)text[0] == prefix && line_isdigit(text[1]))
    {

        unsigned int number = text[1] - '0';

        if (token.length == 3)
            number = (line_isdigit(text[2])) ? number * 10 + text[2] - '0' : REG_NONE;

        if (number < REGISTERS)
            return number;

    }

    return REG_NONE;

}

static unsigned int parseregister(struct line *line, char **names, unsigned int prefix)
{

    struct token token = line_ident(line);
    unsigned int number = numbered(line, token, prefix);

    if (number == REG_NONE)
    {

        if (prefix == 'x' && line_match(line, token, "fp"))
            return REG_FP;

        for (number = 0; number < REGISTERS && !line_match(line, token, names[number]); number++);

    }

    return number;

}

static unsigned int placeregister(struct line *line, unsigned int isfloat, unsigned int shift)
{

    unsigned int number = parseregister(line, (isfloat) ? floats : integers, (isfloat) ? 'f' : 'x');

    if (number < REG_NONE)
        instruction.insn |= number << shift;

    return number < REG_NONE;

}

static unsigned int isbase(struct line *line)
{

    unsigned int saved = line->offset;
    unsigned int found = line_accept(line, '(') && parseregister(line, integers, 'x') < REG_NONE && line_accept(line, ')');

    line->offset = saved;

    return found;

}

static unsigned int parsemodifier(struct line *line)
{

    struct token token = line_ident(line);
    unsigned int i;

    for (i = 0; i < MODIFIERS; i++)
    {

        if (line_match(line, token, modifiers[i].name) && line_accept(line, '('))
        {

            instruction.expr = expr_parse(line);
            instruction.modifier = i + 1;

            return line_accept(line, ')');

        }

    }

    return 0;

}

static unsigned int parseexpr(struct line *line, unsigned int field)
{

    instruction.field = field;

    if (!line_atend(line))
    {

        if (line_accept(line, '%'))
            return parsemodifier(line);

        instruction.expr = expr_parse(line);

        return 1;

    }

    return 0;

}

static unsigned int parseoffset(struct line *line, unsigned int field)
{

    return isbase(line) || parseexpr(line, field);

}

static unsigned int parseconstant(struct line *line, unsigned int limit, unsigned int shift)
{

    struct num value = expr_parseconstant(line).value;

    if (!num_lessu(value, num_make(limit)))
        core_errorlate("Immediate out of range");

    instruction.insn |= value.low << shift;

    return 1;

}

static unsigned int parsecsr(struct line *line)
{

    line_skipspace(line);

    if (!line_isdigit(line_peek(line)))
    {

        struct token token = line_ident(line);
        unsigned int i;

        for (i = 0; i < CSRS; i++)
        {

            if (line_match(line, token, csrs[i].name))
            {

                instruction.insn |= csrs[i].number << SHIFT_IMM;

                return 1;

            }

        }

        return 0;

    }

    return parseconstant(line, 0x1000, SHIFT_IMM);

}

static unsigned int parserounding(struct line *line, unsigned int isexact)
{

    unsigned int mode = (isexact) ? 0 : ROUNDING_DYNAMIC;

    if (line_accept(line, ','))
    {

        struct token token = line_ident(line);

        for (mode = 0; mode < ROUNDINGS && !line_match(line, token, roundings[mode]); mode++);

        if (mode == ROUNDINGS)
            return 0;

        if (mode == ROUNDINGS - 1)
            mode = ROUNDING_DYNAMIC;

    }

    instruction.insn |= mode << 12;

    return 1;

}

static unsigned int parsefence(struct line *line, unsigned int shift)
{

    struct token token = line_ident(line);
    char *text = line_text(line, token);
    unsigned int i;

    for (i = 0; i < token.length; i++)
    {

        if (text[i] == 'i')
            instruction.insn |= 8 << shift;
        else if (text[i] == 'o')
            instruction.insn |= 4 << shift;
        else if (text[i] == 'r')
            instruction.insn |= 2 << shift;
        else if (text[i] == 'w')
            instruction.insn |= 1 << shift;
        else
            return 0;

    }

    return token.length > 0;

}

static unsigned int parseoperand(struct line *line, unsigned int type, unsigned int flags)
{

    switch (type)
    {

    case 'd':
        return placeregister(line, 0, SHIFT_RD);

    case 's':
        return placeregister(line, 0, SHIFT_RS1);

    case 't':
        return placeregister(line, 0, SHIFT_RS2);

    case 'D':
        return placeregister(line, 1, SHIFT_RD);

    case 'S':
        return placeregister(line, 1, SHIFT_RS1);

    case 'T':
        return placeregister(line, 1, SHIFT_RS2);

    case 'R':
        return placeregister(line, 1, SHIFT_RS3);

    case 'U':
        {

            unsigned int found = placeregister(line, 1, SHIFT_RS1);

            instruction.insn |= (instruction.insn & (0x1F << SHIFT_RS1)) << (SHIFT_RS2 - SHIFT_RS1);

            return found;

        }

    case 'j':
        return parseexpr(line, FIELD_LOAD);

    case 'o':
        return parseoffset(line, FIELD_LOAD);

    case 'q':
        return parseoffset(line, FIELD_STORE);

    case 'z':
        return isbase(line) || num_iszero(expr_parseconstant(line).value);

    case 'u':
        return parseexpr(line, FIELD_UPPER);

    case 'p':
        return parseexpr(line, FIELD_BRANCH);

    case 'a':
        return parseexpr(line, FIELD_JUMP);

    case 'A':
    case 'c':
    case 'I':
        return parseexpr(line, FIELD_SYMBOL);

    case '>':
        return parseconstant(line, (is64()) ? 64 : 32, SHIFT_IMM);

    case '<':
        return parseconstant(line, 32, SHIFT_IMM);

    case 'E':
        return parsecsr(line);

    case 'Z':
        return parseconstant(line, 32, SHIFT_RS1);

    case 'm':
        return parserounding(line, flags & F_EXACT);

    case 'P':
        return parsefence(line, 24);

    case 'Q':
        return parsefence(line, 20);

    }

    return line_accept(line, type);

}

static unsigned int parse(struct line *line, struct template *template)
{

    unsigned int i;

    instruction.insn = template->match;
    instruction.field = FIELD_NONE;
    instruction.modifier = 0;
    instruction.expr = expr_make(num_make(0));

    for (i = 0; template->args[i]; i++)
    {

        if (!parseoperand(line, template->args[i], template->flags))
            return 0;

    }

    return line_atend(line);

}

static unsigned int lower(unsigned int value, unsigned int field)
{

    return (field == FIELD_STORE) ? ((value & 0xFE0) << 20) | ((value & 0x1F) << 7) : (value & 0xFFF) << 20;

}

static void encodelower(unsigned int insn)
{

    struct expr *expr = &instruction.expr;

    if (!instruction.modifier)
    {

        if (!expr_isconstant(expr))
            core_errorlate("Immediate is not constant");

        if (!is64())
            expr->value = num_extend(expr->value, 32);

        if (!num_fits(expr->value, 12))
            core_errorlate("Immediate out of range");

        insn |= lower(expr->value.low, instruction.field);

    }

    else
    {

        struct modifier *modifier = &modifiers[instruction.modifier - 1];
        unsigned int reloc = (instruction.field == FIELD_STORE) ? modifier->store : modifier->load;

        if (reloc != RELOC_LO12I && reloc != RELOC_LO12S)
            section_emitreloc(expr, reloc, 1);
        else if (expr_isconstant(expr))
            insn |= lower(expr->value.low, instruction.field);
        else
            section_emitreloc(expr, reloc, 0);

    }

    emit(insn);

}

static void encodeupper(unsigned int insn)
{

    struct expr *expr = &instruction.expr;

    if (!instruction.modifier)
    {

        if (!expr_isconstant(expr))
            core_errorlate("Immediate is not constant");

        if (!num_fitsu(expr->value, 20))
            core_errorlate("Immediate out of range");

        insn |= expr->value.low << 12;

    }

    else
    {

        unsigned int reloc = modifiers[instruction.modifier - 1].upper;

        if (reloc == RELOC_HI20 && expr_isconstant(expr))
            insn |= (expr->value.low + 0x800) & 0xFFFFF000;
        else
            section_emitreloc(expr, reloc, 0);

    }

    emit(insn);

}

static unsigned int distance(struct expr *expr)
{

    return num_sub(num_add(symbol_get(expr->add)->value, expr->value), num_make(section_offset())).low;

}

static void encodejump(unsigned int insn)
{

    struct expr *expr = &instruction.expr;

    if (section_islocal(expr))
    {

        unsigned int offset = distance(expr);

        if ((offset + 0x100000) & 0xFFE00001)
            core_errorlate("Jump out of range");

        insn |= ((offset & 0x100000) << 11) | ((offset & 0x7FE) << 20) | ((offset & 0x800) << 9) | (offset & 0xFF000);

    }

    else
    {

        section_emitreloc(expr, RELOC_JAL, 0);

    }

    emit(insn);

}

static unsigned int isshort(unsigned int index)
{

    if (!core_relaxislong(index))
    {

        if (!section_islocal(&instruction.expr) || section_isnear(&instruction.expr, section_offset(), BRANCH_LOWEST, BRANCH_HIGHEST))
            return 1;

        if (core_pass() > 1)
        {

            core_relaxsetlong(index);
            section_setstretch(section_stretch() + 4);

        }

    }

    return 0;

}

static void encodebranch(unsigned int insn)
{

    struct expr *expr = &instruction.expr;

    if (isshort(core_relaxnext()))
    {

        if (section_islocal(expr))
        {

            unsigned int offset = distance(expr);

            if (offset & 1)
                core_errorlate("Branch to an odd address");

            insn |= ((offset & 0x1000) << 19) | ((offset & 0x7E0) << 20) | ((offset & 0x1E) << 7) | ((offset & 0x800) >> 4);

        }

        else
        {

            section_emitreloc(expr, RELOC_BRANCH, 0);

        }

        emit(insn);

    }

    else
    {

        emit((insn ^ INSN_INVERT) | (8 << 7));
        encodejump(INSN_JAL);

    }

}

static void encodeaddress(unsigned int insn, unsigned int flags)
{

    unsigned int base = (insn >> SHIFT_RS1) & 0x1F;
    unsigned int label = symbol_numericdefine("pcrel", LABELSIZE, core_pass());

    if (!base)
        base = (insn >> SHIFT_RD) & 0x1F;

    if (label)
        core_define(label, section_current(), num_make(section_offset()), 0);
    else
        core_error("Too many symbols");

    section_emitreloc(&instruction.expr, RELOC_PCRELHI20, 0);
    emit(INSN_AUIPC | (base << SHIFT_RD));

    instruction.expr = expr_make(num_make(0));
    instruction.expr.add = label;

    section_emitreloc(&instruction.expr, (flags & F_STORE) ? RELOC_PCRELLO12S : RELOC_PCRELLO12I, 1);
    emit(insn | (base << SHIFT_RS1));

}

static void encodecall(unsigned int insn, unsigned int flags)
{

    unsigned int base = insn >> SHIFT_RD;

    section_emitreloc(&instruction.expr, RELOC_CALL, 0);
    emit(INSN_AUIPC | (base << SHIFT_RD));
    emit(INSN_JALR | (base << SHIFT_RS1) | ((flags & F_TAIL) ? 0 : base << SHIFT_RD));

}

static void loadconstant(struct num value, unsigned int rd)
{

    struct num low = num_extend(value, 12);
    struct num high = num_sub(value, low);

    if (is64() && !num_fits(value, 32))
    {

        unsigned int shift = 12;

        while (!(num_shr(high, shift).low & 1))
            shift++;

        loadconstant(num_extend(num_shr(high, shift), 64 - shift), rd);
        emit(INSN_SLLI | rd << SHIFT_RD | rd << SHIFT_RS1 | shift << SHIFT_IMM);

        if (!num_iszero(low))
            emit(INSN_ADDI | rd << SHIFT_RD | rd << SHIFT_RS1 | lower(low.low, FIELD_LOAD));

    }

    else
    {

        unsigned int base = (num_iszero(high)) ? 0 : rd;

        if (base)
            emit(INSN_LUI | rd << SHIFT_RD | high.low);

        if (!num_iszero(low) || !base)
            emit(((is64()) ? INSN_ADDIW : INSN_ADDI) | rd << SHIFT_RD | base << SHIFT_RS1 | lower(low.low, FIELD_LOAD));

    }

}

static void encodeconstant(unsigned int insn)
{

    struct num value = instruction.expr.value;
    unsigned int rd = insn >> SHIFT_RD;

    if (!expr_isconstant(&instruction.expr))
        core_errorlate("Immediate is not constant");

    if (!is64())
        value = num_extend(value, 32);

    if (num_fits(value, 12))
        emit(INSN_ADDI | rd << SHIFT_RD | lower(value.low, FIELD_LOAD));
    else
        loadconstant(value, rd);

}

static void encode(struct template *template)
{

    unsigned int insn = instruction.insn;

    expr_reduce(&instruction.expr);

    switch (instruction.field)
    {

    case FIELD_LOAD:
    case FIELD_STORE:
        encodelower(insn);

        break;

    case FIELD_UPPER:
        encodeupper(insn);

        break;

    case FIELD_BRANCH:
        encodebranch(insn);

        break;

    case FIELD_JUMP:
        encodejump(insn);

        break;

    case FIELD_SYMBOL:
        if (template->flags & F_ADDRESS)
            encodeaddress(insn, template->flags);
        else if (template->flags & F_CALL)
            encodecall(insn, template->flags);
        else
            encodeconstant(insn);

        break;

    default:
        emit(insn);

        break;

    }

}

static void assemble(struct line *line, struct token name)
{

    struct template *template = template_find(line_text(line, name), name.length);
    unsigned int start = line->offset;

    while (template && ((!is64() && (template->flags & F_64)) || !parse(line, template)))
    {

        line->offset = start;
        template = template_next(template);

    }

    if (template)
    {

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

    template_setup(templates, TEMPLATES);
    section_recordalign(4);

}

static unsigned int directive(struct line *line, struct token name)
{

    if (line_match(line, name, ".option") || line_match(line, name, ".attribute"))
        line->offset = line->end;
    else
        return 0;

    return 1;

}

static void padding(unsigned int count, unsigned int normal)
{

    section_fill(count % 4, 0);

    for (count = count / 4; count; count--)
        emit(INSN_NOP);

}

static unsigned int reloctype(unsigned int kind, unsigned int size, unsigned int modifier, unsigned int external)
{

    switch (kind)
    {

    case CORE_RELOC_ABSOLUTE:
        return (size == 8) ? RELOC_64 : ((size == 4) ? RELOC_32 : 0);

    case CORE_RELOC_ADD:
        return (size == 8) ? RELOC_ADD64 : ((size == 4) ? RELOC_ADD32 : ((size == 2) ? RELOC_ADD16 : RELOC_ADD8));

    case CORE_RELOC_SUB:
        return (size == 8) ? RELOC_SUB64 : ((size == 4) ? RELOC_SUB32 : ((size == 2) ? RELOC_SUB16 : RELOC_SUB8));

    }

    return 0;

}

static struct arch arch32 = {"riscv32", 243, 0, 0, 1, 0, 1, 4, '#', ';', start, core_nothing, core_nothing, directive, assemble, padding, reloctype};
static struct arch arch64 = {"riscv64", 243, 0, 1, 1, 0, 1, 4, '#', ';', start, core_nothing, core_nothing, directive, assemble, padding, reloctype};

struct arch *riscv_arch32(void)
{

    return &arch32;

}

struct arch *riscv_arch64(void)
{

    return &arch64;

}

