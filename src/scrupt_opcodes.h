#ifndef SCRUPT_OPCODES_H
#define SCRUPT_OPCODES_H

/* ---- Data Movement (0x00 - 0x0F) ---- */
#define SCR_OP_NOP   0x00   /* No operation */
#define SCR_OP_MOV   0x01   /* Rd = Rs */
#define SCR_OP_LDI   0x02   /* Rd = sign-extended 8-bit immediate */
#define SCR_OP_LDIH  0x03   /* Rd = 16-bit immediate (operand_b:operand_c) */
#define SCR_OP_LD    0x04   /* Trusted mode only: Rd = *(uint32_t*)Rs */
#define SCR_OP_ST    0x05   /* Trusted mode only: *(uint32_t*)Rd = Rs */
#define SCR_OP_LDF   0x06   /* Rd = param_table[operand_b] */
#define SCR_OP_STF   0x07   /* param_table[operand_b] = Rs */

/* ---- Arithmetic (0x10 - 0x1F) ---- */
#define SCR_OP_ADD   0x10   /* Rd = Rd + Rs */
#define SCR_OP_SUB   0x11   /* Rd = Rd - Rs */
#define SCR_OP_MUL   0x12   /* Rd = (Rd * Rs) >> 16  (Q16.16 multiply) */
#define SCR_OP_DIV   0x13   /* Rd = (Rd << 16) / Rs  (Q16.16 divide) */
#define SCR_OP_MULU  0x14   /* Rd = Rd * Rs (unsigned 32-bit) */
#define SCR_OP_INC   0x15   /* Rd = Rd + 1 */
#define SCR_OP_DEC   0x16   /* Rd = Rd - 1 */
#define SCR_OP_ABS   0x17   /* Rd = abs(Rd) */
#define SCR_OP_NEG   0x18   /* Rd = -Rd */

/* ---- Logic and Bit (0x20 - 0x2F) ---- */
#define SCR_OP_AND   0x20   /* Rd = Rd & Rs */
#define SCR_OP_OR    0x21   /* Rd = Rd | Rs */
#define SCR_OP_XOR   0x22   /* Rd = Rd ^ Rs */
#define SCR_OP_NOT   0x23   /* Rd = ~Rd */
#define SCR_OP_SHL   0x24   /* Rd = Rd << (Rs & 0x1F) */
#define SCR_OP_SHR   0x25   /* Rd = Rd >> (Rs & 0x1F) (logical) */

/* ---- Comparison (0x30 - 0x3F) ---- */
#define SCR_OP_CMP   0x30   /* Set flags: Rd - Rs */
#define SCR_OP_TST   0x31   /* Set flags: Rd & Rs */
#define SCR_OP_CMPF  0x32   /* Set flags comparing as float pattern */
#define SCR_OP_ISNAN 0x33   /* ZF=1 if Rd is NaN pattern */

/* ---- Control Flow (0x40 - 0x4F) ---- */
#define SCR_OP_JMP   0x40   /* PC += signed 8-bit offset */
#define SCR_OP_JZ    0x41   /* Jump if ZF=1 */
#define SCR_OP_JNZ   0x42   /* Jump if ZF=0 */
#define SCR_OP_JE    0x43   /* Jump if equal (ZF=1) — alias for JZ */
#define SCR_OP_JNE   0x44   /* Jump if not equal (ZF=0) — alias for JNZ */
#define SCR_OP_JG    0x45   /* Jump if greater (signed, ZF=0, SF=OF) */
#define SCR_OP_JL    0x46   /* Jump if less (signed, SF!=OF) */
#define SCR_OP_JC    0x47   /* Jump if carry / unsigned less (CF=1) */

/* ---- System (0x50 - 0x5F) ---- */
#define SCR_OP_SVC   0x50   /* System call: SVC #func_id */
#define SCR_OP_HALT  0x51   /* Stop VM execution */
#define SCR_OP_PUSH  0x52   /* Push Rd onto VM stack */
#define SCR_OP_POP   0x53   /* Pop from VM stack into Rd */
#define SCR_OP_CALL  0x54   /* Push return address, jump to offset */
#define SCR_OP_RET   0x55   /* Pop PC from VM stack */

/* ---- Measurement-Specific (0x60 - 0x6F) ---- */
#define SCR_OP_GETT  0x60   /* Rd = tdc_read(channel) */
#define SCR_OP_GETA  0x61   /* Rd = adc_read(channel) */
#define SCR_OP_PUTP  0x62   /* gpio_set(port, value) */
#define SCR_OP_GETS  0x63   /* Rd = signal_quality_index() */

/* ---- Register encoding helper ---- */
#define REG_R0  0
#define REG_R1  1
#define REG_R2  2
#define REG_R3  3
#define REG_R4  4
#define REG_R5  5
#define REG_R6  6
#define REG_R7  7

/* ---- Build 4-byte instruction macros ---- */
#define SCR_INSTR(op, a, b, c)  (uint8_t)(op), (uint8_t)(a), (uint8_t)(b), (uint8_t)(c)
#define SCR_NOP()               SCR_INSTR(SCR_OP_NOP, 0, 0, 0)
#define SCR_HALT()              SCR_INSTR(SCR_OP_HALT, 0, 0, 0)
#define SCR_RET()               SCR_INSTR(SCR_OP_RET, 0, 0, 0)

#endif /* SCRUPT_OPCODES_H */
