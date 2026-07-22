#ifndef SCRUPT_TYPES_H
#define SCRUPT_TYPES_H

#include <stdint.h>

/* ---- Core types ---- */
typedef int32_t  scr_reg_t;       /* Register value (Q16.16 fixed-point friendly) */
typedef uint8_t  scr_opcode_t;    /* Single-byte opcode */
typedef uint16_t scr_addr_t;      /* Bytecode address (max 65535) */

/* ---- Error codes ---- */
typedef enum {
    SCR_ERR_OK          = 0,
    SCR_ERR_DIV_ZERO    = 1,
    SCR_ERR_STACK_OVF   = 2,
    SCR_ERR_STACK_UF    = 3,
    SCR_ERR_BAD_OPCODE  = 4,
    SCR_ERR_BAD_ADDR    = 5,
    SCR_ERR_TIMEOUT     = 6,
    SCR_ERR_HALTED      = 7,
    SCR_ERR_BAD_PROGRAM = 8,
    SCR_ERR_BAD_SVC     = 9,
} scr_err_t;

#define SCR_REGISTER_COUNT    8u
#define SCR_STACK_SIZE       32u
#define SCR_PARAM_COUNT      64u
#define SCR_SVC_COUNT        20u
#define SCR_DEFAULT_STEP_LIMIT UINT32_C(100000)

/* ---- Status Register bits ---- */
#define SCR_FLAG_ZF  0x01   /* Zero flag */
#define SCR_FLAG_CF  0x02   /* Carry / unsigned-less flag */
#define SCR_FLAG_SF  0x04   /* Sign flag */
#define SCR_FLAG_OF  0x08   /* Overflow flag */

/* ---- One complete VM instruction: always 4 bytes ---- */
typedef struct {
    uint8_t opcode;
    uint8_t operand_a;    /* Typically destination register or flags */
    uint8_t operand_b;    /* Typically source register or immediate high byte */
    uint8_t operand_c;    /* Typically immediate low byte or unused */
} scr_instr_t;

/* ---- VM State ---- */
typedef struct {
    scr_reg_t   reg[SCR_REGISTER_COUNT]; /* R0-R7 general purpose registers */
    scr_addr_t  pc;           /* Program counter */
    uint8_t     sp;           /* Stack pointer (index into vm_stack) */
    uint8_t     sr;           /* Status register (ZF|CF|SF|OF) */
    uint8_t     halted;       /* 1 = VM stopped */
    uint8_t     err_code;     /* scr_err_t */
    scr_reg_t   vm_stack[SCR_STACK_SIZE]; /* Data and call stack */
} scr_vm_t;

/* ---- Parameter table (runtime-mutable) ---- */
extern int32_t scr_param_table[SCR_PARAM_COUNT];

/* ---- Scrupt program descriptor ---- */
typedef struct {
    const uint8_t *bytecode;   /* Pointer to bytecode in Flash */
    uint16_t       length;     /* Bytecode length in bytes (must be multiple of 4) */
    uint16_t       checksum;   /* CRC-16 of bytecode */
    const char    *name;       /* Human-readable name for debug */
} scr_program_t;

/* ---- System call (SVC) function pointer ---- */
typedef void (*scr_svc_func_t)(scr_vm_t *vm);

#endif /* SCRUPT_TYPES_H */
