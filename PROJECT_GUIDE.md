# CYT2BL3 FOC 参考源码与控制流程导读

参考目录：`D:\桌面\无刷电机学习\LQCYT2FOCspeed521`，今后只读。本文件保存在外层工作区；文中实现问题供后续独立工程参考，不授权修改该参考目录。

对应源码：参考目录中的 `src/main_cm0plus.c`、`src/main_cm4.c`、`src/system/rev_a/`、`LQ_Foc/Foc/`、`LQ_Foc/Driver/` 和 `tools/uart_motor_host/`。本文未加前缀的源码路径及摘要表路径均相对于参考目录。用途：沿实际源码追踪串口命令、控制状态、角度与电流反馈及 PWM 输出。

输入为 UART 五参数命令、AS5047P 角度、两路相电流 ADC、一路母线电压 ADC 和两个按键；输出为 TCPWM 比较值及 UART 状态帧。说明基于 2026 年 11 月 24 日本地源码，验证范围为源码静态分析和现有主机离线测试。本次未进行动力学仿真、IAR 目标编译或实机验证。下文算例均注明测试输入或构造条件，不代表电机实测数据。

## 项目定位与代码来源

当前工程面向 CYT2BL3 CM0+／CM4 和 LQ-CYT2FOC-V3 板卡。CM0+ 负责时钟和 CM4 启动，电机控制、通信与状态均在 CM4。当前业务没有双核控制数据交换，也没有 FreeRTOS 任务调度；SDK 中存在 IPC 文件不等于控制业务使用了 IPC。

大部分基础控制与驱动文件保留龙邱版权头；UART 协议、MIT 数学模块、上位机及测试可从当前源码单独追踪，但本目录没有 Git 历史，不能仅凭文件布局确认各模块由谁编写。该说明是 Codex 生成的源码导读，不作为学习者已经掌握或独立完成这些模块的证明。

## 架构与闭环

```mermaid
flowchart TD
    A[CM0+ main] --> B[SystemInit 配置时钟]
    B --> C[Cy_SysEnableApplCore 启动 CM4]
    C --> D[CM4 main 初始化 UART 和 FOC]
    D --> E[主循环解析命令与发送状态]
    D --> F[PWM 比较中断]
    H[Windows MotorLink] -->|UART 命令| E
    E -->|校验后写入 foc.mit| G[MIT 参数与运行模式]
    G --> F
    F --> I[编码器读取和机械电角度解算]
    F --> J[相电流采样与 Clarke Park]
    I --> K[速度估计与 MIT 外环]
    K -->|Iq_ref| L[dq 电流 PID]
    J -->|Id Iq| L
    L -->|Ud Uq| M[逆 Park 和 SVPWM]
    M --> N[TCPWM 比较寄存器]
    N --> O[逆变器与电机]
    O -->|编码器与 ADC| F
    F -->|更新 foc| E
    E -->|UART 状态| H
```

这是模块关系图，函数的实际执行顺序见后文。`Iq_ref` 是软件请求，`Iq` 是经 ADC 和坐标变换得到的反馈；`Ud/Uq` 是电流控制器计算值，后续还有调制缩放和占空比截断，不能直接当作电机实际施加电压。模型真值或实际电磁力矩在当前接口中均不可直接获得。

## 程序入口与启动顺序

### CM0+ 入口

`cm0plus_cm4/lqcyt2bl3cm0p.ewp` 实际引用 `src/main_cm0plus.c`。`src/main_cm0plus_simple.c` 是另一个留存文件，不能把它当作当前工程入口。

启动汇编 `common/src/startup/iar/startup_cm0plus.s` 建立启动环境并进入 IAR C 运行库，然后执行 `main()`：

1. 调用 `SystemInit()`，内部进入 `SystemInit_Config(160000000UL)`。
2. 打开全局中断。
3. 调用 `Cy_SysEnableApplCore(CY_CORTEX_M4_APPL_ADDR)`，设置 CM4 向量表地址并使能 CM4。
4. 循环执行 `__WFI()`。

CM4 入口地址来自链接符号 `__cm4_vector_base_linker_symbol`，不是业务代码随意指定的地址。两核工程共同使用 `common/linker_directives_tviibe4m.icf`。本次只读取这些配置。

当前 `system_cyt2bl.h` 选择内部 IMO，再经 PLL 配置高频时钟；文件顶部“16 MHz 外置晶振”的历史描述不能作为当前时钟源结论。`SystemInit_Config()` 的 PERI 分频配置与部分头文件的 80 MHz 默认说明也存在差异，因此下文 20 kHz 等时序均指源码设计值，实际频率需测量确认。

### CM4 入口

`cm4_mc/lqcyt2bl3cm4.ewp` 引用 `src/main_cm4.c`。CM4 启动代码包括 FPU 初始化；应用入口依次执行：

```text
main
 ├─ SystemCoreClockUpdate
 ├─ uart_init(460800)
 ├─ led_key_init
 ├─ __enable_irq
 ├─ foc_init
 ├─ foc_uart_control_init
 └─ while (1)
     ├─ foc_uart_control_poll
     ├─ 每 20 ms：foc_uart_control_send_status
     ├─ 每 500 ms：翻转 LED1
     └─ Cy_SysTick_DelayInUs(1000)
```

`lq_printf()` 当前是空实现，`Term_Input()` 也不回显。主函数虽保留日志调用，串口线上实际使用二进制协议。

### FOC 初始化

`foc_control.c:foc_init()` 的主要步骤为：

