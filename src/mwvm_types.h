#ifndef MWVM_TYPES_H
#define MWVM_TYPES_H

#include <stdint.h>

/* ---- Core types ---- */
typedef int32_t  mwvm_reg_t;       /* Register value (Q16.16 fixed-point friendly) */
typedef uint8_t  mwvm_opcode_t;    /* Single-byte opcode */
typedef uint16_t mwvm_addr_t;      /* Bytecode address (max 65535) */

/* ---- Error codes ---- */
typedef enum {
    MWVM_ERR_OK          = 0,
    MWVM_ERR_DIV_ZERO    = 1,
    MWVM_ERR_STACK_OVF   = 2,
    MWVM_ERR_STACK_UF    = 3,
    MWVM_ERR_BAD_OPCODE  = 4,
    MWVM_ERR_BAD_ADDR    = 5,
    MWVM_ERR_TIMEOUT     = 6,
    MWVM_ERR_HALTED      = 7,
    MWVM_ERR_BAD_PROGRAM = 8,
    MWVM_ERR_BAD_SVC     = 9,
} mwvm_err_t;

#define MWVM_REGISTER_COUNT    8u
#define MWVM_STACK_SIZE       32u
#define MWVM_PARAM_COUNT      64u
#define MWVM_SVC_COUNT             20u
#define MWVM_DEFAULT_STEP_LIMIT UINT32_C(100000)

/* ---- Status Register bits ---- */
#define MWVM_FLAG_ZF  0x01   /* Zero flag */
#define MWVM_FLAG_CF  0x02   /* Carry / unsigned-less flag */
#define MWVM_FLAG_SF  0x04   /* Sign flag */
#define MWVM_FLAG_OF  0x08   /* Overflow flag */

/* ---- One complete VM instruction: always 4 bytes ---- */
typedef struct {
    uint8_t opcode;
    uint8_t operand_a;    /* Typically destination register or flags */
    uint8_t operand_b;    /* Typically source register or immediate high byte */
    uint8_t operand_c;    /* Typically immediate low byte or unused */
} mwvm_instr_t;

/* ---- VM State ---- */
typedef struct {
    mwvm_reg_t   reg[MWVM_REGISTER_COUNT]; /* R0-R7 general purpose registers */
    mwvm_addr_t  pc;           /* Program counter */
    uint8_t     sp;           /* Stack pointer (index into vm_stack) */
    uint8_t     sr;           /* Status register (ZF|CF|SF|OF) */
    uint8_t     halted;       /* 1 = VM stopped */
    uint8_t     err_code;     /* mwvm_err_t */
    mwvm_reg_t   vm_stack[MWVM_STACK_SIZE]; /* Data and call stack */
} mwvm_vm_t;

/* ---- Parameter table (runtime-mutable) ---- */
extern int32_t mwvm_param_table[MWVM_PARAM_COUNT];

/* ---- MCU Workflow program descriptor ---- */
typedef struct {
    const uint8_t *bytecode;   /* Pointer to bytecode in Flash */
    uint16_t       length;     /* Bytecode length in bytes (must be multiple of 4) */
    uint16_t       checksum;   /* CRC-16 of bytecode */
    const char    *name;       /* Human-readable name for debug */
} mwvm_program_t;

/* ---- System call (SVC) function pointer ---- */
typedef void (*mwvm_svc_func_t)(mwvm_vm_t *vm);

#endif /* MWVM_TYPES_H */
