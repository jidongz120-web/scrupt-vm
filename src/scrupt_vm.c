#include "scrupt_vm.h"
#include "scrupt_opcodes.h"

/* ---- Parameter table (SRAM) ---- */
int32_t scr_param_table[SCR_PARAM_COUNT];

/* ---- SVC handler table (defined in scrupt_builtins.c) ---- */
extern scr_svc_func_t scr_svc_table[256];

/* ---- Macros ---- */
#define VM_STACK_SIZE 32
#define SIGN_EXT8(v)  ((int32_t)((int8_t)(v)))

/* ---- Flag helpers ---- */
void scr_set_zf(scr_vm_t *vm, int z) { if (z) vm->sr |= SCR_FLAG_ZF;  else vm->sr &= ~SCR_FLAG_ZF; }
void scr_set_cf(scr_vm_t *vm, int c) { if (c) vm->sr |= SCR_FLAG_CF;  else vm->sr &= ~SCR_FLAG_CF; }
void scr_set_sf(scr_vm_t *vm, int s) { if (s) vm->sr |= SCR_FLAG_SF;  else vm->sr &= ~SCR_FLAG_SF; }
void scr_set_of(scr_vm_t *vm, int o) { if (o) vm->sr |= SCR_FLAG_OF;  else vm->sr &= ~SCR_FLAG_OF; }
int  scr_get_zf(const scr_vm_t *vm)   { return (vm->sr & SCR_FLAG_ZF) != 0; }
int  scr_get_cf(const scr_vm_t *vm)   { return (vm->sr & SCR_FLAG_CF) != 0; }
int  scr_get_sf(const scr_vm_t *vm)   { return (vm->sr & SCR_FLAG_SF) != 0; }
int  scr_get_of(const scr_vm_t *vm)   { return (vm->sr & SCR_FLAG_OF) != 0; }

/* ---- Parameter table ---- */
void scr_param_write(uint8_t idx, int32_t value)
{
    if (idx < SCR_PARAM_COUNT) scr_param_table[idx] = value;
}

int32_t scr_param_read(uint8_t idx)
{
    return (idx < SCR_PARAM_COUNT) ? scr_param_table[idx] : 0;
}

/* ---- VM lifecycle ---- */

void scr_vm_init(scr_vm_t *vm)
{
    int i;
    for (i = 0; i < 8; i++) vm->reg[i] = 0;
    vm->pc = 0;
    vm->sp = 0;
    vm->sr = 0;
    vm->halted = 0;
    vm->err_code = SCR_ERR_OK;
    for (i = 0; i < VM_STACK_SIZE; i++) vm->vm_stack[i] = 0;
}

void scr_vm_reset(scr_vm_t *vm)
{
    scr_vm_init(vm);
}

/* ---- Error string ---- */
const char *scr_err_str(scr_err_t err)
{
    switch (err) {
        case SCR_ERR_OK:         return "OK";
        case SCR_ERR_DIV_ZERO:   return "DIV_ZERO";
        case SCR_ERR_STACK_OVF:  return "STACK_OVF";
        case SCR_ERR_STACK_UF:   return "STACK_UF";
        case SCR_ERR_BAD_OPCODE: return "BAD_OPCODE";
        case SCR_ERR_BAD_ADDR:   return "BAD_ADDR";
        case SCR_ERR_TIMEOUT:    return "TIMEOUT";
        case SCR_ERR_HALTED:     return "HALTED";
        default:                 return "UNKNOWN";
    }
}

/* ---- Core execution loop ---- */

