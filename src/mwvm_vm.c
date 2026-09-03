#include "mwvm_vm.h"
#include "mwvm_opcodes.h"
#include "mwvm_builtins.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#ifndef MWVM_ENABLE_UNSAFE_MEMORY
#define MWVM_ENABLE_UNSAFE_MEMORY 0
#endif

#define MWVM_SIGN_EXT8(value) ((int32_t)(int8_t)(value))
#define MWVM_SIGN_BIT UINT32_C(0x80000000)

int32_t mwvm_param_table[MWVM_PARAM_COUNT];

void mwvm_set_zf(mwvm_vm_t *vm, int value) { if (value) vm->sr |= MWVM_FLAG_ZF; else vm->sr &= (uint8_t)~MWVM_FLAG_ZF; }
void mwvm_set_cf(mwvm_vm_t *vm, int value) { if (value) vm->sr |= MWVM_FLAG_CF; else vm->sr &= (uint8_t)~MWVM_FLAG_CF; }
void mwvm_set_sf(mwvm_vm_t *vm, int value) { if (value) vm->sr |= MWVM_FLAG_SF; else vm->sr &= (uint8_t)~MWVM_FLAG_SF; }
void mwvm_set_of(mwvm_vm_t *vm, int value) { if (value) vm->sr |= MWVM_FLAG_OF; else vm->sr &= (uint8_t)~MWVM_FLAG_OF; }
int mwvm_get_zf(const mwvm_vm_t *vm) { return (vm->sr & MWVM_FLAG_ZF) != 0u; }
int mwvm_get_cf(const mwvm_vm_t *vm) { return (vm->sr & MWVM_FLAG_CF) != 0u; }
int mwvm_get_sf(const mwvm_vm_t *vm) { return (vm->sr & MWVM_FLAG_SF) != 0u; }
int mwvm_get_of(const mwvm_vm_t *vm) { return (vm->sr & MWVM_FLAG_OF) != 0u; }

static mwvm_reg_t reg_from_u32(uint32_t value)
{
    if ((value & MWVM_SIGN_BIT) != 0u) {
        return (mwvm_reg_t)(-(int64_t)((~value) + 1u));
    }
    return (mwvm_reg_t)value;
}

static void set_result_flags(mwvm_vm_t *vm, mwvm_reg_t value)
{
    mwvm_set_zf(vm, value == 0);
    mwvm_set_sf(vm, value < 0);
}

static mwvm_reg_t add_with_flags(mwvm_vm_t *vm, mwvm_reg_t a, mwvm_reg_t b)
{
    uint32_t ua = (uint32_t)a;
    uint32_t ub = (uint32_t)b;
    uint32_t result = ua + ub;
    mwvm_reg_t signed_result = reg_from_u32(result);

    mwvm_set_cf(vm, result < ua);
    mwvm_set_of(vm, ((~(ua ^ ub) & (ua ^ result)) & MWVM_SIGN_BIT) != 0u);
    set_result_flags(vm, signed_result);
    return signed_result;
}

static mwvm_reg_t sub_with_flags(mwvm_vm_t *vm, mwvm_reg_t a, mwvm_reg_t b)
{
    uint32_t ua = (uint32_t)a;
    uint32_t ub = (uint32_t)b;
    uint32_t result = ua - ub;
    mwvm_reg_t signed_result = reg_from_u32(result);

    mwvm_set_cf(vm, ua < ub);
    mwvm_set_of(vm, (((ua ^ ub) & (ua ^ result)) & MWVM_SIGN_BIT) != 0u);
    set_result_flags(vm, signed_result);
    return signed_result;
}

static void set_error(mwvm_vm_t *vm, mwvm_err_t error)
{
    vm->err_code = (uint8_t)error;
    vm->halted = 1u;
}

static int jump_relative(mwvm_vm_t *vm, const mwvm_program_t *program,
                         int8_t offset)
{
    int32_t target = (int32_t)vm->pc + (int32_t)offset * 4;

    if ((target < 0) || ((uint32_t)target + 4u > program->length) ||
        (((uint32_t)target & 3u) != 0u)) {
        set_error(vm, MWVM_ERR_BAD_ADDR);
        return 0;
    }
    vm->pc = (mwvm_addr_t)target;
    return 1;
}

