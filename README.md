# CYT2BL3 无刷电机 FOC 参考例程说明

参考目录：`D:\桌面\无刷电机学习\LQCYT2FOCspeed521`，今后只读。说明文件保存在外层工作区，后续实现和修复应使用外层的新文件或独立工程，不改动参考目录。

对应源码：参考目录中的 `src/main_cm4.c`、`src/main_cm0plus.c`、`LQ_Foc/`，以及 `tools/uart_motor_host/`。本文未加前缀的源码路径均相对于该参考目录。

参考例程基于龙邱 CYT2BL3 FOC 工程，当前代码主线是 **Windows 上位机通过 UART 下发电流域 MIT 形式命令，由 CM4 执行编码器反馈和 dq 电流闭环**。输入为电机位置、速度、两个增益和 q 轴前馈电流；输出经电流控制、SVPWM 和 TCPWM 比较寄存器作用于三相逆变器。反馈包含电机累计角度、估计速度、测得的 q 轴电流、运行模式和故障码。

本文及配套导读根据 2026 年 11 月 24 日的本地文件整理。已执行三组主机离线测试，均通过；本次未执行 IAR 目标编译、烧录或实机测试。现有 `debug/Exe` 中的二进制不能证明当前源码已经通过这些验证。

## 阅读入口

- [源码与控制流程导读](PROJECT_GUIDE.md)：启动顺序、闭环图、函数输入输出、公式映射、手算样例、实现问题、验证记录和自检题。
- [UART 协议](LQCYT2FOCspeed521/UART_PROTOCOL.md)：参考例程的帧格式、CRC、命令约束和台架操作条件。
- [Windows 上位机使用说明](LQCYT2FOCspeed521/tools/uart_motor_host/README.md)：参考工具的启动、连接和命令操作。
- [工作区规范](CLAUDE.md)：参考目录只读边界、新文件和独立工程的归属；[AGENTS.md](AGENTS.md) 是规范读取入口。

## 当前功能范围

| 内容 | 当前源码行为 |
| --- | --- |
| 控制核心 | CM4 执行 FOC；CM0+ 配置系统时钟并启动 CM4，随后等待中断 |
| 调度方式 | 裸机主循环配合中断；当前业务路径未使用 FreeRTOS |
| 远程控制 | UART 是当前唯一启用的远程控制入口，只接受 STOP 和 MIT 两种模式 |
| MIT 输出 | `Iq_ref = clamp(Kp*(q_ref-q) + Kd*(dq_ref-dq) + Iq_ff, -1, 1)`，单位 A |
| 位置与速度 | 电机轴累计角度 rad、由角度差分得到的机械速度 rad/s；当前减速比为 1 |
| 编码器 | 当前主线初始化并读取 SCB3 电机端 AS5047P；SCB4 输出轴接口留存但未接入 |
| 校准 | 每次上电需显式请求校准；读取旧记录不会直接解除 MIT 校准门槛 |
| 旧功能 | CAN、速度环、扭矩换算和回零代码留存，不能据此宣称它们已接入当前闭环 |

`Kp` 单位为 A/rad，`Kd` 单位为 A·s/rad，`Iq_ff` 单位为 A。这是电流域 PD 加前馈结构，未定义在线参数更新律，也没有经过标定的 Nm 指令或力矩反馈。

## 目录职责

```text
LQCYT2FOCspeed521/
├── src/
│   ├── main_cm0plus.c         CM0+ 入口
│   ├── main_cm4.c             CM4 初始化与主循环
│   └── system/rev_a/          两核系统时钟与核心启动
├── LQ_Foc/
│   ├── Driver/                UART、SPI、LED/按键等板级驱动
│   └── Foc/                   FOC、坐标变换、PWM/ADC、UART 控制与历史模块
├── common/、hdr/              SDK、CMSIS、启动代码、寄存器定义与链接文件
├── cm0plus_cm4/               CM0+ IAR 工程与历史构建产物
├── cm4_mc/                    CM4 IAR 工程与历史构建产物
├── tests/                     两组 C 主机测试及控制模块桩接口
└── tools/uart_motor_host/     C# WinForms 上位机、构建脚本和协议自测
```

`foc_calib_flash.o` 和 `lq_can.o` 只有预编译目标文件，本目录没有它们的对应 C 实现。校准流程、存储行为和 CAN 底层实现的内部细节不能仅凭头文件确认。

