/**
 * scrupt_builtins.c — SVC handler stubs for Scrupt VM
 *
 * Replace the stub implementations with platform-specific code:
 *   svc_delay_ms, svc_uart_putc, svc_uart_puts, svc_get_tick
 *   svc_tdc_*, svc_adc_*: hardware measurement functions
 *
 * Register custom handlers: scr_svc_register(id, func);
 */

#include "scrupt_builtins.h"
#include "scrupt_opcodes.h"
#include <stddef.h>

scr_svc_func_t scr_svc_table[SCR_SVC_COUNT];

void scr_svc_register(uint8_t svc_id, scr_svc_func_t handler)
{
    if (svc_id < SCR_SVC_COUNT) scr_svc_table[svc_id] = handler;
}

static void svc_delay_ms(scr_vm_t *vm)  { (void)vm; /* HAL_Delay(vm->reg[0]) */ }
static void svc_uart_putc(scr_vm_t *vm) { (void)vm; /* send char */ }
static void svc_uart_puts(scr_vm_t *vm) { (void)vm; /* send string */ }
static void svc_uart_getc(scr_vm_t *vm) { (void)vm; /* recv char */ }
static void svc_get_tick(scr_vm_t *vm)  { vm->reg[0] = 0; /* sys tick */ }
static void svc_tdc_init(scr_vm_t *vm)  { (void)vm; }
static void svc_tdc_start(scr_vm_t *vm) { (void)vm; }
static void svc_tdc_read(scr_vm_t *vm)  { (void)vm; }
static void svc_tdc_status(scr_vm_t *vm){ (void)vm; }
static void svc_adc_read(scr_vm_t *vm)  { (void)vm; }
static void svc_noop(scr_vm_t *vm)      { (void)vm; }
static void svc_measure_zero(scr_vm_t *vm) { vm->reg[0] = 0; }

void scr_svc_register_defaults(void)
{
    scr_svc_table[0x00] = svc_delay_ms;
    scr_svc_table[0x01] = svc_uart_putc;
    scr_svc_table[0x02] = svc_uart_puts;
    scr_svc_table[0x03] = svc_uart_getc;
    scr_svc_table[0x04] = svc_tdc_init;
    scr_svc_table[0x05] = svc_tdc_start;
    scr_svc_table[0x06] = svc_tdc_read;
    scr_svc_table[0x07] = svc_tdc_status;
    scr_svc_table[0x08] = svc_adc_read;
    scr_svc_table[0x09] = svc_noop; /* GPIO_SET */
    scr_svc_table[0x0A] = svc_noop; /* GPIO_GET */
    scr_svc_table[0x0B] = svc_noop; /* FLASH_WRITE */
    scr_svc_table[0x0C] = svc_noop; /* FLASH_READ */
    scr_svc_table[0x0D] = svc_get_tick;
    scr_svc_table[0x0E] = svc_noop; /* LOG_EVENT */
    scr_svc_table[0x0F] = svc_noop; /* CRC_CHECK */
    scr_svc_table[SVC_MEASURE_TDC] = svc_measure_zero;
    scr_svc_table[SVC_MEASURE_ADC] = svc_measure_zero;
    scr_svc_table[SVC_MEASURE_GPIO] = svc_noop;
    scr_svc_table[SVC_SIGNAL_QUALITY] = svc_measure_zero;
}
