#include <fudge.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"
#include "literal.h"
#include "directive.h"
#include "template.h"
#include "aarch64.h"

#define TEMPLATES                       613
#define SYSREGS                         77
#define SYSOPS                          28
#define PSTATES                         5
#define BARRIERS                        12
#define CONDITIONS                      17
#define CONDITION_AL                    14
#define SHIFTS                          4
#define EXTENDS                         8
#define ARRANGEMENTS                    8
#define F_SF                            0x0001
#define F_N                             0x0002
#define F_W                             0x0004
#define F_X                             0x0008
#define F_ROR                           0x0010
#define F_WORD                          0x0020
#define F_ANY                           0x0040
#define F_UNSCALED                      0x0080
#define F_PAIR                          0x0100
#define F_FP                            0x0200
#define F_NOSIZE                        0x0400
#define F_Q0                            0x0800
#define F_Q1                            0x1000
#define F_SAMESIZE                      0x2000
#define F_NARROW                        0x4000
#define A_SHIFT                         16
#define A_BYTES                         0x00030000
#define A_BH                            0x000F0000
#define A_BHS                           0x003F0000
#define A_HS                            0x003C0000
#define A_SD                            0x00B00000
#define A_FP                            0x00B00000
#define A_4S                            0x00200000
#define A_2D                            0x00800000
#define A_PAIR                          0x00900000
#define A_ACROSS                        0x002F0000
#define A_ALL                           0x00BF0000
#define A_MASK                          0x00FF0000
#define CLASS_NONE                      0
#define CLASS_B                         1
#define CLASS_H                         2
#define CLASS_S                         3
#define CLASS_D                         4
#define CLASS_Q                         5
#define CLASS_W                         6
#define CLASS_X                         7
#define CLASS_WSP                       8
#define CLASS_XSP                       9
#define REG_ZERO                        31
#define REG_LINK                        30
#define REG_FRAME                       29
#define ELEMENT_B                       0
#define ELEMENT_H                       1
#define ELEMENT_S                       2
#define ELEMENT_D                       3
#define ELEMENT_NONE                    4
#define LIST_MAX                        4
#define SHIFT_RD                        0
#define SHIFT_RN                        5
#define SHIFT_RA                        10
#define SHIFT_RM                        16
#define BIT_SF                          0x80000000
#define BIT_Q                           0x40000000
#define BIT_N                           0x00400000
#define INSN_NOP                        0xD503201F
#define INSN_MOVN                       0x12800000
#define INSN_MOVZ                       0x52800000
#define INSN_ORRI                       0x320003E0
#define INSN_LITERAL                    0x18000000
#define FIXUP_NONE                      0
#define FIXUP_ADD                       1
#define FIXUP_LOAD                      2
#define FIXUP_BRANCH26                  3
#define FIXUP_BRANCH19                  4
#define FIXUP_BRANCH14                  5
#define FIXUP_ADR                       6
#define FIXUP_ADRP                      7
#define FIXUP_LITERAL                   8
#define RELOC_ABS64                     257
#define RELOC_ABS32                     258
#define RELOC_ABS16                     259
#define RELOC_PREL64                    260
#define RELOC_PREL32                    261
#define RELOC_PREL16                    262
#define RELOC_LDLO19                    273
#define RELOC_ADRLO21                   274
#define RELOC_ADRHI21                   275
#define RELOC_ADDLO12                   277
#define RELOC_LDST8                     278
#define RELOC_TSTBR14                   279
#define RELOC_CONDBR19                  280
#define RELOC_JUMP26                    282
#define RELOC_CALL26                    283
#define RELOC_LDST16                    284
#define RELOC_LDST32                    285
#define RELOC_LDST64                    286
#define RELOC_LDST128                   299
#define LOADSIZES                       5

struct named
{

    char *name;
    unsigned int value;

};

struct instruction
{

    unsigned int insn;
    unsigned int flags;
    unsigned int width;
    unsigned int type;
    unsigned int transfer;
    unsigned int arrangement;
    unsigned int wide;
    unsigned int scale;
    unsigned int fixup;
    struct expr expr;

};

struct reg
{

    unsigned int class;
    unsigned int number;
    unsigned int arrangement;
    unsigned int element;

};

