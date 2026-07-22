#include "scrupt_vm.h"
#include "scrupt_opcodes.h"
#include "scrupt_builtins.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#ifndef SCR_ENABLE_UNSAFE_MEMORY
#define SCR_ENABLE_UNSAFE_MEMORY 0
#endif

#define SIGN_EXT8(value) ((int32_t)(int8_t)(value))
#define SIGN_BIT UINT32_C(0x80000000)

int32_t scr_param_table[SCR_PARAM_COUNT];

void scr_set_zf(scr_vm_t *vm, int value) { if (value) vm->sr |= SCR_FLAG_ZF; else vm->sr &= (uint8_t)~SCR_FLAG_ZF; }
void scr_set_cf(scr_vm_t *vm, int value) { if (value) vm->sr |= SCR_FLAG_CF; else vm->sr &= (uint8_t)~SCR_FLAG_CF; }
void scr_set_sf(scr_vm_t *vm, int value) { if (value) vm->sr |= SCR_FLAG_SF; else vm->sr &= (uint8_t)~SCR_FLAG_SF; }
void scr_set_of(scr_vm_t *vm, int value) { if (value) vm->sr |= SCR_FLAG_OF; else vm->sr &= (uint8_t)~SCR_FLAG_OF; }
int scr_get_zf(const scr_vm_t *vm) { return (vm->sr & SCR_FLAG_ZF) != 0u; }
int scr_get_cf(const scr_vm_t *vm) { return (vm->sr & SCR_FLAG_CF) != 0u; }
int scr_get_sf(const scr_vm_t *vm) { return (vm->sr & SCR_FLAG_SF) != 0u; }
int scr_get_of(const scr_vm_t *vm) { return (vm->sr & SCR_FLAG_OF) != 0u; }

static scr_reg_t reg_from_u32(uint32_t value)
{
    if ((value & SIGN_BIT) != 0u) {
        return (scr_reg_t)(-(int64_t)((~value) + 1u));
    }
    return (scr_reg_t)value;
}

static void set_result_flags(scr_vm_t *vm, scr_reg_t value)
{
    scr_set_zf(vm, value == 0);
    scr_set_sf(vm, value < 0);
}

static scr_reg_t add_with_flags(scr_vm_t *vm, scr_reg_t a, scr_reg_t b)
{
    uint32_t ua = (uint32_t)a;
    uint32_t ub = (uint32_t)b;
    uint32_t result = ua + ub;
    scr_reg_t signed_result = reg_from_u32(result);

    scr_set_cf(vm, result < ua);
    scr_set_of(vm, ((~(ua ^ ub) & (ua ^ result)) & SIGN_BIT) != 0u);
    set_result_flags(vm, signed_result);
    return signed_result;
}

static scr_reg_t sub_with_flags(scr_vm_t *vm, scr_reg_t a, scr_reg_t b)
{
    uint32_t ua = (uint32_t)a;
    uint32_t ub = (uint32_t)b;
    uint32_t result = ua - ub;
    scr_reg_t signed_result = reg_from_u32(result);

    scr_set_cf(vm, ua < ub);
    scr_set_of(vm, (((ua ^ ub) & (ua ^ result)) & SIGN_BIT) != 0u);
    set_result_flags(vm, signed_result);
    return signed_result;
}

static void set_error(scr_vm_t *vm, scr_err_t error)
{
    vm->err_code = (uint8_t)error;
    vm->halted = 1u;
}

static int jump_relative(scr_vm_t *vm, const scr_program_t *program,
                         int8_t offset)
{
    int32_t target = (int32_t)vm->pc + (int32_t)offset * 4;

    if ((target < 0) || ((uint32_t)target + 4u > program->length) ||
        (((uint32_t)target & 3u) != 0u)) {
        set_error(vm, SCR_ERR_BAD_ADDR);
        return 0;
    }
    vm->pc = (scr_addr_t)target;
    return 1;
}

static int dispatch_svc(scr_vm_t *vm, uint8_t svc_id)
{
    if ((svc_id >= SCR_SVC_COUNT) || (scr_svc_table[svc_id] == NULL)) {
        set_error(vm, SCR_ERR_BAD_SVC);
        return 0;
    }
    scr_svc_table[svc_id](vm);
    return vm->err_code == SCR_ERR_OK;
}