static int dispatch_svc(mwvm_vm_t *vm, uint8_t svc_id)
{
    if ((svc_id >= MWVM_SVC_COUNT) || (mwvm_svc_table[svc_id] == NULL)) {
        set_error(vm, MWVM_ERR_BAD_SVC);
        return 0;
    }
    mwvm_svc_table[svc_id](vm);
    return vm->err_code == MWVM_ERR_OK;
}

void mwvm_param_write(uint8_t index, int32_t value)
{
    if (index < MWVM_PARAM_COUNT) mwvm_param_table[index] = value;
}

int32_t mwvm_param_read(uint8_t index)
{
    return (index < MWVM_PARAM_COUNT) ? mwvm_param_table[index] : 0;
}

void mwvm_vm_init(mwvm_vm_t *vm)
{
    uint32_t index;
    if (vm == NULL) return;

    for (index = 0u; index < MWVM_REGISTER_COUNT; ++index) vm->reg[index] = 0;
    for (index = 0u; index < MWVM_STACK_SIZE; ++index) vm->vm_stack[index] = 0;
    vm->pc = 0u;
    vm->sp = 0u;
    vm->sr = 0u;
    vm->halted = 0u;
    vm->err_code = MWVM_ERR_OK;
}

void mwvm_vm_reset(mwvm_vm_t *vm)
{
    mwvm_vm_init(vm);
}

const char *mwvm_err_str(mwvm_err_t error)
{
    switch (error) {
        case MWVM_ERR_OK: return "OK";
        case MWVM_ERR_DIV_ZERO: return "DIV_ZERO";
        case MWVM_ERR_STACK_OVF: return "STACK_OVF";
        case MWVM_ERR_STACK_UF: return "STACK_UF";
        case MWVM_ERR_BAD_OPCODE: return "BAD_OPCODE";
        case MWVM_ERR_BAD_ADDR: return "BAD_ADDR";
        case MWVM_ERR_TIMEOUT: return "TIMEOUT";
        case MWVM_ERR_HALTED: return "HALTED";
        case MWVM_ERR_BAD_PROGRAM: return "BAD_PROGRAM";
        case MWVM_ERR_BAD_SVC: return "BAD_SVC";
        default: return "UNKNOWN";
    }
}

mwvm_err_t mwvm_vm_execute(mwvm_vm_t *vm, const mwvm_program_t *program)
{
    return mwvm_vm_execute_steps(vm, program, MWVM_DEFAULT_STEP_LIMIT);
}

