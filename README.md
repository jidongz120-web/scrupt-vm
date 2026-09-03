<div align="center">
  <img src="docs/assets/mcu-workflow-vm-architecture.svg" alt="MCU Workflow VM 嵌入式字节码执行流程" width="100%">

  # MCU Workflow VM — 面向 MCU 的安全字节码流程引擎

  **面向超声波气表测量流程的轻量级安全字节码原型。**

  [![CI](https://github.com/jidongz120-web/mcu-workflow-vm/actions/workflows/ci.yml/badge.svg)](https://github.com/jidongz120-web/mcu-workflow-vm/actions/workflows/ci.yml)
  [![C99](https://img.shields.io/badge/C-C99-00599C.svg)](https://en.wikipedia.org/wiki/C99)
  [![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
  [![No malloc](https://img.shields.io/badge/dynamic%20allocation-none-brightgreen.svg)](#核心设计)

  [中文](#为什么需要-mcu-workflow-vm) · [English Overview](#english-overview)
</div>

## 为什么需要 MCU Workflow VM？

在超声波气表、传感器节点和工业控制器中，测量顺序、等待时间、阈值和异常
处理经常需要调整。本项目面向这类测量流程设计并实现轻量级原型，用于验证将
可变流程编码为字节码、再由稳定的 VM 和硬件驱动执行的技术方案。

该原型把可变流程编码为紧凑的寄存器型字节码，并通过 SVC 将流程逻辑与硬件访问
隔离。设备固件可保留稳定的 VM 和硬件驱动，流程更新机制仍需在目标硬件上继续
集成和验证：

```text
Playbook 字节码 → 取指/译码 → 寄存器执行 → SVC 安全边界 → TDC / ADC / GPIO
```

它适合资源受限 MCU，不使用动态内存，核心由 3 个 C 源文件组成。

## 核心设计

| 能力 | 设计 |
|---|---|
| 指令集 | 45 条指令，覆盖数据、算术、逻辑、比较、控制流、系统和测量 |
| 指令编码 | 固定 4 字节：`[opcode] [A] [B] [C]` |
| 执行模型 | 8 个 32 位通用寄存器，支持 Q16.16 运算 |
| 状态标志 | ZF / CF / SF / OF，算术和逻辑指令自动更新 |
| 栈 | 32 层共享数据/调用栈，带上下溢检查 |
| 参数表 | 64 个运行时可读写的 `int32_t` 参数 |
| 系统调用 | 20 个可替换 SVC 处理器，隔离 VM 与硬件 |
| 执行保护 | 默认最多 100,000 步，也可按调用指定预算 |
| 内存模型 | 原始地址 `LD/ST` 默认禁用，只允许显式可信构建开启 |
| 依赖 | C99 标准库，无动态分配，无第三方运行时 |

> [!IMPORTANT]
> VM 会校验程序长度、指令边界、跳转目标、返回地址、参数索引、栈和 SVC
> 编号。默认构建禁用原始地址 `LD/ST`，硬件访问应通过 SVC 完成。

## 快速开始

下面的字节码计算 `10 + 9 + ... + 1`。`DEC` 会更新 ZF，计数器到零后
`JNZ` 自动退出：

```c
#include "mwvm_builtins.h"
#include "mwvm_opcodes.h"
#include "mwvm_vm.h"

static const uint8_t code[] = {
    MWVM_INSTR(MWVM_OP_LDI, MWVM_REG_R0, 0, 0),
    MWVM_INSTR(MWVM_OP_LDI, MWVM_REG_R1, 10, 0),
    MWVM_INSTR(MWVM_OP_ADD, MWVM_REG_R0, MWVM_REG_R1, 0),
    MWVM_INSTR(MWVM_OP_DEC, MWVM_REG_R1, 0, 0),
    MWVM_INSTR(MWVM_OP_JNZ, 0xFD, 0, 0),
    MWVM_HALT()
};

mwvm_vm_t vm;
const mwvm_program_t program = { code, sizeof(code), 0, "sum" };

mwvm_vm_init(&vm);
mwvm_svc_register_defaults();
mwvm_err_t error = mwvm_vm_execute(&vm, &program);
/* error == MWVM_ERR_OK, vm.reg[MWVM_REG_R0] == 55 */
```

需要更严格的单次执行预算时：

```c
mwvm_err_t error = mwvm_vm_execute_steps(&vm, &program, 5000);
```

## 构建与测试

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

CMake 集成：

```cmake
add_subdirectory(mcu-workflow-vm)
target_link_libraries(your_firmware PRIVATE mcu_workflow::vm)
```

可使用 `-DMCU_WORKFLOW_BUILD_EXAMPLE=OFF` 或 `-DMCU_WORKFLOW_BUILD_TESTS=OFF` 关闭可选目标。

## 指令集

| 类别 | 指令 |
|---|---|
| 数据搬移（8） | `NOP MOV LDI LDIH LD ST LDF STF` |
| 算术（9） | `ADD SUB MUL DIV MULU INC DEC ABS NEG` |
| 逻辑（6） | `AND OR XOR NOT SHL SHR` |
| 比较（4） | `CMP TST CMPF ISNAN` |
| 控制流（8） | `JMP JZ JNZ JE JNE JG JL JC` |
| 系统（6） | `SVC HALT PUSH POP CALL RET` |
| 测量（4） | `GETT GETA PUTP GETS` |

`MUL` 和 `DIV` 使用 Q16.16 语义。所有相对跳转以“指令条数”为单位，并从
已经前移到下一条指令的 PC 计算。

## 接入硬件

普通 SVC 处理器可以读取和写入 VM 寄存器：

```c
static void read_battery(mwvm_vm_t *vm)
{
    vm->reg[MWVM_REG_R0] = board_read_battery_mv();
}

mwvm_svc_register(3, read_battery);
```

测量专用指令使用以下约定：

- `GETT Rd, channel`：通道通过 R0 传入，处理器将结果写回 R0，VM 再复制到 `Rd`。
- `GETA Rd, channel`：与 `GETT` 相同。
- `PUTP port, value`：端口和值分别通过 R0、R1 传入。
- `GETS Rd`：处理器通过 R0 返回信号质量。

对应处理器编号为 `MWVM_SVC_MEASURE_TDC`、`MWVM_SVC_MEASURE_ADC`、
`MWVM_SVC_MEASURE_GPIO` 和 `MWVM_SVC_SIGNAL_QUALITY`。

## 安全边界

- 无效程序、非 4 字节对齐长度和空字节码会返回 `MWVM_ERR_BAD_PROGRAM`。
- 越界跳转、返回地址和参数索引返回 `MWVM_ERR_BAD_ADDR`。
- 无限循环达到预算后返回 `MWVM_ERR_TIMEOUT`。
- 未注册或越界 SVC 返回 `MWVM_ERR_BAD_SVC`。
- 栈上下溢和 Q16.16 除零均有独立错误码。
- 反汇编 API 对输出缓冲区执行截断并始终写入结束符。

如果字节码完全可信，并且确实需要把寄存器值作为 MCU 原始地址访问，可以显式
启用：

```sh
cmake -S . -B build -DMCU_WORKFLOW_ENABLE_UNSAFE_MEMORY=ON
```

不要对来自网络、外部存储或用户输入的字节码启用该选项。

## 项目结构

```text
.
├── src/                 # VM、指令、SVC 和反汇编器
├── example/             # 可运行求和示例
├── tests/               # 边界、控制流、SVC 和缓冲区测试
├── docs/assets/         # README 架构图
├── .github/workflows/   # Windows / Linux CI
└── CMakeLists.txt
```

## English Overview

MCU Workflow VM is a small register-based bytecode engine for resource-constrained
MCUs. It is a prototype designed around ultrasonic gas-meter measurement
workflows. It separates the workflow description from the VM and hardware
boundary so that this architecture can be evaluated before target-hardware
integration.

The VM provides 45 fixed-width instructions, eight 32-bit registers, a checked
32-entry stack, Q16.16 arithmetic, parameter storage, disassembly support, and
replaceable SVC handlers for hardware integration. Execution is deterministic
and allocation-free.

Safety is enabled by default: program shape and control-flow targets are
validated, execution has a configurable step budget, stack and SVC accesses are
bounded, and raw-address `LD/ST` instructions are disabled unless a trusted
build explicitly enables them.

```c
mwvm_vm_init(&vm);
mwvm_svc_register_defaults();
mwvm_err_t error = mwvm_vm_execute_steps(&vm, &program, 5000);
```

The project builds as portable C99 and includes CMake integration, host tests,
and CI on both Linux and Windows.

## 路线图

- 字节码 CRC-16 校验与版本化程序头
- 独立汇编器和 Playbook 文本格式
- 基于模糊测试的随机字节码验证
- Cortex-M0/M3 的周期和 Flash/SRAM 可复现测量

欢迎提交硬件适配、测试用例和新的 Playbook 示例。如果这个项目对你的固件有用，
可以点一个 Star，让更多嵌入式开发者看到它。

## 许可证

[MIT](LICENSE) © 2026 jidongz120-web
