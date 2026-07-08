/**
 * example.c — Scrupt VM usage example
 *
 * Computes: sum = 10 + 9 + 8 + ... + 1 + 0 = 55
 */

#include "scrupt_vm.h"
#include "scrupt_opcodes.h"
#include "scrupt_builtins.h"
#include <stdio.h>
#include <stdint.h>

/* Program: R0 = sum(10 to 0), R1 = counter */
static const uint8_t prog_sum[] = {
    /* R0 = 0,  R1 = 10 */
    0x02, 0x00, 0x00, 0x00,        /* LDI R0, 0   */
    0x02, 0x01, 0x0A, 0x00,        /* LDI R1, 10  */

    /* loop: */
    0x10, 0x00, 0x01, 0x00,        /* ADD R0, R1  */
    0x16, 0x01, 0x00, 0x00,        /* DEC R1      */
    0x42, 0xFD, 0x00, 0x00,        /* JNZ loop(-3)*/

    /* done: */
    0x51, 0x00, 0x00, 0x00,        /* HALT        */
};

int main(void)
{
    scr_vm_t vm;
    scr_program_t prog;

    prog.bytecode = prog_sum;
    prog.length   = sizeof(prog_sum);
    prog.checksum = 0;
    prog.name     = "sum_10_to_0";

    scr_vm_init(&vm);
    scr_svc_register_defaults();

    scr_err_t err = scr_vm_execute(&vm, &prog);

    printf("Result: R0 = %ld (expected 55)\n", (long)vm.reg[0]);
    printf("Halted: %d  Error: %s\n", vm.halted, scr_err_str(err));

    return (vm.reg[0] == 55) ? 0 : 1;
}