mwvm_err_t mwvm_vm_execute_steps(mwvm_vm_t *vm, const mwvm_program_t *program,
                               uint32_t max_steps)
{
    uint32_t steps = 0u;

    if (vm == NULL) return MWVM_ERR_BAD_PROGRAM;
    vm->pc = 0u;
    vm->halted = 0u;
    vm->err_code = MWVM_ERR_OK;

    if ((program == NULL) || (program->bytecode == NULL) ||
        (program->length == 0u) || ((program->length & 3u) != 0u)) {
        set_error(vm, MWVM_ERR_BAD_PROGRAM);
        return MWVM_ERR_BAD_PROGRAM;
    }
    if (max_steps == 0u) max_steps = MWVM_DEFAULT_STEP_LIMIT;

    while (!vm->halted && (vm->pc < program->length)) {
        mwvm_instr_t instruction;
        uint8_t a;
        uint8_t b;

        if ((steps++ >= max_steps) || (vm->pc + 4u > program->length) ||
            ((vm->pc & 3u) != 0u)) {
            set_error(vm, (steps > max_steps) ? MWVM_ERR_TIMEOUT : MWVM_ERR_BAD_ADDR);
            break;
        }

        instruction.opcode = program->bytecode[vm->pc];
        instruction.operand_a = program->bytecode[vm->pc + 1u];
        instruction.operand_b = program->bytecode[vm->pc + 2u];
        instruction.operand_c = program->bytecode[vm->pc + 3u];
        vm->pc = (mwvm_addr_t)(vm->pc + 4u);
        a = instruction.operand_a & 7u;
        b = instruction.operand_b & 7u;

        switch (instruction.opcode) {
            case MWVM_OP_NOP:
                break;
            case MWVM_OP_MOV:
                vm->reg[a] = vm->reg[b];
                set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_LDI:
                vm->reg[a] = MWVM_SIGN_EXT8(instruction.operand_b);
                set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_LDIH:
                vm->reg[a] = (int16_t)(((uint16_t)instruction.operand_b << 8) |
                                       instruction.operand_c);
                set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_LD:
#if MWVM_ENABLE_UNSAFE_MEMORY
                vm->reg[a] = *(volatile int32_t *)(uintptr_t)(uint32_t)vm->reg[b];
#else
                set_error(vm, MWVM_ERR_BAD_ADDR);
#endif
                break;
            case MWVM_OP_ST:
#if MWVM_ENABLE_UNSAFE_MEMORY
                *(volatile int32_t *)(uintptr_t)(uint32_t)vm->reg[a] = vm->reg[b];
#else
                set_error(vm, MWVM_ERR_BAD_ADDR);
#endif
                break;
            case MWVM_OP_LDF:
                if (instruction.operand_b >= MWVM_PARAM_COUNT) set_error(vm, MWVM_ERR_BAD_ADDR);
                else vm->reg[a] = mwvm_param_read(instruction.operand_b);
                break;
            case MWVM_OP_STF:
                if (instruction.operand_b >= MWVM_PARAM_COUNT) set_error(vm, MWVM_ERR_BAD_ADDR);
                else mwvm_param_write(instruction.operand_b, vm->reg[a]);
                break;
            case MWVM_OP_ADD:
                vm->reg[a] = add_with_flags(vm, vm->reg[a], vm->reg[b]);
                break;
            case MWVM_OP_SUB:
                vm->reg[a] = sub_with_flags(vm, vm->reg[a], vm->reg[b]);
                break;
            case MWVM_OP_MUL: {
                int64_t scaled = ((int64_t)vm->reg[a] * vm->reg[b]) / INT64_C(65536);
                mwvm_set_of(vm, (scaled > INT32_MAX) || (scaled < INT32_MIN));
                vm->reg[a] = reg_from_u32((uint32_t)scaled);
                set_result_flags(vm, vm->reg[a]);
                break;
            }
            case MWVM_OP_DIV:
                if (vm->reg[b] == 0) {
                    set_error(vm, MWVM_ERR_DIV_ZERO);
                } else {
                    int64_t quotient = ((int64_t)vm->reg[a] * INT64_C(65536)) /
                                       vm->reg[b];
                    mwvm_set_of(vm, (quotient > INT32_MAX) || (quotient < INT32_MIN));
                    vm->reg[a] = reg_from_u32((uint32_t)quotient);
                    set_result_flags(vm, vm->reg[a]);
                }
                break;
            case MWVM_OP_MULU:
                vm->reg[a] = reg_from_u32((uint32_t)vm->reg[a] * (uint32_t)vm->reg[b]);
                set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_INC:
                vm->reg[a] = add_with_flags(vm, vm->reg[a], 1);
                break;
            case MWVM_OP_DEC:
                vm->reg[a] = sub_with_flags(vm, vm->reg[a], 1);
                break;
            case MWVM_OP_ABS:
                if (vm->reg[a] < 0) vm->reg[a] = sub_with_flags(vm, 0, vm->reg[a]);
                else { mwvm_set_cf(vm, 0); mwvm_set_of(vm, 0); set_result_flags(vm, vm->reg[a]); }
                break;
            case MWVM_OP_NEG:
                vm->reg[a] = sub_with_flags(vm, 0, vm->reg[a]);
                break;
            case MWVM_OP_AND:
                vm->reg[a] &= vm->reg[b];
                mwvm_set_cf(vm, 0); mwvm_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_OR:
                vm->reg[a] |= vm->reg[b];
                mwvm_set_cf(vm, 0); mwvm_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_XOR:
                vm->reg[a] ^= vm->reg[b];
                mwvm_set_cf(vm, 0); mwvm_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_NOT:
                vm->reg[a] = reg_from_u32(~(uint32_t)vm->reg[a]);
                mwvm_set_cf(vm, 0); mwvm_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_SHL:
                vm->reg[a] = reg_from_u32((uint32_t)vm->reg[a] << ((uint32_t)vm->reg[b] & 31u));
                mwvm_set_cf(vm, 0); mwvm_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_SHR:
                vm->reg[a] = reg_from_u32((uint32_t)vm->reg[a] >> ((uint32_t)vm->reg[b] & 31u));
                mwvm_set_cf(vm, 0); mwvm_set_of(vm, 0); set_result_flags(vm, vm->reg[a]);
                break;
            case MWVM_OP_CMP:
                (void)sub_with_flags(vm, vm->reg[a], vm->reg[b]);
                break;
            case MWVM_OP_TST: {
                mwvm_reg_t value = vm->reg[a] & vm->reg[b];
                mwvm_set_cf(vm, 0); mwvm_set_of(vm, 0); set_result_flags(vm, value);
                break;
            }
            case MWVM_OP_CMPF:
                mwvm_set_zf(vm, vm->reg[a] == vm->reg[b]);
                mwvm_set_sf(vm, vm->reg[a] < vm->reg[b]);
                mwvm_set_cf(vm, 0); mwvm_set_of(vm, 0);
                break;
            case MWVM_OP_ISNAN:
                mwvm_set_zf(vm, vm->reg[a] == INT32_MAX);
                break;
            case MWVM_OP_JMP:
                (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case MWVM_OP_JZ: case MWVM_OP_JE:
                if (mwvm_get_zf(vm)) (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case MWVM_OP_JNZ: case MWVM_OP_JNE:
                if (!mwvm_get_zf(vm)) (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case MWVM_OP_JG:
                if (!mwvm_get_zf(vm) && (mwvm_get_sf(vm) == mwvm_get_of(vm)))
                    (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case MWVM_OP_JL:
                if (mwvm_get_sf(vm) != mwvm_get_of(vm))
                    (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case MWVM_OP_JC:
                if (mwvm_get_cf(vm)) (void)jump_relative(vm, program, (int8_t)instruction.operand_a);
                break;
            case MWVM_OP_SVC:
                (void)dispatch_svc(vm, instruction.operand_a);
                break;
            case MWVM_OP_HALT:
                vm->halted = 1u;
                break;
            case MWVM_OP_PUSH:
                if (vm->sp >= MWVM_STACK_SIZE) set_error(vm, MWVM_ERR_STACK_OVF);
                else vm->vm_stack[vm->sp++] = vm->reg[a];
                break;
            case MWVM_OP_POP:
                if (vm->sp == 0u) set_error(vm, MWVM_ERR_STACK_UF);
                else vm->reg[a] = vm->vm_stack[--vm->sp];
                break;
            case MWVM_OP_CALL: {
                mwvm_addr_t return_address = vm->pc;
                if (vm->sp >= MWVM_STACK_SIZE) set_error(vm, MWVM_ERR_STACK_OVF);
                else if (jump_relative(vm, program, (int8_t)instruction.operand_a))
                    vm->vm_stack[vm->sp++] = (mwvm_reg_t)return_address;
                break;
            }
            case MWVM_OP_RET:
                if (vm->sp == 0u) set_error(vm, MWVM_ERR_STACK_UF);
                else {
                    mwvm_reg_t target = vm->vm_stack[--vm->sp];
                    if ((target < 0) || ((uint32_t)target + 4u > program->length) ||
                        (((uint32_t)target & 3u) != 0u)) set_error(vm, MWVM_ERR_BAD_ADDR);
                    else vm->pc = (mwvm_addr_t)target;
                }
                break;
            case MWVM_OP_GETT:
            case MWVM_OP_GETA:
            case MWVM_OP_GETS: {
                uint8_t svc_id = (instruction.opcode == MWVM_OP_GETT) ? MWVM_SVC_MEASURE_TDC :
                                 (instruction.opcode == MWVM_OP_GETA) ? MWVM_SVC_MEASURE_ADC :
                                                                      MWVM_SVC_SIGNAL_QUALITY;
                mwvm_reg_t saved_r0 = vm->reg[0];
                if (instruction.opcode != MWVM_OP_GETS) vm->reg[0] = instruction.operand_b;
                if (dispatch_svc(vm, svc_id)) {
                    mwvm_reg_t measured = vm->reg[0];
                    if (a != 0u) vm->reg[0] = saved_r0;
                    vm->reg[a] = measured;
                    set_result_flags(vm, measured);
                }
                break;
            }
            case MWVM_OP_PUTP: {
                mwvm_reg_t saved_r0 = vm->reg[0];
                mwvm_reg_t saved_r1 = vm->reg[1];
                vm->reg[0] = instruction.operand_a;
                vm->reg[1] = instruction.operand_b;
                (void)dispatch_svc(vm, MWVM_SVC_MEASURE_GPIO);
                vm->reg[0] = saved_r0;
                vm->reg[1] = saved_r1;
                break;
            }
            default:
                set_error(vm, MWVM_ERR_BAD_OPCODE);
                break;
        }

        if (vm->err_code != MWVM_ERR_OK) vm->halted = 1u;
    }

    if ((vm->err_code == MWVM_ERR_OK) && (vm->pc >= program->length)) vm->halted = 1u;
    return (mwvm_err_t)vm->err_code;
}