static struct template templates[TEMPLATES] = {
    {"add", "d,n,M", 0x0B000000, F_SF},
    {"add", "D,N,E", 0x0B200000, F_SF},
    {"add", "D,N,i", 0x11000000, F_SF},
    {"add", "V,W,X", 0x0E208400, 0},
    {"add", "1,2,3", 0x5EE08400, 0},
    {"sub", "d,n,M", 0x4B000000, F_SF},
    {"sub", "D,N,E", 0x4B200000, F_SF},
    {"sub", "D,N,i", 0x51000000, F_SF},
    {"sub", "V,W,X", 0x2E208400, 0},
    {"sub", "1,2,3", 0x7EE08400, 0},
    {"adds", "d,n,M", 0x2B000000, F_SF},
    {"adds", "d,N,E", 0x2B200000, F_SF},
    {"adds", "d,N,i", 0x31000000, F_SF},
    {"subs", "d,n,M", 0x6B000000, F_SF},
    {"subs", "d,N,E", 0x6B200000, F_SF},
    {"subs", "d,N,i", 0x71000000, F_SF},
    {"cmn", "n,M", 0x2B00001F, F_SF},
    {"cmn", "N,E", 0x2B20001F, F_SF},
    {"cmn", "N,i", 0x3100001F, F_SF},
    {"cmp", "n,M", 0x6B00001F, F_SF},
    {"cmp", "N,E", 0x6B20001F, F_SF},
    {"cmp", "N,i", 0x7100001F, F_SF},
    {"neg", "d,M", 0x4B0003E0, F_SF},
    {"neg", "V,W", 0x2E20B800, 0},
    {"neg", "1,2", 0x7EE0B800, 0},
    {"negs", "d,M", 0x6B0003E0, F_SF},
    {"adc", "d,n,m", 0x1A000000, F_SF},
    {"adcs", "d,n,m", 0x3A000000, F_SF},
    {"sbc", "d,n,m", 0x5A000000, F_SF},
    {"sbcs", "d,n,m", 0x7A000000, F_SF},
    {"ngc", "d,m", 0x5A0003E0, F_SF},
    {"ngcs", "d,m", 0x7A0003E0, F_SF},
    {"and", "d,n,M", 0x0A000000, F_SF | F_ROR},
    {"and", "D,n,I", 0x12000000, F_SF},
    {"and", "V,W,X", 0x0E201C00, F_NOSIZE | A_BYTES},
    {"orr", "d,n,M", 0x2A000000, F_SF | F_ROR},
    {"orr", "D,n,I", 0x32000000, F_SF},
    {"orr", "V,W,X", 0x0EA01C00, F_NOSIZE | A_BYTES},
    {"orr", "V,?", 0x0F001400, F_NOSIZE | A_HS},
    {"eor", "d,n,M", 0x4A000000, F_SF | F_ROR},
    {"eor", "D,n,I", 0x52000000, F_SF},
    {"eor", "V,W,X", 0x2E201C00, F_NOSIZE | A_BYTES},
    {"ands", "d,n,M", 0x6A000000, F_SF | F_ROR},
    {"ands", "d,n,I", 0x72000000, F_SF},
    {"tst", "n,M", 0x6A00001F, F_SF | F_ROR},
    {"tst", "n,I", 0x7200001F, F_SF},
    {"bic", "d,n,M", 0x0A200000, F_SF | F_ROR},
    {"bic", "V,W,X", 0x0E601C00, F_NOSIZE | A_BYTES},
    {"bic", "V,?", 0x2F001400, F_NOSIZE | A_HS},
    {"bic", "D,n,}", 0x12000000, F_SF},
    {"bics", "d,n,M", 0x6A200000, F_SF | F_ROR},
    {"orn", "d,n,M", 0x2A200000, F_SF | F_ROR},
    {"orn", "V,W,X", 0x0EE01C00, F_NOSIZE | A_BYTES},
    {"eon", "d,n,M", 0x4A200000, F_SF | F_ROR},
    {"mvn", "d,M", 0x2A2003E0, F_SF | F_ROR},
    {"mvn", "V,W", 0x2E205800, F_NOSIZE | A_BYTES},
    {"not", "V,W", 0x2E205800, F_NOSIZE | A_BYTES},
    {"bsl", "V,W,X", 0x2E601C00, F_NOSIZE | A_BYTES},
    {"bit", "V,W,X", 0x2EA01C00, F_NOSIZE | A_BYTES},
    {"bif", "V,W,X", 0x2EE01C00, F_NOSIZE | A_BYTES},
    {"mov", "d,m", 0x2A0003E0, F_SF},
    {"mov", "D,N", 0x11000000, F_SF},
    {"mov", "V,=", 0x0EA01C00, F_NOSIZE | A_BYTES},
    {"mov", "d,v", 0x0E003C00, 0},
    {"mov", "0,4", 0x6E000400, 0},
    {"mov", "0,n", 0x4E001C00, 0},
    {"mov", "+,v", 0x5E000400, 0},
    {"mov", "d,U", 0x00000000, F_SF},
    {"movn", "d,u", 0x12800000, F_SF},
    {"movz", "d,u", 0x52800000, F_SF},
    {"movk", "d,u", 0x72800000, F_SF},
    {"lsl", "d,n,m", 0x1AC02000, F_SF},
    {"lsl", "d,n,l", 0x53000000, F_SF | F_N},
    {"lsr", "d,n,m", 0x1AC02400, F_SF},
    {"lsr", "d,n,R", 0x53000000, F_SF | F_N},
    {"asr", "d,n,m", 0x1AC02800, F_SF},
    {"asr", "d,n,R", 0x13000000, F_SF | F_N},
    {"ror", "d,n,m", 0x1AC02C00, F_SF},
    {"ror", "d,e,6", 0x13800000, F_SF | F_N},
    {"lslv", "d,n,m", 0x1AC02000, F_SF},
    {"lsrv", "d,n,m", 0x1AC02400, F_SF},
    {"asrv", "d,n,m", 0x1AC02800, F_SF},
    {"rorv", "d,n,m", 0x1AC02C00, F_SF},
    {"extr", "d,n,m,6", 0x13800000, F_SF | F_N},
    {"bfi", "d,n,g", 0x33000000, F_SF | F_N},
    {"ubfiz", "d,n,g", 0x53000000, F_SF | F_N},
    {"sbfiz", "d,n,g", 0x13000000, F_SF | F_N},
    {"bfxil", "d,n,G", 0x33000000, F_SF | F_N},
    {"ubfx", "d,n,G", 0x53000000, F_SF | F_N},
    {"sbfx", "d,n,G", 0x13000000, F_SF | F_N},
    {"bfm", "d,n,q", 0x33000000, F_SF | F_N},
    {"ubfm", "d,n,q", 0x53000000, F_SF | F_N},
    {"sbfm", "d,n,q", 0x13000000, F_SF | F_N},
    {"bfc", "d,g", 0x330003E0, F_SF | F_N},
    {"sxtb", "d,w", 0x13001C00, F_SF | F_N},
    {"sxth", "d,w", 0x13003C00, F_SF | F_N},
    {"sxtw", "d,w", 0x13007C00, F_SF | F_N | F_X},
    {"uxtb", "d,w", 0x53001C00, 0},
    {"uxth", "d,w", 0x53003C00, 0},
    {"uxtw", "d,r", 0x2A0003E0, 0},
    {"csel", "d,n,m,C", 0x1A800000, F_SF},
    {"csinc", "d,n,m,C", 0x1A800400, F_SF},
    {"csinv", "d,n,m,C", 0x5A800000, F_SF},
    {"csneg", "d,n,m,C", 0x5A800400, F_SF},
    {"cset", "d,K", 0x1A9F07E0, F_SF},
    {"csetm", "d,K", 0x5A9F03E0, F_SF},
    {"cinc", "d,e,K", 0x1A800400, F_SF},
    {"cinv", "d,e,K", 0x5A800000, F_SF},
    {"cneg", "d,e,K", 0x5A800400, F_SF},
    {"ccmn", "n,m,z,C", 0x3A400000, F_SF},
    {"ccmn", "n,5,z,C", 0x3A400800, F_SF},
    {"ccmp", "n,m,z,C", 0x7A400000, F_SF},
    {"ccmp", "n,5,z,C", 0x7A400800, F_SF},
    {"madd", "d,n,m,a", 0x1B000000, F_SF},
    {"msub", "d,n,m,a", 0x1B008000, F_SF},
    {"mul", "d,n,m", 0x1B007C00, F_SF},
    {"mul", "V,W,X", 0x0E209C00, A_BHS},
    {"mul", "V,W,j", 0x0F008000, A_HS},
    {"mneg", "d,n,m", 0x1B00FC00, F_SF},
    {"smaddl", "d,w,r,a", 0x9B200000, F_X},
    {"umaddl", "d,w,r,a", 0x9BA00000, F_X},
    {"smsubl", "d,w,r,a", 0x9B208000, F_X},
    {"umsubl", "d,w,r,a", 0x9BA08000, F_X},
    {"smnegl", "d,w,r", 0x9B20FC00, F_X},
    {"umnegl", "d,w,r", 0x9BA0FC00, F_X},
    {"smull", "d,w,r", 0x9B207C00, F_X},
    {"smull", "L,W,X", 0x0E20C000, F_Q0 | A_BHS},
    {"smull", "L,W,j", 0x0F00A000, F_Q0 | A_HS},
    {"umull", "d,w,r", 0x9BA07C00, F_X},
    {"umull", "L,W,X", 0x2E20C000, F_Q0 | A_BHS},
    {"umull", "L,W,j", 0x2F00A000, F_Q0 | A_HS},
    {"smull2", "L,W,X", 0x0E20C000, F_Q1 | A_BHS},
    {"smull2", "L,W,j", 0x0F00A000, F_Q1 | A_HS},
    {"umull2", "L,W,X", 0x2E20C000, F_Q1 | A_BHS},
    {"umull2", "L,W,j", 0x2F00A000, F_Q1 | A_HS},
    {"smulh", "d,n,m", 0x9B407C00, F_X},
    {"umulh", "d,n,m", 0x9BC07C00, F_X},
    {"udiv", "d,n,m", 0x1AC00800, F_SF},
    {"sdiv", "d,n,m", 0x1AC00C00, F_SF},
    {"clz", "d,n", 0x5AC01000, F_SF},
    {"clz", "V,W", 0x2E204800, A_BHS},
    {"cls", "d,n", 0x5AC01400, F_SF},
    {"cls", "V,W", 0x0E204800, A_BHS},
    {"rbit", "d,n", 0x5AC00000, F_SF},
    {"rbit", "V,W", 0x2E605800, F_NOSIZE | A_BYTES},
    {"rev", "d,n", 0x5AC00800, F_W},
    {"rev", "d,n", 0xDAC00C00, F_X},
    {"rev16", "d,n", 0x5AC00400, F_SF},
    {"rev16", "V,W", 0x0E201800, A_BYTES},
    {"rev32", "d,n", 0xDAC00800, F_X},
    {"rev32", "V,W", 0x2E200800, A_BH},
    {"rev64", "d,n", 0xDAC00C00, F_X},
    {"rev64", "V,W", 0x0E200800, A_BHS},
    {"b", "b", 0x14000000, 0},
    {"bl", "b", 0x94000000, 0},
    {"br", "n", 0xD61F0000, F_X},
    {"blr", "n", 0xD63F0000, F_X},
    {"ret", "", 0xD65F03C0, 0},
    {"ret", "n", 0xD65F0000, F_X},
    {"b.eq", "c", 0x54000000, 0},
    {"beq", "c", 0x54000000, 0},
    {"b.ne", "c", 0x54000001, 0},
    {"bne", "c", 0x54000001, 0},
    {"b.cs", "c", 0x54000002, 0},
    {"bcs", "c", 0x54000002, 0},
    {"b.cc", "c", 0x54000003, 0},
    {"bcc", "c", 0x54000003, 0},
    {"b.mi", "c", 0x54000004, 0},
    {"bmi", "c", 0x54000004, 0},
    {"b.pl", "c", 0x54000005, 0},
    {"bpl", "c", 0x54000005, 0},
    {"b.vs", "c", 0x54000006, 0},
    {"bvs", "c", 0x54000006, 0},
    {"b.vc", "c", 0x54000007, 0},
    {"bvc", "c", 0x54000007, 0},
    {"b.hi", "c", 0x54000008, 0},
    {"bhi", "c", 0x54000008, 0},
    {"b.ls", "c", 0x54000009, 0},
    {"bls", "c", 0x54000009, 0},
    {"b.ge", "c", 0x5400000A, 0},
    {"bge", "c", 0x5400000A, 0},
    {"b.lt", "c", 0x5400000B, 0},
    {"blt", "c", 0x5400000B, 0},
    {"b.gt", "c", 0x5400000C, 0},
    {"bgt", "c", 0x5400000C, 0},
    {"b.le", "c", 0x5400000D, 0},
    {"ble", "c", 0x5400000D, 0},
    {"b.hs", "c", 0x54000002, 0},
    {"bhs", "c", 0x54000002, 0},
    {"b.lo", "c", 0x54000003, 0},
    {"blo", "c", 0x54000003, 0},
    {"cbz", "d,c", 0x34000000, F_SF},
    {"cbnz", "d,c", 0x35000000, F_SF},
    {"tbz", "d,B,f", 0x36000000, 0},
    {"tbnz", "d,B,f", 0x37000000, 0},
    {"adr", "d,A", 0x10000000, F_X},
    {"adrp", "d,P", 0x90000000, F_X},
    {"svc", "h", 0xD4000001, 0},
    {"hvc", "h", 0xD4000002, 0},
    {"smc", "h", 0xD4000003, 0},
    {"brk", "h", 0xD4200000, 0},
    {"hlt", "h", 0xD4400000, 0},
    {"nop", "", 0xD503201F, 0},
    {"yield", "", 0xD503203F, 0},
    {"wfe", "", 0xD503205F, 0},
    {"wfi", "", 0xD503207F, 0},
    {"sev", "", 0xD503209F, 0},
    {"sevl", "", 0xD50320BF, 0},
    {"eret", "", 0xD69F03E0, 0},
    {"clrex", "", 0xD5033F5F, 0},
    {"isb", "", 0xD5033FDF, 0},
    {"isb", "o", 0xD50330DF, 0},
    {"dsb", "o", 0xD503309F, 0},
    {"dmb", "o", 0xD50330BF, 0},
    {"mrs", "d,S", 0xD5200000, F_X},
    {"msr", "S,d", 0xD5000000, F_X},
    {"msr", "p", 0xD500401F, 0},
    {"tlbi", "y", 0xD5000000, 0},
    {"ic", "y", 0xD5000000, 0},
    {"dc", "y", 0xD5000000, 0},
    {"at", "y", 0xD5000000, 0},
    {"ldr", "t,&", 0x38400000, F_ANY},
    {"str", "t,@", 0x38000000, F_ANY},
    {"ldur", "t,@", 0x38400000, F_ANY | F_UNSCALED},
    {"stur", "t,@", 0x38000000, F_ANY | F_UNSCALED},
    {"ldrb", "d,@", 0x38400000, F_W},
    {"strb", "d,@", 0x38000000, F_W},
    {"ldrh", "d,@", 0x78400000, F_W},
    {"strh", "d,@", 0x78000000, F_W},
    {"ldrsb", "d,@", 0x38C00000, F_W},
    {"ldrsb", "d,@", 0x38800000, F_X},
    {"ldrsh", "d,@", 0x78C00000, F_W},
    {"ldrsh", "d,@", 0x78800000, F_X},
    {"ldrsw", "d,@", 0xB8800000, F_X},
    {"ldurb", "d,@", 0x38400000, F_W | F_UNSCALED},
    {"sturb", "d,@", 0x38000000, F_W | F_UNSCALED},
    {"ldurh", "d,@", 0x78400000, F_W | F_UNSCALED},
    {"sturh", "d,@", 0x78000000, F_W | F_UNSCALED},
    {"ldursb", "d,@", 0x38C00000, F_W | F_UNSCALED},
    {"ldursb", "d,@", 0x38800000, F_X | F_UNSCALED},
    {"ldursh", "d,@", 0x78C00000, F_W | F_UNSCALED},
    {"ldursh", "d,@", 0x78800000, F_X | F_UNSCALED},
    {"ldursw", "d,@", 0xB8800000, F_X | F_UNSCALED},
    {"ldp", "t,T,@", 0x28400000, F_ANY | F_PAIR},
    {"stp", "t,T,@", 0x28000000, F_ANY | F_PAIR},
    {"ldpsw", "d,T,@", 0x68400000, F_X | F_PAIR},
    {"ldnp", "t,T,@", 0x28400000, F_ANY | F_PAIR | F_UNSCALED},
    {"stnp", "t,T,@", 0x28000000, F_ANY | F_PAIR | F_UNSCALED},
    {"ldxr", "d,Y", 0x885F7C00, F_WORD},
    {"ldxrb", "d,Y", 0x085F7C00, F_W},
    {"ldxrh", "d,Y", 0x485F7C00, F_W},
    {"ldaxr", "d,Y", 0x885FFC00, F_WORD},
    {"ldaxrb", "d,Y", 0x085FFC00, F_W},
    {"ldaxrh", "d,Y", 0x485FFC00, F_W},
    {"ldar", "d,Y", 0x88DFFC00, F_WORD},
    {"ldarb", "d,Y", 0x08DFFC00, F_W},
    {"ldarh", "d,Y", 0x48DFFC00, F_W},
    {"stlr", "d,Y", 0x889FFC00, F_WORD},
    {"stlrb", "d,Y", 0x089FFC00, F_W},
    {"stlrh", "d,Y", 0x489FFC00, F_W},
    {"stxr", "r,d,Y", 0x88007C00, F_WORD},
    {"stxrb", "r,d,Y", 0x08007C00, F_W},
    {"stxrh", "r,d,Y", 0x48007C00, F_W},
    {"stlxr", "r,d,Y", 0x8800FC00, F_WORD},
    {"stlxrb", "r,d,Y", 0x0800FC00, F_W},
    {"stlxrh", "r,d,Y", 0x4800FC00, F_W},
    {"fadd", "F,H,J", 0x1E202800, 0},
    {"fadd", "V,W,X", 0x0E20D400, F_FP},
    {"fsub", "F,H,J", 0x1E203800, 0},
    {"fsub", "V,W,X", 0x0EA0D400, F_FP},
    {"fdiv", "F,H,J", 0x1E201800, 0},
    {"fdiv", "V,W,X", 0x2E20FC00, F_FP},
    {"fmax", "F,H,J", 0x1E204800, 0},
    {"fmax", "V,W,X", 0x0E20F400, F_FP},
    {"fmin", "F,H,J", 0x1E205800, 0},
    {"fmin", "V,W,X", 0x0EA0F400, F_FP},
    {"fmaxnm", "F,H,J", 0x1E206800, 0},
    {"fmaxnm", "V,W,X", 0x0E20C400, F_FP},
    {"fminnm", "F,H,J", 0x1E207800, 0},
    {"fminnm", "V,W,X", 0x0EA0C400, F_FP},
    {"fmul", "F,H,J", 0x1E200800, 0},
    {"fmul", "V,W,X", 0x2E20DC00, F_FP},
    {"fmul", "V,W,j", 0x0F809000, F_FP},
    {"fmul", "F,H,j", 0x5F809000, 0},
    {"fnmul", "F,H,J", 0x1E208800, 0},
    {"fabd", "F,H,J", 0x7EA0D400, 0},
    {"fabd", "V,W,X", 0x2EA0D400, F_FP},
    {"fmla", "V,W,X", 0x0E20CC00, F_FP},
    {"fmla", "V,W,j", 0x0F801000, F_FP},
    {"fmla", "F,H,j", 0x5F801000, 0},
    {"fmls", "V,W,X", 0x0EA0CC00, F_FP},
    {"fmls", "V,W,j", 0x0F805000, F_FP},
    {"fmls", "F,H,j", 0x5F805000, 0},
    {"fmadd", "F,H,J,Z", 0x1F000000, 0},
    {"fmsub", "F,H,J,Z", 0x1F008000, 0},
    {"fnmadd", "F,H,J,Z", 0x1F200000, 0},
    {"fnmsub", "F,H,J,Z", 0x1F208000, 0},
    {"fabs", "F,H", 0x1E20C000, 0},
    {"fabs", "V,W", 0x0EA0F800, F_FP},
    {"fneg", "F,H", 0x1E214000, 0},
    {"fneg", "V,W", 0x2EA0F800, F_FP},
    {"fsqrt", "F,H", 0x1E21C000, 0},
    {"fsqrt", "V,W", 0x2EA1F800, F_FP},
    {"frintn", "F,H", 0x1E244000, 0},
    {"frintn", "V,W", 0x0E218800, F_FP},
    {"frintp", "F,H", 0x1E24C000, 0},
    {"frintp", "V,W", 0x0EA18800, F_FP},
    {"frintm", "F,H", 0x1E254000, 0},
    {"frintm", "V,W", 0x0E219800, F_FP},
    {"frintz", "F,H", 0x1E25C000, 0},
    {"frintz", "V,W", 0x0EA19800, F_FP},
    {"frinta", "F,H", 0x1E264000, 0},
    {"frinta", "V,W", 0x2E218800, F_FP},
    {"frintx", "F,H", 0x1E274000, 0},
    {"frintx", "V,W", 0x2E219800, F_FP},
    {"frinti", "F,H", 0x1E27C000, 0},
    {"frinti", "V,W", 0x2EA19800, F_FP},
    {"fcmp", "H,J", 0x1E202000, 0},
    {"fcmp", "H,9", 0x1E202008, 0},
    {"fcmpe", "H,J", 0x1E202010, 0},
    {"fcmpe", "H,9", 0x1E202018, 0},
    {"fccmp", "H,J,z,C", 0x1E200400, 0},
    {"fccmpe", "H,J,z,C", 0x1E200410, 0},
    {"fcsel", "F,H,J,C", 0x1E200C00, 0},
    {"fcvt", "x,H", 0x1E224000, 0},
    {"scvtf", "F,n", 0x1E220000, F_SF},
    {"scvtf", "F,H", 0x5E21D800, 0},
    {"scvtf", "V,W", 0x0E21D800, F_FP},
    {"scvtf", "F,n,>", 0x1E020000, F_SF},
    {"scvtf", "V,W,8", 0x0F00E400, F_NOSIZE | A_SD},
    {"scvtf", "F,H,8", 0x5F00E400, F_NOSIZE},
    {"ucvtf", "F,n", 0x1E230000, F_SF},
    {"ucvtf", "F,H", 0x7E21D800, 0},
    {"ucvtf", "V,W", 0x2E21D800, F_FP},
    {"ucvtf", "F,n,>", 0x1E030000, F_SF},
    {"ucvtf", "V,W,8", 0x2F00E400, F_NOSIZE | A_SD},
    {"ucvtf", "F,H,8", 0x7F00E400, F_NOSIZE},
    {"fcvtns", "d,H", 0x1E200000, F_SF},
    {"fcvtns", "F,H", 0x5E21A800, 0},
    {"fcvtns", "V,W", 0x0E21A800, F_FP},
    {"fcvtnu", "d,H", 0x1E210000, F_SF},
    {"fcvtnu", "F,H", 0x7E21A800, 0},
    {"fcvtnu", "V,W", 0x2E21A800, F_FP},
    {"fcvtas", "d,H", 0x1E240000, F_SF},
    {"fcvtas", "F,H", 0x5E21C800, 0},
    {"fcvtas", "V,W", 0x0E21C800, F_FP},
    {"fcvtau", "d,H", 0x1E250000, F_SF},
    {"fcvtau", "F,H", 0x7E21C800, 0},
    {"fcvtau", "V,W", 0x2E21C800, F_FP},
    {"fcvtps", "d,H", 0x1E280000, F_SF},
    {"fcvtps", "F,H", 0x5EA1A800, 0},
    {"fcvtps", "V,W", 0x0EA1A800, F_FP},
    {"fcvtpu", "d,H", 0x1E290000, F_SF},
    {"fcvtpu", "F,H", 0x7EA1A800, 0},
    {"fcvtpu", "V,W", 0x2EA1A800, F_FP},
    {"fcvtms", "d,H", 0x1E300000, F_SF},
    {"fcvtms", "F,H", 0x5E21B800, 0},
    {"fcvtms", "V,W", 0x0E21B800, F_FP},
    {"fcvtmu", "d,H", 0x1E310000, F_SF},
    {"fcvtmu", "F,H", 0x7E21B800, 0},
    {"fcvtmu", "V,W", 0x2E21B800, F_FP},
    {"fcvtzs", "d,H", 0x1E380000, F_SF},
    {"fcvtzs", "F,H", 0x5EA1B800, 0},
    {"fcvtzs", "V,W", 0x0EA1B800, F_FP},
    {"fcvtzs", "d,H,>", 0x1E180000, F_SF},
    {"fcvtzs", "V,W,8", 0x0F00FC00, F_NOSIZE | A_SD},
    {"fcvtzs", "F,H,8", 0x5F00FC00, F_NOSIZE},
    {"fcvtzu", "d,H", 0x1E390000, F_SF},
    {"fcvtzu", "F,H", 0x7EA1B800, 0},
    {"fcvtzu", "V,W", 0x2EA1B800, F_FP},
    {"fcvtzu", "d,H,>", 0x1E190000, F_SF},
    {"fcvtzu", "V,W,8", 0x2F00FC00, F_NOSIZE | A_SD},
    {"fcvtzu", "F,H,8", 0x7F00FC00, F_NOSIZE},
    {"fmov", "F,H", 0x1E204000, 0},
    {"fmov", "F,n", 0x1E270000, F_SF | F_SAMESIZE},
    {"fmov", "d,H", 0x1E260000, F_SF | F_SAMESIZE},
    {"fmov", "d,)", 0x9EAE0000, F_X},
    {"fmov", "(,n", 0x9EAF0000, F_X},
    {"fmov", "F,;", 0x1E201000, 0},
    {"fmov", "V,!", 0x0F00F400, F_NOSIZE | A_FP},
    {"fcvtl", "L,W", 0x0E217800, F_NARROW | F_Q0 | A_HS},
    {"fcvtl2", "L,W", 0x0E217800, F_NARROW | F_Q1 | A_HS},
    {"fcvtn", "V,Q", 0x0E216800, F_NARROW | F_Q0 | A_HS},
    {"fcvtn2", "V,Q", 0x0E216800, F_NARROW | F_Q1 | A_HS},
    {"fcmeq", "V,W,X", 0x0E20E400, F_FP},
    {"fcmeq", "F,H,J", 0x5E20E400, 0},
    {"fcmeq", "V,W,9", 0x0EA0D800, F_FP},
    {"fcmeq", "F,H,9", 0x5EA0D800, 0},
    {"fcmge", "V,W,X", 0x2E20E400, F_FP},
    {"fcmge", "F,H,J", 0x7E20E400, 0},
    {"fcmge", "V,W,9", 0x2EA0C800, F_FP},
    {"fcmge", "F,H,9", 0x7EA0C800, 0},
    {"fcmgt", "V,W,X", 0x2EA0E400, F_FP},
    {"fcmgt", "F,H,J", 0x7EA0E400, 0},
    {"fcmgt", "V,W,9", 0x0EA0C800, F_FP},
    {"fcmgt", "F,H,9", 0x5EA0C800, 0},
    {"fcmle", "V,W,9", 0x2EA0D800, F_FP},
    {"fcmle", "F,H,9", 0x7EA0D800, 0},
    {"fcmlt", "V,W,9", 0x0EA0E800, F_FP},
    {"fcmlt", "F,H,9", 0x5EA0E800, 0},
    {"faddp", "V,W,X", 0x2E20D400, F_FP},
    {"faddp", "*,W", 0x7E30D800, F_FP | A_PAIR},
    {"fmaxp", "V,W,X", 0x2E20F400, F_FP},
    {"fmaxp", "*,W", 0x7E30F800, F_FP | A_PAIR},
    {"fminp", "V,W,X", 0x2EA0F400, F_FP},
    {"fminp", "*,W", 0x7EB0F800, F_FP | A_PAIR},
    {"fmaxnmp", "V,W,X", 0x2E20C400, F_FP},
    {"fmaxnmp", "*,W", 0x7E30C800, F_FP | A_PAIR},
    {"fminnmp", "V,W,X", 0x2EA0C400, F_FP},
    {"fminnmp", "*,W", 0x7EB0C800, F_FP | A_PAIR},
    {"fmaxv", "*,W", 0x2E30F800, F_FP | A_4S},
    {"fminv", "*,W", 0x2EB0F800, F_FP | A_4S},
    {"fmaxnmv", "*,W", 0x2E30C800, F_FP | A_4S},
    {"fminnmv", "*,W", 0x2EB0C800, F_FP | A_4S},
    {"mla", "V,W,X", 0x0E209400, A_BHS},
    {"mla", "V,W,j", 0x2F000000, A_HS},
    {"mls", "V,W,X", 0x2E209400, A_BHS},
    {"mls", "V,W,j", 0x2F004000, A_HS},
    {"smax", "V,W,X", 0x0E206400, A_BHS},
    {"smin", "V,W,X", 0x0E206C00, A_BHS},
    {"umax", "V,W,X", 0x2E206400, A_BHS},
    {"umin", "V,W,X", 0x2E206C00, A_BHS},
    {"smaxp", "V,W,X", 0x0E20A400, A_BHS},
    {"sminp", "V,W,X", 0x0E20AC00, A_BHS},
    {"umaxp", "V,W,X", 0x2E20A400, A_BHS},
    {"uminp", "V,W,X", 0x2E20AC00, A_BHS},
    {"sabd", "V,W,X", 0x0E207400, A_BHS},
    {"uabd", "V,W,X", 0x2E207400, A_BHS},
    {"saba", "V,W,X", 0x0E207C00, A_BHS},
    {"uaba", "V,W,X", 0x2E207C00, A_BHS},
    {"shadd", "V,W,X", 0x0E200400, A_BHS},
    {"uhadd", "V,W,X", 0x2E200400, A_BHS},
    {"srhadd", "V,W,X", 0x0E201400, A_BHS},
    {"urhadd", "V,W,X", 0x2E201400, A_BHS},
    {"shsub", "V,W,X", 0x0E202400, A_BHS},
    {"uhsub", "V,W,X", 0x2E202400, A_BHS},
    {"sqadd", "V,W,X", 0x0E200C00, 0},
    {"uqadd", "V,W,X", 0x2E200C00, 0},
    {"sqsub", "V,W,X", 0x0E202C00, 0},
    {"uqsub", "V,W,X", 0x2E202C00, 0},
    {"zip1", "V,W,X", 0x0E003800, 0},
    {"zip2", "V,W,X", 0x0E007800, 0},
    {"uzp1", "V,W,X", 0x0E001800, 0},
    {"uzp2", "V,W,X", 0x0E005800, 0},
    {"trn1", "V,W,X", 0x0E002800, 0},
    {"trn2", "V,W,X", 0x0E006800, 0},
    {"addp", "V,W,X", 0x0E20BC00, 0},
    {"addp", "*,W", 0x5EF1B800, F_NOSIZE | A_2D},
    {"sshl", "V,W,X", 0x0E204400, 0},
    {"sshl", "1,2,3", 0x5EE04400, 0},
    {"ushl", "V,W,X", 0x2E204400, 0},
    {"ushl", "1,2,3", 0x7EE04400, 0},
    {"cmtst", "V,W,X", 0x0E208C00, 0},
    {"cmtst", "1,2,3", 0x5EE08C00, 0},
    {"cmhi", "V,W,X", 0x2E203400, 0},
    {"cmhi", "1,2,3", 0x7EE03400, 0},
    {"cmhs", "V,W,X", 0x2E203C00, 0},
    {"cmhs", "1,2,3", 0x7EE03C00, 0},
    {"cmeq", "V,W,X", 0x2E208C00, 0},
    {"cmeq", "1,2,3", 0x7EE08C00, 0},
    {"cmeq", "V,W,9", 0x0E209800, 0},
    {"cmeq", "1,2,9", 0x5EE09800, 0},
    {"cmge", "V,W,X", 0x0E203C00, 0},
    {"cmge", "1,2,3", 0x5EE03C00, 0},
    {"cmge", "V,W,9", 0x2E208800, 0},
    {"cmge", "1,2,9", 0x7EE08800, 0},
    {"cmgt", "V,W,X", 0x0E203400, 0},
    {"cmgt", "1,2,3", 0x5EE03400, 0},
    {"cmgt", "V,W,9", 0x0E208800, 0},
    {"cmgt", "1,2,9", 0x5EE08800, 0},
    {"cmle", "V,W,9", 0x2E209800, 0},
    {"cmle", "1,2,9", 0x7EE09800, 0},
    {"cmlt", "V,W,9", 0x0E20A800, 0},
    {"cmlt", "1,2,9", 0x5EE0A800, 0},
    {"saddl", "L,W,X", 0x0E200000, F_Q0 | A_BHS},
    {"saddl2", "L,W,X", 0x0E200000, F_Q1 | A_BHS},
    {"uaddl", "L,W,X", 0x2E200000, F_Q0 | A_BHS},
    {"uaddl2", "L,W,X", 0x2E200000, F_Q1 | A_BHS},
    {"ssubl", "L,W,X", 0x0E202000, F_Q0 | A_BHS},
    {"ssubl2", "L,W,X", 0x0E202000, F_Q1 | A_BHS},
    {"usubl", "L,W,X", 0x2E202000, F_Q0 | A_BHS},
    {"usubl2", "L,W,X", 0x2E202000, F_Q1 | A_BHS},
    {"sabdl", "L,W,X", 0x0E207000, F_Q0 | A_BHS},
    {"sabdl2", "L,W,X", 0x0E207000, F_Q1 | A_BHS},
    {"uabdl", "L,W,X", 0x2E207000, F_Q0 | A_BHS},
    {"uabdl2", "L,W,X", 0x2E207000, F_Q1 | A_BHS},
    {"sabal", "L,W,X", 0x0E205000, F_Q0 | A_BHS},
    {"sabal2", "L,W,X", 0x0E205000, F_Q1 | A_BHS},
    {"uabal", "L,W,X", 0x2E205000, F_Q0 | A_BHS},
    {"uabal2", "L,W,X", 0x2E205000, F_Q1 | A_BHS},
    {"smlal", "L,W,X", 0x0E208000, F_Q0 | A_BHS},
    {"smlal", "L,W,j", 0x0F002000, F_Q0 | A_HS},
    {"smlal2", "L,W,X", 0x0E208000, F_Q1 | A_BHS},
    {"smlal2", "L,W,j", 0x0F002000, F_Q1 | A_HS},
    {"umlal", "L,W,X", 0x2E208000, F_Q0 | A_BHS},
    {"umlal", "L,W,j", 0x2F002000, F_Q0 | A_HS},
    {"umlal2", "L,W,X", 0x2E208000, F_Q1 | A_BHS},
    {"umlal2", "L,W,j", 0x2F002000, F_Q1 | A_HS},
    {"smlsl", "L,W,X", 0x0E20A000, F_Q0 | A_BHS},
    {"smlsl", "L,W,j", 0x0F006000, F_Q0 | A_HS},
    {"smlsl2", "L,W,X", 0x0E20A000, F_Q1 | A_BHS},
    {"smlsl2", "L,W,j", 0x0F006000, F_Q1 | A_HS},
    {"umlsl", "L,W,X", 0x2E20A000, F_Q0 | A_BHS},
    {"umlsl", "L,W,j", 0x2F006000, F_Q0 | A_HS},
    {"umlsl2", "L,W,X", 0x2E20A000, F_Q1 | A_BHS},
    {"umlsl2", "L,W,j", 0x2F006000, F_Q1 | A_HS},
    {"saddw", "L,Q,X", 0x0E201000, F_Q0 | A_BHS},
    {"saddw2", "L,Q,X", 0x0E201000, F_Q1 | A_BHS},
    {"uaddw", "L,Q,X", 0x2E201000, F_Q0 | A_BHS},
    {"uaddw2", "L,Q,X", 0x2E201000, F_Q1 | A_BHS},
    {"ssubw", "L,Q,X", 0x0E203000, F_Q0 | A_BHS},
    {"ssubw2", "L,Q,X", 0x0E203000, F_Q1 | A_BHS},
    {"usubw", "L,Q,X", 0x2E203000, F_Q0 | A_BHS},
    {"usubw2", "L,Q,X", 0x2E203000, F_Q1 | A_BHS},
    {"addhn", "V,Q,k", 0x0E204000, F_Q0 | A_BHS},
    {"addhn2", "V,Q,k", 0x0E204000, F_Q1 | A_BHS},
    {"raddhn", "V,Q,k", 0x2E204000, F_Q0 | A_BHS},
    {"raddhn2", "V,Q,k", 0x2E204000, F_Q1 | A_BHS},
    {"subhn", "V,Q,k", 0x0E206000, F_Q0 | A_BHS},
    {"subhn2", "V,Q,k", 0x0E206000, F_Q1 | A_BHS},
    {"rsubhn", "V,Q,k", 0x2E206000, F_Q0 | A_BHS},
    {"rsubhn2", "V,Q,k", 0x2E206000, F_Q1 | A_BHS},
    {"abs", "V,W", 0x0E20B800, 0},
    {"abs", "1,2", 0x5EE0B800, 0},
    {"cnt", "V,W", 0x0E205800, A_BYTES},
    {"xtn", "V,Q", 0x0E212800, F_Q0 | A_BHS},
    {"xtn2", "V,Q", 0x0E212800, F_Q1 | A_BHS},
    {"sqxtn", "V,Q", 0x0E214800, F_Q0 | A_BHS},
    {"sqxtn2", "V,Q", 0x0E214800, F_Q1 | A_BHS},
    {"uqxtn", "V,Q", 0x2E214800, F_Q0 | A_BHS},
    {"uqxtn2", "V,Q", 0x2E214800, F_Q1 | A_BHS},
    {"sqxtun", "V,Q", 0x2E212800, F_Q0 | A_BHS},
    {"sqxtun2", "V,Q", 0x2E212800, F_Q1 | A_BHS},
    {"sxtl", "L,W`", 0x0F00A400, F_Q0 | F_NOSIZE | A_BHS},
    {"sxtl2", "L,W`", 0x0F00A400, F_Q1 | F_NOSIZE | A_BHS},
    {"uxtl", "L,W`", 0x2F00A400, F_Q0 | F_NOSIZE | A_BHS},
    {"uxtl2", "L,W`", 0x2F00A400, F_Q1 | F_NOSIZE | A_BHS},
    {"saddlp", ":,W", 0x0E202800, A_BHS},
    {"uaddlp", ":,W", 0x2E202800, A_BHS},
    {"sadalp", ":,W", 0x0E206800, A_BHS},
    {"uadalp", ":,W", 0x2E206800, A_BHS},
    {"addv", "*,W", 0x0E31B800, A_ACROSS},
    {"smaxv", "*,W", 0x0E30A800, A_ACROSS},
    {"sminv", "*,W", 0x0E31A800, A_ACROSS},
    {"umaxv", "*,W", 0x2E30A800, A_ACROSS},
    {"uminv", "*,W", 0x2E31A800, A_ACROSS},
    {"saddlv", "/,W", 0x0E303800, A_ACROSS},
    {"uaddlv", "/,W", 0x2E303800, A_ACROSS},
    {"shl", "V,W,7", 0x0F005400, F_NOSIZE},
    {"shl", "1,2,7", 0x5F005400, F_NOSIZE},
    {"sli", "V,W,7", 0x2F005400, F_NOSIZE},
    {"sli", "1,2,7", 0x7F005400, F_NOSIZE},
    {"sshr", "V,W,8", 0x0F000400, F_NOSIZE},
    {"sshr", "1,2,8", 0x5F000400, F_NOSIZE},
    {"ushr", "V,W,8", 0x2F000400, F_NOSIZE},
    {"ushr", "1,2,8", 0x7F000400, F_NOSIZE},
    {"ssra", "V,W,8", 0x0F001400, F_NOSIZE},
    {"ssra", "1,2,8", 0x5F001400, F_NOSIZE},
    {"usra", "V,W,8", 0x2F001400, F_NOSIZE},
    {"usra", "1,2,8", 0x7F001400, F_NOSIZE},
    {"srshr", "V,W,8", 0x0F002400, F_NOSIZE},
    {"srshr", "1,2,8", 0x5F002400, F_NOSIZE},
    {"urshr", "V,W,8", 0x2F002400, F_NOSIZE},
    {"urshr", "1,2,8", 0x7F002400, F_NOSIZE},
    {"srsra", "V,W,8", 0x0F003400, F_NOSIZE},
    {"srsra", "1,2,8", 0x5F003400, F_NOSIZE},
    {"ursra", "V,W,8", 0x2F003400, F_NOSIZE},
    {"ursra", "1,2,8", 0x7F003400, F_NOSIZE},
    {"sri", "V,W,8", 0x2F004400, F_NOSIZE},
    {"sri", "1,2,8", 0x7F004400, F_NOSIZE},
    {"sshll", "L,W,7", 0x0F00A400, F_Q0 | F_NOSIZE | A_BHS},
    {"sshll2", "L,W,7", 0x0F00A400, F_Q1 | F_NOSIZE | A_BHS},
    {"ushll", "L,W,7", 0x2F00A400, F_Q0 | F_NOSIZE | A_BHS},
    {"ushll2", "L,W,7", 0x2F00A400, F_Q1 | F_NOSIZE | A_BHS},
    {"shrn", "V,Q,8", 0x0F008400, F_Q0 | F_NOSIZE | A_BHS},
    {"shrn2", "V,Q,8", 0x0F008400, F_Q1 | F_NOSIZE | A_BHS},
    {"rshrn", "V,Q,8", 0x0F008C00, F_Q0 | F_NOSIZE | A_BHS},
    {"rshrn2", "V,Q,8", 0x0F008C00, F_Q1 | F_NOSIZE | A_BHS},
    {"sqshrn", "V,Q,8", 0x0F009400, F_Q0 | F_NOSIZE | A_BHS},
    {"sqshrn2", "V,Q,8", 0x0F009400, F_Q1 | F_NOSIZE | A_BHS},
    {"uqshrn", "V,Q,8", 0x2F009400, F_Q0 | F_NOSIZE | A_BHS},
    {"uqshrn2", "V,Q,8", 0x2F009400, F_Q1 | F_NOSIZE | A_BHS},
    {"sqshrun", "V,Q,8", 0x2F008400, F_Q0 | F_NOSIZE | A_BHS},
    {"sqshrun2", "V,Q,8", 0x2F008400, F_Q1 | F_NOSIZE | A_BHS},
    {"sqrshrun", "V,Q,8", 0x2F008C00, F_Q0 | F_NOSIZE | A_BHS},
    {"sqrshrun2", "V,Q,8", 0x2F008C00, F_Q1 | F_NOSIZE | A_BHS},
    {"sqrshrn", "V,Q,8", 0x0F009C00, F_Q0 | F_NOSIZE | A_BHS},
    {"sqrshrn2", "V,Q,8", 0x0F009C00, F_Q1 | F_NOSIZE | A_BHS},
    {"uqrshrn", "V,Q,8", 0x2F009C00, F_Q0 | F_NOSIZE | A_BHS},
    {"uqrshrn2", "V,Q,8", 0x2F009C00, F_Q1 | F_NOSIZE | A_BHS},
    {"dup", "V,%", 0x0E000C00, F_NOSIZE},
    {"dup", "V,v", 0x0E000400, F_NOSIZE},
    {"dup", "+,v", 0x5E000400, 0},
    {"umov", "d,v", 0x0E003C00, 0},
    {"smov", "d,v", 0x0E002C00, 0},
    {"ins", "0,4", 0x6E000400, 0},
    {"ins", "0,n", 0x4E001C00, 0},
    {"ext", "V,W,X,|", 0x2E000000, F_NOSIZE | A_BYTES},
    {"tbl", "V,{,X", 0x0E000000, F_NOSIZE | A_BYTES},
    {"tbx", "V,{,X", 0x0E001000, F_NOSIZE | A_BYTES},
    {"movi", "V,~", 0x6F00E400, F_NOSIZE | A_2D},
    {"movi", "V,?", 0x0F000400, F_NOSIZE | A_BHS},
    {"movi", "1,~", 0x2F00E400, 0},
    {"mvni", "V,?", 0x2F000400, F_NOSIZE | A_HS},
    {"ld1", "<,^", 0x0C400000, 0},
    {"st1", "<,^", 0x0C000000, 0},
    {"ld2", "$,^", 0x0C408000, 0},
    {"st2", "$,^", 0x0C008000, 0},
    {"ld3", "$,^", 0x0C404000, 0},
    {"st3", "$,^", 0x0C004000, 0},
    {"ld4", "$,^", 0x0C400000, 0},
    {"st4", "$,^", 0x0C000000, 0},
    {"ld1r", "$,^", 0x0D40C000, 0}
};

