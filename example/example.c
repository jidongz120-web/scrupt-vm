#include "scrupt_builtins.h"
#include "scrupt_opcodes.h"
#include "scrupt_vm.h"

#include <stdio.h>

/* R0 = 10 + 9 + ... + 1. DEC now updates ZF, so JNZ exits at zero. */
static const uint8_t sum_program[] = {
    SCR_INSTR(SCR_OP_LDI, REG_R0, 0, 0),
    SCR_INSTR(SCR_OP_LDI, REG_R1, 10, 0),
    SCR_INSTR(SCR_OP_ADD, REG_R0, REG_R1, 0),
    SCR_INSTR(SCR_OP_DEC, REG_R1, 0, 0),
    SCR_INSTR(SCR_OP_JNZ, 0xFD, 0, 0),
    SCR_HALT()
};

int main(void)
{
    scr_vm_t vm;
    const scr_program_t program = {
        sum_program, sizeof(sum_program), 0u, "sum_10_to_1"
    };
    scr_err_t error;

    scr_vm_init(&vm);
    scr_svc_register_defaults();
    error = scr_vm_execute(&vm, &program);

    printf("R0 = %ld (expected 55)\n", (long)vm.reg[REG_R0]);
    printf("VM stopped: %s\n", scr_err_str(error));
    return (error == SCR_ERR_OK && vm.reg[REG_R0] == 55) ? 0 : 1;
}