1. 清零 `foc`、`ee_data` 和故障信息，设置 `calibration_result=1`，表示未校准或失败。
2. 设置控制周期、极对数、PID、限流、滤波和保护阈值。
3. 初始化 FOC 计数、SCB3 编码器、正弦表、ADC 和 PWM，启动 PWM 定时器。
4. `foc_measure_adc_offset()` 对两路电流 ADC 各采 100 次求均值，获得零偏。
5. 将运行模式设为 STOP，调用 `foc_calib_init()` 和 `foc_calib_load()` 读取存储记录。
6. 不使用读取结果解除校准门槛；若此时双键均按下，显式调用 `foc_calibration_task_fixed()`。
7. 读取角度、清除积分及目标值，初始化限位和回零结构。
8. 设为 STOP 后注册 PWM 中断，等待稳定，记录当前位置并继续保持 STOP。

注意第 3 步已启动 PWM 定时器，第 8 步才注册控制中断。应区分“软件模式为 STOP”和“整个启动过程所有门极都关闭”；现有代码不能直接证明后者。

`foc_calibration_task_fixed()` 只有声明，具体实现位于预编译目标文件中，无法从当前 C 源码复核其注入过程、时长、限幅、方向判断和写存储行为。`foc.motor.calibration_current=1 A` 只是传入状态中的请求，不能视为校准实际电流已测得为 1 A。存储结构含电角度偏移和 ADC 零偏，但没有电机身份或极对数字段，因此当前固件要求每次上电重新校准。

## 执行周期与中断

| 路径 | 触发与设计周期 | 工作内容 |
| --- | --- | --- |
| `PWM_Mid_Point_Handler()` | TCPWM CNT50 比较中断，设计 20 kHz，即 50 µs | 顺序触发 ADC 5、6、10，读取结果，更新毫秒计数，调用 `foc_update()` |
| 角度解算 | 每次 `foc_update()` | SCB3 编码器读取、累计角度、电角度和 sin/cos |
| MIT 外环与速度估计 | 每 20 次 FOC 更新，即 1 ms；非 STOP | `speed_update()` 后执行 `mit_loop()` |
| dq 电流环 | 每次有效运行的 FOC 更新，即 50 µs | Clarke、Park、PID 和 SVPWM |
| 按键扫描 | 每 40 次 FOC 更新，即 2 ms | 双键停机锁存；没有独立防抖时间状态机 |
| 软件保护 | 非 STOP 累计 200 次更新，即约 10 ms | 检查编码器标志、滤波后相电流和母线电压 |
| UART RX ISR | 收到字节或错误时 | PDL 收字节到 512 字节环形缓冲区 |
| UART 解析与超时 | 主循环轮询，含约 1 ms 忙等及处理耗时 | 每轮最多读取 128 字节；检查 100 ms 命令超时 |
| 状态反馈 | 主循环按板端计数每 20 ms | 快照、编码、阻塞写 UART，FOC 中断保持开启 |

`foc.timing.timestamp` 每次 FOC 更新加 1，实际单位是 **FOC 周期次数**，并非结构注释里的 µs。`g_system_tick_1ms` 每 20 次 PWM ISR 加 1；它也依赖实际中断频率和中断能够持续运行。

`FOC_ANGLE_LOOP_FREQ=500 Hz` 目前用于按键扫描分频。`position_loop()` 在可见源码里只有前置声明，当前 `foc_update()` 没有调用位置环，不能把这个宏解释成完整位置 PID 正在 500 Hz 运行。

### 一次 FOC 更新的实际顺序

```text
PWM_Mid_Point_Handler
 ├─ 清 TCPWM 中断
 ├─ 软件触发 ADC5 → 等待 → g_adc_a_result
 ├─ 软件触发 ADC6 → 等待 → g_adc_b_result
 ├─ 软件触发 ADC10 → 等待 → g_adc_c_result
 ├─ LED2 计数、g_system_tick_1ms 计数
 └─ foc_update
     ├─ foc_sys_tick_update
     ├─ as5047p_update
     ├─ el_angle_conversion
     ├─ 满 40 次：key_scan
     ├─ STOP：跟踪 ADC 零偏、写零命令占空参数、清电流参考并返回
     ├─ current_sample
     ├─ 满 200 次：protect_check，若故障则写零命令并返回
     ├─ 满 20 次：speed_update；校准成功时执行 mit_loop 或旧 speed_loop
     ├─ clarke_transform → park_transform → current_amplitude_calc
     └─ current_loop → svpwm_calc → foc_duty_set
```

ADC 为同一 SAR 上三次顺序软件触发，不是三路硬件同时采样。`trigger_router_init()` 虽存在，但当前初始化路径没有调用，ADC 配置也是 `CY_ADC_TRIGGER_OFF`。

## 信号与状态归属

| 信号或状态 | 单位与含义 | 来源和所有权 | 输出去向或副作用 |
| --- | --- | --- | --- |
| `command.q_ref`、`dq_ref` | 电机累计位置 rad、机械速度 rad/s 的请求 | 上位机生成，主循环解码 | 通过校验后写入 `foc.mit` |
| `foc.mit` | 目标位置、目标速度、增益和前馈电流 | 主循环在关中断临界区整体写入 | ISR 的 `mit_loop()` 读取 |
| `foc.angle.raw_angle` | 编码器单圈机械角 rad | ISR 调用 SCB3 读取；方向设置会影响它 | 电角度转换 |
| `foc.angle.cum_angle` | 含跨圈累计、零偏和方向处理的电机角 rad | `as5047p_update()`；跨圈状态为函数静态变量 | MIT 误差和 UART 位置反馈 |
| `foc.angle.mech_speed` | 差分和滤波后的机械速度 rad/s | `speed_update()` 的历史角度、速度为函数静态状态 | MIT 阻尼项和状态反馈 |
| `foc.angle.el_angle` | dq 坐标变换的电角度 rad | 机械单圈角、极对数和电角度偏移 | Park 与逆 Park |
| `g_adc_a/b/c_result` | 12 位 ADC 原始计数，无物理单位 | PWM ISR 写；依次对应 U 相、W 相、母线电压 | 采样换算与 STOP 零偏跟踪 |
| `foc.current.ia/ib/ic` | A，U/V/W 三相滤波电流 | `current_sample()` 更新，V 相重构 | Clarke 和软件过流判断 |
| `foc.current.id/iq` | A，旋转 dq 系电流反馈 | `park_transform()` | 电流 PID；UART 只返回 `iq` |
| `foc.current.id_ref/iq_ref` | A，软件目标电流 | MIT 外环写入，STOP/急停也可清零 | 电流 PID，不等于测得电流 |
| `foc.voltage.ud/uq` | V，电流 PID 输出 | 电流 ISR 更新 | 逆 Park；不是已测定端电压 |
| `foc.voltage.ua/ub/uc` | 无量纲，SVPWM 算出的时间比例 | `svpwm_calc()` 更新 | 再经 ±0.8 截断映射到比较寄存器 |
| `foc.control.run_mode` | 模式枚举 | 主循环切换；按键和故障 ISR 可改为 STOP | 决定控制路径 |
| `fault_flag/fault_code` | 故障标志与 64 位位图 | `protect_check()` 更新，默认不自动恢复 | 拒绝 MIT、反馈故障 |
| `s_estop_latched` | 双键停机锁存 | ISR 置位；初始化不会主动清除 | 拒绝后续 MIT，重启才解除 |
| `s_last_command_tick/seq` | 接受命令的毫秒计数与 8 位序号 | UART 控制模块的主循环私有状态 | 命令超时和重复帧判断 |