static struct named sysregs[SYSREGS] = {
    {"midr_el1", 0xC000},
    {"mpidr_el1", 0xC005},
    {"id_aa64pfr0_el1", 0xC020},
    {"id_aa64isar0_el1", 0xC030},
    {"id_aa64mmfr0_el1", 0xC038},
    {"id_aa64mmfr1_el1", 0xC039},
    {"sctlr_el1", 0xC080},
    {"actlr_el1", 0xC081},
    {"cpacr_el1", 0xC082},
    {"ttbr0_el1", 0xC100},
    {"ttbr1_el1", 0xC101},
    {"tcr_el1", 0xC102},
    {"spsr_el1", 0xC200},
    {"elr_el1", 0xC201},
    {"sp_el0", 0xC208},
    {"spsel", 0xC210},
    {"currentel", 0xC212},
    {"afsr0_el1", 0xC288},
    {"afsr1_el1", 0xC289},
    {"esr_el1", 0xC290},
    {"far_el1", 0xC300},
    {"par_el1", 0xC3A0},
    {"mair_el1", 0xC510},
    {"amair_el1", 0xC518},
    {"vbar_el1", 0xC600},
    {"isr_el1", 0xC608},
    {"contextidr_el1", 0xC681},
    {"tpidr_el1", 0xC684},
    {"cntkctl_el1", 0xC708},
    {"ctr_el0", 0xD801},
    {"dczid_el0", 0xD807},
    {"nzcv", 0xDA10},
    {"daif", 0xDA11},
    {"fpcr", 0xDA20},
    {"fpsr", 0xDA21},
    {"pmcr_el0", 0xDCE0},
    {"pmccntr_el0", 0xDCE8},
    {"tpidr_el0", 0xDE82},
    {"tpidrro_el0", 0xDE83},
    {"cntfrq_el0", 0xDF00},
    {"cntpct_el0", 0xDF01},
    {"cntvct_el0", 0xDF02},
    {"cntp_tval_el0", 0xDF10},
    {"cntp_ctl_el0", 0xDF11},
    {"cntp_cval_el0", 0xDF12},
    {"cntv_tval_el0", 0xDF18},
    {"cntv_ctl_el0", 0xDF19},
    {"cntv_cval_el0", 0xDF1A},
    {"vpidr_el2", 0xE000},
    {"vmpidr_el2", 0xE005},
    {"sctlr_el2", 0xE080},
    {"hcr_el2", 0xE088},
    {"mdcr_el2", 0xE089},
    {"cptr_el2", 0xE08A},
    {"hstr_el2", 0xE08B},
    {"ttbr0_el2", 0xE100},
    {"tcr_el2", 0xE102},
    {"vttbr_el2", 0xE108},
    {"vtcr_el2", 0xE10A},
    {"spsr_el2", 0xE200},
    {"elr_el2", 0xE201},
    {"sp_el1", 0xE208},
    {"esr_el2", 0xE290},
    {"far_el2", 0xE300},
    {"mair_el2", 0xE510},
    {"vbar_el2", 0xE600},
    {"cnthctl_el2", 0xE708},
    {"cntvoff_el2", 0xE703},
    {"sctlr_el3", 0xF080},
    {"scr_el3", 0xF088},
    {"spsr_el3", 0xF200},
    {"elr_el3", 0xF201},
    {"icc_pmr_el1", 0xC230},
    {"icc_iar1_el1", 0xC660},
    {"icc_eoir1_el1", 0xC661},
    {"icc_sre_el1", 0xC665},
    {"icc_igrpen1_el1", 0xC667}
};

