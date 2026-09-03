#ifndef MWVM_BUILTINS_H
#define MWVM_BUILTINS_H

#include "mwvm_types.h"

/* ---- SVC Function IDs ---- */
#define MWVM_SVC_DELAY_MS      0x00
#define MWVM_SVC_UART_PUTC     0x01
#define MWVM_SVC_UART_PUTS     0x02
#define MWVM_SVC_UART_GETC     0x03
#define MWVM_SVC_TDC_INIT      0x04
#define MWVM_SVC_TDC_START     0x05
#define MWVM_SVC_TDC_READ      0x06
#define MWVM_SVC_TDC_STATUS    0x07
#define MWVM_SVC_ADC_READ      0x08
#define MWVM_SVC_GPIO_SET      0x09
#define MWVM_SVC_GPIO_GET      0x0A
#define MWVM_SVC_FLASH_WRITE   0x0B
#define MWVM_SVC_FLASH_READ    0x0C
#define MWVM_SVC_GET_TICK      0x0D
#define MWVM_SVC_LOG_EVENT     0x0E
#define MWVM_SVC_CRC_CHECK     0x0F
#define MWVM_SVC_MEASURE_TDC   0x10
#define MWVM_SVC_MEASURE_ADC   0x11
#define MWVM_SVC_MEASURE_GPIO  0x12
#define MWVM_SVC_SIGNAL_QUALITY 0x13

/* ---- SVC table (NULL = unimplemented) ---- */
extern mwvm_svc_func_t mwvm_svc_table[MWVM_SVC_COUNT];

/* Register an SVC handler */
void mwvm_svc_register(uint8_t svc_id, mwvm_svc_func_t handler);
void mwvm_svc_register_defaults(void);

#endif /* MWVM_BUILTINS_H */