反馈的 `q` 是电机轴角度，不是指尖位移或输出轴独立测量。当前 `foc.joint.reduction_ratio=1`；`joint_angle=cum_angle/reduction_ratio` 只是换算。断电后累计圈数的保持并未接入这条主线。

`foc` 同时由主循环和 ISR 使用。`foc_set_mit_command()` 在关中断后复查状态并整体写参数，`foc_uart_control_send_status()` 也在临界区抓取状态快照。它们解决的是 CM4 主循环与 ISR 的并发，不是跨核共享协议；部分门槛判断在临界区外完成，不能将所有共享访问概括成已经完全审计的原子操作。

## 关键函数输入输出

| 函数与文件 | 输入 | 输出或状态变化 | 执行位置 |
| --- | --- | --- | --- |
| `uart_read()`，`Driver/lq_uart.c` | 输出缓冲区与容量 | 从 PDL 环形缓冲取出字节；返回数量 | 主循环 |
| `foc_uart_parser_feed()`，`foc_uart_protocol.c` | 单字节、解析器状态 | 1 表示完整命令，0 表示等待，−1 表示坏帧；更新命令结构 | 主循环 |
| `accept_command()`，`foc_uart_control.c` | 解码后的命令 | 接受 STOP/MIT，或设置拒绝结果；静态内部函数 | 主循环 |
| `foc_set_mit_command()`，`foc_control.c` | `foc_mit_request_t` | 0 成功、1 参数无效、2 未就绪；成功时写参数并进入 MIT | 主循环 |
| `foc_mit_request_valid()`，`foc_mit_math.c` | 五参数请求 | 非零表示有限值且满足数值边界 | 主循环及主机测试 |
| `foc_mit_iq_command()`，同上 | 请求、当前 q 和 dq | 返回 ±1 A 内的电流请求；计算非有限时返回 0 | ISR 外环及主机测试 |
| `as5047p_update()`，`foc_transform.c` | SCB3 数据和参数状态 | 通过两个指针返回单圈角与累计角；修改静态圈数 | 初始化及 ISR |
| `speed_update()`，`foc_control.c` | 累计角和历史状态 | 更新机械速度、方向和运动标志 | ISR 外环 |
| `current_sample()`，同上 | ADC 计数、偏置和滤波历史 | 三相滤波电流、母线电压及保护监测量 | ISR |
| `current_loop()`，同上 | dq 反馈、参考、PID 和周期 | dq 输出电压和积分历史 | ISR |
| `svpwm_calc()`，`foc_transform.c` | dq 电压、电角度、母线电压 | 三相调制比例，调用 PWM 写寄存器 | ISR |
| `foc_duty_set()`，`foc_pwm_adc.c` | 三个无量纲调制参数 | 截断后写 CC0/CC1 缓冲和更新命令 | 初始化相关流程及 ISR |
| `protect_check()`，`foc_control.c` | 保护监测量和阈值 | 置故障位、切 STOP、写 PWM 参数 | ISR，非 STOP 分频执行 |

表中 FOC 文件位于 `LQ_Foc/Foc/`。函数未逐项提供指针有效性防护，调用者需按实际接口提供有效对象和容量。

## 公式到源码的映射

### 编码器与电角度

`foc_transform.c:as5047p_update()` 屏蔽返回值高两位，取低 14 位：

```text
rawAngle = raw_data * 2π / 16384
delta = rawAngle - last_angle
delta > π  → round_count -= 1
delta < -π → round_count += 1
cum_angle = 2π*round_count + rawAngle - encoder_angle_offset
```

随后按 `encoder_dir_reverse` 处理方向。跨圈判断假设相邻有效采样转角小于 π；断帧或异常大跳变会破坏圈数判断。首次初始化分支提前返回，没有经过后面的方向反转逻辑。

`el_angle_conversion()` 使用单圈机械角形成电角度：

```text
theta_e = wrap(pole_pairs * mech_angle - el_angle_offset, 0, 2π)
elec_speed = pole_pairs * mech_speed
```

当前 `pole_pairs=7` 是配置值，项目规范注明源于 14 磁极资料的推断，实物极对数和正方向仍需验证。sin/cos 使用 5400 点正弦表及线性插值；该 float 数组按 4 字节一项计算为 21600 字节，约 21.1 KiB。没有本次运行测得的查表误差指标。

### 速度估计

`foc_control.c:speed_update()`：