## 一条命令经过哪些模块

```text
MainForm → MotorLink.Work → Protocol.Command
    → UART / Scb_UART_IntrISR → PDL 接收环形缓冲区
    → foc_uart_control_poll → foc_uart_parser_feed → accept_command
    → foc_set_mit_command → foc.mit
    → PWM_Mid_Point_Handler → foc_update
    → current_sample → speed_update / mit_loop → Iq_ref
    → Clarke / Park → current_loop
    → svpwm_calc → foc_duty_set → TCPWM 比较寄存器
```

上图为进入 MIT 后的主要数据路径，外环按分频执行；STOP、保护和初始化分支见配套导读。状态反馈从 `foc` 快照经 UART 编码回到上位机显示。

## 离线复现

在外层工作区 `D:\桌面\无刷电机学习` 运行以下命令。它们只读取参考源码，不连接串口、不启动电机，测试程序写入系统临时目录，不写入参考目录。

```powershell
$testDir = Join-Path $env:TEMP ('LQFOC_Check_' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $testDir | Out-Null
$focSourceDir = '.\LQCYT2FOCspeed521\LQ_Foc\Foc'
$testSourceDir = '.\LQCYT2FOCspeed521\tests'

$protocolExe = Join-Path $testDir 'foc_uart_host_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -pedantic -I $focSourceDir (Join-Path $testSourceDir 'foc_uart_host_test.c') (Join-Path $focSourceDir 'foc_uart_protocol.c') (Join-Path $focSourceDir 'foc_mit_math.c') -lm -o $protocolExe
if ($LASTEXITCODE -ne 0) { throw 'Protocol test build failed' }
& $protocolExe
if ($LASTEXITCODE -ne 0) { throw 'Protocol test failed' }

$controlExe = Join-Path $testDir 'foc_uart_control_host_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -pedantic -DFOC_UART_CONTROL_HOST_TEST -I $focSourceDir -I $testSourceDir (Join-Path $testSourceDir 'foc_uart_control_host_test.c') (Join-Path $focSourceDir 'foc_uart_control.c') (Join-Path $focSourceDir 'foc_uart_protocol.c') (Join-Path $focSourceDir 'foc_mit_math.c') -lm -o $controlExe
if ($LASTEXITCODE -ne 0) { throw 'Control test build failed' }
& $controlExe
if ($LASTEXITCODE -ne 0) { throw 'Control test failed' }

powershell -NoProfile -ExecutionPolicy Bypass -File .\LQCYT2FOCspeed521\tools\uart_motor_host\Run.ps1 -Test
if ($LASTEXITCODE -ne 0) { throw 'C# protocol self-test failed' }
```

两组 C 测试成功时不打印内容，以退出码 0 为通过；C# 自测打印 `UART host protocol self-test: PASS`。覆盖范围见 [验证记录](PROJECT_GUIDE.md#验证记录)。

参考工程配置名为 `debug`。`LQCYT2FOCspeed521.eww` 同时包含两核，`lqcyt2bl3cm4.eww` 只包含 CM4。本机查到 `C:\Program Files\IAR Systems\Embedded Workbench 9.2\common\bin\IarBuild.exe`，文件版本为 9.2.2.0；旧源码注释中的 9.40.1 不能代替实际工具链记录。IAR 构建会写入工程输出，今后只在另建的独立工程中执行，不能直接构建只读参考目录。独立工程的命令模板见导读；不要将主机 GCC 测试当成 IAR 编译。

## 上机前需要先解决的实现问题

当前 AS5047P 宏组合请求 320 MHz SPI 外设时钟，而分频函数收到的源时钟为 80 MHz，计算出的整数分频参数下溢，SDK 返回参数错误且调用处未检查。后续应在独立工程中核对并修复这条配置链，再验证编码器通信。

另外，STOP 路径会跳过速度、电流和母线电压更新；`foc_duty_set(0,0,0)` 仍写 PWM 比较值，不能据此认定桥臂已关闭。通信超时检查也依赖主循环持续运行。这些问题及其源码依据集中记录在 [实现问题与适用边界](PROJECT_GUIDE.md#实现问题与适用边界)，本次文档整理没有修改它们。

参考源码保留龙邱版权头和 [原始项目声明](LQCYT2FOCspeed521/龙邱开源协议.txt)。阅读和测试记录不构成对本人独立实现范围或实机成果的认定。
