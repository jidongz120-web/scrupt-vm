/**
 * mwvm_builtins.c — SVC handler stubs for MCU Workflow VM
 *
 * Replace the stub implementations with platform-specific code:
 *   svc_delay_ms, svc_uart_putc, svc_uart_puts, svc_get_tick
 *   svc_tdc_*, svc_adc_*: hardware measurement functions
 *
 * Register custom handlers: mwvm_svc_register(id, func);
 */

#include "mwvm_builtins.h"
#include "mwvm_opcodes.h"
#include <stddef.h>

mwvm_svc_func_t mwvm_svc_table[MWVM_SVC_COUNT];

void mwvm_svc_register(uint8_t svc_id, mwvm_svc_func_t handler)
{
    if (svc_id < MWVM_SVC_COUNT) mwvm_svc_table[svc_id] = handler;
}

static void svc_delay_ms(mwvm_vm_t *vm)  { (void)vm; /* HAL_Delay(vm->reg[0]) */ }
static void svc_uart_putc(mwvm_vm_t *vm) { (void)vm; /* send char */ }
static void svc_uart_puts(mwvm_vm_t *vm) { (void)vm; /* send string */ }
static void svc_uart_getc(mwvm_vm_t *vm) { (void)vm; /* recv char */ }
static void svc_get_tick(mwvm_vm_t *vm)  { vm->reg[0] = 0; /* sys tick */ }
static void svc_tdc_init(mwvm_vm_t *vm)  { (void)vm; }
static void svc_tdc_start(mwvm_vm_t *vm) { (void)vm; }
static void svc_tdc_read(mwvm_vm_t *vm)  { (void)vm; }
static void svc_tdc_status(mwvm_vm_t *vm){ (void)vm; }
static void svc_adc_read(mwvm_vm_t *vm)  { (void)vm; }
static void svc_noop(mwvm_vm_t *vm)      { (void)vm; }
static void svc_measure_zero(mwvm_vm_t *vm) { vm->reg[0] = 0; }

void mwvm_svc_register_defaults(void)
{
    mwvm_svc_table[0x00] = svc_delay_ms;
    mwvm_svc_table[0x01] = svc_uart_putc;
    mwvm_svc_table[0x02] = svc_uart_puts;
    mwvm_svc_table[0x03] = svc_uart_getc;
    mwvm_svc_table[0x04] = svc_tdc_init;
    mwvm_svc_table[0x05] = svc_tdc_start;
    mwvm_svc_table[0x06] = svc_tdc_read;
    mwvm_svc_table[0x07] = svc_tdc_status;
    mwvm_svc_table[0x08] = svc_adc_read;
    mwvm_svc_table[0x09] = svc_noop; /* GPIO_SET */
    mwvm_svc_table[0x0A] = svc_noop; /* GPIO_GET */
    mwvm_svc_table[0x0B] = svc_noop; /* FLASH_WRITE */
    mwvm_svc_table[0x0C] = svc_noop; /* FLASH_READ */
    mwvm_svc_table[0x0D] = svc_get_tick;
    mwvm_svc_table[0x0E] = svc_noop; /* LOG_EVENT */
    mwvm_svc_table[0x0F] = svc_noop; /* CRC_CHECK */
    mwvm_svc_table[MWVM_SVC_MEASURE_TDC] = svc_measure_zero;
    mwvm_svc_table[MWVM_SVC_MEASURE_ADC] = svc_measure_zero;
    mwvm_svc_table[MWVM_SVC_MEASURE_GPIO] = svc_noop;
    mwvm_svc_table[MWVM_SVC_SIGNAL_QUALITY] = svc_measure_zero;
}