static struct named sysops[SYSOPS] = {
    {"vmalle1", 0x4438},
    {"vae1", 0x4439},
    {"aside1", 0x443A},
    {"vaae1", 0x443B},
    {"vale1", 0x443D},
    {"vmalle1is", 0x4418},
    {"vae1is", 0x4419},
    {"aside1is", 0x441A},
    {"vaae1is", 0x441B},
    {"vale1is", 0x441D},
    {"alle1", 0x643C},
    {"alle2", 0x6438},
    {"vmalls12e1", 0x643E},
    {"iallu", 0x43A8},
    {"ialluis", 0x4388},
    {"ivau", 0x5BA9},
    {"ivac", 0x43B1},
    {"isw", 0x43B2},
    {"csw", 0x43D2},
    {"cisw", 0x43F2},
    {"zva", 0x5BA1},
    {"cvac", 0x5BD1},
    {"cvau", 0x5BD9},
    {"civac", 0x5BF1},
    {"s1e1r", 0x43C0},
    {"s1e1w", 0x43C1},
    {"s1e0r", 0x43C2},
    {"s1e0w", 0x43C3}
};

static struct named pstates[PSTATES] = {
    {"spsel", 0x00A0},
    {"daifset", 0x300C0},
    {"daifclr", 0x300E0},
    {"uao", 0x0060},
    {"pan", 0x0080}
};