```text
delta_q = clamp(cum_angle - last_cum_angle, -π/2, π/2)
raw_speed = delta_q * 1000
k = 0.04，若 |raw_speed| < 5 rad/s；否则 k = speed_filter_k = 0.3
mech_speed = k*raw_speed + (1-k)*last_speed
```

低于 0.2 rad/s 的计数超过 3，即第 4 次符合条件时，部分速度状态和运动标志会清零。差分速度是估计量，滤波会增加延迟。STOP 和重新启动时历史量没有可靠同步，影响见后文。

### ADC 换算与滤波

`foc_control.h` 的 `ADC_TO_CURRENT=0.00806 A/count` 使用约 3.3 V 参考、12 位 ADC、5 mΩ 采样电阻和 20 倍放大的假设。实际板卡阻值和通道增益必须另行核对。

`foc_control.c:current_sample()` 对 U、W 两路分别执行：

```text
i_raw = (adc_origin - adc_offset) * 0.00806
stage1 = 0.90*stage1 + 0.10*i_raw
stage2 = 0.92*stage2 + 0.08*stage1
ia = iu_stage2
ic = iw_stage2
ib = -(ia + ic)
```

这是两路相电流采样加第三相重构，依据为 `ia+ib+ic=0`，不能按旧注释称为单电阻重构。`current_filter_k=0.95` 虽被赋值，实际滤波使用上面的硬编码系数。

母线换算为 `vbus_raw=g_adc_c_result*0.0088 V/count`，再用 `0.995*old+0.005*new` 滤波。零偏校准在初始化时平均 100 次；STOP 时还进行 0.01 系数的偏置跟踪，并限制在 2000～2096 count。STOP 下没有同步更新电流和母线反馈。

### Clarke 与 Park

`foc_transform.c:clarke_transform()`：

```text
i_alpha = ia
i_beta = (ia + 2*ib) / √3
```

`park_transform()`：

```text
id = i_alpha*cos(theta_e) + i_beta*sin(theta_e)
iq = -i_alpha*sin(theta_e) + i_beta*cos(theta_e)
```

αβ 是定子静止坐标系，dq 随电角度旋转。角度偏置、编码器方向或相序错误都会使 dq 反馈失去预期物理含义。`current_amplitude_calc()` 用 `sqrt(id²+iq²)` 得到幅值，再乘 0.7071 或 2 形成 `rms/pp`；这里的 RMS 是正弦平衡条件下的换算，不是采样窗口实际均方根测量。

### MIT 外环

`foc_control.c:mit_loop()` 从 `foc.mit` 组装请求，设置 `id_ref=0`，调用 `foc_mit_math.c:foc_mit_iq_command()`：

```text
Iq_raw = Kp*(q_ref-q) + Kd*(dq_ref-dq) + Iq_ff
Iq_ref = clamp(Iq_raw, -1 A, +1 A)
```

位置项相当于电流域刚度，速度项相当于电流域阻尼，前馈直接增加 q 轴电流请求。这里没有参数在线更新、摩擦辨识或自适应律，也没有力矩常数标定。

参数边界由 `foc_mit_request_valid()` 实现：全部为有限值，`0≤Kp≤10 A/rad`、`0≤Kd≤1 A·s/rad`、`|dq_ref|≤5 rad/s`、`|Iq_ff|≤1 A`。位置误差边界属于 UART 命令接受逻辑，不在这个纯数学函数里。

### 电流 PID

`foc_control.c:current_loop()` 分别处理 d、q 轴：

```text
e = i_ref - i_measured
若 |e| < 0.10 A，则 e = 0
integral = clamp(integral + Ki*e*Ts, -7 V, +7 V)
derivative = (e-last_error)/Ts
u = clamp(Kp*e + integral + Kd*derivative, -9 V, +9 V)
```

当前配置 `Ts=50 µs`、`Kp=0.22 V/A`、`Ki=7 V/(A·s)`、`Kd=0`，实际使用 PI。0.10 A 是误差死区，不保证真实跟踪误差始终小于它。积分限幅存在，但没有按最终 PWM 饱和量做反算的抗饱和反馈，也没有显式电机交叉耦合或反电动势补偿。

### 逆 Park 与 SVPWM

`foc_transform.c:svpwm_calc()` 先计算：

```text
u_alpha = ud*cos(theta_e) - uq*sin(theta_e)
u_beta  = ud*sin(theta_e) + uq*cos(theta_e)
Vref = sqrt(u_alpha²+u_beta²) * modulation_scale
modulation = Vref / vbus
```

当 `|mech_speed|<5 rad/s` 时，`modulation_scale=0.7` 且调制比上限为 0.8；其余为 1.0 和 0.95。根据电压矢量角度分 6 个扇区，计算：

```text
K = Ts*√3*modulation
T1 = K*sin(π/3-angle_in_sector)
T2 = K*sin(angle_in_sector)
若 T1+T2>Ts，按比例缩短 T1、T2
T0 = Ts-T1-T2
```

按扇区分配 `Ta/Tb/Tc` 后，使用 `ua=Ta/Ts` 等作为 `foc_duty_set()` 的输入。该函数继续对每相独立截断到 ±0.8；因此 `foc.voltage.ua/ub/uc` 不一定等于最终写入寄存器时使用的数值，独立截断还可能改变电压矢量。

`foc_pwm_init()` 实际选择向上计数，使用 CC0 置位、CC1 清零来安排脉冲，不能仅凭旧注释称为计数器上下计数的中心对齐模式。当前周期为 4000 count、比较偏置为 95 count，映射见后面的 STOP 算例。

## UART 命令从接收到生效

完整字节布局以 [UART_PROTOCOL.md](LQCYT2FOCspeed521/UART_PROTOCOL.md) 为准。SCB5 使用 P7.0 RX、P7.1 TX，配置目标为 460800、8N1；多字节字段小端，浮点按 32 位位模式编码。命令 30 字节，反馈 31 字节，CRC16 覆盖版本字段至载荷末尾。