scr_err_t scr_vm_execute(scr_vm_t *vm, const scr_program_t *prog)
{
    const scr_instr_t *inst;
    int8_t offset;
    int64_t result;

    vm->pc = 0;
    vm->halted = 0;
    vm->err_code = SCR_ERR_OK;

    while (!vm->halted && vm->pc < prog->length) {

        /* Check address alignment */
        if (vm->pc & 0x03) {
            vm->err_code = SCR_ERR_BAD_ADDR;
            break;
        }

        /* Fetch 4-byte instruction */
        inst = (const scr_instr_t *)(&prog->bytecode[vm->pc]);
        vm->pc += 4;

        switch (inst->opcode) {

        /* ---- NOP ---- */
        case SCR_OP_NOP:
            break;

        /* ---- Data Movement ---- */
        case SCR_OP_MOV:
            vm->reg[inst->operand_a & 0x07] = vm->reg[inst->operand_b & 0x07];
            break;

        case SCR_OP_LDI:
            vm->reg[inst->operand_a & 0x07] = SIGN_EXT8(inst->operand_b);
            break;

        case SCR_OP_LDIH:
            vm->reg[inst->operand_a & 0x07] =
                (int32_t)((int16_t)(((uint16_t)inst->operand_b << 8) | inst->operand_c));
            break;

        case SCR_OP_LD:
            vm->reg[inst->operand_a & 0x07] =
                *(int32_t *)(uint32_t)vm->reg[inst->operand_b & 0x07];
            break;

        case SCR_OP_ST:
            *(int32_t *)(uint32_t)vm->reg[inst->operand_a & 0x07] =
                vm->reg[inst->operand_b & 0x07];
            break;

        case SCR_OP_LDF:
            vm->reg[inst->operand_a & 0x07] = scr_param_read(inst->operand_b);
            break;

        case SCR_OP_STF:
            scr_param_write(inst->operand_b, vm->reg[inst->operand_a & 0x07]);
            break;

        /* ---- Arithmetic ---- */
        case SCR_OP_ADD:
            vm->reg[inst->operand_a & 0x07] += vm->reg[inst->operand_b & 0x07];
            break;

        case SCR_OP_SUB:
            vm->reg[inst->operand_a & 0x07] -= vm->reg[inst->operand_b & 0x07];
            break;

        case SCR_OP_MUL:
            /* Q16.16 multiply: (a * b) >> 16 */
            result = (int64_t)vm->reg[inst->operand_a & 0x07] *
                     (int64_t)vm->reg[inst->operand_b & 0x07];
            vm->reg[inst->operand_a & 0x07] = (int32_t)(result >> 16);
            break;

        case SCR_OP_DIV:
            /* Q16.16 divide: (a << 16) / b */
            if (vm->reg[inst->operand_b & 0x07] == 0) {
                vm->err_code = SCR_ERR_DIV_ZERO;
                vm->halted = 1;
            } else {
                result = ((int64_t)vm->reg[inst->operand_a & 0x07] << 16) /
                         (int64_t)vm->reg[inst->operand_b & 0x07];
                vm->reg[inst->operand_a & 0x07] = (int32_t)result;
            }
            break;

        case SCR_OP_MULU:
            vm->reg[inst->operand_a & 0x07] =
                (int32_t)((uint32_t)vm->reg[inst->operand_a & 0x07] *
                          (uint32_t)vm->reg[inst->operand_b & 0x07]);
            break;

        case SCR_OP_INC:
            vm->reg[inst->operand_a & 0x07]++;
            break;

        case SCR_OP_DEC:
            vm->reg[inst->operand_a & 0x07]--;
            break;

        case SCR_OP_ABS:
            if (vm->reg[inst->operand_a & 0x07] < 0)
                vm->reg[inst->operand_a & 0x07] = -vm->reg[inst->operand_a & 0x07];
            break;

        case SCR_OP_NEG:
            vm->reg[inst->operand_a & 0x07] = -vm->reg[inst->operand_a & 0x07];
            break;

        /* ---- Logic and Bit ---- */
        case SCR_OP_AND:
            vm->reg[inst->operand_a & 0x07] &= vm->reg[inst->operand_b & 0x07];
            break;

        case SCR_OP_OR:
            vm->reg[inst->operand_a & 0x07] |= vm->reg[inst->operand_b & 0x07];
            break;

        case SCR_OP_XOR:
            vm->reg[inst->operand_a & 0x07] ^= vm->reg[inst->operand_b & 0x07];
            break;

        case SCR_OP_NOT:
            vm->reg[inst->operand_a & 0x07] = ~vm->reg[inst->operand_a & 0x07];
            break;

        case SCR_OP_SHL:
            vm->reg[inst->operand_a & 0x07] <<=
                (vm->reg[inst->operand_b & 0x07] & 0x1F);
            break;

        case SCR_OP_SHR:
            vm->reg[inst->operand_a & 0x07] =
                (int32_t)((uint32_t)vm->reg[inst->operand_a & 0x07] >>
                          (vm->reg[inst->operand_b & 0x07] & 0x1F));
            break;

        /* ---- Comparison ---- */
        case SCR_OP_CMP: {
            int32_t a = vm->reg[inst->operand_a & 0x07];
            int32_t b = vm->reg[inst->operand_b & 0x07];
            scr_set_zf(vm, a == b);
            scr_set_sf(vm, (a - b) < 0);
            scr_set_cf(vm, (uint32_t)a < (uint32_t)b);
            scr_set_of(vm, 0);
            break;
        }

        case SCR_OP_TST: {
            int32_t r = vm->reg[inst->operand_a & 0x07] &
                        vm->reg[inst->operand_b & 0x07];
            scr_set_zf(vm, r == 0);
            scr_set_sf(vm, r < 0);
            break;
        }

        case SCR_OP_CMPF:
            /* Compare as float pattern (simplified: signed compare with NaN check) */
            scr_set_zf(vm, vm->reg[inst->operand_a & 0x07] ==
                           vm->reg[inst->operand_b & 0x07]);
            scr_set_sf(vm, vm->reg[inst->operand_a & 0x07] <
                           vm->reg[inst->operand_b & 0x07]);
            break;

        case SCR_OP_ISNAN:
            /* NaN in IEEE 754: exp all 1s, mantissa != 0. In Q16.16 we treat 0x7FFFFFFF as NaN */
            scr_set_zf(vm, (vm->reg[inst->operand_a & 0x07] == 0x7FFFFFFF));
            break;

        /* ---- Control Flow ---- */
        case SCR_OP_JMP:
            offset = (int8_t)inst->operand_a;
            if (offset < 0) {
                vm->pc -= (uint16_t)((-offset) * 4);
            } else {
                vm->pc += (uint16_t)(offset * 4);
            }
            break;

        case SCR_OP_JZ: case SCR_OP_JE:
            if (scr_get_zf(vm)) {
                offset = (int8_t)inst->operand_a;
                if (offset < 0) vm->pc -= (uint16_t)((-offset) * 4);
                else             vm->pc += (uint16_t)(offset * 4);
            }
            break;

        case SCR_OP_JNZ: case SCR_OP_JNE:
            if (!scr_get_zf(vm)) {
                offset = (int8_t)inst->operand_a;
                if (offset < 0) vm->pc -= (uint16_t)((-offset) * 4);
                else             vm->pc += (uint16_t)(offset * 4);
            }
            break;

        case SCR_OP_JG:
            if (!scr_get_zf(vm) && (scr_get_sf(vm) == scr_get_of(vm))) {
                offset = (int8_t)inst->operand_a;
                if (offset < 0) vm->pc -= (uint16_t)((-offset) * 4);
                else             vm->pc += (uint16_t)(offset * 4);
            }
            break;

        case SCR_OP_JL:
            if (scr_get_sf(vm) != scr_get_of(vm)) {
                offset = (int8_t)inst->operand_a;
                if (offset < 0) vm->pc -= (uint16_t)((-offset) * 4);
                else             vm->pc += (uint16_t)(offset * 4);
            }
            break;

        case SCR_OP_JC:
            if (scr_get_cf(vm)) {
                offset = (int8_t)inst->operand_a;
                if (offset < 0) vm->pc -= (uint16_t)((-offset) * 4);
                else             vm->pc += (uint16_t)(offset * 4);
            }
            break;

        /* ---- System ---- */
        case SCR_OP_SVC:
            if (inst->operand_a < 16 && scr_svc_table[inst->operand_a]) {
                scr_svc_table[inst->operand_a](vm);
            }
            break;

        case SCR_OP_HALT:
            vm->halted = 1;
            break;

        case SCR_OP_PUSH:
            if (vm->sp >= VM_STACK_SIZE) {
                vm->err_code = SCR_ERR_STACK_OVF;
                vm->halted = 1;
            } else {
                vm->vm_stack[vm->sp++] = vm->reg[inst->operand_a & 0x07];
            }
            break;

        case SCR_OP_POP:
            if (vm->sp == 0) {
                vm->err_code = SCR_ERR_STACK_UF;
                vm->halted = 1;
            } else {
                vm->reg[inst->operand_a & 0x07] = vm->vm_stack[--vm->sp];
            }
            break;

        case SCR_OP_CALL:
            /* Push return address (current PC) and jump */
            if (vm->sp >= VM_STACK_SIZE) {
                vm->err_code = SCR_ERR_STACK_OVF;
                vm->halted = 1;
            } else {
                vm->vm_stack[vm->sp++] = (int32_t)vm->pc;
                offset = (int8_t)inst->operand_a;
                if (offset < 0) vm->pc -= (uint16_t)((-offset) * 4);
                else             vm->pc += (uint16_t)(offset * 4);
            }
            break;

        case SCR_OP_RET:
            if (vm->sp == 0) {
                vm->err_code = SCR_ERR_STACK_UF;
                vm->halted = 1;
            } else {
                vm->pc = (scr_addr_t)vm->vm_stack[--vm->sp];
            }
            break;

        /* ---- Measurement (stubs — implemented via SVC handler) ---- */
        case SCR_OP_GETT:
        case SCR_OP_GETA:
        case SCR_OP_PUTP:
        case SCR_OP_GETS:
            /* These measurement-specific opcodes (0x60-0x63) map to SVC IDs
             * 0x10-0x13. Dispatch via SVC table if registered. */
            {
                uint8_t svc_id = inst->opcode - 0x50;  /* 0x60→0x10, 0x63→0x13 */
                if (svc_id < 16 && scr_svc_table[svc_id]) {
                    scr_svc_table[svc_id](vm);
                }
            }
            break;

        default:
            vm->err_code = SCR_ERR_BAD_OPCODE;
            vm->halted = 1;
            break;
        }

        if (vm->err_code) vm->halted = 1;
    } /* end while */

    return (scr_err_t)vm->err_code;
}