static struct named barriers[BARRIERS] = {
    {"oshld", 1},
    {"oshst", 2},
    {"osh", 3},
    {"nshld", 5},
    {"nshst", 6},
    {"nsh", 7},
    {"ishld", 9},
    {"ishst", 10},
    {"ish", 11},
    {"ld", 13},
    {"st", 14},
    {"sy", 15}
};

static struct named conditions[CONDITIONS] = {
    {"eq", 0},
    {"ne", 1},
    {"cs", 2},
    {"hs", 2},
    {"cc", 3},
    {"lo", 3},
    {"mi", 4},
    {"pl", 5},
    {"vs", 6},
    {"vc", 7},
    {"hi", 8},
    {"ls", 9},
    {"ge", 10},
    {"lt", 11},
    {"gt", 12},
    {"le", 13},
    {"al", CONDITION_AL}
};

static char *shifts[SHIFTS] = {"lsl", "lsr", "asr", "ror"};
static char *extends[EXTENDS] = {"uxtb", "uxth", "uxtw", "uxtx", "sxtb", "sxth", "sxtw", "sxtx"};
static char *arrangements[ARRANGEMENTS] = {"8b", "16b", "4h", "8h", "2s", "4s", "1d", "2d"};
static unsigned int loadrelocs[LOADSIZES] = {RELOC_LDST8, RELOC_LDST16, RELOC_LDST32, RELOC_LDST64, RELOC_LDST128};
static struct instruction instruction;

static unsigned int findnamed(struct line *line, struct token token, struct named *named, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count && !line_match(line, token, named[i].name); i++);

    return i;

}

static unsigned int findname(struct line *line, struct token token, char **names, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count && !line_match(line, token, names[i]); i++);

    return i;

}

static unsigned int acceptword(struct line *line, char *word)
{

    unsigned int saved = line->offset;

    if (!line_match(line, line_ident(line), word))
    {

        line->offset = saved;

        return 0;

    }

    return 1;

}

static unsigned int parseindex(struct line *line, unsigned int limit)
{

    if (line_accept(line, '['))
    {

        unsigned int index = expr_parseconstant(line).value.low;

        if (index < limit && line_accept(line, ']'))
            return index;

    }

    return limit;

}

static unsigned int readnumber(struct line *line, struct token token, unsigned int from)
{

    unsigned int number = 0;
    unsigned int i;

    for (i = from; i < token.length && i < from + 2; i++)
    {

        unsigned int c = (unsigned char)line->data[token.start + i];

        if (!line_isdigit(c))
            return REG_ZERO + 1;

        number = number * 10 + c - '0';

    }

    return (i > from && i == token.length) ? number : REG_ZERO + 1;

}

static unsigned int classof(unsigned int c)
{

    switch (c)
    {

    case 'b':
        return CLASS_B;

    case 'h':
        return CLASS_H;

    case 's':
        return CLASS_S;

    case 'd':
        return CLASS_D;

    case 'q':
        return CLASS_Q;

    case 'w':
        return CLASS_W;

    case 'x':
        return CLASS_X;

    }

    return CLASS_NONE;

}

static void setreg(struct reg *reg, unsigned int class, unsigned int number)
{

    reg->class = class;
    reg->number = number;

}

static unsigned int parsereg(struct line *line, struct reg *reg)
{

    struct token token = line_ident(line);

    setreg(reg, CLASS_NONE, 0);

    if (token.length)
    {

        unsigned int class = classof((unsigned char)line->data[token.start]);
        unsigned int number = readnumber(line, token, 1);

        if (class && number <= REG_ZERO && (number < REG_ZERO || class < CLASS_W))
            setreg(reg, class, number);
        else if (line_match(line, token, "sp"))
            setreg(reg, CLASS_XSP, REG_ZERO);
        else if (line_match(line, token, "wsp"))
            setreg(reg, CLASS_WSP, REG_ZERO);
        else if (line_match(line, token, "xzr"))
            setreg(reg, CLASS_X, REG_ZERO);
        else if (line_match(line, token, "wzr"))
            setreg(reg, CLASS_W, REG_ZERO);
        else if (line_match(line, token, "lr"))
            setreg(reg, CLASS_X, REG_LINK);
        else if (line_match(line, token, "fp"))
            setreg(reg, CLASS_X, REG_FRAME);

    }

    return reg->class;

}

static unsigned int parsevector(struct line *line, struct reg *reg)
{

    struct token token = line_ident(line);
    struct token number;
    unsigned int i;

    for (i = 0; i < token.length && line->data[token.start + i] != '.'; i++);

    if (i < token.length && line->data[token.start] == 'v')
    {

        number.start = token.start;
        number.length = i;
        reg->number = readnumber(line, number, 1);
        reg->element = ELEMENT_NONE;
        token.start += i + 1;
        token.length -= i + 1;
        reg->arrangement = findname(line, token, arrangements, ARRANGEMENTS) + 1;

        if (reg->arrangement > ARRANGEMENTS && token.length == 1)
            reg->element = classof((unsigned char)line->data[token.start]) - CLASS_B;

        return reg->number <= REG_ZERO && (reg->arrangement <= ARRANGEMENTS || reg->element < ELEMENT_NONE);

    }

    return 0;

}

static unsigned int elementof(unsigned int arrangement)
{

    return (arrangement - 1) / 2;

}

static unsigned int isquad(unsigned int arrangement)
{

    return (arrangement - 1) % 2;

}

static unsigned int placegeneral(struct line *line, unsigned int shift, unsigned int stack, unsigned int width)
{

    struct reg reg;

    if (parsereg(line, &reg) >= CLASS_W)
    {

        unsigned int regwidth = (reg.class == CLASS_X || reg.class == CLASS_XSP) ? 64 : 32;

        if ((stack) ? (reg.number == REG_ZERO && reg.class < CLASS_WSP) : reg.class >= CLASS_WSP)
            return 0;

        if (!width)
        {

            if (!instruction.width)
                instruction.width = regwidth;

            width = instruction.width;

        }

        instruction.insn |= reg.number << shift;

        return regwidth == width;

    }

    return 0;

}

static unsigned int placefloat(struct line *line, unsigned int shift)
{

    struct reg reg;

    if (parsereg(line, &reg) >= CLASS_H && reg.class <= CLASS_D)
    {

        if (!instruction.type)
            instruction.type = reg.class;

        instruction.insn |= reg.number << shift;

        return instruction.type == reg.class;

    }

    return 0;

}

static unsigned int placescalar(struct line *line, unsigned int shift, unsigned int class)
{

    struct reg reg;
    unsigned int found = parsereg(line, &reg) == class;

    instruction.insn |= reg.number << shift;

    return found;

}

static unsigned int setarrangement(unsigned int arrangement)
{

    if (!instruction.arrangement)
        instruction.arrangement = arrangement;

    return arrangement <= ARRANGEMENTS && instruction.arrangement == arrangement;

}

static unsigned int placevector(struct line *line, unsigned int shift)
{

    struct reg reg;

    if (parsevector(line, &reg))
    {

        instruction.insn |= reg.number << shift;

        return setarrangement(reg.arrangement);

    }

    return 0;

}

static unsigned int placewide(struct line *line, unsigned int shift)
{

    struct reg reg;

    if (parsevector(line, &reg))
    {

        if (!instruction.wide)
            instruction.wide = reg.arrangement;

        instruction.insn |= reg.number << shift;

        return reg.arrangement <= ARRANGEMENTS && instruction.wide == reg.arrangement;

    }

    return 0;

}

static unsigned int placelane(struct line *line, unsigned int shift, unsigned int issource)
{

    struct reg reg;

    if (parsevector(line, &reg) && reg.element < ELEMENT_NONE)
    {

        unsigned int limit = 16 >> reg.element;
        unsigned int lane = parseindex(line, limit);

        instruction.insn |= reg.number << shift;

        if (!issource)
        {

            instruction.scale = reg.element;
            instruction.insn |= (((lane << 1) | 1) << reg.element) << SHIFT_RM;

        }

        else
        {

            if (instruction.scale != reg.element)
                return 0;

            instruction.insn |= (lane << reg.element) << 11;

        }

        return lane < limit;

    }

    return 0;

}

static unsigned int placeindexed(struct line *line)
{

    unsigned int element = (instruction.arrangement) ? elementof(instruction.arrangement) : instruction.type - CLASS_B;
    struct reg reg;

    if (parsevector(line, &reg) && reg.element == element && element)
    {

        unsigned int lane = parseindex(line, 16 >> element) << (element - 1);

        instruction.insn |= (reg.number << SHIFT_RM) | ((lane & 4) << 9) | ((lane & 2) << 20) | ((lane & 1) << 20);

        return lane < 8 && (element > ELEMENT_H || reg.number < 16);

    }

    return 0;

}

static unsigned int placelist(struct line *line, unsigned int shift)
{

    unsigned int count = 0;
    unsigned int first = 0;
    struct reg reg;

    if (!line_accept(line, '{'))
        return 0;

    do
    {

        if (!parsevector(line, &reg) || (reg.arrangement <= ARRANGEMENTS && !setarrangement(reg.arrangement)))
            return 0;

        if (!count)
            first = reg.number;

        if (reg.number != (first + count) % 32)
            return 0;

        count++;

        if (line_accept(line, '-'))
        {

            if (!parsevector(line, &reg) || !setarrangement(reg.arrangement))
                return 0;

            count = (reg.number - first) % 32 + 1;

        }

    } while (line_accept(line, ','));

    instruction.insn |= first << shift;
    instruction.scale = (reg.arrangement > ARRANGEMENTS) ? reg.element : ELEMENT_NONE;

    return (line_accept(line, '}') && count <= LIST_MAX) ? count : 0;

}

