#include "mwvm_builtins.h"
#include "mwvm_opcodes.h"
#include "mwvm_vm.h"

#include <stdio.h>

/* R0 = 10 + 9 + ... + 1. DEC now updates ZF, so JNZ exits at zero. */
static const uint8_t sum_program[] = {
    MWVM_INSTR(MWVM_OP_LDI, MWVM_REG_R0, 0, 0),
    MWVM_INSTR(MWVM_OP_LDI, MWVM_REG_R1, 10, 0),
    MWVM_INSTR(MWVM_OP_ADD, MWVM_REG_R0, MWVM_REG_R1, 0),
    MWVM_INSTR(MWVM_OP_DEC, MWVM_REG_R1, 0, 0),
    MWVM_INSTR(MWVM_OP_JNZ, 0xFD, 0, 0),
    MWVM_HALT()
};

int main(void)
{
    mwvm_vm_t vm;
    const mwvm_program_t program = {
        sum_program, sizeof(sum_program), 0u, "sum_10_to_1"
    };
    mwvm_err_t error;

    mwvm_vm_init(&vm);
    mwvm_svc_register_defaults();
    error = mwvm_vm_execute(&vm, &program);

    printf("R0 = %ld (expected 55)\n", (long)vm.reg[MWVM_REG_R0]);
    printf("VM stopped: %s\n", mwvm_err_str(error));
    return (error == MWVM_ERR_OK && vm.reg[MWVM_REG_R0] == 55) ? 0 : 1;
}