`foc_uart_control_poll()` 先检查 MIT 命令是否超过 100 ms，再处理 RX 错误和输入字节。解析器逐字节识别帧头、版本、类型、长度和 CRC；不合法帧不会刷新命令计时。`accept_command()` 按以下顺序判断：

1. 电机 ID 必须是 `THIS_MOTOR_ID=0x56`；只接受模式 0 STOP 或 5 MIT。
2. 五个浮点参数均需通过数值校验。STOP 同样经过这一步，因此自写上位机应使用全零参数 STOP，不能以非法参数尝试停机。
3. STOP 接受任意序号，记录接受时间及序号并请求停止。
4. MIT 需通过双键锁存、序号、校准、故障和编码器状态检查。
5. 从非 MIT 进入时要求 `|q_ref-q|≤0.05 rad`、`dq_ref=0`、`Iq_ff=0`；MIT 运行中接收新命令时要求误差不超过 0.10 rad。
6. 调用 `foc_set_mit_command()`，临界区内复查就绪状态、写入五参数并进入 MIT，成功后刷新时间和序号。

新 MIT 序号要求 `(uint8_t)(next-previous)` 落在 1～127，允许 255→0，不允许重复或倒退。100 ms 超时时请求 STOP 并清除序号窗口，之后可重新建立命令序列。拒绝一条新命令不会立即清掉旧 MIT 参数，板端继续原指令直到合法 STOP、其他停机条件或命令超时；本项目上位机在发现拒绝反馈后会主动发送 STOP。

UART 的 0.10 rad 限制只在接受命令时判断，ISR 中没有持续检查该误差。板端没有收到新命令时，不能把这项门槛描述为持续运行的位置限位。

`foc_uart_control_send_status()` 返回最近接受的序号、当前模式、结果码、故障位图、累计角、机械速度和 Iq。结果码表示最近的通信处理结果，不证明最新序号已经被外环执行；状态也不包含 `Iq_ref`、母线电压、温度或校准进度。

| result | 含义 | 常见来源 |
| ---: | --- | --- |
| 0 | 接受 | STOP 或 MIT 成功 |
| 1 | 坏帧 | CRC、长度、版本、类型或 RX 错误 |
| 2 | ID 错误 | 目标不是 0x56 |
| 3 | 参数错误 | 非有限、越界或进入位置误差过大 |
| 4 | 未就绪 | 未校准、故障或编码器标志 |
| 5 | 序号无效 | MIT 重复、倒退或跨越窗口 |
| 6 | 超时 | MIT 无有效命令达到 100 ms |
| 7 | 模式不支持 | 请求当前 UART 未开放的模式 |
| 8 | 双键锁存 | 急停锁存优先体现在反馈中 |

故障位 0～6 在头文件中分别定义为过流、过压、欠压、编码器丢失、通信超时、过温和校准失败。但 `protect_check()` 并未完整实现所有已定义故障；尤其不能把位定义当作温度检测链已经存在。

## Windows 上位机流程

`Program.cs` 遇到 `--self-test` 运行离线自测，否则创建 `MainForm`。界面将参数和按钮交给 `MotorLink`，串口读写由单独后台线程执行；反馈经 `BeginInvoke()` 返回 UI 线程。

```text
Connect：打开串口 → 复位状态 → 持续发送 STOP
Arm：要求 60 ms 内有无故障且 result=0 的 STOP 反馈
     → 以反馈位置作为 qTarget，零速度、零前馈进入 MIT
Work：约每 10 ms 发送当前 STOP/MIT，接收状态帧
Apply：要求已收到 MIT 确认
       → qTarget = 最新反馈位置 + 输入位置增量
Stop：清除 armed，尽快发送 STOP
Disconnect/异常退出：尽力发送 3 帧 STOP，随后关闭串口
```

输入增量限制 ±0.05 rad；“应用”会形成新的绝对 `qTarget`，后台发送时保持该目标，不会每 10 ms 重复累加位移。`dq_ref` 是阻尼项中的目标速度，不会自动积分为运动轨迹。

运行中，反馈超过 80 ms 未更新、首次 MIT 超过 70 ms 未确认、位置误差超过 0.09 rad、板端拒绝命令或报告故障，都会使上位机转为 STOP。Windows 线程调度和串口写入并不保证严格实时；退出发送 STOP 是尽力操作，断线后依靠板端检查。`SelfTest.cs` 只验证协议编码解析，未模拟这套线程、超时和真实串口行为。

## 当前参数与历史模块

| 参数 | 当前生效值或行为 | 源码位置 |
| --- | --- | --- |
| 板卡选择 | `LQ_CYT2FOC_V3` | `allheader.h` |
| 电机 ID | `RIGHT_WALK_MOTOR=0x56` | `foc_can.h`，UART 复用该宏 |
| K1 / K2 | P0.0 / P0.1，低电平按下 | `allheader.h`、`lq_led_key.h` |
| 电机端编码器 | SCB3；P13.0 MISO、P13.1 MOSI、P13.2 CLK、P13.3 SS | `Driver/lq_as5047p.c` |
| 电流 ADC / 母线 ADC | CH5 / CH6 / CH10，对应板级定义 P6.5 / P6.6 / P7.2 | `foc_pwm_adc.c`、`Driver/lq_adc.h` |
| PWM 引脚 | A P14.0/1；B P18.4/5；C P18.6/7 | `foc_pwm_adc.h` |
| 电机极对数 / 减速比 | 7 / 1 | `foc_control.c:foc_init()` |
| Iq 请求硬限幅 | ±1 A | `foc_mit_math.c` |
| 相电流故障门槛 | 大于 3 A，使用滤波后的三相最大绝对值 | `foc_control.h`、`protect_check()` |
| 电压故障门槛 | 大于 20 V 或小于 7.5 V；有效电压判断为大于 0.1 V | 同上 |
| 温度门槛 | 赋值 85 ℃，但当前保护函数没有温度判断 | `foc_init()`、`protect_check()` |
| PWM 参数截断 | ±0.8 | `foc_pwm_adc.h:limitduty` |

