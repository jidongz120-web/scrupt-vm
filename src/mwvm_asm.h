#ifndef MWVM_ASM_H
#define MWVM_ASM_H

#include "mwvm_types.h"
#include <stdint.h>

/* Disassemble one instruction (4 bytes). Returns length written. */
int mwvm_disasm_instr(const uint8_t *bytecode, char *buf, int buf_len);

/* Disassemble an entire program. Returns total chars written. */
int mwvm_disasm_program(const mwvm_program_t *prog, char *buf, int buf_len);

/* Get opcode mnemonic string */
const char *mwvm_opcode_name(uint8_t opcode);

#endif /* MWVM_ASM_H */
