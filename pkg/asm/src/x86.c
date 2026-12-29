#include <fudge.h>
#include <hash.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"
#include "x86.h"

#define OPERANDS                        3
#define PREFIXES                        8
#define TEMPLATEHASH                    1024
#define SB                              0x01
#define SW                              0x02
#define SL                              0x04
#define SQ                              0x08
#define SZ                              0x10
#define SWL                             (SW | SL)
#define SWLQ                            (SW | SL | SQ)
#define SBWLQ                           (SB | SW | SL | SQ)
#define F_D64                           0x0001
#define F_NO64                          0x0002
#define F_ONLY64                        0x0004
#define F_REG                           0x0008
#define F_JUMP                          0x0010
#define F_CALL                          0x0020
#define F_REL8                          0x0040
#define F_FAR                           0x0080
#define F_NOSIZE                        0x0100
#define F_REXW                          0x0200
#define F_SREGPUSH                      0x0400
#define F_SREGPOP                       0x0800
#define F_CC                            0x1000
#define F_INT                           0x2000
#define F_PREFIX                        0x4000
#define F_MP                            0x8000
#define F_IMMCC                         0x10000
#define EXT_R                           8
#define EXT_NONE                        9
#define C_NONE                          0
#define C_R                             1
#define C_RM                            2
#define C_M                             3
#define C_I                             4
#define C_I8                            5
#define C_U8                            6
#define C_I16                           7
#define C_I64                           8
#define C_ONE                           9
#define C_ACC                           10
#define C_CL                            11
#define C_DX                            12
#define C_SREG                          13
#define C_CREG                          14
#define C_DREG                          15
#define C_RM8                           16
#define C_RM16                          17
#define C_RM32                          18
#define C_REL                           19
#define C_IND                           20
#define C_MOFFS                         21
#define C_MOFFS64                       22
#define C_X                             23
#define C_XM                            24
#define C_XR                            25
#define C_ST                            26
#define C_STI                           27
#define RC_R8                           1
#define RC_R16                          2
#define RC_R32                          3
#define RC_R64                          4
#define RC_SREG                         5
#define RC_CREG                         6
#define RC_DREG                         7
#define RC_RIP                          8
#define RC_EIP                          9
#define RC_XMM                          10
#define RC_ST                           11
#define REG_HIGH                        0x100
#define REG_REX                         0x200
#define OP_NONE                         0
#define OP_REG                          1
#define OP_IMM                          2
#define OP_MEM                          3
#define CONDITIONS                      30
#define GPRS                            8
#define SEGMENTS                        6
#define REGNAMESIZE                     2
#define NOPS16                          5
#define NOPS32                          8
#define NOPS64                          11
#define PREDICATES                      8
#define TEMPLATES                       749

struct operand
{

    unsigned int kind;
    unsigned int indirect;
    unsigned int reg;
    unsigned int base;
    unsigned int index;
    unsigned int scale;
    unsigned int segment;
    unsigned int hasexpr;
    struct expr expr;

};

struct instruction
{

    struct operand ops[OPERANDS];
    unsigned int nops;
    unsigned char prefixes[PREFIXES];
    unsigned int nprefixes;
    unsigned int size;
    unsigned int cc;

};

struct template
{

    char *name;
    unsigned int opcode;
    unsigned int ext;
    unsigned int sizes;
    unsigned int flags;
    unsigned int ops[OPERANDS];

};

struct roles
{

    unsigned int rm;
    unsigned int reg;
    unsigned int imm;
    unsigned int imm2;
    unsigned int opreg;
    unsigned int moffs;

};

struct field
{

    unsigned int size;
    unsigned int kind;
    struct expr expr;

};

struct encoding
{

    unsigned char prefixes[PREFIXES];
    unsigned int nprefixes;
    unsigned int rex;
    unsigned int needrex;
    unsigned int high;
    unsigned int opcode;
    unsigned int hasmodrm;
    unsigned int modrm;
    unsigned int hassib;
    unsigned int sib;
    struct field disp;
    unsigned int rip;
    struct field imm;
    struct field imm2;

};

struct lookup
{

    unsigned int first;
    unsigned int size;
    unsigned int cc;

};

struct condition
{

    char *name;
    unsigned int value;

};