存在另一组 `FOC_UNDER_VOLTAGE_TH=8`、`FOC_OVER_VOLTAGE_TH=28` 等宏，当前 `foc_init()` 使用的是不带 `FOC_` 前缀的阈值，不能混用。

`speed_loop()` 作为旧路径保留；UART 不能进入速度模式。`torque_loop()` 及力矩常数接口保留在 `foc_transform.c`，当前更新函数不调用它。`foc_homing.c` 的初始化有调用，启动和周期任务没有接入；其中 `s_motor` 是单电机状态，不是当前同时控制六电机。CAN 初始化、发送状态和看门狗没有被当前主循环调用，不能据留存代码认定 CAN 已启用。

## 数据样例与独立复核

### 来自现有测试的协议与电流样例

`tests/foc_uart_host_test.c` 使用的合成命令为：ID 0x56、模式 5、序号 254、`q_ref=0.04 rad`、`dq_ref=0`、`Kp=4 A/rad`、`Kd=0.2 A·s/rad`、`Iq_ff=0`。C 测试验证编码和解析往返；C# 自测额外检查以下固定帧：

```text
A5 5A 01 01 FE 16 56 05 0A D7 23 3D 00 00 00 00
00 00 80 40 CD CC 4C 3E 00 00 00 00 C0 04
```

帧头序号为 FE，载荷长度为 0x16=22，总长 30；CRC 为 0x04C0，小端发送 `C0 04`。若为该请求另外构造 `q=0`、`dq=0`，公式得到 `Iq_ref=4*0.04=0.16 A`；这是教学计算，不是电流跟踪实测。

C 数学测试中的另一组输入为 `q_ref=0.1`、`Kp=10`、`Kd=1`、目标速度和前馈为 0：`q=0,dq=0` 得到 +1 A，`q=0.2,dq=0` 得到 −1 A；`q=NaN` 时返回 0。它们验证纯函数，不经过 UART 的校准和位置门槛。

### 构造 ADC 和坐标变换算例

假设 U 路原始计数 2172、零偏 2048，则 `iu_raw=(2172-2048)*0.00806=0.99944 A`。若两级滤波历史均为 0，首次调用得到 `stage1=0.099944 A`、`stage2=0.00799552 A`。因此不能把刚收到的原始采样换算值当作这一拍送入 Park 的电流。

单独构造滤波后 `ia=1 A, ib=-0.5 A, ic=-0.5 A`，则 `i_alpha=1 A, i_beta=0`。当 `theta_e=π/2` 时，理想三角函数给出 `id=0, iq=-1 A`；实际查表和浮点运算会产生微小数值误差。这个例子可用于复核 Park 正负号，但本次未对目标端变换函数做运行测试。

### 构造电流 PI 单步算例

在 `Iq_ref=1 A`、测量 `Iq=0.5 A`、积分初值 0、`Ts=50 µs` 下，误差 0.5 A 不落入死区：

```text
integral_new = 7 * 0.5 * 0.00005 = 0.000175 V
uq = 0.22 * 0.5 + 0.000175 = 0.110175 V
```

这仍是 PID 电压输出，后续低速调制缩放、母线归一化及 PWM 截断都会影响实际输出。

### 边界判断样例

| 情况 | 实际逻辑 |
| --- | --- |
| 上一序号 255，下一序号 0 | 差值为 1，作为新 MIT 序号接受 |
| 上一序号 0，下一序号 0 | 重复 MIT，返回结果 5 |
| 上次接受时刻 1000 ms，当前 1099 / 1100 ms | 分别未超时 / 超时；要求主循环执行检查 |
| 从 STOP 请求 MIT，位置误差 0.08 rad | 首帧门槛为 0.05，拒绝；运行中同样误差可通过 0.10 门槛 |
| CRC 错误，但仍有旧 MIT 参数 | 不刷新接受时间；板端不因此立即 STOP，上位机收到错误反馈后主动 STOP |
| STOP 帧带 NaN 参数 | 参数校验先于 STOP 分支，拒绝该帧 |
| 双键锁存后收到有效 STOP | 可以接受 STOP，但反馈仍显示锁存结果 8；不能再进入 MIT |

## 实现问题与适用边界

以下问题来自当前源码和公式推导，尚未通过本次实机试验确认外部表现。本次只补文档，未修改这些控制或驱动行为。

### SPI 时钟参数存在确定的计算错误

`Driver/lq_as5047p.h` 定义 `SOURCE_CLOCK_FRQ=80 MHz`、`SCB_SPI_BAUDRATE=8 MHz`、`SCB_SPI_OVERSAMPLING=40`，因此 `SCB_SPI_CLOCK_FREQ=320 MHz`。

`SetPeripheFracDiv24_5(320000000, 80000000, 1)` 计算：

```text
divSetting = (80000000 << 5) / 320000000 = 8
dividerIntValue = ((8 >> 5) & 0xFFF) - 1 = 0xFFFFFFFF
dividerFracValue = 8
```

`src/drivers/sysclk/cy_sysclk.h:Cy_SysClk_PeriphSetFracDivider()` 对该 24 位整数参数返回 `CY_SYSCLK_BAD_PARAM`，不会按请求更新分频值；调用者忽略返回值。实际 SPI 因而依赖原有分频状态，不能认定实现了 8 MHz 通信。这是继续上机前应优先处理的配置问题，不应只修改说明文字。

### STOP 反馈和速度历史存在缺口

