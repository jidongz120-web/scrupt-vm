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
    scr_instr_t inst;
    char line[128];
    int len;
    int used;

    if ((bytecode == NULL) || (buf == NULL) || (buf_len <= 0)) return 0;
    inst.opcode = bytecode[0];
    inst.operand_a = bytecode[1];
    inst.operand_b = bytecode[2];
    inst.operand_c = bytecode[3];
    used = snprintf(line, sizeof(line), "%04X: %-5s", 0, scr_opcode_name(inst.opcode));

#define APPEND(...) do { \
    int available = (int)sizeof(line) - used; \
    int written = (available > 0) ? snprintf(line + used, (size_t)available, __VA_ARGS__) : 0; \
    if (written > 0) used += (written < available) ? written : available - 1; \
} while (0)

    switch (inst.opcode) {
        case SCR_OP_MOV:
        case SCR_OP_LD:
            APPEND("R%d, [R%d]", inst.operand_a & 7, inst.operand_b & 7);
            break;
        case SCR_OP_ST:
            APPEND("[R%d], R%d", inst.operand_a & 7, inst.operand_b & 7);
            break;
        case SCR_OP_LDI:
            APPEND("R%d, #%d", inst.operand_a & 7, (int8_t)inst.operand_b);
            break;
        case SCR_OP_LDIH:
            APPEND("R%d, #%d", inst.operand_a & 7,
                   (int16_t)((inst.operand_b << 8) | inst.operand_c));
            break;
        case SCR_OP_LDF:
            APPEND("R%d, PARAM[%d]", inst.operand_a & 7, inst.operand_b);
            break;
        case SCR_OP_STF:
            APPEND("PARAM[%d], R%d", inst.operand_b, inst.operand_a & 7);
            break;
        case SCR_OP_ADD: case SCR_OP_SUB: case SCR_OP_MUL:
        case SCR_OP_DIV: case SCR_OP_MULU:
        case SCR_OP_AND: case SCR_OP_OR:  case SCR_OP_XOR:
        case SCR_OP_SHL: case SCR_OP_SHR:
            APPEND("R%d, R%d", inst.operand_a & 7, inst.operand_b & 7);
            break;
        case SCR_OP_INC: case SCR_OP_DEC: case SCR_OP_ABS:
        case SCR_OP_NEG: case SCR_OP_NOT:
        case SCR_OP_PUSH: case SCR_OP_POP:
            APPEND("R%d", inst.operand_a & 7);
            break;
        case SCR_OP_CMP: case SCR_OP_TST:
            APPEND("R%d, R%d", inst.operand_a & 7, inst.operand_b & 7);
            break;
        case SCR_OP_JMP: case SCR_OP_JZ:  case SCR_OP_JNZ:
        case SCR_OP_JE:  case SCR_OP_JNE: case SCR_OP_JG:
        case SCR_OP_JL:  case SCR_OP_JC:
            APPEND("%+d", (int8_t)inst.operand_a);
            break;
        case SCR_OP_SVC:
            APPEND("#0x%02X", inst.operand_a);
            break;
        case SCR_OP_CALL:
            APPEND("%+d", (int8_t)inst.operand_a);
            break;
        case SCR_OP_GETT: case SCR_OP_GETA:
            APPEND("R%d, CH%d", inst.operand_a & 7, inst.operand_b);
            break;
        case SCR_OP_GETS:
            APPEND("R%d", inst.operand_a & 7);
            break;
        case SCR_OP_PUTP:
            APPEND("#%d, #%d", inst.operand_a, inst.operand_b);
            break;
        case SCR_OP_NOP: case SCR_OP_HALT: case SCR_OP_RET:
        default:
            break;
    }

#undef APPEND
    len = (used < buf_len - 1) ? used : buf_len - 1;
    {
        int index;
        for (index = 0; index < len; ++index) buf[index] = line[index];
    }
    buf[len] = '\0';
    return len;
}

int scr_disasm_program(const scr_program_t *prog, char *buf, int buf_len)
{
    int total = 0;
    scr_addr_t addr = 0;
    char header[128];

    if ((prog == NULL) || (prog->bytecode == NULL) ||
        (buf == NULL) || (buf_len <= 0)) return 0;

    (void)snprintf(header, sizeof(header), "Program: %s (%d bytes)\r\n",
                   (prog->name != NULL) ? prog->name : "(unnamed)", prog->length);
    while ((header[total] != '\0') && (total < buf_len - 1)) {
        buf[total] = header[total];
        total++;
    }
    buf[total] = '\0';

    while ((uint32_t)addr + 4u <= prog->length) {
        char line[64];
        char rendered[96];
        int index = 0;
        (void)scr_disasm_instr(&prog->bytecode[addr], line, sizeof(line));
        (void)snprintf(rendered, sizeof(rendered), "%04X: %s\r\n", addr, line + 6);
        while ((rendered[index] != '\0') && (total < buf_len - 1)) {
            buf[total++] = rendered[index++];
        }
        buf[total] = '\0';
        addr += 4;
    }

    return total;
}
