#include "scrupt_asm.h"
#include "scrupt_builtins.h"
#include "scrupt_opcodes.h"
#include "scrupt_vm.h"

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

static scr_err_t run(scr_vm_t *vm, const uint8_t *code, uint16_t length)
{
    scr_program_t program = { code, length, 0u, "test" };
    return scr_vm_execute(vm, &program);
}

static void measurement_handler(scr_vm_t *vm)
{
    vm->reg[0] += 100;
}

static void test_sum_loop(void)
{
    static const uint8_t code[] = {
        SCR_INSTR(SCR_OP_LDI, REG_R0, 0, 0),
        SCR_INSTR(SCR_OP_LDI, REG_R1, 10, 0),
        SCR_INSTR(SCR_OP_ADD, REG_R0, REG_R1, 0),
        SCR_INSTR(SCR_OP_DEC, REG_R1, 0, 0),
        SCR_INSTR(SCR_OP_JNZ, 0xFD, 0, 0),
        SCR_HALT()
    };
    scr_vm_t vm;
    scr_vm_init(&vm);
    CHECK_EQ("sum error", run(&vm, code, sizeof(code)), SCR_ERR_OK);
    CHECK_EQ("sum result", vm.reg[0], 55);
    CHECK_EQ("counter reached zero", vm.reg[1], 0);
    CHECK_EQ("zero flag updated", scr_get_zf(&vm), 1);
}

static void test_program_validation(void)
{
    static const uint8_t short_code[] = { SCR_OP_HALT, 0, 0 };
    scr_program_t invalid = { short_code, sizeof(short_code), 0u, "bad" };
    scr_vm_t vm;
    scr_vm_init(&vm);
    CHECK_EQ("misaligned program", scr_vm_execute(&vm, &invalid), SCR_ERR_BAD_PROGRAM);
    CHECK_EQ("null program", scr_vm_execute(&vm, NULL), SCR_ERR_BAD_PROGRAM);
}

static void test_control_flow_safety(void)
{
    static const uint8_t bad_jump[] = { SCR_INSTR(SCR_OP_JMP, 0xFE, 0, 0) };
    static const uint8_t loop[] = { SCR_INSTR(SCR_OP_JMP, 0xFF, 0, 0) };
    static const uint8_t call_return[] = {
        SCR_INSTR(SCR_OP_CALL, 1, 0, 0),
        SCR_HALT(),
        SCR_INSTR(SCR_OP_LDI, REG_R0, 7, 0),
        SCR_RET()
    };
    scr_program_t loop_program = { loop, sizeof(loop), 0u, "loop" };
    scr_vm_t vm;

    scr_vm_init(&vm);
    CHECK_EQ("jump underflow", run(&vm, bad_jump, sizeof(bad_jump)), SCR_ERR_BAD_ADDR);
    scr_vm_init(&vm);
    CHECK_EQ("step timeout", scr_vm_execute_steps(&vm, &loop_program, 8u), SCR_ERR_TIMEOUT);
    scr_vm_init(&vm);
    CHECK_EQ("call return", run(&vm, call_return, sizeof(call_return)), SCR_ERR_OK);
    CHECK_EQ("call result", vm.reg[0], 7);
    CHECK_EQ("call stack balanced", vm.sp, 0);
}

static void test_arithmetic_flags(void)
{
    static const uint8_t increment[] = {
        SCR_INSTR(SCR_OP_INC, REG_R0, 0, 0), SCR_HALT()
    };
    static const uint8_t signed_less[] = {
        SCR_INSTR(SCR_OP_CMP, REG_R0, REG_R1, 0),
        SCR_INSTR(SCR_OP_JL, 1, 0, 0),
        SCR_INSTR(SCR_OP_LDI, REG_R2, 1, 0),
        SCR_HALT()
    };
    static const uint8_t divide_zero[] = {
        SCR_INSTR(SCR_OP_DIV, REG_R0, REG_R1, 0), SCR_HALT()
    };
    scr_vm_t vm;

    scr_vm_init(&vm);
    vm.reg[0] = INT32_MAX;
    CHECK_EQ("increment", run(&vm, increment, sizeof(increment)), SCR_ERR_OK);
    CHECK_EQ("increment wraps", vm.reg[0], INT32_MIN);
    CHECK_EQ("overflow flag", scr_get_of(&vm), 1);

    scr_vm_init(&vm);
    vm.reg[0] = INT32_MIN;
    vm.reg[1] = 1;
    CHECK_EQ("signed compare", run(&vm, signed_less, sizeof(signed_less)), SCR_ERR_OK);
    CHECK_EQ("JL honors overflow", vm.reg[2], 0);

    scr_vm_init(&vm);
    vm.reg[0] = 65536;
    CHECK_EQ("division by zero", run(&vm, divide_zero, sizeof(divide_zero)), SCR_ERR_DIV_ZERO);
}

static void test_stack_and_memory_safety(void)
{
    static const uint8_t pop_empty[] = {
        SCR_INSTR(SCR_OP_POP, REG_R0, 0, 0), SCR_HALT()
    };
    static const uint8_t push_forever[] = {
        SCR_INSTR(SCR_OP_PUSH, REG_R0, 0, 0),
        SCR_INSTR(SCR_OP_JMP, 0xFE, 0, 0)
    };
    static const uint8_t raw_load[] = {
        SCR_INSTR(SCR_OP_LD, REG_R0, REG_R1, 0), SCR_HALT()
    };
    scr_vm_t vm;

    scr_vm_init(&vm);
    CHECK_EQ("stack underflow", run(&vm, pop_empty, sizeof(pop_empty)), SCR_ERR_STACK_UF);
    scr_vm_init(&vm);
    CHECK_EQ("stack overflow", run(&vm, push_forever, sizeof(push_forever)), SCR_ERR_STACK_OVF);
    scr_vm_init(&vm);
    CHECK_EQ("raw memory disabled", run(&vm, raw_load, sizeof(raw_load)), SCR_ERR_BAD_ADDR);
}

static void test_svc_dispatch(void)
{
    static const uint8_t measurement[] = {
        SCR_INSTR(SCR_OP_GETT, REG_R2, 3, 0), SCR_HALT()
    };
    static const uint8_t bad_svc[] = {
        SCR_INSTR(SCR_OP_SVC, 0xFE, 0, 0), SCR_HALT()
    };
    scr_vm_t vm;

    scr_svc_register_defaults();
    scr_svc_register(SVC_MEASURE_TDC, measurement_handler);
    scr_vm_init(&vm);
    CHECK_EQ("measurement dispatch", run(&vm, measurement, sizeof(measurement)), SCR_ERR_OK);
    CHECK_EQ("measurement result", vm.reg[2], 103);
    CHECK_EQ("R0 restored", vm.reg[0], 0);
    scr_vm_init(&vm);
    CHECK_EQ("bad SVC", run(&vm, bad_svc, sizeof(bad_svc)), SCR_ERR_BAD_SVC);
}

static void test_disassembler_bounds(void)
{
    static const uint8_t code[] = { SCR_INSTR(SCR_OP_LDI, REG_R0, 42, 0) };
    struct { char text[8]; char guard[4]; } output;
    int length;

    memset(&output, 'X', sizeof(output));
    length = scr_disasm_instr(code, output.text, sizeof(output.text));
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
    puts("All Scrupt VM tests passed.");
    return 0;
}