static struct template templates[TEMPLATES] = {
    {"add", 0x04, EXT_NONE, SB, 0, {C_I, C_ACC}},
    {"add", 0x83, 0, SWLQ, 0, {C_I8, C_RM}},
    {"add", 0x05, EXT_NONE, SWLQ, 0, {C_I, C_ACC}},
    {"add", 0x80, 0, SB, 0, {C_I, C_RM}},
    {"add", 0x81, 0, SWLQ, 0, {C_I, C_RM}},
    {"add", 0x00, EXT_R, SB, 0, {C_R, C_RM}},
    {"add", 0x01, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"add", 0x02, EXT_R, SB, 0, {C_M, C_R}},
    {"add", 0x03, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"or", 0x0C, EXT_NONE, SB, 0, {C_I, C_ACC}},
    {"or", 0x83, 1, SWLQ, 0, {C_I8, C_RM}},
    {"or", 0x0D, EXT_NONE, SWLQ, 0, {C_I, C_ACC}},
    {"or", 0x80, 1, SB, 0, {C_I, C_RM}},
    {"or", 0x81, 1, SWLQ, 0, {C_I, C_RM}},
    {"or", 0x08, EXT_R, SB, 0, {C_R, C_RM}},
    {"or", 0x09, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"or", 0x0A, EXT_R, SB, 0, {C_M, C_R}},
    {"or", 0x0B, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"adc", 0x14, EXT_NONE, SB, 0, {C_I, C_ACC}},
    {"adc", 0x83, 2, SWLQ, 0, {C_I8, C_RM}},
    {"adc", 0x15, EXT_NONE, SWLQ, 0, {C_I, C_ACC}},
    {"adc", 0x80, 2, SB, 0, {C_I, C_RM}},
    {"adc", 0x81, 2, SWLQ, 0, {C_I, C_RM}},
    {"adc", 0x10, EXT_R, SB, 0, {C_R, C_RM}},
    {"adc", 0x11, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"adc", 0x12, EXT_R, SB, 0, {C_M, C_R}},
    {"adc", 0x13, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"sbb", 0x1C, EXT_NONE, SB, 0, {C_I, C_ACC}},
    {"sbb", 0x83, 3, SWLQ, 0, {C_I8, C_RM}},
    {"sbb", 0x1D, EXT_NONE, SWLQ, 0, {C_I, C_ACC}},
    {"sbb", 0x80, 3, SB, 0, {C_I, C_RM}},
    {"sbb", 0x81, 3, SWLQ, 0, {C_I, C_RM}},
    {"sbb", 0x18, EXT_R, SB, 0, {C_R, C_RM}},
    {"sbb", 0x19, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"sbb", 0x1A, EXT_R, SB, 0, {C_M, C_R}},
    {"sbb", 0x1B, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"and", 0x24, EXT_NONE, SB, 0, {C_I, C_ACC}},
    {"and", 0x83, 4, SWLQ, 0, {C_I8, C_RM}},
    {"and", 0x25, EXT_NONE, SWLQ, 0, {C_I, C_ACC}},
    {"and", 0x80, 4, SB, 0, {C_I, C_RM}},
    {"and", 0x81, 4, SWLQ, 0, {C_I, C_RM}},
    {"and", 0x20, EXT_R, SB, 0, {C_R, C_RM}},
    {"and", 0x21, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"and", 0x22, EXT_R, SB, 0, {C_M, C_R}},
    {"and", 0x23, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"sub", 0x2C, EXT_NONE, SB, 0, {C_I, C_ACC}},
    {"sub", 0x83, 5, SWLQ, 0, {C_I8, C_RM}},
    {"sub", 0x2D, EXT_NONE, SWLQ, 0, {C_I, C_ACC}},
    {"sub", 0x80, 5, SB, 0, {C_I, C_RM}},
    {"sub", 0x81, 5, SWLQ, 0, {C_I, C_RM}},
    {"sub", 0x28, EXT_R, SB, 0, {C_R, C_RM}},
    {"sub", 0x29, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"sub", 0x2A, EXT_R, SB, 0, {C_M, C_R}},
    {"sub", 0x2B, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"xor", 0x34, EXT_NONE, SB, 0, {C_I, C_ACC}},
    {"xor", 0x83, 6, SWLQ, 0, {C_I8, C_RM}},
    {"xor", 0x35, EXT_NONE, SWLQ, 0, {C_I, C_ACC}},
    {"xor", 0x80, 6, SB, 0, {C_I, C_RM}},
    {"xor", 0x81, 6, SWLQ, 0, {C_I, C_RM}},
    {"xor", 0x30, EXT_R, SB, 0, {C_R, C_RM}},
    {"xor", 0x31, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"xor", 0x32, EXT_R, SB, 0, {C_M, C_R}},
    {"xor", 0x33, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"cmp", 0x3C, EXT_NONE, SB, 0, {C_I, C_ACC}},
    {"cmp", 0x83, 7, SWLQ, 0, {C_I8, C_RM}},
    {"cmp", 0x3D, EXT_NONE, SWLQ, 0, {C_I, C_ACC}},
    {"cmp", 0x80, 7, SB, 0, {C_I, C_RM}},
    {"cmp", 0x81, 7, SWLQ, 0, {C_I, C_RM}},
    {"cmp", 0x38, EXT_R, SB, 0, {C_R, C_RM}},
    {"cmp", 0x39, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"cmp", 0x3A, EXT_R, SB, 0, {C_M, C_R}},
    {"cmp", 0x3B, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"test", 0xA8, EXT_NONE, SB, 0, {C_I, C_ACC}},
    {"test", 0xA9, EXT_NONE, SWLQ, 0, {C_I, C_ACC}},
    {"test", 0xF6, 0, SB, 0, {C_I, C_RM}},
    {"test", 0xF7, 0, SWLQ, 0, {C_I, C_RM}},
    {"test", 0x84, EXT_R, SB, 0, {C_R, C_RM}},
    {"test", 0x85, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"test", 0x84, EXT_R, SB, 0, {C_M, C_R}},
    {"test", 0x85, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"mov", 0xA0, EXT_NONE, SB, 0, {C_MOFFS, C_ACC}},
    {"mov", 0xA1, EXT_NONE, SWL, 0, {C_MOFFS, C_ACC}},
    {"mov", 0xA2, EXT_NONE, SB, 0, {C_ACC, C_MOFFS}},
    {"mov", 0xA3, EXT_NONE, SWL, 0, {C_ACC, C_MOFFS}},
    {"mov", 0x88, EXT_R, SB, 0, {C_R, C_RM}},
    {"mov", 0x89, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"mov", 0x8A, EXT_R, SB, 0, {C_M, C_R}},
    {"mov", 0x8B, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"mov", 0xB0, EXT_NONE, SB, F_REG, {C_I, C_R}},
    {"mov", 0xB8, EXT_NONE, SWL, F_REG, {C_I, C_R}},
    {"mov", 0xC6, 0, SB, 0, {C_I, C_RM}},
    {"mov", 0xC7, 0, SWLQ, 0, {C_I, C_RM}},
    {"mov", 0xB8, EXT_NONE, SQ, F_REG, {C_I64, C_R}},
    {"mov", 0x8C, EXT_R, SWLQ, 0, {C_SREG, C_R}},
    {"mov", 0x8C, EXT_R, SW | SZ, F_NOSIZE, {C_SREG, C_M}},
    {"mov", 0x8E, EXT_R, SWLQ | SZ, F_NOSIZE, {C_RM, C_SREG}},
    {"mov", 0x0F20, EXT_R, SL | SQ, F_NOSIZE, {C_CREG, C_R}},
    {"mov", 0x0F22, EXT_R, SL | SQ, F_NOSIZE, {C_R, C_CREG}},
    {"mov", 0x0F21, EXT_R, SL | SQ, F_NOSIZE, {C_DREG, C_R}},
    {"mov", 0x0F23, EXT_R, SL | SQ, F_NOSIZE, {C_R, C_DREG}},
    {"movabs", 0xB8, EXT_NONE, SQ, F_REG, {C_I64, C_R}},
    {"movabs", 0xA0, EXT_NONE, SB, 0, {C_MOFFS64, C_ACC}},
    {"movabs", 0xA1, EXT_NONE, SWLQ, 0, {C_MOFFS64, C_ACC}},
    {"movabs", 0xA2, EXT_NONE, SB, 0, {C_ACC, C_MOFFS64}},
    {"movabs", 0xA3, EXT_NONE, SWLQ, 0, {C_ACC, C_MOFFS64}},
    {"movzbw", 0x0FB6, EXT_R, SW, 0, {C_RM8, C_R}},
    {"movzbl", 0x0FB6, EXT_R, SL, 0, {C_RM8, C_R}},
    {"movzbq", 0x0FB6, EXT_R, SQ, 0, {C_RM8, C_R}},
    {"movzwl", 0x0FB7, EXT_R, SL, 0, {C_RM16, C_R}},
    {"movzwq", 0x0FB7, EXT_R, SQ, 0, {C_RM16, C_R}},
    {"movsbw", 0x0FBE, EXT_R, SW, 0, {C_RM8, C_R}},
    {"movsbl", 0x0FBE, EXT_R, SL, 0, {C_RM8, C_R}},
    {"movsbq", 0x0FBE, EXT_R, SQ, 0, {C_RM8, C_R}},
    {"movswl", 0x0FBF, EXT_R, SL, 0, {C_RM16, C_R}},
    {"movswq", 0x0FBF, EXT_R, SQ, 0, {C_RM16, C_R}},
    {"movslq", 0x63, EXT_R, SQ, 0, {C_RM32, C_R}},
    {"lea", 0x8D, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"inc", 0x40, EXT_NONE, SWL, F_REG | F_NO64, {C_R}},
    {"inc", 0xFE, 0, SB, 0, {C_RM}},
    {"inc", 0xFF, 0, SWLQ, 0, {C_RM}},
    {"dec", 0x48, EXT_NONE, SWL, F_REG | F_NO64, {C_R}},
    {"dec", 0xFE, 1, SB, 0, {C_RM}},
    {"dec", 0xFF, 1, SWLQ, 0, {C_RM}},
    {"not", 0xF6, 2, SB, 0, {C_RM}},
    {"not", 0xF7, 2, SWLQ, 0, {C_RM}},
    {"neg", 0xF6, 3, SB, 0, {C_RM}},
    {"neg", 0xF7, 3, SWLQ, 0, {C_RM}},
    {"mul", 0xF6, 4, SB, 0, {C_RM}},
    {"mul", 0xF7, 4, SWLQ, 0, {C_RM}},
    {"imul", 0xF6, 5, SB, 0, {C_RM}},
    {"imul", 0xF7, 5, SWLQ, 0, {C_RM}},
    {"imul", 0x0FAF, EXT_R, SWLQ, 0, {C_RM, C_R}},
    {"imul", 0x6B, EXT_R, SWLQ, 0, {C_I8, C_RM, C_R}},
    {"imul", 0x69, EXT_R, SWLQ, 0, {C_I, C_RM, C_R}},
    {"imul", 0x6B, EXT_R, SWLQ, 0, {C_I8, C_R}},
    {"imul", 0x69, EXT_R, SWLQ, 0, {C_I, C_R}},
    {"div", 0xF6, 6, SB, 0, {C_RM}},
    {"div", 0xF7, 6, SWLQ, 0, {C_RM}},
    {"idiv", 0xF6, 7, SB, 0, {C_RM}},
    {"idiv", 0xF7, 7, SWLQ, 0, {C_RM}},
    {"rol", 0xD0, 0, SB, 0, {C_ONE, C_RM}},
    {"rol", 0xD1, 0, SWLQ, 0, {C_ONE, C_RM}},
    {"rol", 0xC0, 0, SB, 0, {C_U8, C_RM}},
    {"rol", 0xC1, 0, SWLQ, 0, {C_U8, C_RM}},
    {"rol", 0xD2, 0, SB, 0, {C_CL, C_RM}},
    {"rol", 0xD3, 0, SWLQ, 0, {C_CL, C_RM}},
    {"rol", 0xD0, 0, SB, 0, {C_RM}},
    {"rol", 0xD1, 0, SWLQ, 0, {C_RM}},
    {"ror", 0xD0, 1, SB, 0, {C_ONE, C_RM}},
    {"ror", 0xD1, 1, SWLQ, 0, {C_ONE, C_RM}},
    {"ror", 0xC0, 1, SB, 0, {C_U8, C_RM}},
    {"ror", 0xC1, 1, SWLQ, 0, {C_U8, C_RM}},
    {"ror", 0xD2, 1, SB, 0, {C_CL, C_RM}},
    {"ror", 0xD3, 1, SWLQ, 0, {C_CL, C_RM}},
    {"ror", 0xD0, 1, SB, 0, {C_RM}},
    {"ror", 0xD1, 1, SWLQ, 0, {C_RM}},
    {"rcl", 0xD0, 2, SB, 0, {C_ONE, C_RM}},
    {"rcl", 0xD1, 2, SWLQ, 0, {C_ONE, C_RM}},
    {"rcl", 0xC0, 2, SB, 0, {C_U8, C_RM}},
    {"rcl", 0xC1, 2, SWLQ, 0, {C_U8, C_RM}},
    {"rcl", 0xD2, 2, SB, 0, {C_CL, C_RM}},
    {"rcl", 0xD3, 2, SWLQ, 0, {C_CL, C_RM}},
    {"rcl", 0xD0, 2, SB, 0, {C_RM}},
    {"rcl", 0xD1, 2, SWLQ, 0, {C_RM}},
    {"rcr", 0xD0, 3, SB, 0, {C_ONE, C_RM}},
    {"rcr", 0xD1, 3, SWLQ, 0, {C_ONE, C_RM}},
    {"rcr", 0xC0, 3, SB, 0, {C_U8, C_RM}},
    {"rcr", 0xC1, 3, SWLQ, 0, {C_U8, C_RM}},
    {"rcr", 0xD2, 3, SB, 0, {C_CL, C_RM}},
    {"rcr", 0xD3, 3, SWLQ, 0, {C_CL, C_RM}},
    {"rcr", 0xD0, 3, SB, 0, {C_RM}},
    {"rcr", 0xD1, 3, SWLQ, 0, {C_RM}},
    {"shl", 0xD0, 4, SB, 0, {C_ONE, C_RM}},
    {"shl", 0xD1, 4, SWLQ, 0, {C_ONE, C_RM}},
    {"shl", 0xC0, 4, SB, 0, {C_U8, C_RM}},
    {"shl", 0xC1, 4, SWLQ, 0, {C_U8, C_RM}},
    {"shl", 0xD2, 4, SB, 0, {C_CL, C_RM}},
    {"shl", 0xD3, 4, SWLQ, 0, {C_CL, C_RM}},
    {"shl", 0xD0, 4, SB, 0, {C_RM}},
    {"shl", 0xD1, 4, SWLQ, 0, {C_RM}},
    {"sal", 0xD0, 4, SB, 0, {C_ONE, C_RM}},
    {"sal", 0xD1, 4, SWLQ, 0, {C_ONE, C_RM}},
    {"sal", 0xC0, 4, SB, 0, {C_U8, C_RM}},
    {"sal", 0xC1, 4, SWLQ, 0, {C_U8, C_RM}},
    {"sal", 0xD2, 4, SB, 0, {C_CL, C_RM}},
    {"sal", 0xD3, 4, SWLQ, 0, {C_CL, C_RM}},
    {"sal", 0xD0, 4, SB, 0, {C_RM}},
    {"sal", 0xD1, 4, SWLQ, 0, {C_RM}},
    {"shr", 0xD0, 5, SB, 0, {C_ONE, C_RM}},
    {"shr", 0xD1, 5, SWLQ, 0, {C_ONE, C_RM}},
    {"shr", 0xC0, 5, SB, 0, {C_U8, C_RM}},
    {"shr", 0xC1, 5, SWLQ, 0, {C_U8, C_RM}},
    {"shr", 0xD2, 5, SB, 0, {C_CL, C_RM}},
    {"shr", 0xD3, 5, SWLQ, 0, {C_CL, C_RM}},
    {"shr", 0xD0, 5, SB, 0, {C_RM}},
    {"shr", 0xD1, 5, SWLQ, 0, {C_RM}},
    {"sar", 0xD0, 7, SB, 0, {C_ONE, C_RM}},
    {"sar", 0xD1, 7, SWLQ, 0, {C_ONE, C_RM}},
    {"sar", 0xC0, 7, SB, 0, {C_U8, C_RM}},
    {"sar", 0xC1, 7, SWLQ, 0, {C_U8, C_RM}},
    {"sar", 0xD2, 7, SB, 0, {C_CL, C_RM}},
    {"sar", 0xD3, 7, SWLQ, 0, {C_CL, C_RM}},
    {"sar", 0xD0, 7, SB, 0, {C_RM}},
    {"sar", 0xD1, 7, SWLQ, 0, {C_RM}},
    {"shld", 0x0FA4, EXT_R, SWLQ, 0, {C_U8, C_R, C_RM}},
    {"shld", 0x0FA5, EXT_R, SWLQ, 0, {C_CL, C_R, C_RM}},
    {"shld", 0x0FA5, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"shrd", 0x0FAC, EXT_R, SWLQ, 0, {C_U8, C_R, C_RM}},
    {"shrd", 0x0FAD, EXT_R, SWLQ, 0, {C_CL, C_R, C_RM}},
    {"shrd", 0x0FAD, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"bt", 0x0FA3, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"bt", 0x0FBA, 4, SWLQ, 0, {C_U8, C_RM}},
    {"bts", 0x0FAB, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"bts", 0x0FBA, 5, SWLQ, 0, {C_U8, C_RM}},
    {"btr", 0x0FB3, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"btr", 0x0FBA, 6, SWLQ, 0, {C_U8, C_RM}},
    {"btc", 0x0FBB, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"btc", 0x0FBA, 7, SWLQ, 0, {C_U8, C_RM}},
    {"bsf", 0x0FBC, EXT_R, SWLQ, 0, {C_RM, C_R}},
    {"bsr", 0x0FBD, EXT_R, SWLQ, 0, {C_RM, C_R}},
    {"bswap", 0x0FC8, EXT_NONE, SL | SQ, F_REG, {C_R}},
    {"xchg", 0x90, EXT_NONE, SWLQ, F_REG, {C_ACC, C_R}},
    {"xchg", 0x90, EXT_NONE, SWLQ, F_REG, {C_R, C_ACC}},
    {"xchg", 0x86, EXT_R, SB, 0, {C_R, C_RM}},
    {"xchg", 0x87, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"xchg", 0x86, EXT_R, SB, 0, {C_M, C_R}},
    {"xchg", 0x87, EXT_R, SWLQ, 0, {C_M, C_R}},
    {"cmpxchg", 0x0FB0, EXT_R, SB, 0, {C_R, C_RM}},
    {"cmpxchg", 0x0FB1, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"xadd", 0x0FC0, EXT_R, SB, 0, {C_R, C_RM}},
    {"xadd", 0x0FC1, EXT_R, SWLQ, 0, {C_R, C_RM}},
    {"push", 0x50, EXT_NONE, SWLQ, F_REG | F_D64, {C_R}},
    {"push", 0x6A, EXT_NONE, SWLQ, F_D64, {C_I8}},
    {"push", 0x68, EXT_NONE, SWLQ, F_D64, {C_I}},
    {"push", 0xFF, 6, SWLQ, F_D64, {C_M}},
    {"push", 0x00, EXT_NONE, SWLQ, F_D64 | F_SREGPUSH, {C_SREG}},
    {"pop", 0x58, EXT_NONE, SWLQ, F_REG | F_D64, {C_R}},
    {"pop", 0x8F, 0, SWLQ, F_D64, {C_M}},
    {"pop", 0x00, EXT_NONE, SWLQ, F_D64 | F_SREGPOP, {C_SREG}},

