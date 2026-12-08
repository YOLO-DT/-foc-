/*******************************************************************************
 * @file                LQ_encoder.h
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


#ifndef _LQ_ENCODER_H_
#define _LQ_ENCODER_H_

#include "LQ_counter.h"
#include "tcpwm/cy_tcpwm_quaddec.h"

typedef enum
{
    QAB_Encoder_0 = 0,
    QAB_Encoder_1,
    QAB_Encoder_2,
    QAB_Encoder_3,
}QAB_ENC_Prt_t;



void LQ_Dir_Encoder_Init(GPIO_TCP_t pinA, GPIO_Name_t dir);     // 方向编码器初始化
void LQ_Qab_Encoder_Init(GPIO_TCP_t pinA, GPIO_TCP_t pinB);     // 正交编码器初始化

int32_t Read_Encoder_SDZ(GPIO_TCP_t pinA, GPIO_Name_t dir);     // 方向编码器读取
int32_t Read_Encoder_QAB(GPIO_TCP_t pinA);                      // 方向编码器读取


void Test_Dir_Encoder(void);
void Test_AB_encoder(void);

#endif