static unsigned int listopcode(unsigned int count)
{

    switch (count)
    {

    case 1:
        return 0x7000;

    case 2:
        return 0xA000;

    case 3:
        return 0x6000;

    }

    return 0x2000;

}

static unsigned int structcount(unsigned int opcode)
{

    switch (opcode)
    {

    case 0x8000:
        return 2;

    case 0x4000:
        return 3;

    case 0x0000:
        return 4;

    }

    return 1;

}

static unsigned int setlane(struct line *line, unsigned int element)
{

    unsigned int limit = 16 >> element;
    unsigned int lane = parseindex(line, limit);

    if (lane < limit)
    {

        unsigned int bits = lane << element;

        instruction.insn |= 0x01000000 | ((bits & 8) << 27) | ((bits & 7) << 10);
        instruction.scale = 0;

        if (element == ELEMENT_H)
            instruction.insn |= 0x4000;
        else if (element == ELEMENT_S)
            instruction.insn |= 0x8000;
        else if (element == ELEMENT_D)
            instruction.insn |= 0x8400;

    }

    return lane < limit;

}

static unsigned int parselist(struct line *line, unsigned int plain)
{

    unsigned int count = placelist(line, SHIFT_RD);

    if (count)
    {

        if (instruction.scale < ELEMENT_NONE)
            return plain && count == 1 && setlane(line, instruction.scale);

        if (!plain && count != structcount(instruction.insn & 0xF000))
            return 0;

        instruction.insn |= ((plain) ? listopcode(count) : 0) | (elementof(instruction.arrangement) << 10);

    }

    return count;

}

static unsigned int parsetable(struct line *line)
{

    unsigned int arrangement = instruction.arrangement;
    unsigned int count;

    instruction.arrangement = 0;
    count = placelist(line, SHIFT_RN);

    if (count)
    {

        unsigned int found = instruction.arrangement == 2;

        instruction.insn |= (count - 1) << 13;
        instruction.arrangement = arrangement;

        return found;

    }

    return 0;

}

static unsigned int isregister(struct line *line)
{

    unsigned int saved = line->offset;
    struct reg reg;
    unsigned int found;

    line_skipspace(line);

    found = line_isidentstart(line_peek(line)) && (parsereg(line, &reg) || (line->offset = saved, parsevector(line, &reg)));
    line->offset = saved;

    return found;

}

static unsigned int parseexpr(struct line *line)
{

    line_accept(line, '#');

    if (!line_atend(line) && !isregister(line))
    {

        instruction.expr = expr_parse(line);

        expr_reduce(&instruction.expr);

        return 1;

    }

    return 0;

}

static unsigned int parseconstant(struct line *line)
{

    if (parseexpr(line))
    {

        if (!expr_isconstant(&instruction.expr))
            core_errorlate("Immediate is not constant");

        return 1;

    }

    return 0;

}

static unsigned int parsefield(struct line *line, unsigned int limit)
{

    if (parseconstant(line))
    {

        if (!num_lessu(instruction.expr.value, num_make(limit)))
            core_errorlate("Immediate out of range");

        return instruction.expr.value.low & (limit - 1);

    }

    return limit;

}

static unsigned int placefield(struct line *line, unsigned int limit, unsigned int shift)
{

    unsigned int value = parsefield(line, limit);

    if (value < limit)
        instruction.insn |= value << shift;

    return value < limit;

}

static unsigned int parselow(struct line *line, unsigned int fixup)
{

    unsigned int saved = line->offset;

    line_accept(line, '#');

    if (line_accept(line, ':'))
    {

        struct token token = line_ident(line);

        if (line_match(line, token, "lo12") && line_accept(line, ':'))
        {

            instruction.expr = expr_parse(line);
            instruction.fixup = fixup;

            return 1;

        }

        core_errortoken("Unsupported relocation modifier: ", line, token);

    }

    line->offset = saved;

    return 0;

}

static unsigned int parsearithmetic(struct line *line)
{

    if (!parselow(line, FIXUP_ADD))
    {

        if (parseconstant(line))
        {

            struct num value = instruction.expr.value;
            unsigned int shift = 0;

            if (line_accept(line, ','))
            {

                if (!acceptword(line, "lsl"))
                    return 0;

                value = num_shl(value, parsefield(line, 16));

            }

            if (instruction.width == 32)
                value = num_extend(value, 32);

            if (num_isnegative(value))
            {

                value = num_neg(value);
                instruction.insn ^= 0x40000000;

            }

            if (!num_fitsu(value, 12) && !(value.low & 0xFFF))
            {

                value = num_shr(value, 12);
                shift = 1;

            }

            if (!num_fitsu(value, 12))
                core_errorlate("Immediate out of range");

            instruction.insn |= (shift << 22) | ((value.low & 0xFFF) << 10);

        }

        else
        {

            return 0;

        }

    }

    return 1;

}

static unsigned int parseshifted(struct line *line)
{

    if (placegeneral(line, SHIFT_RM, 0, 0))
    {

        if (line_accept(line, ','))
        {

            unsigned int type = findname(line, line_ident(line), shifts, SHIFTS);

            if (type == SHIFTS || (type == SHIFTS - 1 && !(instruction.flags & F_ROR)))
                return 0;

            instruction.insn |= type << 22;

            return placefield(line, instruction.width, 10);

        }

        return 1;

    }

    return 0;

}

static unsigned int parseextended(struct line *line)
{

    struct reg reg;
    unsigned int option = (instruction.width == 64) ? 3 : 2;
    unsigned int found = 1;

    if (parsereg(line, &reg) != CLASS_W && reg.class != CLASS_X)
        return 0;

    if (line_accept(line, ','))
    {

        struct token token = line_ident(line);
        unsigned int extend = findname(line, token, extends, EXTENDS);

        if (extend < EXTENDS)
            option = extend;
        else if (!line_match(line, token, "lsl"))
            return 0;

        if (!line_atend(line))
            found = placefield(line, 8, 10);

    }

    instruction.insn |= (reg.number << SHIFT_RM) | (option << 13);

    return found && (reg.class == CLASS_X) == (option % 4 == 3);

}

static unsigned int placemasked(struct num value)
{

    struct num ones = num_not(num_make(0));
    unsigned int size = 64;
    unsigned int rotate = 0;
    unsigned int count = 0;
    unsigned int edges = 0;
    unsigned int i;

    if (instruction.width == 32)
    {

        value = num_truncate(value, 32);
        value = num_or(value, num_shl(value, 32));

    }

    if (num_iszero(value) || num_equal(value, ones))
        return 0;

    while (size > 2 && num_equal(num_truncate(value, size / 2), num_truncate(num_shr(value, size / 2), size / 2)))
        size /= 2;

    for (i = 0; i < size; i++)
    {

        unsigned int bit = num_shr(value, i).low & 1;
        unsigned int before = num_shr(value, (i + size - 1) % size).low & 1;

        count += bit;

        if (bit && !before)
        {

            edges++;
            rotate = i;

        }

    }

    if (edges == 1)
    {

        if (size == 64)
            instruction.insn |= BIT_N;
        else
            instruction.insn |= (~(size * 2 - 1) & 0x3F) << 10;

        instruction.insn |= (((size - rotate) % size) << 16) | ((count - 1) << 10);

    }

    return edges == 1;

}

static unsigned int placechunk(struct num value)
{

    unsigned int shift;

    for (shift = 0; shift < instruction.width; shift += 16)
    {

        struct num chunk = num_shr(value, shift);

        if (num_fitsu(chunk, 16) && num_equal(num_shl(chunk, shift), value))
        {

            instruction.insn |= (chunk.low << SHIFT_RN) | (shift << 17);

            return 1;

        }

    }

    return 0;

}

static unsigned int placeconstant(struct num value)
{

    struct num inverted = num_not(value);
    unsigned int rd = instruction.insn & 0x1F;

    if (instruction.width == 32)
    {

        value = num_truncate(value, 32);
        inverted = num_truncate(inverted, 32);

    }

    instruction.insn = INSN_MOVZ | rd;

    if (placechunk(value))
        return 1;

    instruction.insn = INSN_MOVN | rd;

    if (placechunk(inverted))
        return 1;

    instruction.insn = INSN_ORRI | rd;

    return placemasked(value);

}

static unsigned int parsemove(struct line *line)
{

    if (parseconstant(line))
    {

        if (!placeconstant(instruction.expr.value))
            core_errorlate("Immediate cannot be moved by one instruction");

        return 1;

    }

    return 0;

}

static unsigned int parsemask(struct line *line, unsigned int inverted)
{

    if (parseconstant(line))
    {

        if (!placemasked((inverted) ? num_not(instruction.expr.value) : instruction.expr.value))
            core_errorlate("Immediate is not a bitmask");

        return 1;

    }

    return 0;

}

static unsigned int parsewide(struct line *line)
{

    if (placefield(line, 0x10000, SHIFT_RN))
    {

        if (line_accept(line, ','))
        {

            unsigned int shift;

            if (!acceptword(line, "lsl"))
                return 0;

            shift = parsefield(line, instruction.width);
            instruction.insn |= (shift / 16) << 21;

            return shift < instruction.width && !(shift % 16);

        }

        return 1;

    }

    return 0;

}

static void placebits(unsigned int rotate, unsigned int last)
{

    instruction.insn |= ((rotate % instruction.width) << 16) | (last << 10);

}

static unsigned int parsebits(struct line *line, unsigned int type)
{

    unsigned int width = instruction.width;
    unsigned int first = parsefield(line, width);

    if (first < width)
    {

        unsigned int second;

        if (type == 'l')
            placebits(width - first, width - 1 - first);
        else if (type == 'R')
            placebits(first, width - 1);

        if (type == 'l' || type == 'R')
            return 1;

        if (!line_accept(line, ','))
            return 0;

        second = parsefield(line, 128);

        if (type != 'q' && (!second || first + second > width))
            core_errorlate("Immediate out of range");

        if (type == 'g')
            placebits(width - first, (second - 1) % width);
        else if (type == 'G')
            placebits(first, (first + second - 1) % width);
        else
            placebits(first, second % width);

        return second < 128;

    }

    return 0;

}

static unsigned int parsecondition(struct line *line, unsigned int inverted)
{

    unsigned int i = findnamed(line, line_ident(line), conditions, CONDITIONS);

    if (i < CONDITIONS)
        instruction.insn |= (conditions[i].value ^ inverted) << 12;

    return i < CONDITIONS;

}

static unsigned int parsetarget(struct line *line, unsigned int fixup)
{

    instruction.fixup = fixup;

    return parseexpr(line);

}

static unsigned int parsebit(struct line *line)
{

    unsigned int bit = parsefield(line, instruction.width);

    if (bit < instruction.width)
        instruction.insn |= ((bit & 31) << 19) | ((bit >> 5) << 31);

    return bit < instruction.width;

}

static unsigned int readgeneric(struct line *line, struct token token)
{

    unsigned int fields[5];
    unsigned int nfields = 0;
    unsigned int i;

    for (i = 0; i < token.length; i++)
    {

        unsigned int c = (unsigned char)line->data[token.start + i];

        if (line_isdigit(c))
        {

            if (!nfields)
                return 0;

            fields[nfields - 1] = fields[nfields - 1] * 10 + c - '0';

        }

        else if (c == 's' || c == '_')
        {

            if (c == 's' || nfields)
            {

                if (nfields == 5)
                    return 0;

                fields[nfields++] = 0;

            }

        }

        else if (c != 'c')
        {

            return 0;

        }

    }

    return (nfields == 5) ? ((fields[0] & 3) << 14) | ((fields[1] & 7) << 11) | ((fields[2] & 15) << 7) | ((fields[3] & 15) << 3) | (fields[4] & 7) : 0;

}

static unsigned int parsesystem(struct line *line)
{

    struct token token = line_ident(line);
    unsigned int i = findnamed(line, token, sysregs, SYSREGS);
    unsigned int value = (i < SYSREGS) ? sysregs[i].value : readgeneric(line, token);

    instruction.insn |= value << SHIFT_RN;

    return value;

}

static unsigned int parsepstate(struct line *line)
{

    unsigned int i = findnamed(line, line_ident(line), pstates, PSTATES);

    if (i < PSTATES && line_accept(line, ','))
    {

        instruction.insn |= pstates[i].value;

        return placefield(line, 16, 8);

    }

    return 0;

}