`foc_update()` 在 STOP 分支提前返回，保留角度读取和 ADC 原始采样，但跳过 `current_sample()`、`speed_update()`、Park 和保护检查。因此 UART 位置仍可更新，速度、Iq 和母线电压可能保留之前的值；新状态帧的到达时间不能证明这些测量量已经刷新。

`speed_update()` 的 `last_cum_angle` 初值为 0，STOP 时也不持续同步。假设第一次运行前累计角为 1 rad，首次外环会产生约 `1*1000=1000 rad/s` 原始差分，按 0.3 滤波后为约 300 rad/s，而不是真实启动速度。以 `Kd=0.05`、速度目标 0 计算，阻尼项就会给出 −15 A 并被限到 −1 A。该例为静态构造，说明首次进入及 STOP 后重新进入 MIT 需要同步速度估计历史。

### STOP 没有实现门极关闭

STOP 调用的是 `foc_duty_set(0,0,0)`，而不是 `foc_pwm_disable()` 或硬件门极使能控制。当前常量给出：

```text
PWM_TIMER_PERIOD = 4000
PWM_TIMER_PERIOD_HALF = 4000/2 - 95 = 1905
duty=0 → CC0=1905，CC1=2095
```

比较值并非消除全部开关动作，定时器也继续运行；按 CC0 置位、CC1 清零的配置，两个比较点相隔 190 count。实际门极极性、死区和零线电压状态需用硬件验证。将 STOP 描述成软件停止请求是准确的，宣称它已关闭逆变器或实现物理断电则没有依据。初始化阶段的 PWM 启动和标定期间的行为也需单独检查。

### 软件保护不等于快速硬件保护

相电流先经过两级滤波，再每约 10 ms 调用 `protect_check()` 判断大于 3 A；这不是逐 PWM 周期的原始电流跳闸，更不是经验证的硬件过流切断。STOP 时该函数不执行。

过温阈值与故障位存在，但当前路径没有温度采集和过温分支。可见编码器读取只取低 14 位，未校验返回帧的状态位和奇偶校验，也没有可见代码根据通信失败设置 `encoder_lose_flag`。因此“已有编码器丢失判断分支”不代表“编码器故障检测链已完整实现”。

电压有两组阈值宏、旧文本故障打印与位定义也有不一致；分析状态时应以当前赋值和位定义为准。UART 没有开放故障清除命令，`foc_clear_fault()` 的存在不等于上位机能调用它。

### 命令超时依赖控制程序继续运行

100 ms 超时在 `foc_uart_control_poll()` 执行，时间来源又是 PWM ISR。ADC 和 SPI 读取含无超时轮询；若 ISR 卡住，主循环和毫秒计数都可能停止，无法保证通信失联后仍能按 100 ms 停机。当前系统配置还定义了关闭 WDT 的宏。普通断线且程序正常调度，与程序卡死，应分开验证。

`foc_sys_tick_update()` 进入时关闭中断、退出时直接打开，没有保存原始 PRIMASK；UART 的 NVIC 优先级未在该驱动中显式设置。不能仅凭 PWM 优先级为 1 就断言它始终拥有最高实时优先级。中断嵌套、ADC/SPI 等待和执行时间需要目标端测量。

### PWM 接口与采样时序需要目标端核对

SVPWM 输出时间比例，底层接受带符号且独立限幅的参数，并使用带 95 count 偏置的比较值。实际电压比例与标准占空定义是否一致，尚需结合驱动桥极性和波形核对。

`foc_pwm_init()` 中尝试清计数的表达式为 `(MOTOR_A_TCPWM_TIMER + 0x08)` 等。该宏是寄存器结构体指针，C 指针加法按结构体大小前进，不是增加 8 字节。后面的 `foc_pwm_start()` 又通过 `unCOUNTER` 正确清零，但不能消除前面表达式可能访问错误地址的问题；应独立核对 SDK 结构和目标行为。

源码中的时钟常量和系统配置也需要统一核对。在实际中断周期未测定前，50 µs、1 ms 和 100 ms 都不能写成实测时序指标。电机极对数、编码器方向、电角度偏移、采样电阻、相序、供电电流与 Iq 的关系同样没有在本次得到硬件确认。

## 验证记录

本次为 2026 年 11 月 24 日的文档整理与离线基线检查，没有修改固件、上位机或测试源码。目录不是 Git 仓库，无法通过 Git 区分历史作者与已有未提交变更；已核对下表 8 份关键源码的前后 SHA256，全部一致。

| 检查 | 工具与实际结果 | 能证明的范围 |
| --- | --- | --- |
| C 协议与 MIT 数学 | MinGW GCC 13.2.0；C11、`-Wall -Wextra -Werror -pedantic`；编译及执行退出 0 | CRC 标准向量、命令往返、坏帧恢复、长度错误、序号回绕、超时边界、参数和电流限幅、状态编码 |
| C UART 控制模块 | 同一 GCC，定义 `FOC_UART_CONTROL_HOST_TEST`；编译及执行退出 0 | 用桩接口验证接受 MIT、误差拒绝、重复序号、超时、坏帧不续期、超时后的首次进入约束和急停锁存 |
| C# 上位机协议自测 | Windows .NET Framework C# 编译器，`Run.ps1 -Test`；输出 `UART host protocol self-test: PASS` | 黄金帧、CRC、状态字段、坏帧和非有限值拒绝、分包与重同步 |
| IAR 工具位置检查 | 查到 Embedded Workbench 9.2 下的 `IarBuild.exe`，文件版本 9.2.2.0 | 仅证明文件存在，不证明目标编译或许可证有效 |
| IAR 目标编译 | 本次未执行；本次修改仅涉及说明文件和文档归属 | 不产生“固件编译通过”的结论 |
| 烧录与实机 | 本次未执行 | 无电流、角度精度、控制性能、时序或保护效果实测结论 |