void scr_param_write(uint8_t index, int32_t value)
{
    if (index < SCR_PARAM_COUNT) scr_param_table[index] = value;
}

int32_t scr_param_read(uint8_t index)
{
    return (index < SCR_PARAM_COUNT) ? scr_param_table[index] : 0;
}

void scr_vm_init(scr_vm_t *vm)
{
    uint32_t index;
    if (vm == NULL) return;

    for (index = 0u; index < SCR_REGISTER_COUNT; ++index) vm->reg[index] = 0;
    for (index = 0u; index < SCR_STACK_SIZE; ++index) vm->vm_stack[index] = 0;
    vm->pc = 0u;
    vm->sp = 0u;
    vm->sr = 0u;
    vm->halted = 0u;
    vm->err_code = SCR_ERR_OK;
}

void scr_vm_reset(scr_vm_t *vm)
{
    scr_vm_init(vm);
}

const char *scr_err_str(scr_err_t error)
{
    switch (error) {
        case SCR_ERR_OK: return "OK";
        case SCR_ERR_DIV_ZERO: return "DIV_ZERO";
        case SCR_ERR_STACK_OVF: return "STACK_OVF";
        case SCR_ERR_STACK_UF: return "STACK_UF";
        case SCR_ERR_BAD_OPCODE: return "BAD_OPCODE";
        case SCR_ERR_BAD_ADDR: return "BAD_ADDR";
        case SCR_ERR_TIMEOUT: return "TIMEOUT";
        case SCR_ERR_HALTED: return "HALTED";
        case SCR_ERR_BAD_PROGRAM: return "BAD_PROGRAM";
        case SCR_ERR_BAD_SVC: return "BAD_SVC";
        default: return "UNKNOWN";
    }
}

scr_err_t scr_vm_execute(scr_vm_t *vm, const scr_program_t *program)
{
    return scr_vm_execute_steps(vm, program, SCR_DEFAULT_STEP_LIMIT);
}