static unsigned int parsebarrier(struct line *line)
{

    line_skipspace(line);

    if (line_isidentstart(line_peek(line)))
    {

        unsigned int i = findnamed(line, line_ident(line), barriers, BARRIERS);

        if (i < BARRIERS)
            instruction.insn |= barriers[i].value << 8;

        return i < BARRIERS;

    }

    return placefield(line, 16, 8);

}

static unsigned int parseoperation(struct line *line)
{

    unsigned int i = findnamed(line, line_ident(line), sysops, SYSOPS);

    if (i < SYSOPS)
    {

        instruction.insn |= sysops[i].value << SHIFT_RN;

        if (line_accept(line, ','))
            return placegeneral(line, SHIFT_RD, 0, 64);

        instruction.insn |= REG_ZERO;

        return 1;

    }

    return 0;

}

static unsigned int parsebase(struct line *line)
{

    return line_accept(line, '[') && placegeneral(line, SHIFT_RN, 1, 64);

}

static unsigned int parseplain(struct line *line)
{

    if (parsebase(line))
    {

        if (line_accept(line, ',') && parsefield(line, 1))
            return 0;

        return line_accept(line, ']');

    }

    return 0;

}

static unsigned int placetransfer(struct line *line)
{

    struct reg reg;

    if (parsereg(line, &reg) && reg.class <= CLASS_X)
    {

        instruction.transfer = reg.class;
        instruction.insn |= reg.number;
        instruction.scale = (reg.class >= CLASS_W) ? reg.class - CLASS_W + ELEMENT_S : reg.class - CLASS_B;

        if (instruction.flags & F_PAIR)
        {

            if (reg.class < CLASS_W)
                instruction.insn |= 0x04000000 | ((instruction.scale - ELEMENT_S) << 30);
            else
                instruction.insn |= (instruction.scale - ELEMENT_S) << 31;

            return instruction.scale >= ELEMENT_S;

        }

        if (reg.class < CLASS_W)
            instruction.insn |= 0x04000000;

        instruction.insn |= (reg.class == CLASS_Q) ? 0x00800000 : instruction.scale << 30;

        return 1;

    }

    return 0;

}

static unsigned int placesecond(struct line *line)
{

    struct reg reg;
    unsigned int class = (instruction.transfer) ? instruction.transfer : CLASS_X;

    parsereg(line, &reg);

    instruction.insn |= reg.number << SHIFT_RA;

    return reg.class == class;

}

static unsigned int placepair(struct num value, unsigned int mode)
{

    unsigned int scale = (instruction.transfer) ? instruction.scale : ELEMENT_S;
    struct num scaled = num_extend(num_shr(value, scale), 64 - scale);

    if (!num_equal(num_shl(scaled, scale), value) || !num_fits(scaled, 7))
        core_errorlate("Offset out of range");

    instruction.insn |= (scaled.low & 0x7F) << 15;

    if (!(instruction.flags & F_UNSCALED))
        instruction.insn |= (mode) ? ((mode == 1) ? 0x00800000 : 0x01800000) : 0x01000000;

    return 1;

}

static unsigned int placeoffset(struct num value, unsigned int mode)
{

    unsigned int scale;

    if (instruction.flags & F_PAIR)
        return placepair(value, mode);

    scale = (instruction.transfer) ? instruction.scale : instruction.insn >> 30;

    if (mode && (instruction.flags & F_UNSCALED))
        return 0;

    if (!mode && !(instruction.flags & F_UNSCALED) && num_fitsu(value, 12 + scale) && !(value.low & ((1 << scale) - 1)))
    {

        instruction.insn |= 0x01000000 | ((value.low >> scale) << 10);

    }

    else
    {

        if (!num_fits(value, 9))
            core_errorlate("Offset out of range");

        instruction.insn |= ((value.low & 0x1FF) << 12) | ((mode) ? ((mode == 1) ? 0x400 : 0xC00) : 0);

    }

    return 1;

}

static unsigned int parseregoffset(struct line *line)
{

    unsigned int scale = (instruction.transfer) ? instruction.scale : instruction.insn >> 30;
    unsigned int option = 3;
    struct reg reg;

    if ((instruction.flags & (F_PAIR | F_UNSCALED)) || (parsereg(line, &reg) != CLASS_W && reg.class != CLASS_X))
        return 0;

    if (line_accept(line, ','))
    {

        struct token token = line_ident(line);
        unsigned int extend = findname(line, token, extends, EXTENDS);

        if (extend < EXTENDS)
            option = extend;
        else if (!line_match(line, token, "lsl"))
            return 0;

        line_skipspace(line);

        if (line_peek(line) != ']')
        {

            unsigned int amount = parsefield(line, 8);

            if (amount && amount != scale)
                core_errorlate("Shift does not match the access size");

            if (amount || !scale)
                instruction.insn |= 0x1000;

        }

    }

    instruction.insn |= 0x00200800 | (reg.number << SHIFT_RM) | (option << 13);

    return (reg.class == CLASS_X) == (option % 4 == 3) && line_accept(line, ']');

}

static unsigned int parseaddress(struct line *line)
{

    if (parsebase(line))
    {

        if (!line_accept(line, ']'))
        {

            if (!line_accept(line, ','))
                return 0;

            if (!isregister(line))
            {

                if (parselow(line, FIXUP_LOAD))
                {

                    instruction.insn |= 0x01000000;

                    return !(instruction.flags & (F_PAIR | F_UNSCALED)) && line_accept(line, ']');

                }

                return parseconstant(line) && line_accept(line, ']') && placeoffset(instruction.expr.value, (line_accept(line, '!')) ? 2 : 0);

            }

            return parseregoffset(line);

        }

        if (line_accept(line, ','))
            return parseconstant(line) && placeoffset(instruction.expr.value, 1);

        return placeoffset(num_make(0), 0);

    }

    return 0;

}

static unsigned int parseliteral(struct line *line)
{

    unsigned int saved = line->offset;
    unsigned int class = instruction.transfer;

    line_skipspace(line);

    if (line_peek(line) == '[')
        return parseaddress(line);

    if (class >= CLASS_S)
    {

        unsigned int size = 1 << instruction.scale;
        unsigned int rd = instruction.insn & 0x1F;
        unsigned int base = (class < CLASS_W) ? 0x1C000000 | ((class - CLASS_S) << 30) : INSN_LITERAL | ((class - CLASS_W) << 30);

        instruction.fixup = FIXUP_LITERAL;

        if (line_accept(line, '='))
        {

            if (!parseexpr(line) || class == CLASS_Q)
                return 0;

            instruction.expr.add = literal_add(&instruction.expr, size);
            instruction.expr.sub = 0;
            instruction.expr.value = num_make(0);
            instruction.insn = base | rd;

            return 1;

        }

        instruction.insn = base | rd;

        return parseexpr(line);

    }

    line->offset = saved;

    return 0;

}

static unsigned int parsestructure(struct line *line)
{

    if (parsebase(line) && line_accept(line, ']'))
    {

        if (line_accept(line, ','))
        {

            unsigned int rm = REG_ZERO;

            if (isregister(line))
            {

                struct reg reg;

                if (parsereg(line, &reg) != CLASS_X)
                    return 0;

                rm = reg.number;

            }

            else if (!parseconstant(line))
            {

                return 0;

            }

            instruction.insn |= 0x00800000 | (rm << SHIFT_RM);

        }

        return 1;

    }

    return 0;

}

static unsigned int parsezero(struct line *line)
{

    struct token token;

    line_accept(line, '#');

    token = line_word(line);

    return line_match(line, token, "0") || line_match(line, token, "0.0");

}

static unsigned int isfloat(unsigned int value, struct num mantissa, int exponent)
{

    struct num left = num_shl(mantissa, 7);
    struct num right = num_shl(num_make(16 + (value & 15)), ((value >> 4) & 7) ^ 4);

    for (; exponent > 0; exponent--)
        left = num_mul(left, num_make(10));

    for (; exponent < 0; exponent++)
        right = num_mul(right, num_make(10));

    return num_equal(left, right);

}

static unsigned int parsefloat(struct line *line)
{

    struct num mantissa = num_make(0);
    unsigned int negative = 0;
    unsigned int fraction = 0;
    int exponent = 0;
    unsigned int value;

    line_accept(line, '#');

    negative = line_accept(line, '-');

    line_skipspace(line);

    while (line_isdigit(line_peek(line)) || (line_peek(line) == '.' && !fraction))
    {

        unsigned int c = line_peek(line);

        if (c != '.')
        {

            mantissa = num_add(num_mul(mantissa, num_make(10)), num_make(c - '0'));
            exponent -= fraction;

        }

        else
        {

            fraction = 1;

        }

        line->offset++;

    }

    if (line_peek(line) == 'e')
    {

        unsigned int minus;
        int power = 0;

        line->offset++;

        minus = line_accept(line, '-');

        if (!minus)
            line_accept(line, '+');

        while (line_isdigit(line_peek(line)))
        {

            power = power * 10 + line_peek(line) - '0';
            line->offset++;

        }

        exponent += (minus) ? -power : power;

    }

    for (value = 0; exponent > -16 && exponent < 16 && value < 128; value++)
    {

        if (isfloat(value, mantissa, exponent))
            return value | (negative << 7);

    }

    return 0x100;

}

static void placesplit(unsigned int value)
{

    instruction.insn |= ((value >> 5) << 16) | ((value & 0x1F) << 5);

}

static unsigned int parsescalarfloat(struct line *line)
{

    unsigned int value = parsefloat(line);

    instruction.insn |= (value & 0xFF) << 13;

    return value < 0x100;

}

static unsigned int parsevectorfloat(struct line *line)
{

    unsigned int value = parsefloat(line);

    placesplit(value & 0xFF);

    if (elementof(instruction.arrangement) == ELEMENT_D)
        instruction.insn |= 0x20000000;

    return value < 0x100;

}

static unsigned int parsemodified(struct line *line)
{

    unsigned int element = elementof(instruction.arrangement);
    unsigned int value = parsefield(line, 0x100);
    unsigned int mode = (element == ELEMENT_B) ? 14 : ((element == ELEMENT_H) ? 8 : 0);

    if (value < 0x100)
    {

        if (line_accept(line, ','))
        {

            unsigned int ones = acceptword(line, "msl");
            unsigned int shift;

            if (!ones && !acceptword(line, "lsl"))
                return 0;

            shift = parsefield(line, 32);

            if (shift % 8 || shift >= (unsigned int)(8 << element) || (ones && (element != ELEMENT_S || !shift || shift > 16)))
                return 0;

            mode = (ones) ? 11 + shift / 8 : mode | (shift / 4);

        }

        placesplit(value);

        instruction.insn |= mode << 12;

    }

    return value < 0x100;

}

static unsigned int parsebytes(struct line *line)
{

    if (parseconstant(line))
    {

        unsigned int bits = 0;
        unsigned int i;

        for (i = 0; i < 8; i++)
        {

            unsigned int byte = num_byte(instruction.expr.value, i);

            if (byte && byte != 0xFF)
                return 0;

            bits |= (byte & 1) << i;

        }

        placesplit(bits);

        return 1;

    }

    return 0;

}

static unsigned int parsevectorshift(struct line *line, unsigned int isright)
{

    unsigned int element = (instruction.arrangement) ? elementof(instruction.arrangement) : ((instruction.type) ? instruction.type - CLASS_B : ELEMENT_D);
    unsigned int size = 8 << element;
    unsigned int shift = parsefield(line, 128);

    if (shift > size || (isright) ? !shift : shift == size)
        core_errorlate("Immediate out of range");

    instruction.insn |= ((isright) ? size * 2 - shift : size + shift) << SHIFT_RM;

    return shift < 128;

}

static unsigned int parsefraction(struct line *line)
{

    unsigned int bits = parsefield(line, 128);

    if (!bits || bits > instruction.width)
        core_errorlate("Immediate out of range");

    instruction.insn |= ((64 - bits) & 0x3F) << 10;

    return bits < 128;

}

static unsigned int placeduplicate(struct line *line)
{

    unsigned int element = elementof(instruction.arrangement);

    instruction.insn |= (1 << element) << SHIFT_RM;

    return placegeneral(line, SHIFT_RN, 0, (element == ELEMENT_D) ? 64 : 32);

}

static unsigned int placeresult(struct line *line)
{

    struct reg reg;

    instruction.wide = parsereg(line, &reg);
    instruction.insn |= reg.number;

    return reg.class && reg.class <= CLASS_D;

}

static unsigned int placeboth(struct line *line, unsigned int isvector)
{

    unsigned int found = (isvector) ? placevector(line, SHIFT_RN) : placegeneral(line, SHIFT_RN, 0, 0);

    instruction.insn |= ((instruction.insn >> SHIFT_RN) & 0x1F) << SHIFT_RM;

    return found;

}