UART 控制测试替换了中断原语、UART 驱动、`foc_set_run_mode()` 和 `foc_set_mit_command()`；它未运行完整 `foc_control.c`，因此不覆盖真实临界区、速度估计启动行为、电流环或 PWM。测试通过与前文发现配置问题并不矛盾，它们覆盖的层次不同。

主机测试复现命令见 [README.md](README.md#离线复现)。产物写入系统临时目录，本次没有运行任何清理脚本。`一键删除工程下的临时文件.bat` 含递归删除工程输出和设置的命令，不应作为阅读或验证步骤直接执行。

后续目标构建只能在参考目录之外、已经建立的独立工程中执行。下面是命令模板，`YOUR_DEVELOPMENT_PROJECT` 需要替换为该独立工程路径；本次未创建工程副本，也未执行模板：

```powershell
$iarBuild = 'C:\Program Files\IAR Systems\Embedded Workbench 9.2\common\bin\IarBuild.exe'
$workingProject = 'D:\桌面\无刷电机学习\YOUR_DEVELOPMENT_PROJECT'
if (-not (Test-Path -LiteralPath $workingProject -PathType Container)) {
    throw 'Prepare an independent development project outside the reference directory first'
}
$cm0Project = Join-Path $workingProject 'cm0plus_cm4\lqcyt2bl3cm0p.ewp'
$cm4Project = Join-Path $workingProject 'cm4_mc\lqcyt2bl3cm4.ewp'
& $iarBuild $cm0Project -build debug -log all
if ($LASTEXITCODE -ne 0) { throw 'CM0+ IAR build failed' }
& $iarBuild $cm4Project -build debug -log all
if ($LASTEXITCODE -ne 0) { throw 'CM4 IAR build failed' }
```

构建会更新独立工程配置的 `debug` 输出，不能把路径指向只读参考目录。若失败，应保留真实错误，不修改工程或链接文件绕过检查，也不要用现存 hex/out 冒充本次产物。

### 说明对应的关键源码摘要

以下为本次阅读的参考文件 SHA256；从外层工作区复核时，需要在表中路径前加 `LQCYT2FOCspeed521/`。摘要用于识别说明对应版本，不能替代完整实验和构建记录。参考目录保持不变；后续独立工程的变更和实验应使用新路径、新摘要与新记录，不覆盖这里的参考版本对应关系。

| 文件 | SHA256 |
| --- | --- |
| `src/main_cm4.c` | `7E7F95F49ACCDD4B876519F988340F22324FF411A235ED558EFA275500BA81C4` |
| `LQ_Foc/Foc/foc_control.c` | `A8395940A16864A7EF9227A97DFD943FE21CD5C3D5290BF7EBF429060BF0694F` |
| `LQ_Foc/Foc/foc_transform.c` | `658DE760D8A8E25228C121EC81CF70AE90301F4A81674B98A233DC3233B0D3CE` |
| `LQ_Foc/Foc/foc_pwm_adc.c` | `1DE9A603A3726B858C15CF82AD7DA206E289826D6A593AD469756A9D1A612AA3` |
| `LQ_Foc/Foc/foc_uart_control.c` | `E592DDE87E2ED1DBEF941CB72302C20AFBFEA30D5BDE8976E827510E9677F588` |
| `LQ_Foc/Foc/foc_uart_protocol.c` | `37C7723A9673B2F1E7B5267FA8D620C88F7C821CD39BBF3108CC6AB31213606E` |
| `LQ_Foc/Foc/foc_mit_math.c` | `BFC93C6F89A97CB824B95940B71F658101BBD429313D033F08DF32E89337A221` |
| `LQ_Foc/Driver/lq_as5047p.h` | `34E18A13C21F092193692DD5ED2F30EEBBABD46FB88D92588B574B4E9AEC9D26` |

## 阅读顺序与学习验收

先读 `main_cm4.c:main()` 和 `foc_control.c:foc_update()`，在纸上区分主循环与 ISR。再读 `foc_uart_control.c:accept_command()`、`foc_set_mit_command()` 和 `mit_loop()`，追踪一帧命令怎样影响 `Iq_ref`。最后读 `current_sample()`、Clarke/Park、`current_loop()`、`svpwm_calc()` 与 `foc_duty_set()`，完成反馈到寄存器的闭环。

使用现有结果进行自检：

1. 在黄金命令帧中标出序号、长度、`q_ref`、`Kp` 和 CRC；解释 CRC 为什么不包含 A5 5A。
2. 不运行代码，独立算出示例 0.16 A 和两个滤波阶段的值，指出它们分别是什么信号。
3. 解释为什么 `Kp` 的单位是 A/rad，以及为什么 1 A 目标不能写成 1 Nm 输出。
4. 给定 `ia=1, ib=ic=-0.5, theta_e=π/2`，复核 `iq` 符号；指出编码器方向错误的影响。
5. 描述从 STOP 进入 MIT、坏帧、序号重复、100 ms 无有效命令和双键锁存的不同路径。
6. 沿源码解释 STOP 下为什么位置可变而速度和 Iq 可能不变，以及重新进入时速度差分为何会跳变。
7. 用 80 MHz、8 MHz 和过采样 40 复核 SPI 分频错误；指出 SDK 返回值在哪里被忽略。
8. 独立算出零命令对应 CC0=1905、CC1=2095，并说明为什么不能由此宣称桥臂断电。
9. 说明三组离线测试各覆盖哪层，以及其中哪些真实驱动和控制函数没有执行。

### 学习者独立复述记录

此处留给学习者自行填写，Codex 不代填验收结论：

- 复述日期与所对应的源码摘要：待填写。
- 不看导读说明的一条完整调用链：待填写。
- 自己复核的数据、计算过程和与脚本结果的对照：待填写。
- 能指出的模型或实现假设及至少一个失败工况：待填写。
- 尚未理解的函数、信号或硬件行为：待填写。

完成代码阅读、文档生成或离线测试，不自动构成上述学习验收通过。
