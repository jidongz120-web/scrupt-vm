# Scrupt VM — 嵌入式寄存器型字节码虚拟机

Scrupt VM 是一个面向嵌入式系统的轻量级虚拟机，专为资源受限的 MCU 设计。
在超声波气表项目中用于编排测量流程（Playbook），无需重新编译固件即可调整测量逻辑。

## 特性

- **45 条指令**：数据搬移、算术、逻辑、比较、控制流、系统调用、测量专用
- **固定 4 字节指令宽度**：取指/译码简单，无对齐问题
- **8 个通用寄存器 (R0-R7)**：32 位宽，适配 Q16.16 定点运算
- **32 层调用栈**：支持函数调用/返回
- **16 个 SVC 系统调用**：硬件操作通过 SVC 接口隔离
- **64 个参数表条目**：运行时可读写参数
- **状态标志**：ZF/CF/SF/OF 四标志位
- **跨平台 C 语言实现**：不依赖特定硬件，可移植到任何 MCU

## 内存占用

| 资源 | 大小 |
|------|------|
| 虚拟机状态 (scr_vm_t) | 166 字节 SRAM |
| 参数表 (64 × int32) | 256 字节 SRAM |
| SVC 表 (16 入口) | 64 字节 SRAM |
| 代码 (Flash) | ~2 KB |

## 文件结构

```
scrupt-vm/
├── src/
│   ├── scrupt_vm.c/h          # VM 执行引擎
│   ├── scrupt_types.h          # 核心类型定义
│   ├── scrupt_opcodes.h        # 指令码定义
│   ├── scrupt_asm.c/h          # 反汇编器
│   ├── scrupt_builtins.c/h     # SVC 系统调用 (硬件无关桩代码)
├── example/
│   └── example.c               # 使用示例
└── README.md
```

## 快速开始

```c
#include "scrupt_vm.h"
#include "scrupt_opcodes.h"

// 定义程序 (字节码)
const uint8_t prog_bytes[] = {
    // R0 = 0, R1 = 10
    SCR_INSTR(SCR_OP_LDI, REG_R0, 0, 0),        // LDI R0, 0
    SCR_INSTR(SCR_OP_LDI, REG_R1, 10, 0),       // LDI R1, 10
    // loop: R0 = R0 + R1, R1 = R1 - 1
    SCR_INSTR(SCR_OP_ADD, REG_R0, REG_R1, 0),   // ADD R0, R1
    SCR_INSTR(SCR_OP_DEC, REG_R1, 0, 0),        // DEC R1
    // if R1 != 0, goto loop (jump back 12 bytes / 3 instructions)
    SCR_INSTR(SCR_OP_JNZ, 0xFD, 0, 0),          // JNZ -3 (loop)
    SCR_HALT()                                    // HALT
};

scr_program_t prog = {
    .bytecode = prog_bytes,
    .length   = sizeof(prog_bytes),
    .checksum = 0,
    .name     = "sum_10_to_0"
};

scr_vm_t vm;

void main(void)
{
    scr_vm_init(&vm);
    scr_svc_register_defaults();
    scr_vm_execute(&vm, &prog);
    // Result: vm.reg[REG_R0] = 55 (10+9+...+1+0)
}
```

## 指令集 (45 条)

| 类别 | 指令 |
|:----:|:-----|
| 数据搬移 (8) | NOP, MOV, LDI, LDIH, LD, ST, LDF, STF |
| 算术 (9) | ADD, SUB, MUL(Q16.16), DIV(Q16.16), MULU, INC, DEC, ABS, NEG |
| 逻辑 (6) | AND, OR, XOR, NOT, SHL, SHR |
| 比较 (4) | CMP, TST, CMPF, ISNAN |
| 控制流 (8) | JMP, JZ, JNZ, JE, JNE, JG, JL, JC |
| 系统 (6) | SVC, HALT, PUSH, POP, CALL, RET |
| 测量 (4) | GETT(读TDC), GETA(读ADC), PUTP(写GPIO), GETS(信号质量) |

## 指令格式

每条指令固定 4 字节：`[opcode] [operand_a] [operand_b] [operand_c]`

## 许可证

MIT