scr_err_t scr_vm_execute_steps(scr_vm_t *vm, const scr_program_t *program,
                               uint32_t max_steps)
{
    uint32_t steps = 0u;

    if (vm == NULL) return SCR_ERR_BAD_PROGRAM;
    vm->pc = 0u;
    vm->halted = 0u;
    vm->err_code = SCR_ERR_OK;

    if ((program == NULL) || (program->bytecode == NULL) ||
        (program->length == 0u) || ((program->length & 3u) != 0u)) {
        set_error(vm, SCR_ERR_BAD_PROGRAM);
        return SCR_ERR_BAD_PROGRAM;
    }
    if (max_steps == 0u) max_steps = SCR_DEFAULT_STEP_LIMIT;

    while (!vm->halted && (vm->pc < program->length)) {
        scr_instr_t instruction;
        uint8_t a;
        uint8_t b;

        if ((steps++ >= max_steps) || (vm->pc + 4u > program->length) ||
            ((vm->pc & 3u) != 0u)) {
            set_error(vm, (steps > max_steps) ? SCR_ERR_TIMEOUT : SCR_ERR_BAD_ADDR);
            break;
        }

        instruction.opcode = program->bytecode[vm->pc];
        instruction.operand_a = program->bytecode[vm->pc + 1u];
        instruction.operand_b = program->bytecode[vm->pc + 2u];
        instruction.operand_c = program->bytecode[vm->pc + 3u];
        vm->pc = (scr_addr_t)(vm->pc + 4u);
        a = instruction.operand_a & 7u;
        b = instruction.operand_b & 7u;

        switch (instruction.opcode) {
            case SCR_OP_NOP:
                break;
            case SCR_OP_MOV:
                vm->reg[a] = vm->reg[b];
                set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_LDI:
                vm->reg[a] = SIGN_EXT8(instruction.operand_b);
                set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_LDIH:
                vm->reg[a] = (int16_t)(((uint16_t)instruction.operand_b << 8) |
                                       instruction.operand_c);
                set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_LD:
#if SCR_ENABLE_UNSAFE_MEMORY
                vm->reg[a] = *(volatile int32_t *)(uintptr_t)(uint32_t)vm->reg[b];
#else
                set_error(vm, SCR_ERR_BAD_ADDR);
#endif
                break;
            case SCR_OP_ST:
#if SCR_ENABLE_UNSAFE_MEMORY
                *(volatile int32_t *)(uintptr_t)(uint32_t)vm->reg[a] = vm->reg[b];
#else
                set_error(vm, SCR_ERR_BAD_ADDR);
#endif
                break;
            case SCR_OP_LDF:
                if (instruction.operand_b >= SCR_PARAM_COUNT) set_error(vm, SCR_ERR_BAD_ADDR);
                else vm->reg[a] = scr_param_read(instruction.operand_b);
                break;
            case SCR_OP_STF:
                if (instruction.operand_b >= SCR_PARAM_COUNT) set_error(vm, SCR_ERR_BAD_ADDR);
                else scr_param_write(instruction.operand_b, vm->reg[a]);
                break;
            case SCR_OP_ADD:
                vm->reg[a] = add_with_flags(vm, vm->reg[a], vm->reg[b]);
                break;
            case SCR_OP_SUB:
                vm->reg[a] = sub_with_flags(vm, vm->reg[a], vm->reg[b]);
                break;
            case SCR_OP_MUL: {
                int64_t scaled = ((int64_t)vm->reg[a] * vm->reg[b]) / INT64_C(65536);
                scr_set_of(vm, (scaled > INT32_MAX) || (scaled < INT32_MIN));
                vm->reg[a] = reg_from_u32((uint32_t)scaled);
                set_result_flags(vm, vm->reg[a]);
                break;
            }
            case SCR_OP_DIV:
                if (vm->reg[b] == 0) {
                    set_error(vm, SCR_ERR_DIV_ZERO);
                } else {
                    int64_t quotient = ((int64_t)vm->reg[a] * INT64_C(65536)) /
                                       vm->reg[b];
                    scr_set_of(vm, (quotient > INT32_MAX) || (quotient < INT32_MIN));
                    vm->reg[a] = reg_from_u32((uint32_t)quotient);
                    set_result_flags(vm, vm->reg[a]);
                }
                break;
            case SCR_OP_MULU:
                vm->reg[a] = reg_from_u32((uint32_t)vm->reg[a] * (uint32_t)vm->reg[b]);
                set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_INC:
                vm->reg[a] = add_with_flags(vm, vm->reg[a], 1);
                break;
            case SCR_OP_DEC:
                vm->reg[a] = sub_with_flags(vm, vm->reg[a], 1);
                break;
            case SCR_OP_ABS:
                if (vm->reg[a] < 0) vm->reg[a] = sub_with_flags(vm, 0, vm->reg[a]);
                else { scr_set_cf(vm, 0); scr_set_of(vm, 0); set_result_flags(vm, vm->reg[a]); }
                break;
            case SCR_OP_NEG:
                vm->reg[a] = sub_with_flags(vm, 0, vm->reg[a]);
                break;
            case SCR_OP_AND:
                vm->reg[a] &= vm->reg[b];
                scr_set_cf(vm, 0); scr_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_OR:
                vm->reg[a] |= vm->reg[b];
                scr_set_cf(vm, 0); scr_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_XOR:
                vm->reg[a] ^= vm->reg[b];
                scr_set_cf(vm, 0); scr_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_NOT:
                vm->reg[a] = reg_from_u32(~(uint32_t)vm->reg[a]);
                scr_set_cf(vm, 0); scr_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_SHL:
                vm->reg[a] = reg_from_u32((uint32_t)vm->reg[a] << ((uint32_t)vm->reg[b] & 31u));
                scr_set_cf(vm, 0); scr_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_SHR:
                vm->reg[a] = reg_from_u32((uint32_t)vm->reg[a] >> ((uint32_t)vm->reg[b] & 31u));
                scr_set_cf(vm, 0); scr_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case SCR_OP_CMP:
                (void)sub_with_flags(vm, vm->reg[a], vm->reg[b]);
                break;
            case SCR_OP_TST: {
                scr_reg_t value = vm->reg[a] & vm->reg[b];
                scr_set_cf(vm, 0); scr_set_of(vm, 0); set_result_flags(vm, value);
                break;
            }
            case SCR_OP_CMPF:
                scr_set_zf(vm, vm->reg[a] == vm->reg[b]);
                scr_set_sf(vm, vm->reg[a] < vm->reg[b]);
                scr_set_cf(vm, 0); scr_set_of(vm, 0);
                break;
            case SCR_OP_ISNAN:
                scr_set_zf(vm, vm->reg[a] == INT32_MAX);
                break;
            case SCR_OP_JMP:
                (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case SCR_OP_JZ: case SCR_OP_JE:
                if (scr_get_zf(vm)) (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case SCR_OP_JNZ: case SCR_OP_JNE:
                if (!scr_get_zf(vm)) (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case SCR_OP_JG:
                if (!scr_get_zf(vm) && (scr_get_sf(vm) == scr_get_of(vm)))
                    (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case SCR_OP_JL:
                if (scr_get_sf(vm) != scr_get_of(vm))
                    (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case SCR_OP_JC:
                if (scr_get_cf(vm)) (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case SCR_OP_SVC:
                (void)dispatch_svc(vm, instruction.operand_a);
                break;
            case SCR_OP_HALT:
                vm->halted = 1u;
                break;
            case SCR_OP_PUSH:
                if (vm->sp >= SCR_STACK_SIZE) set_error(vm, SCR_ERR_STACK_OVF);
                else vm->vm_stack[vm->sp++] = vm->reg[a];
                break;
            case SCR_OP_POP:
                if (vm->sp == 0u) set_error(vm, SCR_ERR_STACK_UF);
                else vm->reg[a] = vm->vm_stack[--vm->sp];
                break;
            case SCR_OP_CALL: {
                scr_addr_t return_address = vm->pc;
                if (vm->sp >= SCR_STACK_SIZE) set_error(vm, SCR_ERR_STACK_OVF);
                else if (jump_relative(vm, program, (int8_t)instruction.operand_a))
                    vm->vm_stack[vm->sp++] = (scr_reg_t)return_address;
                break;
            }
            case SCR_OP_RET:
                if (vm->sp == 0u) set_error(vm, SCR_ERR_STACK_UF);
                else {
                    scr_reg_t target = vm->vm_stack[--vm->sp];
                    if ((target < 0) || ((uint32_t)target + 4u > program->length) ||
                        (((uint32_t)target & 3u) != 0u)) set_error(vm, SCR_ERR_BAD_ADDR);
                    else vm->pc = (scr_addr_t)target;
                }
                break;
            case SCR_OP_GETT:
            case SCR_OP_GETA:
            case SCR_OP_GETS: {
                uint8_t svc_id = (instruction.opcode == SCR_OP_GETT) ? SVC_MEASURE_TDC :
                                 (instruction.opcode == SCR_OP_GETA) ? SVC_MEASURE_ADC :
                                                                      SVC_SIGNAL_QUALITY;
                scr_reg_t saved_r0 = vm->reg[0];
                if (instruction.opcode != SCR_OP_GETS) vm->reg[0] = instruction.operand_b;
                if (dispatch_svc(vm, svc_id)) {
                    scr_reg_t measured = vm->reg[0];
                    if (a != 0u) vm->reg[0] = saved_r0;
                    vm->reg[a] = measured;
                    set_result_flags(vm, measured);
                }
                break;
            }
            case SCR_OP_PUTP: {
                scr_reg_t saved_r0 = vm->reg[0];
                scr_reg_t saved_r1 = vm->reg[1];
                vm->reg[0] = instruction.operand_a;
                vm->reg[1] = instruction.operand_b;
                (void)dispatch_svc(vm, SVC_MEASURE_GPIO);
                vm->reg[0] = saved_r0;
                vm->reg[1] = saved_r1;
                break;
            }
            default:
                set_error(vm, SCR_ERR_BAD_OPCODE);
                break;
        }

        if (vm->err_code != SCR_ERR_OK) vm->halted = 1u;
    }

    if ((vm->err_code == SCR_ERR_OK) && (vm->pc >= program->length)) vm->halted = 1u;
    return (scr_err_t)vm->err_code;
}
