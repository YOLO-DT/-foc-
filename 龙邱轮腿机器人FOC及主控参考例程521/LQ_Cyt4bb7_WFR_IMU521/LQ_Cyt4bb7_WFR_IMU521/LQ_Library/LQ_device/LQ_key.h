/*******************************************************************************
 * @file                LQ_key.h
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

#ifndef _LQ_KEY_H_
#define _LQ_KEY_H_
#include "Config.h"

#include "LQ_GPIO.h"
#include "LQ_LED.h"

//定义模块号
typedef enum
{
    KEY0 = 0,    //母板按键0
    KEY1,
    KEY2,
    KEY3,
    DSW0,    //母板拨码开关0
    DSW1,
} KEYn_e;

typedef enum
{
    kLOW  = 0,    //按下
    kHIGH = 1,    //松开
    kFAIL = 0xff, //错误
} KEYs_e;

typedef enum //
{
    NOKEYDOWN  = 0,
    KEY0DOWN   = 0x01,
    KEY1DOWN   = 0x02,
    KEY2DOWN   = 0x04,
    KEY01DOWN  = 0x03,
    KEY02DOWN  = 0x05,
    KEY12DOWN  = 0x06,
    KEY012DOWN = 0x07,
    KEYError   = 0xFF,
} KEYdown_e;

//定义的管脚对应实际按键
#ifdef BOARD_MINI_MBV2 /* 默认cyt4bb7mini母版 */
#define KEY0p      P11_0  //母板上按键0
#define KEY1p      P11_1  //母板上按键1
#define KEY2p      P11_2  //母板上按键2
#define KEY3p      P11_2  //母板上按键2

#define DSW0p      P13_6  //母板上拨码开关0
#define DSW1p      P13_5  //母板上拨码开关1
#define REEDp      P21_5  //干簧管
#else     /* 默认cyt4bb7通用母版 */
#define KEY0p      P11_2  //母板上按键0
#define KEY1p      P02_0  //母板上按键1
#define KEY2p      P11_0  //母板上按键2
#define KEY3p      P11_1  //母板上按键3

#define DSW0p      P10_3  //母板上拨码开关1
#define DSW1p      P10_2  //母板上拨码开关2
#define REEDp      P21_5  //干簧管
#endif

void GPIO_KEY_Init (void);
unsigned char KEY_Read (KEYn_e KEYno);
unsigned char KEY_Read_All (void);
void Test_GPIO_KEY (void);
void Test_ComKEY_Tft (void);
void Test_GPIO_ExINT(void);


#endif // _LQ_KEY_H_

