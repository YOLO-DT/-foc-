# Windows UART 电机调试上位机

直接双击同目录的 `UartMotorHost.exe` 启动，无需打开 PowerShell。该单文件程序使用 Windows 的 .NET Framework 运行库；目标电脑需有 .NET Framework 4.x。源码仍可从项目根目录运行：

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\uart_motor_host\Run.ps1
```

本机使用 Windows 自带的 .NET Framework C# 编译器构建。普通脚本运行的程序生成于 `%TEMP%\LQ_UART_MotorHost`，临时目录可清理。更新单文件发布版时运行 `Run.ps1 -Package`，会覆盖同目录的 `UartMotorHost.exe`；发布版不会自动删除。离线协议自测：

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\uart_motor_host\Run.ps1 -Test
```

操作顺序：连接 USB-UART（板端 SCB5 P7.0 RX、P7.1 TX、共地；交叉接线）→ 选择 COM 口并连接 → 等待有效 STOP 反馈 → 单击“进入 MIT”，程序以实测位置、零速度和零前馈启动 → MIT 被板端确认后，设置五参数并单击“应用”。位置输入是相对单击“应用”时实测位置的增量，限制 ±0.05 rad。板端要求任意时刻目标位置与实测位置差不超过 0.10 rad，程序在 0.09 rad 时主动 STOP。

界面始终以 10 ms 周期发送 STOP 或 MIT；连接默认 STOP。连续 80 ms 没有有效反馈、板端拒绝命令或报告故障时，程序转 STOP。关闭和断开时尝试连续发送三帧 STOP；如果线缆已断开，板端自身 100 ms 命令看门狗负责停机。急停按钮是软件 STOP，物理断电和机械安全措施由现场配置承担。不会自动重新进入 MIT。

这是**电流域 MIT 形式**控制：`Kp` 单位 A/rad，`Kd` 单位 A·s/rad，`Iq_ff` 单位 A，不是 Nm 力矩。板端硬限幅 `Iq_ref` 为 ±1 A；软件没有把电机数据表中的 12 A 堵转电流用作持续运行电流。第一次通电测试前按 `UART_PROTOCOL.md` 完成独立校准和硬件核对，先断开功率输出验证通信，再用 12 V 可调限流电源短时空载测试。
