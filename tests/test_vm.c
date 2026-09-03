#include "mwvm_asm.h"
#include "mwvm_builtins.h"
#include "mwvm_opcodes.h"
#include "mwvm_vm.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK_EQ(name, actual, expected) do { \
    long got_ = (long)(actual); \
    long expected_ = (long)(expected); \
    if (got_ != expected_) { \
        fprintf(stderr, "FAIL %-24s got=%ld expected=%ld\n", name, got_, expected_); \
        failures++; \
    } \
} while (0)

static mwvm_err_t run(mwvm_vm_t *vm, const uint8_t *code, uint16_t length)
{
    mwvm_program_t program = { code, length, 0u, "test" };
    return mwvm_vm_execute(vm, &program);
}

static void measurement_handler(mwvm_vm_t *vm)
{
    vm->reg[0] += 100;
}

static void test_sum_loop(void)
{
    static const uint8_t code[] = {
        MWVM_INSTR(MWVM_OP_LDI, MWVM_REG_R0, 0, 0),
        MWVM_INSTR(MWVM_OP_LDI, MWVM_REG_R1, 10, 0),
        MWVM_INSTR(MWVM_OP_ADD, MWVM_REG_R0, MWVM_REG_R1, 0),
        MWVM_INSTR(MWVM_OP_DEC, MWVM_REG_R1, 0, 0),
        MWVM_INSTR(MWVM_OP_JNZ, 0xFD, 0, 0),
        MWVM_HALT()
    };
    mwvm_vm_t vm;
    mwvm_vm_init(&vm);
    CHECK_EQ("sum error", run(&vm, code, sizeof(code)), MWVM_ERR_OK);
    CHECK_EQ("sum result", vm.reg[0], 55);
    CHECK_EQ("counter reached zero", vm.reg[1], 0);
    CHECK_EQ("zero flag updated", mwvm_get_zf(&vm), 1);
}

static void test_program_validation(void)
{
    static const uint8_t short_code[] = { MWVM_OP_HALT, 0, 0 };
    mwvm_program_t invalid = { short_code, sizeof(short_code), 0u, "bad" };
    mwvm_vm_t vm;
    mwvm_vm_init(&vm);
    CHECK_EQ("misaligned program", mwvm_vm_execute(&vm, &invalid), MWVM_ERR_BAD_PROGRAM);
    CHECK_EQ("null program", mwvm_vm_execute(&vm, NULL), MWVM_ERR_BAD_PROGRAM);
}

static void test_control_flow_safety(void)
{
    static const uint8_t bad_jump[] = { MWVM_INSTR(MWVM_OP_JMP, 0xFE, 0, 0) };
    static const uint8_t loop[] = { MWVM_INSTR(MWVM_OP_JMP, 0xFF, 0, 0) };
    static const uint8_t call_return[] = {
        MWVM_INSTR(MWVM_OP_CALL, 1, 0, 0),
        MWVM_HALT(),
        MWVM_INSTR(MWVM_OP_LDI, MWVM_REG_R0, 7, 0),
        MWVM_RET()
    };
    mwvm_program_t loop_program = { loop, sizeof(loop), 0u, "loop" };
    mwvm_vm_t vm;

    mwvm_vm_init(&vm);
    CHECK_EQ("jump underflow", run(&vm, bad_jump, sizeof(bad_jump)), MWVM_ERR_BAD_ADDR);
    mwvm_vm_init(&vm);
    CHECK_EQ("step timeout", mwvm_vm_execute_steps(&vm, &loop_program, 8u), MWVM_ERR_TIMEOUT);
    mwvm_vm_init(&vm);
    CHECK_EQ("call return", run(&vm, call_return, sizeof(call_return)), MWVM_ERR_OK);
    CHECK_EQ("call result", vm.reg[0], 7);
    CHECK_EQ("call stack balanced", vm.sp, 0);
}

