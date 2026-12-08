# CYT2BL3 UART MIT-form control, version 1

SCB5 uses P7.0 RX, P7.1 TX, common ground, 460800 baud, 8N1. This is a binary UART interface. Text logs and echo are disabled. The board accepts only motor ID `0x56`. The host sends a command every 10 ms; the board sends status every 20 ms. All multibyte fields are little endian. Floats are IEEE-754 binary32.

Frame: `A5 5A | version:u8=1 | type:u8 | seq:u8 | length:u8 | payload[length] | crc16:u16`. CRC16-CCITT-FALSE uses polynomial `0x1021`, initial value `0xFFFF`, no reflection or final XOR, over `version` through the final payload byte. The test vector `123456789` gives `0x29B1`.

| Type | Payload | Total bytes |
| --- | --- | ---: |
| Command `0x01` | `motor_id:u8, mode:u8, q_ref:f32, dq_ref:f32, kp:f32, kd:f32, iq_ff:f32` | 30 |
| Status `0x81` | `motor_id:u8, mode:u8, result:u8, fault_code:u64, q:f32, dq:f32, iq:f32` | 31 |

The frame header `seq` is echoed in status as the most recently accepted command sequence. MIT commands must advance by 1–127 modulo 256; duplicate or older MIT commands are rejected. STOP accepts any sequence. Accepted STOP/MIT commands refresh the 100 ms timeout. Invalid frames or commands do not. After a MIT timeout, the board enters STOP and clears the sequence window so a restarted host can reconnect.

Modes: `0` STOP, `5` MIT form. `q_ref` and `q` are motor radians, `dq_ref` and `dq` are motor rad/s, `kp` is A/rad, `kd` is A·s/rad, and `iq_ff` and `iq` are amperes. `iq_ref = clamp(kp*(q_ref-q) + kd*(dq_ref-dq) + iq_ff, -1 A, +1 A)` is computed at 1 kHz. There is no calibrated torque command or torque estimate in this interface.

Accepted MIT bounds: `0 <= kp <= 10`, `0 <= kd <= 1`, `|dq_ref| <= 5 rad/s`, `|iq_ff| <= 1 A`, `|q_ref-q| <= 0.10 rad`; all floats must be finite. The first MIT command after STOP requires `|q_ref-q| <= 0.05 rad`, `dq_ref=0` and `iq_ff=0`. A fault, encoder loss, unverified calibration or latched button stop rejects MIT. STOP remains available.

Status `result`: `0` accepted, `1` malformed frame, `2` wrong motor ID, `3` invalid value, `4` not ready, `5` duplicate/old sequence, `6` command timeout, `7` unsupported mode, `8` button stop latched. `fault_code` is the existing firmware fault bitfield.

## Bench startup

The ZH3620-1 sheet says 14 magnetic poles, interpreted here as 7 pole pairs; verify against the actual motor and encoder direction. The stored calibration record has no motor or pole-pair identity, so this firmware does not reuse it to enable MIT. Hold both buttons during power-on to explicitly request calibration, then release them. Calibration is required again after each power cycle. Pressing both buttons after release latches STOP until reboot. The calibration routine is supplied only as a prebuilt object; it may move the motor and may write its existing calibration storage. Verify its actual current and motion on a clear bench.

For the first motion test, use a 12 V adjustable supply initially limited to 2 A, an unloaded motor, the firmware's +/-1 A q-axis target limit, and its 3 A phase-current fault threshold. DC supply current is not the q-axis current; if the supply trips during calibration, stop and inspect the setup before changing any limit. Begin with a valid STOP frame, then a MIT frame targeting the measured current position with `dq_ref=0`, `iq_ff=0`, and low gains. Send small position changes while checking status, bus current, temperature and direction. Do not treat the motor's 12 A stall current as a continuous rating.

Host-only check from the repository root:

```powershell
$out = Join-Path $env:TEMP 'foc_uart_host_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -pedantic -I LQ_Foc/Foc tests/foc_uart_host_test.c LQ_Foc/Foc/foc_uart_protocol.c LQ_Foc/Foc/foc_mit_math.c -lm -o $out
& $out
$out = Join-Path $env:TEMP 'foc_uart_control_host_test.exe'
gcc -std=c11 -Wall -Wextra -Werror -pedantic -DFOC_UART_CONTROL_HOST_TEST -I LQ_Foc/Foc -I tests tests/foc_uart_control_host_test.c LQ_Foc/Foc/foc_uart_control.c LQ_Foc/Foc/foc_uart_protocol.c LQ_Foc/Foc/foc_mit_math.c -lm -o $out
& $out
```
