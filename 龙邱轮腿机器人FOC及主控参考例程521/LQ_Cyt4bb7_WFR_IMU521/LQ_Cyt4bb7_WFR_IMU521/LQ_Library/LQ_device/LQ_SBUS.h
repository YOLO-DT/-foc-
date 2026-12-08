/*******************************************************************************
 * @file                LQ_SBUS.h
 * @brief               本文件是LQ_CYT4BB7_Library 软件开源库文件的一部分
 * @copyright           版权所有 (C) 2025-2026 北京龙邱科技有限公司
 * @website             http://www.lqist.cn
 * @taobao              http://longqiu.taobao.com
 *
 * @description         龙邱科技 CYT4BB7核心板驱动库声明
 *
 * 开发环境配置:
 *   - 使用环境 : IAR Systems 9.40.1
 *   - 目标芯片 : CYT4BB7 (Dual Core M7, cFlash:4MB wFlash:256KB RAM:758KB 144Pins)
 *   - 外置晶振 : 16.000MHz
 *   - 系统PLL  : 100MHz + 250MHz + 250MHz
 *
 * 本文件遵循GPL-3.0开源协议发布，旨在为CYT4BB7芯片嵌入式系统设计提供快速上手开发基于CYT4BB7的应用程序的参考实现
 * 商业用途（包括单位使用）需提前联系作者获得授权
 *
 * GPL-3.0 许可证声明摘要:
 * 1. 允许自由使用、修改、分发本软件
 * 2. 分发修改后的版本时，必须以相同许可证发布
 * 3. 必须保留原始版权声明和许可证信息
 * 4. 不提供任何担保，使用风险自负
 * 5. 完整协议文本请参见项目根目录 LICENSE 文件
 *
 * @author              chiusir
 * @email               chiusir@163.com
 * @version             V2.0.0
 * @update              2026年3月24日
 *******************************************************************************/


#ifndef _LQ_SBUS_H_
#define _LQ_SBUS_H_

#include "LQ_TFT18.h"
#include "LQ_LED.h"
#include "LQ_UART.h"

#define sbus_buf_len    (26)      // 定义sbus接收字节数，标准25字节
#define SBUS_RX         (UART8)   // SBUS使用得uartx,初始化要一样

extern uint16_t R_H ; // 右手左右
extern uint16_t R_V ; // 右手上下
extern uint16_t L_V ; // 左手上下
extern uint16_t L_H ; // 左手左右
extern uint16_t SWA ; // A开关
extern uint16_t SWB ; // B开关
extern uint16_t SWC ; // C开关
extern uint16_t SWD ; // D开关
extern uint16_t SWE ; // E开关
extern uint16_t VRF ; // F开关
extern uint16_t VRG ; // G开关
extern uint16_t SWH ; // H开关

extern uint16_t VrA ;    // 左旋钮
extern uint16_t VrB ;    // 右旋钮
extern uint16_t VrC ;    // 左旋钮-后
extern uint16_t VrD ;    // 右旋钮-后
extern uint16_t CH_Flg ; // 信号中断标志位


extern uint8_t sbus_buf[sbus_buf_len]; // SBUS 数据帧
extern uint8_t sbus_Rx_fini_flag;

void update_sbus(void);
void Test_sbus(void);

#endif