static void test_arithmetic_flags(void)
{
    static const uint8_t increment[] = {
        MWVM_INSTR(MWVM_OP_INC, MWVM_REG_R0, 0, 0), MWVM_HALT()
    };
    static const uint8_t signed_less[] = {
        MWVM_INSTR(MWVM_OP_CMP, MWVM_REG_R0, MWVM_REG_R1, 0),
        MWVM_INSTR(MWVM_OP_JL, 1, 0, 0),
        MWVM_INSTR(MWVM_OP_LDI, MWVM_REG_R2, 1, 0),
        MWVM_HALT()
    };
    static const uint8_t divide_zero[] = {
        MWVM_INSTR(MWVM_OP_DIV, MWVM_REG_R0, MWVM_REG_R1, 0), MWVM_HALT()
    };
    mwvm_vm_t vm;

    mwvm_vm_init(&vm);
    vm.reg[0] = INT32_MAX;
    CHECK_EQ("increment", run(&vm, increment, sizeof(increment)), MWVM_ERR_OK);
    CHECK_EQ("increment wraps", vm.reg[0], INT32_MIN);
    CHECK_EQ("overflow flag", mwvm_get_of(&vm), 1);

    mwvm_vm_init(&vm);
    vm.reg[0] = INT32_MIN;
    vm.reg[1] = 1;
    CHECK_EQ("signed compare", run(&vm, signed_less, sizeof(signed_less)), MWVM_ERR_OK);
    CHECK_EQ("JL honors overflow", vm.reg[2], 0);

    mwvm_vm_init(&vm);
    vm.reg[0] = 65536;
    CHECK_EQ("division by zero", run(&vm, divide_zero, sizeof(divide_zero)), MWVM_ERR_DIV_ZERO);
}

static void test_stack_and_memory_safety(void)
{
    static const uint8_t pop_empty[] = {
        MWVM_INSTR(MWVM_OP_POP, MWVM_REG_R0, 0, 0), MWVM_HALT()
    };
    static const uint8_t push_forever[] = {
        MWVM_INSTR(MWVM_OP_PUSH, MWVM_REG_R0, 0, 0),
        MWVM_INSTR(MWVM_OP_JMP, 0xFE, 0, 0)
    };
    static const uint8_t raw_load[] = {
        MWVM_INSTR(MWVM_OP_LD, MWVM_REG_R0, MWVM_REG_R1, 0), MWVM_HALT()
    };
    mwvm_vm_t vm;

    mwvm_vm_init(&vm);
    CHECK_EQ("stack underflow", run(&vm, pop_empty, sizeof(pop_empty)), MWVM_ERR_STACK_UF);
    mwvm_vm_init(&vm);
    CHECK_EQ("stack overflow", run(&vm, push_forever, sizeof(push_forever)), MWVM_ERR_STACK_OVF);
    mwvm_vm_init(&vm);
    CHECK_EQ("raw memory disabled", run(&vm, raw_load, sizeof(raw_load)), MWVM_ERR_BAD_ADDR);
}

static void test_svc_dispatch(void)
{
    static const uint8_t measurement[] = {
        MWVM_INSTR(MWVM_OP_GETT, MWVM_REG_R2, 3, 0), MWVM_HALT()
    };
    static const uint8_t bad_svc[] = {
        MWVM_INSTR(MWVM_OP_SVC, 0xFE, 0, 0), MWVM_HALT()
    };
    mwvm_vm_t vm;

    mwvm_svc_register_defaults();
    mwvm_svc_register(MWVM_SVC_MEASURE_TDC, measurement_handler);
    mwvm_vm_init(&vm);
    CHECK_EQ("measurement dispatch", run(&vm, measurement, sizeof(measurement)), MWVM_ERR_OK);
    CHECK_EQ("measurement result", vm.reg[2], 103);
    CHECK_EQ("R0 restored", vm.reg[0], 0);
    mwvm_vm_init(&vm);
    CHECK_EQ("bad SVC", run(&vm, bad_svc, sizeof(bad_svc)), MWVM_ERR_BAD_SVC);
}

static void test_disassembler_bounds(void)
{
    static const uint8_t code[] = { MWVM_INSTR(MWVM_OP_LDI, MWVM_REG_R0, 42, 0) };
    struct { char text[8]; char guard[4]; } output;
    int length;

    memset(&output, 'X', sizeof(output));
    length = mwvm_disasm_instr(code, output.text, sizeof(output.text));
    CHECK_EQ("disasm stored length", length, 7);
    CHECK_EQ("disasm terminator", output.text[7], '\0');
    CHECK_EQ("disasm guard", output.guard[0], 'X');
}

int main(void)
{
    test_sum_loop();
    test_program_validation();
    test_control_flow_safety();
    test_arithmetic_flags();
    test_stack_and_memory_safety();
    test_svc_dispatch();
    test_disassembler_bounds();

    if (failures != 0) {
        fprintf(stderr, "%d test(s) failed\n", failures);
        return 1;
    }
    puts("All MCU Workflow VM tests passed.");
    return 0;
}
