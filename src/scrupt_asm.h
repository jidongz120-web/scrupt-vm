#ifndef __SCRUPT_ASM_H
#define __SCRUPT_ASM_H

#include "scrupt_types.h"
#include <stdint.h>

/* Disassemble one instruction (4 bytes). Returns length written. */
int scr_disasm_instr(const uint8_t *bytecode, char *buf, int buf_len);

/* Disassemble an entire program. Returns total chars written. */
int scr_disasm_program(const scr_program_t *prog, char *buf, int buf_len);

/* Get opcode mnemonic string */
const char *scr_opcode_name(uint8_t opcode);

#endif /* __SCRUPT_ASM_H */
