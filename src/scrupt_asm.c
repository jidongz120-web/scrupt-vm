#include "scrupt_asm.h"
#include "scrupt_opcodes.h"
#include <stdio.h>

const char *scr_opcode_name(uint8_t opcode)
{
    switch (opcode) {
        case SCR_OP_NOP:  return "NOP";
        case SCR_OP_MOV:  return "MOV";
        case SCR_OP_LDI:  return "LDI";
        case SCR_OP_LDIH: return "LDIH";
        case SCR_OP_LD:   return "LD";
        case SCR_OP_ST:   return "ST";
        case SCR_OP_LDF:  return "LDF";
        case SCR_OP_STF:  return "STF";
        case SCR_OP_ADD:  return "ADD";
        case SCR_OP_SUB:  return "SUB";
        case SCR_OP_MUL:  return "MUL";
        case SCR_OP_DIV:  return "DIV";
        case SCR_OP_MULU: return "MULU";
        case SCR_OP_INC:  return "INC";
        case SCR_OP_DEC:  return "DEC";
        case SCR_OP_ABS:  return "ABS";
        case SCR_OP_NEG:  return "NEG";
        case SCR_OP_AND:  return "AND";
        case SCR_OP_OR:   return "OR";
        case SCR_OP_XOR:  return "XOR";
        case SCR_OP_NOT:  return "NOT";
        case SCR_OP_SHL:  return "SHL";
        case SCR_OP_SHR:  return "SHR";
        case SCR_OP_CMP:  return "CMP";
        case SCR_OP_TST:  return "TST";
        case SCR_OP_CMPF: return "CMPF";
        case SCR_OP_ISNAN:return "ISNAN";
        case SCR_OP_JMP:  return "JMP";
        case SCR_OP_JZ:   return "JZ";
        case SCR_OP_JNZ:  return "JNZ";
        case SCR_OP_JE:   return "JE";
        case SCR_OP_JNE:  return "JNE";
        case SCR_OP_JG:   return "JG";
        case SCR_OP_JL:   return "JL";
        case SCR_OP_JC:   return "JC";
        case SCR_OP_SVC:  return "SVC";
        case SCR_OP_HALT: return "HALT";
        case SCR_OP_PUSH: return "PUSH";
        case SCR_OP_POP:  return "POP";
        case SCR_OP_CALL: return "CALL";
        case SCR_OP_RET:  return "RET";
        case SCR_OP_GETT: return "GETT";
        case SCR_OP_GETA: return "GETA";
        case SCR_OP_PUTP: return "PUTP";
        case SCR_OP_GETS: return "GETS";
        default:          return "???";
    }
}

int scr_disasm_instr(const uint8_t *bytecode, char *buf, int buf_len)
{
    const scr_instr_t *inst = (const scr_instr_t *)bytecode;
    const char *mnem = scr_opcode_name(inst->opcode);
    int len = 0;

    len = snprintf(buf, buf_len, "%04X: %-5s", 0, mnem);  /* addr filled by caller */

    switch (inst->opcode) {
        case SCR_OP_MOV:
        case SCR_OP_LD:
            len += snprintf(buf + len, buf_len - len, "R%d, [R%d]",
                           inst->operand_a & 0x07, inst->operand_b & 0x07);
            break;
        case SCR_OP_ST:
            len += snprintf(buf + len, buf_len - len, "[R%d], R%d",
                           inst->operand_a & 0x07, inst->operand_b & 0x07);
            break;
        case SCR_OP_LDI:
            len += snprintf(buf + len, buf_len - len, "R%d, #%d",
                           inst->operand_a & 0x07, (int8_t)inst->operand_b);
            break;
        case SCR_OP_LDIH:
            len += snprintf(buf + len, buf_len - len, "R%d, #%d",
                           inst->operand_a & 0x07,
                           (int16_t)((inst->operand_b << 8) | inst->operand_c));
            break;
        case SCR_OP_LDF:
            len += snprintf(buf + len, buf_len - len, "R%d, PARAM[%d]",
                           inst->operand_a & 0x07, inst->operand_b);
            break;
        case SCR_OP_STF:
            len += snprintf(buf + len, buf_len - len, "PARAM[%d], R%d",
                           inst->operand_b, inst->operand_a & 0x07);
            break;
        case SCR_OP_ADD: case SCR_OP_SUB: case SCR_OP_MUL:
        case SCR_OP_DIV: case SCR_OP_MULU:
        case SCR_OP_AND: case SCR_OP_OR:  case SCR_OP_XOR:
        case SCR_OP_SHL: case SCR_OP_SHR:
            len += snprintf(buf + len, buf_len - len, "R%d, R%d",
                           inst->operand_a & 0x07, inst->operand_b & 0x07);
            break;
        case SCR_OP_INC: case SCR_OP_DEC: case SCR_OP_ABS:
        case SCR_OP_NEG: case SCR_OP_NOT:
        case SCR_OP_PUSH: case SCR_OP_POP:
            len += snprintf(buf + len, buf_len - len, "R%d",
                           inst->operand_a & 0x07);
            break;
        case SCR_OP_CMP: case SCR_OP_TST:
            len += snprintf(buf + len, buf_len - len, "R%d, R%d",
                           inst->operand_a & 0x07, inst->operand_b & 0x07);
            break;
        case SCR_OP_JMP: case SCR_OP_JZ:  case SCR_OP_JNZ:
        case SCR_OP_JE:  case SCR_OP_JNE: case SCR_OP_JG:
        case SCR_OP_JL:  case SCR_OP_JC:
            len += snprintf(buf + len, buf_len - len, "%+d",
                           (int8_t)inst->operand_a);
            break;
        case SCR_OP_SVC:
            len += snprintf(buf + len, buf_len - len, "#0x%02X",
                           inst->operand_a);
            break;
        case SCR_OP_CALL:
            len += snprintf(buf + len, buf_len - len, "%+d",
                           (int8_t)inst->operand_a);
            break;
        case SCR_OP_GETT: case SCR_OP_GETA:
            len += snprintf(buf + len, buf_len - len, "R%d, CH%d",
                           inst->operand_a & 0x07, inst->operand_b);
            break;
        case SCR_OP_GETS:
            len += snprintf(buf + len, buf_len - len, "R%d",
                           inst->operand_a & 0x07);
            break;
        case SCR_OP_PUTP:
            len += snprintf(buf + len, buf_len - len, "#%d, #%d",
                           inst->operand_a, inst->operand_b);
            break;
        case SCR_OP_NOP: case SCR_OP_HALT: case SCR_OP_RET:
        default:
            break;
    }

    return len;
}

int scr_disasm_program(const scr_program_t *prog, char *buf, int buf_len)
{
    int total = 0;
    scr_addr_t addr = 0;

    total += snprintf(buf + total, buf_len - total,
                      "Program: %s (%d bytes)\r\n", prog->name, prog->length);

    while (addr < prog->length) {
        char line[64];
        int n = scr_disasm_instr(&prog->bytecode[addr], line, sizeof(line));
        /* Re-write addr field */
        int len = snprintf(buf + total, buf_len - total,
                          "%04X: %s\r\n", addr, line + 6);
        total += len;
        addr += 4;
    }

    return total;
}
