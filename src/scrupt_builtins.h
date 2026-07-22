#ifndef SCRUPT_BUILTINS_H
#define SCRUPT_BUILTINS_H

#include "scrupt_types.h"

/* ---- SVC Function IDs ---- */
#define SVC_DELAY_MS      0x00
#define SVC_UART_PUTC     0x01
#define SVC_UART_PUTS     0x02
#define SVC_UART_GETC     0x03
#define SVC_TDC_INIT      0x04
#define SVC_TDC_START     0x05
#define SVC_TDC_READ      0x06
#define SVC_TDC_STATUS    0x07
#define SVC_ADC_READ      0x08
#define SVC_GPIO_SET      0x09
#define SVC_GPIO_GET      0x0A
#define SVC_FLASH_WRITE   0x0B
#define SVC_FLASH_READ    0x0C
#define SVC_GET_TICK      0x0D
#define SVC_LOG_EVENT     0x0E
#define SVC_CRC_CHECK     0x0F
#define SVC_MEASURE_TDC   0x10
#define SVC_MEASURE_ADC   0x11
#define SVC_MEASURE_GPIO  0x12
#define SVC_SIGNAL_QUALITY 0x13

/* ---- SVC table (NULL = unimplemented) ---- */
extern scr_svc_func_t scr_svc_table[SCR_SVC_COUNT];

/* Register an SVC handler */
void scr_svc_register(uint8_t svc_id, scr_svc_func_t handler);
void scr_svc_register_defaults(void);

#endif /* SCRUPT_BUILTINS_H */