    {"pusha", 0x60, EXT_NONE, SWL | SZ, F_NO64 | F_D64, {C_NONE}},
    {"popa", 0x61, EXT_NONE, SWL | SZ, F_NO64 | F_D64, {C_NONE}},
    {"pushf", 0x9C, EXT_NONE, SWLQ | SZ, F_D64, {C_NONE}},
    {"popf", 0x9D, EXT_NONE, SWLQ | SZ, F_D64, {C_NONE}},
    {"call", 0xE8, EXT_NONE, SWLQ | SZ, F_CALL | F_D64, {C_REL}},
    {"call", 0xFF, 2, SWLQ | SZ, F_D64, {C_IND}},
    {"jmp", 0xEB, EXT_NONE, SWLQ | SZ, F_JUMP | F_D64, {C_REL}},
    {"jmp", 0xFF, 4, SWLQ | SZ, F_D64, {C_IND}},
    {"jcc", 0x70, EXT_NONE, SZ, F_JUMP | F_CC, {C_REL}},
    {"setcc", 0x0F90, 0, SB | SZ, F_CC, {C_RM8}},
    {"cmovcc", 0x0F40, EXT_R, SWLQ, F_CC, {C_RM, C_R}},
    {"jcxz", 0xE3, 16, SZ, F_REL8, {C_REL}},
    {"jecxz", 0xE3, 32, SZ, F_REL8, {C_REL}},
    {"jrcxz", 0xE3, 64, SZ, F_REL8, {C_REL}},
    {"loop", 0xE2, 0, SZ, F_REL8, {C_REL}},
    {"loope", 0xE1, 0, SZ, F_REL8, {C_REL}},
    {"loopz", 0xE1, 0, SZ, F_REL8, {C_REL}},
    {"loopne", 0xE0, 0, SZ, F_REL8, {C_REL}},
    {"loopnz", 0xE0, 0, SZ, F_REL8, {C_REL}},
    {"ret", 0xC3, EXT_NONE, SWLQ | SZ, F_D64, {C_NONE}},
    {"ret", 0xC2, EXT_NONE, SWLQ | SZ, F_D64, {C_I16}},
    {"lret", 0xCB, EXT_NONE, SWLQ | SZ, 0, {C_NONE}},
    {"lret", 0xCA, EXT_NONE, SWLQ | SZ, 0, {C_I16}},
    {"iret", 0xCF, EXT_NONE, SWLQ | SZ, 0, {C_NONE}},
    {"leave", 0xC9, EXT_NONE, SWLQ | SZ, F_D64, {C_NONE}},
    {"enter", 0xC8, EXT_NONE, SWLQ | SZ, F_D64, {C_I16, C_U8}},
    {"int", 0xCD, EXT_NONE, SZ, F_INT, {C_U8}},
    {"int3", 0xCC, EXT_NONE, SZ, 0, {C_NONE}},
    {"into", 0xCE, EXT_NONE, SZ, F_NO64, {C_NONE}},
    {"in", 0xE4, EXT_NONE, SB, 0, {C_U8, C_ACC}},
    {"in", 0xE5, EXT_NONE, SWL, 0, {C_U8, C_ACC}},
    {"in", 0xEC, EXT_NONE, SB, 0, {C_DX, C_ACC}},
    {"in", 0xED, EXT_NONE, SWL, 0, {C_DX, C_ACC}},
    {"out", 0xE6, EXT_NONE, SB, 0, {C_ACC, C_U8}},
    {"out", 0xE7, EXT_NONE, SWL, 0, {C_ACC, C_U8}},
    {"out", 0xEE, EXT_NONE, SB, 0, {C_ACC, C_DX}},
    {"out", 0xEF, EXT_NONE, SWL, 0, {C_ACC, C_DX}},
    {"nop", 0x90, EXT_NONE, SZ, 0, {C_NONE}},
    {"nop", 0x0F1F, 0, SWLQ, 0, {C_RM}},
    {"hlt", 0xF4, EXT_NONE, SZ, 0, {C_NONE}},
    {"cli", 0xFA, EXT_NONE, SZ, 0, {C_NONE}},
    {"sti", 0xFB, EXT_NONE, SZ, 0, {C_NONE}},
    {"cld", 0xFC, EXT_NONE, SZ, 0, {C_NONE}},
    {"std", 0xFD, EXT_NONE, SZ, 0, {C_NONE}},
    {"clc", 0xF8, EXT_NONE, SZ, 0, {C_NONE}},
    {"stc", 0xF9, EXT_NONE, SZ, 0, {C_NONE}},
    {"cmc", 0xF5, EXT_NONE, SZ, 0, {C_NONE}},
    {"sahf", 0x9E, EXT_NONE, SZ, 0, {C_NONE}},
    {"lahf", 0x9F, EXT_NONE, SZ, 0, {C_NONE}},
    {"wait", 0x9B, EXT_NONE, SZ, 0, {C_NONE}},
    {"fwait", 0x9B, EXT_NONE, SZ, 0, {C_NONE}},
    {"ud2", 0x0F0B, EXT_NONE, SZ, 0, {C_NONE}},
    {"cpuid", 0x0FA2, EXT_NONE, SZ, 0, {C_NONE}},
    {"rdtsc", 0x0F31, EXT_NONE, SZ, 0, {C_NONE}},
    {"rdtscp", 0x0F01F9, EXT_NONE, SZ, 0, {C_NONE}},
    {"rdmsr", 0x0F32, EXT_NONE, SZ, 0, {C_NONE}},
    {"wrmsr", 0x0F30, EXT_NONE, SZ, 0, {C_NONE}},
    {"rdpmc", 0x0F33, EXT_NONE, SZ, 0, {C_NONE}},
    {"wbinvd", 0x0F09, EXT_NONE, SZ, 0, {C_NONE}},
    {"invd", 0x0F08, EXT_NONE, SZ, 0, {C_NONE}},
    {"clts", 0x0F06, EXT_NONE, SZ, 0, {C_NONE}},
    {"pause", 0xF390, EXT_NONE, SZ, 0, {C_NONE}},
    {"mfence", 0x0FAEF0, EXT_NONE, SZ, 0, {C_NONE}},
    {"lfence", 0x0FAEE8, EXT_NONE, SZ, 0, {C_NONE}},
    {"sfence", 0x0FAEF8, EXT_NONE, SZ, 0, {C_NONE}},
    {"swapgs", 0x0F01F8, EXT_NONE, SZ, F_ONLY64, {C_NONE}},
    {"syscall", 0x0F05, EXT_NONE, SZ, 0, {C_NONE}},
    {"sysret", 0x0F07, EXT_NONE, SL | SQ | SZ, 0, {C_NONE}},
    {"sysenter", 0x0F34, EXT_NONE, SZ, 0, {C_NONE}},
    {"sysexit", 0x0F35, EXT_NONE, SL | SQ | SZ, 0, {C_NONE}},
    {"monitor", 0x0F01C8, EXT_NONE, SZ, 0, {C_NONE}},
    {"mwait", 0x0F01C9, EXT_NONE, SZ, 0, {C_NONE}},
    {"xgetbv", 0x0F01D0, EXT_NONE, SZ, 0, {C_NONE}},
    {"xsetbv", 0x0F01D1, EXT_NONE, SZ, 0, {C_NONE}},
    {"cbtw", 0x98, EXT_NONE, SW, 0, {C_NONE}},
    {"cbw", 0x98, EXT_NONE, SW, 0, {C_NONE}},
    {"cwtl", 0x98, EXT_NONE, SL, 0, {C_NONE}},
    {"cwde", 0x98, EXT_NONE, SL, 0, {C_NONE}},
    {"cltq", 0x98, EXT_NONE, SQ, 0, {C_NONE}},
    {"cdqe", 0x98, EXT_NONE, SQ, 0, {C_NONE}},
    {"cwtd", 0x99, EXT_NONE, SW, 0, {C_NONE}},
    {"cwd", 0x99, EXT_NONE, SW, 0, {C_NONE}},
    {"cltd", 0x99, EXT_NONE, SL, 0, {C_NONE}},
    {"cdq", 0x99, EXT_NONE, SL, 0, {C_NONE}},
    {"cqto", 0x99, EXT_NONE, SQ, 0, {C_NONE}},
    {"cqo", 0x99, EXT_NONE, SQ, 0, {C_NONE}},
    {"movsb", 0xA4, EXT_NONE, SB, 0, {C_NONE}},
    {"movsw", 0xA5, EXT_NONE, SW, 0, {C_NONE}},
    {"movsl", 0xA5, EXT_NONE, SL, 0, {C_NONE}},
    {"movsq", 0xA5, EXT_NONE, SQ, 0, {C_NONE}},
    {"cmpsb", 0xA6, EXT_NONE, SB, 0, {C_NONE}},
    {"cmpsw", 0xA7, EXT_NONE, SW, 0, {C_NONE}},
    {"cmpsl", 0xA7, EXT_NONE, SL, 0, {C_NONE}},
    {"cmpsq", 0xA7, EXT_NONE, SQ, 0, {C_NONE}},
    {"stosb", 0xAA, EXT_NONE, SB, 0, {C_NONE}},
    {"stosw", 0xAB, EXT_NONE, SW, 0, {C_NONE}},
    {"stosl", 0xAB, EXT_NONE, SL, 0, {C_NONE}},
    {"stosq", 0xAB, EXT_NONE, SQ, 0, {C_NONE}},
    {"lodsb", 0xAC, EXT_NONE, SB, 0, {C_NONE}},
    {"lodsw", 0xAD, EXT_NONE, SW, 0, {C_NONE}},
    {"lodsl", 0xAD, EXT_NONE, SL, 0, {C_NONE}},
    {"lodsq", 0xAD, EXT_NONE, SQ, 0, {C_NONE}},
    {"scasb", 0xAE, EXT_NONE, SB, 0, {C_NONE}},
    {"scasw", 0xAF, EXT_NONE, SW, 0, {C_NONE}},
    {"scasl", 0xAF, EXT_NONE, SL, 0, {C_NONE}},
    {"scasq", 0xAF, EXT_NONE, SQ, 0, {C_NONE}},
    {"insb", 0x6C, EXT_NONE, SB, 0, {C_NONE}},
    {"insw", 0x6D, EXT_NONE, SW, 0, {C_NONE}},
    {"insl", 0x6D, EXT_NONE, SL, 0, {C_NONE}},
    {"outsb", 0x6E, EXT_NONE, SB, 0, {C_NONE}},
    {"outsw", 0x6F, EXT_NONE, SW, 0, {C_NONE}},
    {"outsl", 0x6F, EXT_NONE, SL, 0, {C_NONE}},
    {"sldt", 0x0F00, 0, SZ, 0, {C_RM16}},
    {"str", 0x0F00, 1, SZ, 0, {C_RM16}},
    {"lldt", 0x0F00, 2, SZ, 0, {C_RM16}},
    {"ltr", 0x0F00, 3, SZ, 0, {C_RM16}},
    {"verr", 0x0F00, 4, SZ, 0, {C_RM16}},
    {"verw", 0x0F00, 5, SZ, 0, {C_RM16}},
    {"sgdt", 0x0F01, 0, SWLQ | SZ, F_D64, {C_M}},
    {"sidt", 0x0F01, 1, SWLQ | SZ, F_D64, {C_M}},
    {"lgdt", 0x0F01, 2, SWLQ | SZ, F_D64, {C_M}},
    {"lidt", 0x0F01, 3, SWLQ | SZ, F_D64, {C_M}},
    {"smsw", 0x0F01, 4, SZ, 0, {C_RM16}},
    {"lmsw", 0x0F01, 6, SZ, 0, {C_RM16}},
    {"invlpg", 0x0F01, 7, SZ, 0, {C_M}},
    {"fxsave", 0x0FAE, 0, SZ, 0, {C_M}},
    {"fxrstor", 0x0FAE, 1, SZ, 0, {C_M}},
    {"ldmxcsr", 0x0FAE, 2, SZ, 0, {C_M}},
    {"stmxcsr", 0x0FAE, 3, SZ, 0, {C_M}},
    {"xsave", 0x0FAE, 4, SZ, 0, {C_M}},
    {"xrstor", 0x0FAE, 5, SZ, 0, {C_M}},
    {"clflush", 0x0FAE, 7, SZ, 0, {C_M}},
    {"fxsave64", 0x0FAE, 0, SZ, F_REXW | F_ONLY64, {C_M}},
    {"fxrstor64", 0x0FAE, 1, SZ, F_REXW | F_ONLY64, {C_M}},
    {"xsave64", 0x0FAE, 4, SZ, F_REXW | F_ONLY64, {C_M}},
    {"xrstor64", 0x0FAE, 5, SZ, F_REXW | F_ONLY64, {C_M}},
    {"cmpxchg8b", 0x0FC7, 1, SZ, 0, {C_M}},
    {"cmpxchg16b", 0x0FC7, 1, SZ, F_REXW | F_ONLY64, {C_M}},
    {"ljmp", 0xEA, EXT_NONE, SWL | SZ, F_FAR | F_NO64 | F_D64, {C_I16, C_I}},
    {"ljmp", 0xFF, 5, SWLQ | SZ, 0, {C_IND}},
    {"lcall", 0x9A, EXT_NONE, SWL | SZ, F_FAR | F_NO64 | F_D64, {C_I16, C_I}},
    {"lcall", 0xFF, 3, SWLQ | SZ, 0, {C_IND}},
    {"addps", 0xF58, EXT_R, SZ, 0, {C_XM, C_X}},
    {"addpd", 0x660F58, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"addss", 0xF30F58, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"addsd", 0xF20F58, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"mulps", 0xF59, EXT_R, SZ, 0, {C_XM, C_X}},
    {"mulpd", 0x660F59, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"mulss", 0xF30F59, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"mulsd", 0xF20F59, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"subps", 0xF5C, EXT_R, SZ, 0, {C_XM, C_X}},
    {"subpd", 0x660F5C, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"subss", 0xF30F5C, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"subsd", 0xF20F5C, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"minps", 0xF5D, EXT_R, SZ, 0, {C_XM, C_X}},
    {"minpd", 0x660F5D, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"minss", 0xF30F5D, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"minsd", 0xF20F5D, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"divps", 0xF5E, EXT_R, SZ, 0, {C_XM, C_X}},
    {"divpd", 0x660F5E, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"divss", 0xF30F5E, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"divsd", 0xF20F5E, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"maxps", 0xF5F, EXT_R, SZ, 0, {C_XM, C_X}},
    {"maxpd", 0x660F5F, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"maxss", 0xF30F5F, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"maxsd", 0xF20F5F, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"sqrtps", 0xF51, EXT_R, SZ, 0, {C_XM, C_X}},
    {"sqrtpd", 0x660F51, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"sqrtss", 0xF30F51, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"sqrtsd", 0xF20F51, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"rsqrtps", 0xF52, EXT_R, SZ, 0, {C_XM, C_X}},
    {"rsqrtss", 0xF30F52, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"rcpps", 0xF53, EXT_R, SZ, 0, {C_XM, C_X}},
    {"rcpss", 0xF30F53, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"andps", 0xF54, EXT_R, SZ, 0, {C_XM, C_X}},
    {"andpd", 0x660F54, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"andnps", 0xF55, EXT_R, SZ, 0, {C_XM, C_X}},
    {"andnpd", 0x660F55, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"orps", 0xF56, EXT_R, SZ, 0, {C_XM, C_X}},
    {"orpd", 0x660F56, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"xorps", 0xF57, EXT_R, SZ, 0, {C_XM, C_X}},
    {"xorpd", 0x660F57, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"unpcklps", 0xF14, EXT_R, SZ, 0, {C_XM, C_X}},
    {"unpcklpd", 0x660F14, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"unpckhps", 0xF15, EXT_R, SZ, 0, {C_XM, C_X}},
    {"unpckhpd", 0x660F15, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"comiss", 0xF2F, EXT_R, SZ, 0, {C_XM, C_X}},
    {"comisd", 0x660F2F, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"ucomiss", 0xF2E, EXT_R, SZ, 0, {C_XM, C_X}},
    {"ucomisd", 0x660F2E, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"cvtps2pd", 0xF5A, EXT_R, SZ, 0, {C_XM, C_X}},
    {"cvtpd2ps", 0x660F5A, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"cvtss2sd", 0xF30F5A, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"cvtsd2ss", 0xF20F5A, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"cvtdq2ps", 0xF5B, EXT_R, SZ, 0, {C_XM, C_X}},
    {"cvtps2dq", 0x660F5B, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"cvttps2dq", 0xF30F5B, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"cvttpd2dq", 0x660FE6, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"cvtdq2pd", 0xF30FE6, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"cvtpd2dq", 0xF20FE6, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"cvtsi2ss", 0xF30F2A, EXT_R, SL | SQ, F_MP, {C_RM, C_X}},
    {"cvtsi2sd", 0xF20F2A, EXT_R, SL | SQ, F_MP, {C_RM, C_X}},
    {"cvttss2si", 0xF30F2C, EXT_R, SL | SQ, F_MP, {C_XM, C_R}},
    {"cvttsd2si", 0xF20F2C, EXT_R, SL | SQ, F_MP, {C_XM, C_R}},
    {"cvtss2si", 0xF30F2D, EXT_R, SL | SQ, F_MP, {C_XM, C_R}},
    {"cvtsd2si", 0xF20F2D, EXT_R, SL | SQ, F_MP, {C_XM, C_R}},
    {"movaps", 0xF28, EXT_R, SZ, 0, {C_XM, C_X}},
    {"movaps", 0xF29, EXT_R, SZ, 0, {C_X, C_M}},
    {"movapd", 0x660F28, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"movapd", 0x660F29, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movups", 0xF10, EXT_R, SZ, 0, {C_XM, C_X}},
    {"movups", 0xF11, EXT_R, SZ, 0, {C_X, C_M}},
    {"movupd", 0x660F10, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"movupd", 0x660F11, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movss", 0xF30F10, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"movss", 0xF30F11, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movsd", 0xF20F10, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"movsd", 0xF20F11, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movdqa", 0x660F6F, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"movdqa", 0x660F7F, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movdqu", 0xF30F6F, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"movdqu", 0xF30F7F, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movlps", 0xF12, EXT_R, SZ, 0, {C_M, C_X}},
    {"movlps", 0xF13, EXT_R, SZ, 0, {C_X, C_M}},
    {"movhps", 0xF16, EXT_R, SZ, 0, {C_M, C_X}},
    {"movhps", 0xF17, EXT_R, SZ, 0, {C_X, C_M}},
    {"movlpd", 0x660F12, EXT_R, SZ, F_MP, {C_M, C_X}},
    {"movlpd", 0x660F13, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movhpd", 0x660F16, EXT_R, SZ, F_MP, {C_M, C_X}},
    {"movhpd", 0x660F17, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movhlps", 0xF12, EXT_R, SZ, 0, {C_XR, C_X}},
    {"movlhps", 0xF16, EXT_R, SZ, 0, {C_XR, C_X}},
    {"movq", 0xF30F7E, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"movq", 0x660FD6, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movq", 0x660F6E, EXT_R, SQ, F_MP, {C_RM, C_X}},
    {"movq", 0x660F7E, EXT_R, SQ, F_MP, {C_X, C_RM}},
    {"movd", 0x660F6E, EXT_R, SZ, F_MP, {C_M, C_X}},
    {"movd", 0x660F7E, EXT_R, SZ, F_MP, {C_X, C_M}},
    {"movd", 0x660F6E, EXT_R, SL | SQ, F_MP, {C_R, C_X}},
    {"movd", 0x660F7E, EXT_R, SL | SQ, F_MP, {C_X, C_R}},
    {"movmskps", 0xF50, EXT_R, SL, 0, {C_XR, C_R}},
    {"movmskpd", 0x660F50, EXT_R, SL, F_MP, {C_XR, C_R}},
    {"pmovmskb", 0x660FD7, EXT_R, SL, F_MP, {C_XR, C_R}},
    {"shufps", 0xFC6, EXT_R, SZ, 0, {C_U8, C_XM, C_X}},
    {"shufpd", 0x660FC6, EXT_R, SZ, F_MP, {C_U8, C_XM, C_X}},
    {"pshufd", 0x660F70, EXT_R, SZ, F_MP, {C_U8, C_XM, C_X}},
    {"pshufhw", 0xF30F70, EXT_R, SZ, F_MP, {C_U8, C_XM, C_X}},
    {"pshuflw", 0xF20F70, EXT_R, SZ, F_MP, {C_U8, C_XM, C_X}},
    {"cmpps", 0xFC2, EXT_R, SZ, 0, {C_U8, C_XM, C_X}},
    {"cmpccps", 0xFC2, EXT_R, SZ, F_IMMCC, {C_XM, C_X}},
    {"cmppd", 0x660FC2, EXT_R, SZ, F_MP, {C_U8, C_XM, C_X}},
    {"cmpccpd", 0x660FC2, EXT_R, SZ, F_MP | F_IMMCC, {C_XM, C_X}},
    {"cmpss", 0xF30FC2, EXT_R, SZ, F_MP, {C_U8, C_XM, C_X}},
    {"cmpccss", 0xF30FC2, EXT_R, SZ, F_MP | F_IMMCC, {C_XM, C_X}},
    {"cmpsd", 0xF20FC2, EXT_R, SZ, F_MP, {C_U8, C_XM, C_X}},
    {"cmpccsd", 0xF20FC2, EXT_R, SZ, F_MP | F_IMMCC, {C_XM, C_X}},
    {"pextrw", 0x660FC5, EXT_R, SL, F_MP, {C_U8, C_XR, C_R}},
    {"pinsrw", 0x660FC4, EXT_R, SZ, F_MP, {C_U8, C_RM32, C_X}},
    {"psrlw", 0x660F71, 2, SZ, F_MP, {C_U8, C_XR}},
    {"psrlw", 0x660FD1, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psraw", 0x660F71, 4, SZ, F_MP, {C_U8, C_XR}},
    {"psraw", 0x660FE1, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psllw", 0x660F71, 6, SZ, F_MP, {C_U8, C_XR}},
    {"psllw", 0x660FF1, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psrld", 0x660F72, 2, SZ, F_MP, {C_U8, C_XR}},
    {"psrld", 0x660FD2, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psrad", 0x660F72, 4, SZ, F_MP, {C_U8, C_XR}},
    {"psrad", 0x660FE2, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pslld", 0x660F72, 6, SZ, F_MP, {C_U8, C_XR}},
    {"pslld", 0x660FF2, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psrlq", 0x660F73, 2, SZ, F_MP, {C_U8, C_XR}},
    {"psrlq", 0x660FD3, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psllq", 0x660F73, 6, SZ, F_MP, {C_U8, C_XR}},
    {"psllq", 0x660FF3, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psrldq", 0x660F73, 3, SZ, F_MP, {C_U8, C_XR}},
    {"pslldq", 0x660F73, 7, SZ, F_MP, {C_U8, C_XR}},
    {"punpcklbw", 0x660F60, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"punpcklwd", 0x660F61, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"punpckldq", 0x660F62, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"packsswb", 0x660F63, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pcmpgtb", 0x660F64, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pcmpgtw", 0x660F65, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pcmpgtd", 0x660F66, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"packuswb", 0x660F67, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"punpckhbw", 0x660F68, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"punpckhwd", 0x660F69, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"punpckhdq", 0x660F6A, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"packssdw", 0x660F6B, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"punpcklqdq", 0x660F6C, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"punpckhqdq", 0x660F6D, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pcmpeqb", 0x660F74, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pcmpeqw", 0x660F75, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pcmpeqd", 0x660F76, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"paddq", 0x660FD4, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pmullw", 0x660FD5, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psubusb", 0x660FD8, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psubusw", 0x660FD9, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pminub", 0x660FDA, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pand", 0x660FDB, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"paddusb", 0x660FDC, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"paddusw", 0x660FDD, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pmaxub", 0x660FDE, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pandn", 0x660FDF, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pavgb", 0x660FE0, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pavgw", 0x660FE3, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pmulhuw", 0x660FE4, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pmulhw", 0x660FE5, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psubsb", 0x660FE8, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psubsw", 0x660FE9, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pminsw", 0x660FEA, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"por", 0x660FEB, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"paddsb", 0x660FEC, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"paddsw", 0x660FED, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pmaxsw", 0x660FEE, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pxor", 0x660FEF, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pmuludq", 0x660FF4, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"pmaddwd", 0x660FF5, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psadbw", 0x660FF6, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psubb", 0x660FF8, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psubw", 0x660FF9, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psubd", 0x660FFA, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"psubq", 0x660FFB, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"paddb", 0x660FFC, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"paddw", 0x660FFD, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"paddd", 0x660FFE, EXT_R, SZ, F_MP, {C_XM, C_X}},
    {"fchs", 0xD9E0, EXT_NONE, SZ, 0, {C_NONE}},
    {"fabs", 0xD9E1, EXT_NONE, SZ, 0, {C_NONE}},
    {"ftst", 0xD9E4, EXT_NONE, SZ, 0, {C_NONE}},
    {"fxam", 0xD9E5, EXT_NONE, SZ, 0, {C_NONE}},
    {"fld1", 0xD9E8, EXT_NONE, SZ, 0, {C_NONE}},
    {"fldl2t", 0xD9E9, EXT_NONE, SZ, 0, {C_NONE}},
    {"fldl2e", 0xD9EA, EXT_NONE, SZ, 0, {C_NONE}},
    {"fldpi", 0xD9EB, EXT_NONE, SZ, 0, {C_NONE}},
    {"fldlg2", 0xD9EC, EXT_NONE, SZ, 0, {C_NONE}},
    {"fldln2", 0xD9ED, EXT_NONE, SZ, 0, {C_NONE}},
    {"fldz", 0xD9EE, EXT_NONE, SZ, 0, {C_NONE}},
    {"f2xm1", 0xD9F0, EXT_NONE, SZ, 0, {C_NONE}},
    {"fyl2x", 0xD9F1, EXT_NONE, SZ, 0, {C_NONE}},
    {"fptan", 0xD9F2, EXT_NONE, SZ, 0, {C_NONE}},
    {"fpatan", 0xD9F3, EXT_NONE, SZ, 0, {C_NONE}},
    {"fxtract", 0xD9F4, EXT_NONE, SZ, 0, {C_NONE}},
    {"fprem1", 0xD9F5, EXT_NONE, SZ, 0, {C_NONE}},
    {"fdecstp", 0xD9F6, EXT_NONE, SZ, 0, {C_NONE}},
    {"fincstp", 0xD9F7, EXT_NONE, SZ, 0, {C_NONE}},
    {"fprem", 0xD9F8, EXT_NONE, SZ, 0, {C_NONE}},
    {"fyl2xp1", 0xD9F9, EXT_NONE, SZ, 0, {C_NONE}},
    {"fsqrt", 0xD9FA, EXT_NONE, SZ, 0, {C_NONE}},
    {"fsincos", 0xD9FB, EXT_NONE, SZ, 0, {C_NONE}},
    {"frndint", 0xD9FC, EXT_NONE, SZ, 0, {C_NONE}},
    {"fscale", 0xD9FD, EXT_NONE, SZ, 0, {C_NONE}},
    {"fsin", 0xD9FE, EXT_NONE, SZ, 0, {C_NONE}},
    {"fcos", 0xD9FF, EXT_NONE, SZ, 0, {C_NONE}},
    {"fnop", 0xD9D0, EXT_NONE, SZ, 0, {C_NONE}},
    {"fninit", 0xDBE3, EXT_NONE, SZ, 0, {C_NONE}},
    {"finit", 0x9BDBE3, EXT_NONE, SZ, 0, {C_NONE}},
    {"fnclex", 0xDBE2, EXT_NONE, SZ, 0, {C_NONE}},
    {"fclex", 0x9BDBE2, EXT_NONE, SZ, 0, {C_NONE}},
    {"fcompp", 0xDED9, EXT_NONE, SZ, 0, {C_NONE}},
    {"fucompp", 0xDAE9, EXT_NONE, SZ, 0, {C_NONE}},
    {"flds", 0xD9, 0, SZ, 0, {C_M}},
    {"fldl", 0xDD, 0, SZ, 0, {C_M}},
    {"fldt", 0xDB, 5, SZ, 0, {C_M}},
    {"filds", 0xDF, 0, SZ, 0, {C_M}},
    {"fildl", 0xDB, 0, SZ, 0, {C_M}},
    {"fildq", 0xDF, 5, SZ, 0, {C_M}},
    {"fildll", 0xDF, 5, SZ, 0, {C_M}},
    {"fsts", 0xD9, 2, SZ, 0, {C_M}},
    {"fstl", 0xDD, 2, SZ, 0, {C_M}},
    {"fstps", 0xD9, 3, SZ, 0, {C_M}},
    {"fstpl", 0xDD, 3, SZ, 0, {C_M}},
    {"fstpt", 0xDB, 7, SZ, 0, {C_M}},
    {"fists", 0xDF, 2, SZ, 0, {C_M}},
    {"fistl", 0xDB, 2, SZ, 0, {C_M}},
    {"fistps", 0xDF, 3, SZ, 0, {C_M}},
    {"fistpl", 0xDB, 3, SZ, 0, {C_M}},
    {"fistpq", 0xDF, 7, SZ, 0, {C_M}},
    {"fistpll", 0xDF, 7, SZ, 0, {C_M}},
    {"fisttps", 0xDF, 1, SZ, 0, {C_M}},
    {"fisttpl", 0xDB, 1, SZ, 0, {C_M}},
    {"fisttpq", 0xDD, 1, SZ, 0, {C_M}},
    {"fldcw", 0xD9, 5, SZ, 0, {C_M}},
    {"fnstcw", 0xD9, 7, SZ, 0, {C_M}},
    {"fstcw", 0x9BD9, 7, SZ, 0, {C_M}},
    {"fldenv", 0xD9, 4, SZ, 0, {C_M}},
    {"fnstenv", 0xD9, 6, SZ, 0, {C_M}},
    {"fstenv", 0x9BD9, 6, SZ, 0, {C_M}},
    {"frstor", 0xDD, 4, SZ, 0, {C_M}},
    {"fnsave", 0xDD, 6, SZ, 0, {C_M}},
    {"fsave", 0x9BDD, 6, SZ, 0, {C_M}},
    {"fbld", 0xDF, 4, SZ, 0, {C_M}},
    {"fbstp", 0xDF, 6, SZ, 0, {C_M}},
    {"fadds", 0xD8, 0, SZ, 0, {C_M}},
    {"faddl", 0xDC, 0, SZ, 0, {C_M}},
    {"fmuls", 0xD8, 1, SZ, 0, {C_M}},
    {"fmull", 0xDC, 1, SZ, 0, {C_M}},
    {"fcoms", 0xD8, 2, SZ, 0, {C_M}},
    {"fcoml", 0xDC, 2, SZ, 0, {C_M}},
    {"fcomps", 0xD8, 3, SZ, 0, {C_M}},
    {"fcompl", 0xDC, 3, SZ, 0, {C_M}},
    {"fsubs", 0xD8, 4, SZ, 0, {C_M}},
    {"fsubl", 0xDC, 4, SZ, 0, {C_M}},
    {"fsubrs", 0xD8, 5, SZ, 0, {C_M}},
    {"fsubrl", 0xDC, 5, SZ, 0, {C_M}},
    {"fdivs", 0xD8, 6, SZ, 0, {C_M}},
    {"fdivl", 0xDC, 6, SZ, 0, {C_M}},
    {"fdivrs", 0xD8, 7, SZ, 0, {C_M}},
    {"fdivrl", 0xDC, 7, SZ, 0, {C_M}},
    {"fiadds", 0xDE, 0, SZ, 0, {C_M}},
    {"fiaddl", 0xDA, 0, SZ, 0, {C_M}},
    {"fimuls", 0xDE, 1, SZ, 0, {C_M}},
    {"fimull", 0xDA, 1, SZ, 0, {C_M}},
    {"ficoms", 0xDE, 2, SZ, 0, {C_M}},
    {"ficoml", 0xDA, 2, SZ, 0, {C_M}},
    {"ficomps", 0xDE, 3, SZ, 0, {C_M}},
    {"ficompl", 0xDA, 3, SZ, 0, {C_M}},
    {"fisubs", 0xDE, 4, SZ, 0, {C_M}},
    {"fisubl", 0xDA, 4, SZ, 0, {C_M}},
    {"fisubrs", 0xDE, 5, SZ, 0, {C_M}},
    {"fisubrl", 0xDA, 5, SZ, 0, {C_M}},
    {"fidivs", 0xDE, 6, SZ, 0, {C_M}},
    {"fidivl", 0xDA, 6, SZ, 0, {C_M}},
    {"fidivrs", 0xDE, 7, SZ, 0, {C_M}},
    {"fidivrl", 0xDA, 7, SZ, 0, {C_M}},
    {"fnstsw", 0xDFE0, EXT_NONE, SW, F_NOSIZE, {C_ACC}},
    {"fnstsw", 0xDD, 7, SZ, 0, {C_M}},
    {"fstsw", 0x9BDFE0, EXT_NONE, SW, F_NOSIZE, {C_ACC}},
    {"fstsw", 0x9BDD, 7, SZ, 0, {C_M}},
    {"fld", 0xD9C0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fst", 0xDDD0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fstp", 0xDDD8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"ffree", 0xDDC0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fxch", 0xD9C8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fxch", 0xD9C9, EXT_NONE, SZ, 0, {C_NONE}},
    {"fucom", 0xDDE0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fucom", 0xDDE1, EXT_NONE, SZ, 0, {C_NONE}},
    {"fucomp", 0xDDE8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fucomp", 0xDDE9, EXT_NONE, SZ, 0, {C_NONE}},
    {"fcom", 0xD8D0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fcom", 0xD8D1, EXT_NONE, SZ, 0, {C_NONE}},
    {"fcomp", 0xD8D8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fcomp", 0xD8D9, EXT_NONE, SZ, 0, {C_NONE}},
    {"fadd", 0xD8C0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fadd", 0xDCC0, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fmul", 0xD8C8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fmul", 0xDCC8, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fsub", 0xD8E0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fsub", 0xDCE0, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fsubr", 0xD8E8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fsubr", 0xDCE8, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fdiv", 0xD8F0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fdiv", 0xDCF0, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fdivr", 0xD8F8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fdivr", 0xDCF8, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"faddp", 0xDEC0, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"faddp", 0xDEC0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"faddp", 0xDEC1, EXT_NONE, SZ, 0, {C_NONE}},
    {"fmulp", 0xDEC8, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fmulp", 0xDEC8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fmulp", 0xDEC9, EXT_NONE, SZ, 0, {C_NONE}},
    {"fsubp", 0xDEE0, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fsubp", 0xDEE0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fsubp", 0xDEE1, EXT_NONE, SZ, 0, {C_NONE}},
    {"fsubrp", 0xDEE8, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fsubrp", 0xDEE8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fsubrp", 0xDEE9, EXT_NONE, SZ, 0, {C_NONE}},
    {"fdivp", 0xDEF0, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fdivp", 0xDEF0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fdivp", 0xDEF1, EXT_NONE, SZ, 0, {C_NONE}},
    {"fdivrp", 0xDEF8, EXT_NONE, SZ, F_REG, {C_ST, C_STI}},
    {"fdivrp", 0xDEF8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fdivrp", 0xDEF9, EXT_NONE, SZ, 0, {C_NONE}},
    {"fcomi", 0xDBF0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcomi", 0xDBF0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fcomip", 0xDFF0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcomip", 0xDFF0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fcompi", 0xDFF0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcompi", 0xDFF0, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fucomi", 0xDBE8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fucomi", 0xDBE8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fucomip", 0xDFE8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fucomip", 0xDFE8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fucompi", 0xDFE8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fucompi", 0xDFE8, EXT_NONE, SZ, F_REG, {C_STI}},
    {"fcmovb", 0xDAC0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcmove", 0xDAC8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcmovbe", 0xDAD0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcmovu", 0xDAD8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcmovnb", 0xDBC0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcmovne", 0xDBC8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcmovnbe", 0xDBD0, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"fcmovnu", 0xDBD8, EXT_NONE, SZ, F_REG, {C_STI, C_ST}},
    {"endbr32", 0xF30F1EFB, EXT_NONE, SZ, 0, {C_NONE}},
    {"endbr64", 0xF30F1EFA, EXT_NONE, SZ, 0, {C_NONE}},
    {"lock", 0xF0, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"rep", 0xF3, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"repe", 0xF3, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"repz", 0xF3, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"repne", 0xF2, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"repnz", 0xF2, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"data16", 0x66, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"data32", 0x66, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"addr16", 0x67, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"addr32", 0x67, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"cs", 0x2E, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"ds", 0x3E, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"es", 0x26, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"ss", 0x36, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"fs", 0x64, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"gs", 0x65, EXT_NONE, SZ, F_PREFIX, {C_NONE}},
    {"notrack", 0x3E, EXT_NONE, SZ, F_PREFIX, {C_NONE}}
};

static char *predicates[PREDICATES] = {"eq", "lt", "le", "unord", "neq", "nlt", "nle", "ord"};

static struct condition conditions[CONDITIONS] = {
    {"o", 0}, {"no", 1}, {"b", 2}, {"c", 2}, {"nae", 2}, {"ae", 3}, {"nb", 3}, {"nc", 3},
    {"e", 4}, {"z", 4}, {"ne", 5}, {"nz", 5}, {"be", 6}, {"na", 6}, {"a", 7}, {"nbe", 7},
    {"s", 8}, {"ns", 9}, {"p", 10}, {"pe", 10}, {"np", 11}, {"po", 11}, {"l", 12}, {"nge", 12},
    {"ge", 13}, {"nl", 13}, {"le", 14}, {"ng", 14}, {"g", 15}, {"nle", 15}
};

static unsigned int hashtable[TEMPLATEHASH];
static unsigned int groups[TEMPLATES];
static unsigned int ready;
static unsigned int ambiguous;
static unsigned int mode;
static unsigned int defaultmode;
static struct instruction instruction;
static unsigned char segmentprefix[SEGMENTS] = {0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65};

static unsigned int regclass(unsigned int reg)
{

    return (reg >> 4) & 0xF;

}

static unsigned int regnum(unsigned int reg)
{

    return reg & 0xF;

}

static unsigned int isgpr(unsigned int reg)
{

    unsigned int class = regclass(reg);

    return class >= RC_R8 && class <= RC_R64;

}

static unsigned int regsize(unsigned int reg)
{

    switch (regclass(reg))
    {

    case RC_R8:
        return SB;

    case RC_R16:
        return SW;

    case RC_R32:
        return SL;

    case RC_R64:
        return SQ;

    }

    return 0;

}

static unsigned int modesize(void)
{

    return (mode == 16) ? SW : ((mode == 32) ? SL : SQ);

}

static unsigned int matchtext(struct line *line, unsigned int start, unsigned int length, char *name)
{

    return cstring_length(name) == length && buffer_match(&line->data[start], name, length);

}

static void buildhash(void)
{

    unsigned int i;

    buffer_clear(hashtable, sizeof (unsigned int) * TEMPLATEHASH);

    for (i = 0; i < TEMPLATES; i++)
    {

        char *name = templates[i].name;
        unsigned int bucket;

        if (i && cstring_match(templates[i - 1].name, name))
        {

            groups[i] = groups[i - 1];

            continue;

        }

        groups[i] = i;

        for (bucket = djb_hash(cstring_length(name), name) % TEMPLATEHASH; hashtable[bucket]; bucket = (bucket + 1) % TEMPLATEHASH);

        hashtable[bucket] = i + 1;

    }

    ready = 1;

}

static char names16[GPRS][REGNAMESIZE] = {{'a', 'x'}, {'c', 'x'}, {'d', 'x'}, {'b', 'x'}, {'s', 'p'}, {'b', 'p'}, {'s', 'i'}, {'d', 'i'}};
static char names8[GPRS][REGNAMESIZE] = {{'a', 'l'}, {'c', 'l'}, {'d', 'l'}, {'b', 'l'}, {'a', 'h'}, {'c', 'h'}, {'d', 'h'}, {'b', 'h'}};
static char namesseg[SEGMENTS][REGNAMESIZE] = {{'e', 's'}, {'c', 's'}, {'s', 's'}, {'d', 's'}, {'f', 's'}, {'g', 's'}};

static unsigned int makereg(unsigned int class, unsigned int number)
{

    return (class << 4) | number;

}

static unsigned int readdecimal(struct line *line, unsigned int start, unsigned int end)
{

    unsigned int value = 0;

    if (start < end && end - start <= 2)
    {

        unsigned int i;

        for (i = start; i < end; i++)
        {

            if (!line_isdigit((unsigned char)line->data[i]))
                return 0xFFFF;

            value = value * 10 + line->data[i] - '0';

        }

    }

    else
    {

        return 0xFFFF;

    }

    return value;

}

static unsigned int resolveregister(struct line *line, unsigned int start, unsigned int length)
{

    unsigned int c0 = (unsigned char)line->data[start];
    unsigned int c1 = (length > 1) ? (unsigned char)line->data[start + 1] : 0;
    unsigned int c2 = (length > 2) ? (unsigned char)line->data[start + 2] : 0;
    unsigned int i;

    if (length == 2)
    {

        for (i = 0; i < GPRS; i++)
        {

            if (c0 == (unsigned char)names16[i][0] && c1 == (unsigned char)names16[i][1])
                return makereg(RC_R16, i);

            if (c0 == (unsigned char)names8[i][0] && c1 == (unsigned char)names8[i][1])
                return makereg(RC_R8, i) | ((i >= 4) ? REG_HIGH : 0);

        }

        for (i = 0; i < SEGMENTS; i++)
        {

            if (c0 == (unsigned char)namesseg[i][0] && c1 == (unsigned char)namesseg[i][1])
                return makereg(RC_SREG, i);

        }

    }

    if (length == 3 && (c0 == 'e' || c0 == 'r'))
    {

        for (i = 0; i < GPRS; i++)
        {

            if (c1 == (unsigned char)names16[i][0] && c2 == (unsigned char)names16[i][1])
                return makereg((c0 == 'e') ? RC_R32 : RC_R64, i);

        }

    }

    if (length == 3 && c2 == 'l')
    {

        for (i = 4; i < GPRS; i++)
        {

            if (c0 == (unsigned char)names16[i][0] && c1 == (unsigned char)names16[i][1])
                return makereg(RC_R8, i) | REG_REX;

        }

    }

    if (length != 2 || c0 != 's' || c1 != 't')
    {

        if (length < 4 || !matchtext(line, start, 3, "xmm"))
        {

            if (!matchtext(line, start, length, "rip"))
            {

                if (!matchtext(line, start, length, "eip"))
                {

                    if (c0 == 'r' && length >= 2 && line_isdigit((unsigned char)line->data[start + 1]))
                    {

                        unsigned int last = (unsigned char)line->data[start + length - 1];
                        unsigned int class = RC_R64;
                        unsigned int end = start + length;
                        unsigned int number;

                        if (last == 'd')
                            class = RC_R32;
                        else if (last == 'w')
                            class = RC_R16;
                        else if (last == 'b' || last == 'l')
                            class = RC_R8;

                        if (class != RC_R64)
                            end--;

                        number = readdecimal(line, start + 1, end);

                        if (number >= 8 && number <= 15)
                            return makereg(class, number);

                        return 0;

                    }

                    if (length < 3 || c0 != 'c' || line->data[start + 1] != 'r')
                    {

                        if (length >= 3 && c0 == 'd' && (line->data[start + 1] == 'r' || line->data[start + 1] == 'b'))
                        {

                            unsigned int number = readdecimal(line, start + 2, start + length);

                            return (number <= 7) ? makereg(RC_DREG, number) : 0;

                        }

                    }

                    else
                    {

                        unsigned int number = readdecimal(line, start + 2, start + length);

                        return (number <= 15) ? makereg(RC_CREG, number) : 0;

                    }

                }

                else
                {

                    return makereg(RC_EIP, 0);

                }

            }

            else
            {

                return makereg(RC_RIP, 0);

            }

        }

        else
        {

            unsigned int number = readdecimal(line, start + 3, start + length);

            return (number <= 15) ? makereg(RC_XMM, number) : 0;

        }

    }

    else
    {

        return makereg(RC_ST, 0);

    }

    return 0;

}

static unsigned int parseregister(struct line *line)
{

    unsigned int start;
    unsigned int reg;

    line->offset++;

    start = line->offset;

    while (line->offset < line->end && (line_isident(line_peek(line))))
        line->offset++;

    reg = (line->offset > start) ? resolveregister(line, start, line->offset - start) : 0;

    if (reg && regclass(reg) == RC_ST && line_peek(line) == '(')
    {

        unsigned int number;

        line->offset++;

        number = line_peek(line) - '0';

        if (number > 7 || line_peekat(line, 1) != ')')
            return 0;

        line->offset += 2;
        reg = makereg(RC_ST, number);

    }

    if (!reg)
    {

        struct token token;

        token.start = start;
        token.length = line->offset - start;

        core_errortoken("Invalid register: %", line, token);

    }

    return reg;

}

static unsigned int isaddressgroup(struct line *line)
{

    unsigned int i = line->offset + 1;

    while (i < line->end && (line->data[i] == ' ' || line->data[i] == '\t'))
        i++;

    return i < line->end && (line->data[i] == '%' || line->data[i] == ',');

}

static unsigned int invalid(struct operand *op)
{

    op->kind = OP_NONE;

    return op->kind;

}

static unsigned int parseoperand(struct operand *op, struct line *line)
{

    buffer_clear(op, sizeof (struct operand));

    if (line_accept(line, '*'))
        op->indirect = 1;

    line_skipspace(line);

    if (line_peek(line) != '$')
    {

        if (line_peek(line) == '%')
        {

            unsigned int reg = parseregister(line);

            if (!reg)
                return invalid(op);

            if (regclass(reg) == RC_SREG && line_accept(line, ':'))
            {

                op->segment = regnum(reg) + 1;

            }

            else
            {

                op->kind = OP_REG;
                op->reg = reg;

                return op->kind;

            }

        }

        op->kind = OP_MEM;

        line_skipspace(line);

        if (!(line_peek(line) == '(' && isaddressgroup(line)))
        {

            op->expr = expr_parse(line);
            op->hasexpr = 1;

        }

        line_skipspace(line);

        if (line_peek(line) == '(')
        {

            line->offset++;

            line_skipspace(line);

            if (line_peek(line) == '%')
            {

                op->base = parseregister(line);

                if (!op->base)
                    return invalid(op);

            }

            if (line_accept(line, ','))
            {

                line_skipspace(line);

                if (line_peek(line) == '%')
                {

                    op->index = parseregister(line);

                    if (!op->index)
                        return invalid(op);

                }

                op->scale = 1;

                if (line_accept(line, ','))
                {

                    struct expr scale = expr_parseconstant(line);

                    op->scale = scale.value.low;

                    if (op->scale != 1 && op->scale != 2 && op->scale != 4 && op->scale != 8)
                    {

                        core_error("Invalid scale factor");

                        return invalid(op);

                    }

                }

            }

            if (!line_accept(line, ')'))
            {

                core_error("Missing ')' in memory operand");

                return invalid(op);

            }

        }

        if (!op->hasexpr && !op->base && !op->index)
        {

            core_error("Invalid memory operand");

            return invalid(op);

        }

    }

    else
    {

        line->offset++;

        op->kind = OP_IMM;
        op->expr = expr_parse(line);
        op->hasexpr = 1;

    }

    return op->kind;

}

static unsigned int findtemplate(struct line *line, unsigned int start, unsigned int length)
{

    unsigned int bucket;

    for (bucket = djb_hash(length, &line->data[start]) % TEMPLATEHASH; hashtable[bucket]; bucket = (bucket + 1) % TEMPLATEHASH)
    {

        if (matchtext(line, start, length, templates[hashtable[bucket] - 1].name))
            return hashtable[bucket];

    }

    return 0;

}

static unsigned int findnamed(char *name)
{

    unsigned int i;

    for (i = 0; i < TEMPLATES; i++)
    {

        if (cstring_match(templates[i].name, name))
            return i + 1;

    }

    return 0;

}

static unsigned int findcondition(struct line *line, unsigned int start, unsigned int length)
{

    unsigned int i;

    for (i = 0; i < CONDITIONS; i++)
    {

        if (matchtext(line, start, length, conditions[i].name))
            return conditions[i].value + 1;

    }

    return 0;

}

static unsigned int suffixsize(unsigned int c)
{

    switch (c)
    {

    case 'b':
        return SB;

    case 'w':
        return SW;

    case 'l':
        return SL;

    case 'q':
        return SQ;

    }

    return 0;

}

static struct lookup lookupconditional(struct line *line, struct token name, unsigned int length, unsigned int size)
{

    struct lookup result;
    unsigned int cc;

    result.first = 0;
    result.size = size;
    result.cc = 0;

    if (length >= 2 && line->data[name.start] == 'j' && (cc = findcondition(line, name.start + 1, length - 1)))
    {

        result.first = findnamed("jcc");
        result.cc = cc - 1;

    }

    else if (length >= 4 && matchtext(line, name.start, 3, "set") && (cc = findcondition(line, name.start + 3, length - 3)))
    {

        result.first = findnamed("setcc");
        result.cc = cc - 1;

    }

    else if (length >= 5 && matchtext(line, name.start, 4, "cmov") && (cc = findcondition(line, name.start + 4, length - 4)))
    {

        result.first = findnamed("cmovcc");
        result.cc = cc - 1;

    }

    return result;

}

static struct lookup lookuppredicate(struct line *line, struct token name)
{

    struct lookup result;
    unsigned int end = name.start + name.length;

    result.first = 0;
    result.size = 0;
    result.cc = 0;

    if (name.length >= 6 && matchtext(line, name.start, 3, "cmp"))
    {

        unsigned int i;

        for (i = 0; i < PREDICATES; i++)
        {

            if (matchtext(line, name.start + 3, name.length - 5, predicates[i]))
            {

                if (matchtext(line, end - 2, 2, "ps"))
                    result.first = findnamed("cmpccps");
                else if (matchtext(line, end - 2, 2, "pd"))
                    result.first = findnamed("cmpccpd");
                else if (matchtext(line, end - 2, 2, "ss"))
                    result.first = findnamed("cmpccss");
                else if (matchtext(line, end - 2, 2, "sd"))
                    result.first = findnamed("cmpccsd");

                result.cc = i;

                break;

            }

        }

    }

    return result;

}

static struct lookup lookupstripped(struct line *line, struct token name)
{

    struct lookup result;
    unsigned int size = suffixsize((unsigned char)line->data[name.start + name.length - 1]);

    result.first = 0;
    result.size = size;
    result.cc = 0;

    if (size && name.length >= 2)
    {

        result.first = findtemplate(line, name.start, name.length - 1);

        if (result.first)
            return result;

    }

    else
    {

        return result;

    }

    return lookupconditional(line, name, name.length - 1, size);

}

static struct lookup lookup(struct line *line, struct token name)
{

    struct lookup result;

    result.first = findtemplate(line, name.start, name.length);
    result.size = 0;
    result.cc = 0;

    if (!result.first)
    {

        result = lookupconditional(line, name, name.length, 0);

        if (!result.first)
        {

            result = lookuppredicate(line, name);

            if (result.first)
                return result;

        }

        else
        {

            return result;

        }

    }

    else
    {

        return result;

    }

    return lookupstripped(line, name);

}

static unsigned int fitsany(struct num value, unsigned int bits)
{

    return num_fits(value, bits) || num_fitsu(value, bits);

}

static unsigned int sizebits(unsigned int size)
{

    switch (size)
    {

    case SB:
        return 8;

    case SW:
        return 16;

    case SL:
        return 32;

    }

    return 64;

}

static unsigned int matchimmediate(struct operand *op, unsigned int size)
{

    if (expr_isplain(&op->expr))
    {

        if (size == SQ)
            return num_fits(op->expr.value, 32);

    }

    else
    {

        return 1;

    }

    return fitsany(op->expr.value, sizebits(size));

}

static unsigned int matchimm8(struct operand *op, unsigned int size)
{

    unsigned int bits = sizebits(size);

    if (expr_isplain(&op->expr))
    {

        if (size != SQ)
        {

            if (!fitsany(op->expr.value, bits))
                return 0;

        }

        else
        {

            return num_fits(op->expr.value, 8);

        }

    }

    else
    {

        return 0;

    }

    return num_fits(num_extend(op->expr.value, bits), 8);

}

static unsigned int isabsolute(struct operand *op)
{

    return op->kind == OP_MEM && !op->base && !op->index && op->hasexpr;

}

static unsigned int matchclass(unsigned int class, struct operand *op, unsigned int size)
{

    if (!op->indirect || class == C_IND)
    {

        switch (class)
        {

        case C_R:
            return op->kind == OP_REG && isgpr(op->reg) && regsize(op->reg) == size;

        case C_RM:
            return (op->kind == OP_REG && isgpr(op->reg) && regsize(op->reg) == size) || op->kind == OP_MEM;

        case C_M:
            return op->kind == OP_MEM;

        case C_RM8:
            return (op->kind == OP_REG && regsize(op->reg) == SB) || op->kind == OP_MEM;

        case C_RM16:
            return (op->kind == OP_REG && regsize(op->reg) == SW) || op->kind == OP_MEM;

        case C_RM32:
            return (op->kind == OP_REG && regsize(op->reg) == SL) || op->kind == OP_MEM;

        case C_I:
            return op->kind == OP_IMM && matchimmediate(op, size);

        case C_I8:
            return op->kind == OP_IMM && matchimm8(op, size);

        case C_U8:
            return op->kind == OP_IMM && (!expr_isplain(&op->expr) || fitsany(op->expr.value, 8));

        case C_I16:
            return op->kind == OP_IMM && (!expr_isplain(&op->expr) || fitsany(op->expr.value, 16));

        case C_I64:
            return op->kind == OP_IMM;

        case C_ONE:
            return op->kind == OP_IMM && expr_isplain(&op->expr) && num_equal(op->expr.value, num_make(1));

        case C_ACC:
            return op->kind == OP_REG && isgpr(op->reg) && regsize(op->reg) == size && regnum(op->reg) == 0;

        case C_CL:
            return op->kind == OP_REG && op->reg == makereg(RC_R8, 1);

        case C_DX:
            if (op->kind == OP_REG)
                return op->reg == makereg(RC_R16, 2);

            return op->kind == OP_MEM && op->base == makereg(RC_R16, 2) && !op->index && !op->hasexpr && !op->segment;

        case C_SREG:
            return op->kind == OP_REG && regclass(op->reg) == RC_SREG;

        case C_CREG:
            return op->kind == OP_REG && regclass(op->reg) == RC_CREG;

        case C_DREG:
            return op->kind == OP_REG && regclass(op->reg) == RC_DREG;

        case C_REL:
            return isabsolute(op) && !op->segment;

        case C_IND:
            return op->indirect && ((op->kind == OP_REG && isgpr(op->reg)) || op->kind == OP_MEM);

        case C_MOFFS:
            return isabsolute(op) && mode != 64;

        case C_MOFFS64:
            return isabsolute(op) && mode == 64;

        case C_X:
        case C_XR:
            return op->kind == OP_REG && regclass(op->reg) == RC_XMM;

        case C_XM:
            return (op->kind == OP_REG && regclass(op->reg) == RC_XMM) || op->kind == OP_MEM;

        case C_ST:
            return op->kind == OP_REG && op->reg == makereg(RC_ST, 0);

        case C_STI:
            return op->kind == OP_REG && regclass(op->reg) == RC_ST;

        }

    }

    return 0;

}

static unsigned int isrmclass(unsigned int class)
{

    return class == C_RM || class == C_M || class == C_RM8 || class == C_RM16 || class == C_RM32 || class == C_IND || class == C_XM || class == C_XR;

}

static unsigned int isregclass(unsigned int class)
{

    return class == C_R || class == C_SREG || class == C_CREG || class == C_DREG || class == C_X;

}

static unsigned int isimmclass(unsigned int class)
{

    return class == C_I || class == C_I8 || class == C_U8 || class == C_I16 || class == C_I64;

}

static unsigned int issizeclass(unsigned int class)
{

    return class == C_R || class == C_RM || class == C_ACC || class == C_I || class == C_I8;

}

static unsigned int countops(struct template *template)
{

    unsigned int count;

    for (count = 0; count < OPERANDS && template->ops[count]; count++);

    return count;

}

#define SIZE_INVALID                    0x100
#define SIZE_AMBIGUOUS                  0x200

static unsigned int choosesize(struct template *template, unsigned int suffix)
{

    unsigned int sizes = template->sizes & SBWLQ;

    if (!suffix)
    {

        unsigned int size = 0;
        unsigned int dependent = 0;
        unsigned int i;

        for (i = 0; i < instruction.nops; i++)
        {

            struct operand *op = &instruction.ops[i];
            unsigned int class = template->ops[i];

            if (!issizeclass(class))
                continue;

            dependent = 1;

            if ((class == C_R || class == C_RM || class == C_ACC) && op->kind == OP_REG && isgpr(op->reg))
            {

                if (size && size != regsize(op->reg))
                    return SIZE_INVALID;

                size = regsize(op->reg);

            }

        }

        if (!size)
        {

            if (!(template->flags & F_D64))
            {

                if (dependent || !sizes || (sizes & (sizes - 1)))
                {

                    if (template->sizes & SZ)
                        return 0;

                }

                else
                {

                    return sizes;

                }

            }

            else
            {

                return modesize();

            }

        }

        else
        {

            return (sizes & size) ? size : SIZE_INVALID;

        }

    }

    else
    {

        return (template->sizes & suffix) ? suffix : SIZE_INVALID;

    }

    return SIZE_AMBIGUOUS;

}

static struct roles getroles(struct template *template)
{

    struct roles roles;
    unsigned int count = countops(template);
    unsigned int i;

    buffer_clear(&roles, sizeof (struct roles));

    for (i = 0; i < count; i++)
    {

        unsigned int class = template->ops[i];

        if (isimmclass(class))
        {

            if (!roles.imm)
                roles.imm = i + 1;
            else
                roles.imm2 = i + 1;

        }

        if (class == C_MOFFS || class == C_MOFFS64)
            roles.moffs = i + 1;

        if ((template->flags & F_REG) && (class == C_R || class == C_STI) && !roles.opreg)
            roles.opreg = i + 1;

        if (template->ext != EXT_NONE && isrmclass(class) && !roles.rm)
            roles.rm = i + 1;

    }

    if (template->ext != EXT_NONE && !roles.rm)
    {

        for (i = 0; i < count; i++)
        {

            if (template->ops[i] == C_R)
                roles.rm = i + 1;

        }

    }

    if (template->ext == EXT_R)
    {

        for (i = 0; i < count; i++)
        {

            if (isregclass(template->ops[i]) && i + 1 != roles.rm)
            {

                roles.reg = i + 1;

                break;

            }

        }

        if (!roles.reg)
            roles.reg = roles.rm;

    }

    return roles;

}

static unsigned int addresssize(struct operand *op)
{

    unsigned int reg = (op->base) ? op->base : op->index;

    if (reg)
    {

        switch (regclass(reg))
        {

        case RC_R16:
            return 16;

        case RC_R32:
        case RC_EIP:
            return 32;

        }

    }

    else
    {

        return mode;

    }

    return 64;

}

static void addprefix(struct encoding *encoding, unsigned int value)
{

    if (encoding->nprefixes < PREFIXES)
        encoding->prefixes[encoding->nprefixes++] = value;

}

static void checkregister(struct encoding *encoding, unsigned int reg)
{

    if (reg)
    {

        if (reg & REG_REX)
            encoding->needrex = 1;

        if (reg & REG_HIGH)
            encoding->high = 1;

        if (regnum(reg) >= 8 && regclass(reg) != RC_CREG)
            encoding->needrex = 1;

        if (mode != 64 && (regclass(reg) == RC_R64 || regclass(reg) == RC_RIP || (regclass(reg) != RC_CREG && regnum(reg) >= 8)))
            core_error("64-bit register used outside of 64-bit mode");

    }

}

static unsigned int encodememory16(struct encoding *encoding, struct operand *op, unsigned int field)
{

    unsigned int bx = makereg(RC_R16, 3);
    unsigned int bp = makereg(RC_R16, 5);
    unsigned int si = makereg(RC_R16, 6);
    unsigned int di = makereg(RC_R16, 7);
    unsigned int base = op->base;
    unsigned int index = op->index;
    unsigned int plain = expr_isplain(&op->expr);

    if ((base == si || base == di) && (index == bx || index == bp))
    {

        base = op->index;
        index = op->base;

    }

    if (op->scale <= 1)
    {

        if (base || index)
        {

            unsigned int rm;

            if (!index && base == si)
                rm = 4;
            else if (!index && base == di)
                rm = 5;
            else if (!index && base == bp)
                rm = 6;
            else if (!index && base == bx)
                rm = 7;
            else if (!base && index == si)
                rm = 4;
            else if (!base && index == di)
                rm = 5;
            else if (base == bx && index == si)
                rm = 0;
            else if (base == bx && index == di)
                rm = 1;
            else if (base == bp && index == si)
                rm = 2;
            else if (base == bp && index == di)
                rm = 3;
            else
                return 0;

            if ((!op->hasexpr || (plain && num_iszero(op->expr.value))) && rm != 6)
            {

                encoding->modrm = (field << 3) | rm;

            }

            else if (plain && num_fits(op->expr.value, 8))
            {

                encoding->modrm = 0x40 | (field << 3) | rm;
                encoding->disp.size = 1;

            }

            else
            {

                encoding->modrm = 0x80 | (field << 3) | rm;
                encoding->disp.size = 2;

            }

        }

        else
        {

            encoding->modrm = (field << 3) | 6;
            encoding->disp.size = 2;

        }

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int encodememory(struct encoding *encoding, struct operand *op, unsigned int field)
{

    unsigned int size = addresssize(op);
    unsigned int plain = expr_isplain(&op->expr);
    unsigned int base = op->base;
    unsigned int index = op->index;

    encoding->hasmodrm = 1;
    encoding->disp.expr = (op->hasexpr) ? op->expr : expr_make(num_make(0));
    encoding->disp.kind = CORE_RELOC_ABSOLUTE;

    if (op->segment)
        addprefix(encoding, segmentprefix[op->segment - 1]);

    if (size != mode)
    {

        if (mode == 64 && size == 16)
        {

            core_error("16-bit addressing is not allowed in 64-bit mode");

            return 0;

        }

        if (mode != 64 && size == 64)
        {

            core_error("64-bit addressing is not allowed outside of 64-bit mode");

            return 0;

        }

        addprefix(encoding, 0x67);

    }

    if (size == 16)
    {

        if (!encodememory16(encoding, op, field & 7))
        {

            core_error("Invalid 16-bit addressing mode");

            return 0;

        }

        return 1;

    }

    if (!base || !index || regclass(base) == regclass(index))
    {

        if (!index || regnum(index) != 4 || regclass(index) == RC_RIP)
        {

            checkregister(encoding, base);
            checkregister(encoding, index);

            if (base && (regclass(base) == RC_RIP || regclass(base) == RC_EIP))
            {

                if (index || mode != 64)
                {

                    core_error("Invalid use of instruction pointer");

                    return 0;

                }

                encoding->modrm = (field & 7) << 3 | 5;
                encoding->disp.size = 4;
                encoding->disp.kind = CORE_RELOC_PCREL;
                encoding->rip = 1;

                return 1;

            }

            if (size == 64)
                encoding->disp.kind = CORE_RELOC_SIGNED;

            if (base || index)
            {

                if (index)
                {

                    unsigned int scale = (op->scale == 8) ? 3 : ((op->scale == 4) ? 2 : ((op->scale == 2) ? 1 : 0));

                    encoding->hassib = 1;
                    encoding->sib = (scale << 6) | ((regnum(index) & 7) << 3) | ((base) ? regnum(base) & 7 : 5);
                    encoding->rex |= (regnum(index) & 8) ? 0x02 : 0;

                    if (!base)
                    {

                        encoding->modrm = (field & 7) << 3 | 4;
                        encoding->disp.size = 4;

                        return 1;

                    }

                }

                else if ((regnum(base) & 7) == 4)
                {

                    encoding->hassib = 1;
                    encoding->sib = 0x24;

                }

                encoding->rex |= (regnum(base) & 8) ? 0x01 : 0;

                if ((!op->hasexpr || (plain && num_iszero(op->expr.value))) && (regnum(base) & 7) != 5)
                {

                    encoding->modrm = (field & 7) << 3 | ((encoding->hassib) ? 4 : regnum(base) & 7);

                }

                else if (plain && num_fits(op->expr.value, 8))
                {

                    encoding->modrm = 0x40 | (field & 7) << 3 | ((encoding->hassib) ? 4 : regnum(base) & 7);
                    encoding->disp.size = 1;

                }

                else
                {

                    encoding->modrm = 0x80 | (field & 7) << 3 | ((encoding->hassib) ? 4 : regnum(base) & 7);
                    encoding->disp.size = 4;

                }

            }

            else
            {

                if (mode == 64)
                {

                    encoding->modrm = (field & 7) << 3 | 4;
                    encoding->hassib = 1;
                    encoding->sib = 0x25;

                }

                else
                {

                    encoding->modrm = (field & 7) << 3 | 5;

                }

                encoding->disp.size = 4;

            }

        }

        else
        {

            core_error("Stack pointer can not be used as index");

            return 0;

        }

    }

    else
    {

        core_error("Base and index registers differ in size");

        return 0;

    }

    return 1;

}

static unsigned int opcodelength(unsigned int opcode)
{

    if (opcode <= 0xFFFFFF)
    {

        if (opcode <= 0xFFFF)
        {

            if (opcode > 0xFF)
                return 2;

        }

        else
        {

            return 3;

        }

    }

    else
    {

        return 4;

    }

    return 1;

}

static void emitopcode(unsigned int opcode)
{

    unsigned int length = opcodelength(opcode);

    if (length >= 4)
        section_emitbyte(opcode >> 24);

    if (length >= 3)
        section_emitbyte(opcode >> 16);

    if (length >= 2)
        section_emitbyte(opcode >> 8);

    section_emitbyte(opcode);

}

static void emitprefixes(struct encoding *encoding)
{

    unsigned int i;

    for (i = 0; i < encoding->nprefixes; i++)
        section_emitbyte(encoding->prefixes[i]);

}

static void emitfield(struct field *field)
{

    if (field->size)
        section_emitexpr(&field->expr, field->size, field->kind);

}

static void emituserprefixes(void)
{

    unsigned int i;

    for (i = 0; i < instruction.nprefixes; i++)
        section_emitbyte(instruction.prefixes[i]);

}

static void makefield(struct field *field, unsigned int class, struct operand *op, unsigned int size)
{

    buffer_copy(&field->expr, &op->expr, sizeof (struct expr));

    field->kind = CORE_RELOC_ABSOLUTE;

    switch (class)
    {

    case C_I8:
    case C_U8:
        field->size = 1;

        break;

    case C_I16:
        field->size = 2;

        break;

    case C_I64:
        field->size = 8;

        break;

    default:
        field->size = (size == SB) ? 1 : ((size == SW) ? 2 : 4);

        if (size == SQ)
            field->kind = CORE_RELOC_SIGNED;

        break;

    }

}

static unsigned int islocaltarget(struct expr *target)
{

    struct symbol *symbol;

    if (target->add && !target->sub && target->modifier == EXPR_MODIFIER_NONE)
    {

        symbol = symbol_get(target->add);

        if (symbol->flags & SYMBOL_FLAG_WEAK)
            return 0;

    }

    else
    {

        return 0;

    }

    return (symbol->flags & SYMBOL_FLAG_DEFINED) && symbol->section == section_current();

}

static unsigned int fitsshort(struct expr *target, unsigned int address)
{

    struct symbol *symbol = symbol_get(target->add);
    struct num value = num_add(symbol->value, target->value);
    int stretch = section_stretch();
    struct num aim;

    if (symbol->pass != core_pass() && stretch)
    {

        if (stretch < 0 || !section_alignsbetween(section_alignseq(), symbol->alignseq))
            value = num_add(value, num_makesigned(stretch));
        else if (num_lessu(value, num_make(address)))
            return 1;

    }

    aim = num_sub(value, num_make(address));

    return !num_less(aim, num_makesigned(-127)) && !num_less(num_make(128), aim);

}

static void emitrel8(struct expr *target)
{

    struct symbol *symbol = (target->add) ? symbol_get(target->add) : 0;
    unsigned int end = section_offset() + 1;
    struct num displacement = num_make(0);

    if (symbol && (symbol->flags & SYMBOL_FLAG_DEFINED) && symbol->section == section_current())
        displacement = num_sub(num_add(symbol->value, target->value), num_make(end));
    else
        core_errorlate("Branch target not in this section");

    if (!num_fits(displacement, 8))
        core_errorlate("Branch out of range");

    section_emitbyte(displacement.low);

}

static void encodejump(struct template *template)
{

    struct expr target;
    unsigned int index = core_relaxnext();
    unsigned int dispsize = (mode == 16) ? 2 : 4;
    unsigned int isjmp = template->opcode == 0xEB;
    unsigned int start = section_offset() + instruction.nprefixes;
    unsigned int isshort = 0;

    buffer_copy(&target, &instruction.ops[0].expr, sizeof (struct expr));
    expr_reduce(&target);
    emituserprefixes();

    if (core_pass() <= 2)
    {

        isshort = islocaltarget(&target);

        if (!isshort && core_pass() == 2)
            core_relaxsetlong(index);

    }

    else if (!core_relaxislong(index))
    {

        isshort = islocaltarget(&target) && fitsshort(&target, start + 1);

        if (!isshort)
        {

            core_relaxsetlong(index);
            section_setstretch(section_stretch() + ((isjmp) ? dispsize - 1 : dispsize));

        }

    }

    if (!isshort)
    {

        if (isjmp)
            section_emitbyte(0xE9);
        else
            emitopcode(0x0F80 + instruction.cc);

        target.value = num_sub(target.value, num_make(dispsize));

        section_emitexpr(&target, dispsize, CORE_RELOC_BRANCH);

    }

    else
    {

        section_emitbyte((isjmp) ? 0xEB : 0x70 + instruction.cc);
        emitrel8(&target);

    }

}

static void encodecall(void)
{

    struct expr target;
    unsigned int dispsize = (mode == 16) ? 2 : 4;

    buffer_copy(&target, &instruction.ops[0].expr, sizeof (struct expr));
    emituserprefixes();
    section_emitbyte(0xE8);

    target.value = num_sub(target.value, num_make(dispsize));

    section_emitexpr(&target, dispsize, CORE_RELOC_CALL);

}

static void encoderel8(struct template *template)
{

    emituserprefixes();

    if (template->ext && template->ext != mode)
    {

        if ((template->ext == 64 && mode != 64) || (template->ext == 16 && mode == 64))
        {

            core_error("Instruction not supported in this mode");

            return;

        }

        section_emitbyte(0x67);

    }

    section_emitbyte(template->opcode);
    expr_reduce(&instruction.ops[0].expr);
    emitrel8(&instruction.ops[0].expr);

}

static void encodefar(struct template *template, unsigned int size)
{

    if ((size == SW && mode != 16) || (size == SL && mode == 16))
        section_emitbyte(0x66);

    emituserprefixes();
    section_emitbyte(template->opcode);
    section_emitexpr(&instruction.ops[1].expr, (size == SW) ? 2 : 4, CORE_RELOC_ABSOLUTE);
    section_emitexpr(&instruction.ops[0].expr, 2, CORE_RELOC_ABSOLUTE);

}

static void encodesegment(struct template *template, unsigned int size)
{

    unsigned int number = regnum(instruction.ops[0].reg);
    unsigned int pop = (template->flags & F_SREGPOP) != 0;
    unsigned int opcode;

    if (number >= 4)
        opcode = ((number == 4) ? 0x0FA0 : 0x0FA8) + pop;
    else if (mode == 64 || (pop && number == 1))
        opcode = 0;
    else
        opcode = (number << 3) + 0x06 + pop;

    if (opcode)
    {

        if ((size == SW && mode != 16) || (size == SL && mode == 16))
            section_emitbyte(0x66);

        emituserprefixes();
        emitopcode(opcode);

    }

    else
    {

        core_error("Invalid segment register for this mode");

    }

}

static void encode(struct template *template, unsigned int size)
{

    struct roles roles = getroles(template);
    unsigned int opcode = template->opcode;

    if (!(template->flags & F_JUMP))
    {

        if (!(template->flags & F_CALL))
        {

            if (!(template->flags & F_REL8))
            {

                if (!(template->flags & F_FAR))
                {

                    if (!(template->flags & (F_SREGPUSH | F_SREGPOP)))
                    {

                        if (!(template->flags & F_INT) || !expr_isplain(&instruction.ops[0].expr) || !num_equal(instruction.ops[0].expr.value, num_make(3)))
                        {

                            struct encoding encoding;
                            unsigned int i;

                            buffer_clear(&encoding, sizeof (struct encoding));

                            for (i = 0; i < instruction.nops; i++)
                            {

                                if (instruction.ops[i].kind == OP_REG)
                                    checkregister(&encoding, instruction.ops[i].reg);

                            }

                            if (roles.moffs)
                            {

                                struct operand *op = &instruction.ops[roles.moffs - 1];

                                if (op->segment)
                                    addprefix(&encoding, segmentprefix[op->segment - 1]);

                                buffer_copy(&encoding.disp.expr, &op->expr, sizeof (struct expr));
                                encoding.disp.kind = CORE_RELOC_ABSOLUTE;
                                encoding.disp.size = (template->ops[roles.moffs - 1] == C_MOFFS64) ? 8 : ((mode == 16) ? 2 : 4);

                            }

                            if (roles.rm && instruction.ops[roles.rm - 1].kind == OP_MEM)
                            {

                                unsigned int field = (template->ext == EXT_R) ? regnum(instruction.ops[roles.reg - 1].reg) : template->ext;

                                if (!encodememory(&encoding, &instruction.ops[roles.rm - 1], field))
                                    return;

                                if (template->ext == EXT_R && (field & 8))
                                    encoding.rex |= 0x04;

                            }

                            else if (roles.rm)
                            {

                                unsigned int rm = regnum(instruction.ops[roles.rm - 1].reg);
                                unsigned int field = (template->ext == EXT_R) ? regnum(instruction.ops[roles.reg - 1].reg) : template->ext;

                                encoding.hasmodrm = 1;
                                encoding.modrm = 0xC0 | ((field & 7) << 3) | (rm & 7);

                                if (rm & 8)
                                    encoding.rex |= 0x01;

                                if (template->ext == EXT_R && (field & 8))
                                    encoding.rex |= 0x04;

                            }

                            if (!(template->flags & F_NOSIZE) && ((size == SW && mode != 16) || (size == SL && mode == 16)))
                                addprefix(&encoding, 0x66);

                            for (i = 0; i < instruction.nprefixes; i++)
                                addprefix(&encoding, instruction.prefixes[i]);

                            if (template->flags & F_MP)
                            {

                                unsigned int shift = (opcodelength(opcode) - 1) * 8;

                                addprefix(&encoding, (opcode >> shift) & 0xFF);

                                opcode &= (1u << shift) - 1;

                            }

                            if (size == SQ && !(template->flags & (F_D64 | F_NOSIZE)))
                                encoding.rex |= 0x08;

                            if (template->flags & F_REXW)
                                encoding.rex |= 0x08;

                            if (roles.opreg)
                            {

                                unsigned int number = regnum(instruction.ops[roles.opreg - 1].reg);

                                opcode += number & 7;

                                if (number & 8)
                                    encoding.rex |= 0x01;

                            }

                            if (template->flags & F_CC)
                                opcode += instruction.cc;

                            if (encoding.rex || encoding.needrex)
                            {

                                if (mode != 64)
                                {

                                    core_error("Instruction requires 64-bit mode");

                                    return;

                                }

                                if (encoding.high)
                                {

                                    core_error("High byte register can not be used with REX prefix");

                                    return;

                                }

                            }

                            if (roles.imm)
                                makefield(&encoding.imm, template->ops[roles.imm - 1], &instruction.ops[roles.imm - 1], size);

                            if (roles.imm2)
                                makefield(&encoding.imm2, template->ops[roles.imm2 - 1], &instruction.ops[roles.imm2 - 1], size);

                            if (template->flags & F_IMMCC)
                            {

                                encoding.imm.expr = expr_make(num_make(instruction.cc));
                                encoding.imm.kind = CORE_RELOC_ABSOLUTE;
                                encoding.imm.size = 1;

                            }

                            if (encoding.rip)
                                encoding.disp.expr.value = num_sub(encoding.disp.expr.value, num_make(4 + encoding.imm.size + encoding.imm2.size));

                            emitprefixes(&encoding);

                            if (encoding.rex || encoding.needrex)
                                section_emitbyte(0x40 | encoding.rex);

                            emitopcode(opcode);

                            if (encoding.hasmodrm)
                                section_emitbyte(encoding.modrm);

                            if (encoding.hassib)
                                section_emitbyte(encoding.sib);

                            emitfield(&encoding.disp);
                            emitfield(&encoding.imm);
                            emitfield(&encoding.imm2);

                        }

                        else
                        {

                            emituserprefixes();
                            section_emitbyte(0xCC);

                        }

                    }

                    else
                    {

                        encodesegment(template, size);

                    }

                }

                else
                {

                    encodefar(template, size);

                }

            }

            else
            {

                encoderel8(template);

            }

        }

        else
        {

            encodecall();

        }

    }

    else
    {

        encodejump(template);

    }

}

static unsigned int validmode(struct template *template, unsigned int size)
{

    if (!(template->flags & F_NO64) || mode != 64)
    {

        if (!(template->flags & F_ONLY64) || mode == 64)
        {

            if (size != SQ || mode == 64)
            {

                if ((template->flags & F_D64) && mode == 64 && size == SL)
                    return 0;

            }

            else
            {

                return 0;

            }

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int trygroup(struct lookup found)
{

    unsigned int i;

    instruction.cc = found.cc;

    for (i = found.first - 1; i < TEMPLATES && groups[i] == found.first - 1; i++)
    {

        struct template *template = &templates[i];
        unsigned int size;
        unsigned int j;

        if ((template->flags & F_PREFIX) || countops(template) != instruction.nops)
            continue;

        size = choosesize(template, found.size);

        if (size == SIZE_AMBIGUOUS)
        {

            ambiguous = 1;

            continue;

        }

        if (size == SIZE_INVALID || !validmode(template, size))
            continue;

        for (j = 0; j < instruction.nops; j++)
        {

            if (!matchclass(template->ops[j], &instruction.ops[j], size))
                break;

        }

        if (j < instruction.nops)
            continue;

        encode(template, size);
        section_setnormal(1);

        return 1;

    }

    return 0;

}

static void assemble(struct line *line, struct token name)
{

    struct lookup found;

    if (!ready)
        buildhash();

    ambiguous = 0;
    instruction.nops = 0;
    instruction.nprefixes = 0;

    while (1)
    {

        found = lookup(line, name);

        if (!found.first || !(templates[found.first - 1].flags & F_PREFIX) || found.size)
            break;

        if (instruction.nprefixes < PREFIXES)
            instruction.prefixes[instruction.nprefixes++] = templates[found.first - 1].opcode;

        if (line_atend(line))
        {

            emituserprefixes();
            section_setnormal(0);

            return;

        }

        name = line_ident(line);

        if (!name.length)
        {

            core_error("Expected instruction after prefix");

            return;

        }

    }

    if (!line_atend(line))
    {

        do
        {

            if (instruction.nops >= OPERANDS)
            {

                core_error("Too many operands");

                return;

            }

            if (parseoperand(&instruction.ops[instruction.nops], line) == OP_NONE)
                return;

            instruction.nops++;

        } while (line_accept(line, ','));

        if (!line_atend(line))
        {

            core_errortoken("Junk at end of line: ", line, line_rest(line));

            return;

        }

    }

    if (found.first)
    {

        if (!trygroup(found))
        {

            if (!found.size)
            {

                struct lookup stripped = lookupstripped(line, name);

                if (stripped.first && stripped.first != found.first && trygroup(stripped))
                    return;

            }

            if (ambiguous)
                core_errortoken("Missing operand size suffix: ", line, name);
            else
                core_errortoken("Invalid operands for instruction: ", line, name);

        }

    }

    else
    {

        core_errortoken("Unknown instruction: ", line, name);

    }

}

static void start32(void)
{

    defaultmode = 32;
    mode = 32;

}

static void start64(void)
{

    defaultmode = 64;
    mode = 64;

}

static unsigned int directive(struct line *line, struct token name)
{

    if (line_match(line, name, ".code16"))
        mode = 16;
    else if (line_match(line, name, ".code32"))
        mode = 32;
    else if (line_match(line, name, ".code64") && defaultmode == 64)
        mode = 64;
    else
        return 0;

    return 1;

}

static unsigned char nops16[NOPS16][NOPS16] = {
    {0x90},
    {0x89, 0xF6},
    {0x8D, 0x74, 0x00},
    {0x8D, 0xB4, 0x00, 0x00},
    {0x2E, 0x8D, 0xB4, 0x00, 0x00}
};

static unsigned char nops32[NOPS32][NOPS32] = {
    {0x90},
    {0x66, 0x90},
    {0x8D, 0x76, 0x00},
    {0x8D, 0x74, 0x26, 0x00},
    {0x2E, 0x8D, 0x74, 0x26, 0x00},
    {0x8D, 0xB6, 0x00, 0x00, 0x00, 0x00},
    {0x8D, 0xB4, 0x26, 0x00, 0x00, 0x00, 0x00},
    {0x2E, 0x8D, 0xB4, 0x26, 0x00, 0x00, 0x00, 0x00}
};

static unsigned char nops64[NOPS64][NOPS64] = {
    {0x90},
    {0x66, 0x90},
    {0x0F, 0x1F, 0x00},
    {0x0F, 0x1F, 0x40, 0x00},
    {0x0F, 0x1F, 0x44, 0x00, 0x00},
    {0x66, 0x0F, 0x1F, 0x44, 0x00, 0x00},
    {0x0F, 0x1F, 0x80, 0x00, 0x00, 0x00, 0x00},
    {0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x66, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x66, 0x2E, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x66, 0x66, 0x2E, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00}
};

static void emitnop(unsigned int length, unsigned int max)
{

    unsigned int i;

    for (i = 0; i < length; i++)
    {

        if (max == NOPS16)
            section_emitbyte(nops16[length - 1][i]);
        else if (max == NOPS32)
            section_emitbyte(nops32[length - 1][i]);
        else
            section_emitbyte(nops64[length - 1][i]);

    }

}

static void padding(unsigned int count, unsigned int normal)
{

    unsigned int max = (mode == 16) ? NOPS16 : ((defaultmode == 64) ? NOPS64 : NOPS32);

    if (!normal && count)
    {

        section_emitbyte(0x90);

        count--;

    }

    if (max != NOPS64 && count / max > 2)
    {

        if (count - 2 <= 127)
        {

            section_emitbyte(0xEB);
            section_emitbyte(count - 2);

            count -= 2;

        }

        else
        {

            section_emitbyte(0xE9);
            section_emitnum(num_make(count - 5), 4);

            count -= 5;

        }

    }

    while (count >= max)
    {

        emitnop(max, max);

        count -= max;

    }

    if (count)
        emitnop(count, max);

}

static unsigned int reloctype32(unsigned int kind, unsigned int size, unsigned int modifier, unsigned int external)
{

    if (modifier != EXPR_MODIFIER_PLT)
    {

        switch (kind)
        {

        case CORE_RELOC_ABSOLUTE:
        case CORE_RELOC_SIGNED:
            return (size == 4) ? 1 : ((size == 2) ? 20 : ((size == 1) ? 22 : 0));

        case CORE_RELOC_PCREL:
        case CORE_RELOC_BRANCH:
        case CORE_RELOC_CALL:
            return (size == 4) ? 2 : ((size == 2) ? 21 : ((size == 1) ? 23 : 0));

        }

    }

    else
    {

        return (size == 4) ? 4 : 0;

    }

    return 0;

}

static unsigned int reloctype64(unsigned int kind, unsigned int size, unsigned int modifier, unsigned int external)
{

    if (modifier != EXPR_MODIFIER_PLT)
    {

        switch (kind)
        {

        case CORE_RELOC_ABSOLUTE:
            return (size == 8) ? 1 : ((size == 4) ? 10 : ((size == 2) ? 12 : ((size == 1) ? 14 : 0)));

        case CORE_RELOC_SIGNED:
            return (size == 8) ? 1 : ((size == 4) ? 11 : ((size == 2) ? 12 : ((size == 1) ? 14 : 0)));

        case CORE_RELOC_PCREL:
            return (size == 8) ? 24 : ((size == 4) ? 2 : ((size == 2) ? 13 : ((size == 1) ? 15 : 0)));

        case CORE_RELOC_BRANCH:
        case CORE_RELOC_CALL:
            if (size == 4)
                return (external) ? 4 : 2;

            return (size == 2) ? 13 : ((size == 1) ? 15 : 0);

        }

    }

    else
    {

        return (size == 4) ? 4 : 0;

    }

    return 0;

}

static struct arch arch32 = {"x86", 3, 0, 0, 0, 0, '#', ';', start32, directive, assemble, padding, reloctype32};
static struct arch arch64 = {"x86_64", 62, 1, 1, 0, 0, '#', ';', start64, directive, assemble, padding, reloctype64};

struct arch *x86_arch32(void)
{

    return &arch32;

}

struct arch *x86_arch64(void)
{

    return &arch64;

}

