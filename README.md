# RV32I Tomasulo CPU Simulator

这是一个使用 C++17 编写的 RV32I RISC-V 处理器模拟器。模拟器采用 Tomasulo 风格的乱序执行结构，支持寄存器重命名、保留站、重排序缓冲区（ROB）、加载/存储缓冲区（LSB）以及分支预测，并按照顺序提交指令。

项目的主要实现位于 `include/` 和 `src/`。

## 功能概览

- RV32I 整数指令：算术、逻辑、移位、比较、立即数、LUI、AUIPC。
- 控制流指令：条件分支、JAL、JALR。
- 访存指令：LB/LBU、LH/LHU、LW、SB、SH、SW。
- Tomasulo 乱序执行与按序提交。
- ROB 负责结果提交、分支恢复和程序终止。
- 支持数据内存与指令内存共享同一内存映像。
- 使用特殊指令 `0x0ff00513`（`li a0, 255`）表示程序结束；结束时将 `x10/a0` 的低 8 位输出到标准输出。

## 目录结构

```text
.
├── CMakeLists.txt             # CMake 构建配置
├── src/
│   └── main.cpp               # 模拟器入口和时钟循环
├── include/                   # 当前实现（头文件内含主要实现）
│   ├── Decoder.hpp            # 指令译码
│   ├── InstructionQueue.hpp   # 取指、预测和发射
│   ├── ReservationStation.hpp # 操作数等待与执行
│   ├── ReorderBuffer.hpp      # 顺序提交与恢复
│   ├── LoadStoreBuffer.hpp    # 访存顺序管理
│   ├── RegisterFile.hpp       # 架构寄存器文件和重命名标签
│   ├── Memory.hpp              # 指令/数据内存
│   ├── Predictor.hpp           # 分支预测器
│   └── ...
├── data/sample/               # 示例程序
├── data/testcases/            # 测试点及其 .c/.data/.dump 文件
└── reference/                 # RISC-V 和课程参考资料
```

## 构建

### 使用 CMake

```bash
cmake -S . -B build
cmake --build build --config Release
```

生成的目标程序名称为 `code`（Windows 下通常为 `build/Release/code.exe`，具体位置取决于生成器）。

### 直接使用 g++

```bash
g++ -std=c++17 -O3 -Wall -Wextra -Wpedantic \
    src/main.cpp -Iinclude -o simulator
```

## 运行

模拟器从标准输入读取 `.data` 文件，不需要额外的命令行参数。

Linux/macOS：

```bash
./simulator < data/sample/sample.data
```

Windows PowerShell：

```powershell
Get-Content -Raw data/sample/sample.data | .\simulator.exe
```

成功运行时，程序会输出一个 `0` 到 `255` 的整数，表示被模拟程序返回的 `a0/x10` 低 8 位。例如：

```text
94
```

如果程序在 `kMaxCycles` 个周期内没有执行到结束指令，模拟器返回非零退出码且不产生正常结果。

## 输入文件格式

`.data` 文件是按地址分段的十六进制字节序列：

```text
@00000000
37 01 02 00 EF 10 00 04
13 05 F0 0F B7 06 03 00
@00001000
37 17 00 00 83 27 C7 06
```

- 以 `@` 开头的行指定接下来写入的起始地址。
- 其后的内容由空格分隔的两位十六进制字节组成。
- 字节按照出现顺序写入连续地址。
- 指令从地址 `0x00000000` 开始取指，每条指令 4 字节，小端序解释。

同一个测试点通常还包含：

- `.c`：便于阅读的 C 源程序；
- `.data`：模拟器的实际输入；
- `.dump`：反汇编结果，用于定位机器指令和程序行为。

## 批量测试

可以用下面的 PowerShell 脚本将所有测试点与参考解释器进行比较：

```powershell
$tests = Get-ChildItem data -Recurse -Filter *.data
foreach ($test in $tests) {
    $expected = Get-Content -Raw $test.FullName | .\interpreter.exe
    $actual = Get-Content -Raw $test.FullName | .\simulator-final.exe
    "{0}: expected={1}, actual={2}, exit={3}" -f `
        $test.BaseName, $expected, $actual, $LASTEXITCODE
}
```

也可以只运行单个测试点：

```powershell
Get-Content -Raw data/testcases/qsort.data | .\simulator-final.exe
```

## 模拟器时钟流程

每个周期按以下顺序调用各模块：

1. 指令队列取指并尝试发射；
2. 保留站执行就绪指令；
3. 加载/存储缓冲区推进访存顺序；
4. ROB 提交最老的已完成指令；
5. 各模块执行 `tick()`，统一提交下一状态；
6. 程序计数器更新到下一条指令或恢复地址。

这种“当前状态 + 下一状态”的更新方式用于模拟硬件时钟边沿，避免模块直接读取同一周期内尚未提交的瞬时状态。

## 开发说明

- 当前实现采用“头文件即实现”的组织方式，新增模块时应优先遵循 `include/` 下现有风格。
- 指令译码、符号扩展和访存宽度是最容易出现边界错误的部分，修改后建议至少运行 `array_test2`、`statement_test`、`pi` 和 `qsort`。

## 参考资料

- [`issue.pdf`](issue.pdf)：课程作业要求；
- [`reference/reference-card.pdf`](reference/reference-card.pdf)：RISC-V 指令速查表；
- [`reference/riscv-spec-20191213.pdf`](reference/riscv-spec-20191213.pdf)：RISC-V 规范；
- [`reference/RISC-V-Reader-Chinese-v2p1.pdf`](reference/RISC-V-Reader-Chinese-v2p1.pdf)：RISC-V 中文参考；
- [`reference/CAAQA5.pdf`](reference/CAAQA5.pdf)：计算机组成与设计相关资料。
