/*******************************************************************************
 * @file                LQ_LED.h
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

#ifndef _LQ_LED_H_
#define _LQ_LED_H_

#include "LQ_GPIO.h"


//定义模块号
typedef enum
{
    LED0=0,  //核心板LED0         DG灯
    LED1=1,  //核心板LED1         DB灯
    LED2=2,  //核心板LED2         DR灯
    LEDALL=4
} LEDn_e;

#define LEDG        LED0
#define LEDB        LED1
#define LEDR        LED2

typedef enum
{
    ON=0,  //开
    OFF=1, //关
    RVS=2, //闪烁
}LEDs_e;

//定义的管脚要对应实际按键
#define LED0p      P05_4   //核心板LED0         DG灯
#define LED1p      P08_3   //核心板LED1         DB灯
#define LED2p      P19_4   //核心板LED2         DR灯
#define buzzer     P13_6   //蜂鸣器

#define Buzzer_Init()   LQ_GPIO_Init_Config(buzzer, GPIO_OUT_STRONG)
#define Buzzer_ON       LQ_Pin_Write(buzzer, 1)
#define Buzzer_OFF      LQ_Pin_Write(buzzer, 0)

void GPIO_LED_Init(void);
void LED_Ctrl(LEDn_e LEDno, LEDs_e sta);
void Test_LED(void);
void Test_buzzer(void);


#endif

