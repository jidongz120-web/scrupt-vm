#include "mwvm_asm.h"
#include "mwvm_opcodes.h"
#include <stdio.h>

const char *mwvm_opcode_name(uint8_t opcode)
{
    switch (opcode) {
        case MWVM_OP_NOP:  return "NOP";
        case MWVM_OP_MOV:  return "MOV";
        case MWVM_OP_LDI:  return "LDI";
        case MWVM_OP_LDIH: return "LDIH";
        case MWVM_OP_LD:   return "LD";
        case MWVM_OP_ST:   return "ST";
        case MWVM_OP_LDF:  return "LDF";
        case MWVM_OP_STF:  return "STF";
        case MWVM_OP_ADD:  return "ADD";
        case MWVM_OP_SUB:  return "SUB";
        case MWVM_OP_MUL:  return "MUL";
        case MWVM_OP_DIV:  return "DIV";
        case MWVM_OP_MULU: return "MULU";
        case MWVM_OP_INC:  return "INC";
        case MWVM_OP_DEC:  return "DEC";
        case MWVM_OP_ABS:  return "ABS";
        case MWVM_OP_NEG:  return "NEG";
        case MWVM_OP_AND:  return "AND";
        case MWVM_OP_OR:   return "OR";
        case MWVM_OP_XOR:  return "XOR";
        case MWVM_OP_NOT:  return "NOT";
        case MWVM_OP_SHL:  return "SHL";
        case MWVM_OP_SHR:  return "SHR";
        case MWVM_OP_CMP:  return "CMP";
        case MWVM_OP_TST:  return "TST";
        case MWVM_OP_CMPF: return "CMPF";
        case MWVM_OP_ISNAN:return "ISNAN";
        case MWVM_OP_JMP:  return "JMP";
        case MWVM_OP_JZ:   return "JZ";
        case MWVM_OP_JNZ:  return "JNZ";
        case MWVM_OP_JE:   return "JE";
        case MWVM_OP_JNE:  return "JNE";
        case MWVM_OP_JG:   return "JG";
        case MWVM_OP_JL:   return "JL";
        case MWVM_OP_JC:   return "JC";
        case MWVM_OP_SVC:  return "SVC";
        case MWVM_OP_HALT: return "HALT";
        case MWVM_OP_PUSH: return "PUSH";
        case MWVM_OP_POP:  return "POP";
        case MWVM_OP_CALL: return "CALL";
        case MWVM_OP_RET:  return "RET";
        case MWVM_OP_GETT: return "GETT";
        case MWVM_OP_GETA: return "GETA";
        case MWVM_OP_PUTP: return "PUTP";
        case MWVM_OP_GETS: return "GETS";
        default:          return "???";
    }
}

int mwvm_disasm_instr(const uint8_t *bytecode, char *buf, int buf_len)
{
    mwvm_instr_t inst;
    char line[128];
    int len;
    int used;

    if ((bytecode == NULL) || (buf == NULL) || (buf_len <= 0)) return 0;
    inst.opcode = bytecode[0];
    inst.operand_a = bytecode[1];
    inst.operand_b = bytecode[2];
    inst.operand_c = bytecode[3];
    used = snprintf(line, sizeof(line), "%04X: %-5s", 0, mwvm_opcode_name(inst.opcode));

#define MWVM_APPEND(...) do { \
    int available = (int)sizeof(line) - used; \
    int written = (available > 0) ? snprintf(line + used, (size_t)available, __VA_ARGS__) : 0; \
    if (written > 0) used += (written < available) ? written : available - 1; \
} while (0)

    switch (inst.opcode) {
        case MWVM_OP_MOV:
        case MWVM_OP_LD:
            MWVM_APPEND("R%d, [R%d]", inst.operand_a & 7, inst.operand_b & 7);
            break;
        case MWVM_OP_ST:
            MWVM_APPEND("[R%d], R%d", inst.operand_a & 7, inst.operand_b & 7);
            break;
        case MWVM_OP_LDI:
            MWVM_APPEND("R%d, #%d", inst.operand_a & 7, (int8_t)inst.operand_b);
            break;
        case MWVM_OP_LDIH:
            MWVM_APPEND("R%d, #%d", inst.operand_a & 7,
                   (int16_t)((inst.operand_b << 8) | inst.operand_c));
            break;
        case MWVM_OP_LDF:
            MWVM_APPEND("R%d, PARAM[%d]", inst.operand_a & 7, inst.operand_b);
            break;
        case MWVM_OP_STF:
            MWVM_APPEND("PARAM[%d], R%d", inst.operand_b, inst.operand_a & 7);
            break;
        case MWVM_OP_ADD: case MWVM_OP_SUB: case MWVM_OP_MUL:
        case MWVM_OP_DIV: case MWVM_OP_MULU:
        case MWVM_OP_AND: case MWVM_OP_OR:  case MWVM_OP_XOR:
        case MWVM_OP_SHL: case MWVM_OP_SHR:
            MWVM_APPEND("R%d, R%d", inst.operand_a & 7, inst.operand_b & 7);
            break;
        case MWVM_OP_INC: case MWVM_OP_DEC: case MWVM_OP_ABS:
        case MWVM_OP_NEG: case MWVM_OP_NOT:
        case MWVM_OP_PUSH: case MWVM_OP_POP:
            MWVM_APPEND("R%d", inst.operand_a & 7);
            break;
        case MWVM_OP_CMP: case MWVM_OP_TST:
            MWVM_APPEND("R%d, R%d", inst.operand_a & 7, inst.operand_b & 7);
            break;
        case MWVM_OP_JMP: case MWVM_OP_JZ:  case MWVM_OP_JNZ:
        case MWVM_OP_JE:  case MWVM_OP_JNE: case MWVM_OP_JG:
        case MWVM_OP_JL:  case MWVM_OP_JC:
            MWVM_APPEND("%+d", (int8_t)inst.operand_a);
            break;
        case MWVM_OP_SVC:
            MWVM_APPEND("#0x%02X", inst.operand_a);
            break;
        case MWVM_OP_CALL:
            MWVM_APPEND("%+d", (int8_t)inst.operand_a);
            break;
        case MWVM_OP_GETT: case MWVM_OP_GETA:
            MWVM_APPEND("R%d, CH%d", inst.operand_a & 7, inst.operand_b);
            break;
        case MWVM_OP_GETS:
            MWVM_APPEND("R%d", inst.operand_a & 7);
            break;
        case MWVM_OP_PUTP:
            MWVM_APPEND("#%d, #%d", inst.operand_a, inst.operand_b);
            break;
        case MWVM_OP_NOP: case MWVM_OP_HALT: case MWVM_OP_RET:
        default:
            break;
    }

#undef MWVM_APPEND
    len = (used < buf_len - 1) ? used : buf_len - 1;
    {
        int index;
        for (index = 0; index < len; ++index) buf[index] = line[index];
    }
    buf[len] = '\0';
    return len;
}

int mwvm_disasm_program(const mwvm_program_t *prog, char *buf, int buf_len)
{
    int total = 0;
    mwvm_addr_t addr = 0;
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
        (void)mwvm_disasm_instr(&prog->bytecode[addr], line, sizeof(line));
        (void)snprintf(rendered, sizeof(rendered), "%04X: %s\r\n", addr, line + 6);
        while ((rendered[index] != '\0') && (total < buf_len - 1)) {
            buf[total++] = rendered[index++];
        }
        buf[total] = '\0';
        addr += 4;
    }

    return total;
}