static unsigned int parsetop(struct line *line, unsigned int shift)
{

    struct reg reg;

    if (parsevector(line, &reg) && reg.element == ELEMENT_D)
    {

        instruction.insn |= reg.number << shift;

        return parseindex(line, 2) == 1;

    }

    return 0;

}

static unsigned int parseconverted(struct line *line)
{

    struct reg reg;

    if (parsereg(line, &reg) >= CLASS_H && reg.class <= CLASS_D)
    {

        instruction.insn |= reg.number | (((reg.class == CLASS_S) ? 0 : ((reg.class == CLASS_D) ? 1 : 3)) << 15);

        return 1;

    }

    return 0;

}

static unsigned int parseoperand(struct line *line, unsigned int type)
{

    switch (type)
    {

    case 'd':
        return placegeneral(line, SHIFT_RD, 0, 0);

    case 'n':
        return placegeneral(line, SHIFT_RN, 0, 0);

    case 'm':
        return placegeneral(line, SHIFT_RM, 0, 0);

    case 'a':
        return placegeneral(line, SHIFT_RA, 0, 0);

    case 'D':
        return placegeneral(line, SHIFT_RD, 1, 0);

    case 'N':
        return placegeneral(line, SHIFT_RN, 1, 0);

    case 'w':
        return placegeneral(line, SHIFT_RN, 0, 32);

    case 'r':
        return placegeneral(line, SHIFT_RM, 0, 32);

    case 'e':
        return placeboth(line, 0);

    case '=':
        return placeboth(line, 1);

    case 'M':
        return parseshifted(line);

    case 'E':
        return parseextended(line);

    case 'i':
        return parsearithmetic(line);

    case 'I':
        return parsemask(line, 0);

    case '}':
        return parsemask(line, 1);

    case 'U':
        return parsemove(line);

    case 'u':
        return parsewide(line);

    case 'h':
        return placefield(line, 0x10000, SHIFT_RN);

    case '5':
        return placefield(line, 32, SHIFT_RM);

    case '6':
        return placefield(line, instruction.width, 10);

    case 'z':
        return placefield(line, 16, 0);

    case '|':
        return placefield(line, (isquad(instruction.arrangement)) ? 16 : 8, 11);

    case 'l':
    case 'R':
    case 'g':
    case 'G':
    case 'q':
        return parsebits(line, type);

    case 'C':
        return parsecondition(line, 0);

    case 'K':
        return parsecondition(line, 1);

    case 'b':
        return parsetarget(line, FIXUP_BRANCH26);

    case 'c':
        return parsetarget(line, FIXUP_BRANCH19);

    case 'f':
        return parsetarget(line, FIXUP_BRANCH14);

    case 'B':
        return parsebit(line);

    case 'A':
        return parsetarget(line, FIXUP_ADR);

    case 'P':
        return parsetarget(line, FIXUP_ADRP);

    case 'S':
        return parsesystem(line);

    case 'p':
        return parsepstate(line);

    case 'o':
        return parsebarrier(line);

    case 'y':
        return parseoperation(line);

    case 'Y':
        return parseplain(line);

    case 't':
        return placetransfer(line);

    case 'T':
        return placesecond(line);

    case '@':
        return parseaddress(line);

    case '&':
        return parseliteral(line);

    case 'F':
        return placefloat(line, SHIFT_RD);

    case 'H':
        return placefloat(line, SHIFT_RN);

    case 'J':
        return placefloat(line, SHIFT_RM);

    case 'Z':
        return placefloat(line, SHIFT_RA);

    case 'x':
        return parseconverted(line);

    case ';':
        return parsescalarfloat(line);

    case '9':
        return parsezero(line);

    case '>':
        return parsefraction(line);

    case 'V':
        return placevector(line, SHIFT_RD);

    case 'W':
        return placevector(line, SHIFT_RN);

    case 'X':
        return placevector(line, SHIFT_RM);

    case 'L':
    case ':':
        return placewide(line, SHIFT_RD);

    case 'Q':
        return placewide(line, SHIFT_RN);

    case 'k':
        return placewide(line, SHIFT_RM);

    case 'j':
        return placeindexed(line);

    case 'v':
        return placelane(line, SHIFT_RN, 0);

    case '0':
        return placelane(line, SHIFT_RD, 0);

    case '4':
        return placelane(line, SHIFT_RN, 1);

    case '1':
        return placescalar(line, SHIFT_RD, CLASS_D);

    case '2':
        return placescalar(line, SHIFT_RN, CLASS_D);

    case '3':
        return placescalar(line, SHIFT_RM, CLASS_D);

    case '*':
    case '/':
    case '+':
        return placeresult(line);

    case '%':
        return placeduplicate(line);

    case '(':
        return parsetop(line, SHIFT_RD);

    case ')':
        return parsetop(line, SHIFT_RN);

    case '7':
        return parsevectorshift(line, 0);

    case '8':
        return parsevectorshift(line, 1);

    case '`':
        instruction.insn |= (8 << elementof(instruction.arrangement)) << SHIFT_RM;

        return 1;

    case '?':
        return parsemodified(line);

    case '~':
        return parsebytes(line);

    case '!':
        return parsevectorfloat(line);

    case '$':
        return parselist(line, 0);

    case '<':
        return parselist(line, 1);

    case '{':
        return parsetable(line);

    case '^':
        return parsestructure(line);

    }

    return line_accept(line, type);

}

static unsigned int checkwidth(void)
{

    unsigned int flags = instruction.flags;

    if (((flags & F_W) && instruction.width != 32) || ((flags & F_X) && instruction.width != 64))
        return 0;

    if ((flags & F_SAMESIZE) && instruction.width != (unsigned int)(8 << (instruction.type - CLASS_B)))
        return 0;

    if (instruction.width == 64)
    {

        if (flags & F_SF)
            instruction.insn |= BIT_SF;

        if (flags & F_N)
            instruction.insn |= BIT_N;

        if (flags & F_WORD)
            instruction.insn |= BIT_Q;

    }

    return 1;

}

static unsigned int checktype(void)
{

    if (instruction.type == CLASS_D && !(instruction.flags & F_NOSIZE))
        instruction.insn |= 1 << 22;
    else if (instruction.type == CLASS_H)
        instruction.insn |= 3 << 22;

    return 1;

}

static unsigned int checkarrangement(char *args)
{

    unsigned int flags = instruction.flags;
    unsigned int arrangement = instruction.arrangement;
    unsigned int element = elementof(arrangement);
    unsigned int quad = isquad(arrangement);
    unsigned int islist = args[0] == '$' || args[0] == '<';
    unsigned int allowed = (flags & A_MASK) ? flags & A_MASK : ((flags & F_FP) ? A_FP : A_ALL);

    if (islist)
        allowed = A_MASK;

    if (!(allowed & (1 << (A_SHIFT + arrangement - 1))) || ((flags & F_Q0) && quad) || ((flags & F_Q1) && !quad))
        return 0;

    if (instruction.scale != ELEMENT_NONE && args[2] == 'v' && instruction.scale != element)
        return 0;

    if (args[0] == '*' || args[0] == '/')
    {

        if (instruction.wide != CLASS_B + element + (args[0] == '/'))
            return 0;

    }

    else if (instruction.wide)
    {

        if (instruction.wide != (element + 1) * 2 + 1 + ((args[0] == ':') ? quad : 1))
            return 0;

    }

    if (quad)
        instruction.insn |= BIT_Q;

    if (flags & F_FP)
        instruction.insn |= (element == ELEMENT_D) << 22;
    else if (flags & F_NARROW)
        instruction.insn |= (element == ELEMENT_S) << 22;
    else if (!(flags & F_NOSIZE) && !islist)
        instruction.insn |= element << 22;

    return 1;

}

static unsigned int checklane(char *args)
{

    if (args[0] == '+')
        return instruction.wide == CLASS_B + instruction.scale;

    if (args[0] == 'd' && args[2] == 'v')
    {

        if (instruction.width == 64)
            instruction.insn |= BIT_Q;

        return instruction.scale <= ELEMENT_S || instruction.width == 64;

    }

    if (args[0] == '0' && args[2] == 'n')
        return (instruction.scale == ELEMENT_D) == (instruction.width == 64);

    return 1;

}

static unsigned int parse(struct line *line, struct template *template)
{

    unsigned int i;

    instruction.insn = template->match;
    instruction.flags = template->flags;
    instruction.width = 0;
    instruction.type = CLASS_NONE;
    instruction.transfer = CLASS_NONE;
    instruction.arrangement = 0;
    instruction.wide = 0;
    instruction.scale = ELEMENT_NONE;
    instruction.fixup = FIXUP_NONE;

    for (i = 0; template->args[i]; i++)
    {

        if (!parseoperand(line, template->args[i]))
            return 0;

    }

    if (line_atend(line) && checkwidth() && checktype())
        return (instruction.arrangement) ? checkarrangement(template->args) : !i || checklane(template->args);

    return 0;

}

static void emit(unsigned int insn)
{

    section_recordalign(4);
    section_emitnum(num_make(insn), 4);

}

static unsigned int fixuptype(unsigned int fixup, unsigned int insn)
{

    switch (fixup)
    {

    case FIXUP_ADD:
        return RELOC_ADDLO12;

    case FIXUP_LOAD:
        return loadrelocs[(instruction.transfer) ? instruction.scale : insn >> 30];

    case FIXUP_BRANCH26:
        return (insn & BIT_SF) ? RELOC_CALL26 : RELOC_JUMP26;

    case FIXUP_BRANCH19:
        return RELOC_CONDBR19;

    case FIXUP_BRANCH14:
        return RELOC_TSTBR14;

    case FIXUP_ADR:
        return RELOC_ADRLO21;

    case FIXUP_ADRP:
        return RELOC_ADRHI21;

    }

    return RELOC_LDLO19;

}

static unsigned int encodeoffset(unsigned int offset, unsigned int bits, unsigned int shift)
{

    unsigned int limit = 1u << (bits + 1);

    if ((offset & 3) || offset + limit >= limit * 2)
        core_errorlate("Branch out of range");

    return ((offset >> 2) & ((1u << bits) - 1)) << shift;

}

static unsigned int encodefixup(unsigned int offset)
{

    switch (instruction.fixup)
    {

    case FIXUP_BRANCH26:
        return encodeoffset(offset, 26, 0);

    case FIXUP_BRANCH14:
        return encodeoffset(offset, 14, 5);

    case FIXUP_ADR:
        if (offset + 0x100000 >= 0x200000)
            core_errorlate("Address out of range");

        return ((offset & 3) << 29) | (((offset >> 2) & 0x7FFFF) << 5);

    }

    return encodeoffset(offset, 19, 5);

}

static void encode(void)
{

    unsigned int insn = instruction.insn;
    struct expr *expr = &instruction.expr;

    if (instruction.fixup)
    {

        expr_reduce(expr);

        if (instruction.fixup > FIXUP_LOAD && instruction.fixup != FIXUP_ADRP && section_islocal(expr))
            insn |= encodefixup(num_sub(num_add(symbol_get(expr->add)->value, expr->value), num_make(section_offset())).low);
        else
            section_emitreloc(expr, fixuptype(instruction.fixup, insn), 0);

    }

    emit(insn);

}

static void assemble(struct line *line, struct token name)
{

    struct template *template = template_find(line_text(line, name), name.length);
    unsigned int start = line->offset;

    while (template && !parse(line, template))
    {

        line->offset = start;
        template = template_next(template);

    }

    if (template)
    {

        encode();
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
    literal_start();

}

static void finish(void)
{

    literal_finish();

}

static void words(struct line *line)
{

    do
    {

        emit(expr_parseconstant(line).value.low);

    } while (line_accept(line, ','));

    directive_checkend(line);

}

static unsigned int directive(struct line *line, struct token name)
{

    if (line_match(line, name, ".arch") || line_match(line, name, ".cpu"))
        line->offset = line->end;
    else if (line_match(line, name, ".ltorg") || line_match(line, name, ".pool"))
        literal_flush();
    else if (line_match(line, name, ".inst"))
        words(line);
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
        return (size == 8) ? RELOC_ABS64 : ((size == 4) ? RELOC_ABS32 : ((size == 2) ? RELOC_ABS16 : 0));

    case CORE_RELOC_PCREL:
        return (size == 8) ? RELOC_PREL64 : ((size == 4) ? RELOC_PREL32 : ((size == 2) ? RELOC_PREL16 : 0));

    }

    return 0;

}

static struct arch arch = {"aarch64", 183, 0, 1, 1, 0, 1, 4, 0, ';', start, finish, core_nothing, directive, assemble, padding, reloctype};

struct arch *aarch64_arch(void)
{

    return &arch;

}

