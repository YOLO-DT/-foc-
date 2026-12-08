/*******************************************************************************
 * @file                LQ_GPIO.h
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

#ifndef _LQ_GPIO_H_
#define _LQ_GPIO_H_

#include <stddef.h>
#include <stdint.h>
#include "syslib/cy_syslib.h"
#include "cy_device_headers.h"
#include "gpio/cy_gpio.h"
#include "sysint/cy_sysint.h"

#ifndef  HIGH
#define  HIGH         (true)
#endif
#ifndef  LOW
#define  LOW          (false)
#endif
#ifndef  RESET
#define  RESET        (0)
#endif
#ifndef  SET
#define  SET          (1)
#endif
/*
类型修饰  en_hsiom_sel_t  可在 gpio_cyt4bb_144_teqfp.h 文件中找到 不同外设对应的具体定义
HSIOM =  0  对应的功能是 GPIO controls 'out'
HSIOM =  1  对应的功能是 GPIO controls 'out', DSI controls output enable
HSIOM =  2  对应的功能是 DSI controls 'out' and output enable
HSIOM =  3  对应的功能是 DSI controls 'out', GPIO controls output enable
HSIOM =  4  对应的功能是 Analog mux bus A
HSIOM =  5  对应的功能是 Analog mux bus B
HSIOM =  6  对应的功能是 Analog mux bus A, DSI control
HSIOM =  7  对应的功能是 Analog mux bus B, DSI control
HSIOM =  8  对应的功能是 Digital Active - tcpwm[0].line[20]:0
HSIOM =  9  对应的功能是 Digital Active - tcpwm[0].line_compl[19]:0
HSIOM = 10  对应的功能是 Digital Active - tcpwm[0].tr_one_cnt_in[60]:0
HSIOM = 11  对应的功能是 Digital Active - tcpwm[0].tr_one_cnt_in[58]:0
HSIOM = 12  对应的功能是 Deep sleep function 0
HSIOM = 13  对应的功能是 Deep sleep function 1
HSIOM = 14  对应的功能是 Deep sleep function 2
HSIOM = 15  对应的功能是 Deep sleep function 3
HSIOM = 16  对应的功能是 Active function 4
HSIOM = 17  对应的功能是 Active function 5
HSIOM = 18  对应的功能是 Active function 6
HSIOM = 19  对应的功能是 Active function 7
HSIOM = 20  对应的功能是 Digital Active - lin[0].lin_tx[2]:1
HSIOM = 21  对应的功能是 Digital Active - canfd[0].ttcan_rx[0]:1
HSIOM = 22  对应的功能是 Active function 10
HSIOM = 23  对应的功能是 Digital Active - smif[0].spihb_data6:0
HSIOM = 24  对应的功能是 Active function 12
HSIOM = 25  对应的功能是 Digital Active - sdhc[0].card_dat_7to4[2]:0
HSIOM = 26  对应的功能是 Digital Active - peri.tr_io_input[14]:0
HSIOM = 27  对应的功能是 Active function 15
HSIOM = 28  对应的功能是 Deep sleep function 4
HSIOM = 29  对应的功能是 Deep sleep function 5
HSIOM = 30  对应的功能是 Deep sleep function 6
HSIOM = 31  对应的功能是 Deep sleep function 7
*/

/* 获取GPIO对应 MODULE 宏定义L */
#define PIN_GetModule(GPIO_NAME) ((GPIO_NAME >>4)& 0xFF)

/* 获取GPIO对应 管脚序列号 宏定义Q */
#define PIN_GetIndex(GPIO_NAME)   (GPIO_NAME & 0x00F)

typedef enum		// 枚举引脚模式
{
  GPIO_ANALOG,          //模拟输入
  GPIO_OUT_PP_UP,       //上拉推挽输出
  GPIO_OUT_PP_DOWN,     //下拉推挽输出
  GPIO_OUT_OD_LOW,      //下拉开漏输出
  GPIO_OUT_OD_HIGH,     //上拉开漏输出
  GPIO_OUT_STRONG,      //强输出模式（LED、蜂鸣器等输出用此模式）
  GPIO_OUT_UP_DOWN,     //电阻上下拉（）
  GPIO_IN_HIGHZ,        //高阻态输入
  GPIO_IN_UP,           //上拉输入
  GPIO_IN_DOWN,         //下拉输入
  GPIO_IN_OD_LOW,
  GPIO_IN_OD_HIGH,
  GPIO_IN_STRONG,       //强力输入？
  GPIO_IN_UP_DOWN,

}GPIO_MODE_t;

/* CYT4BB7-P144枚举引脚名称 */
typedef enum
{
    P00_0 = 0x000,  P00_1 = 0x001,  P00_2 = 0x002,  P00_3 = 0x003,
    P01_0 = 0x010,  P01_1 = 0x011,
    P02_0 = 0x020,  P02_1 = 0x021,  P02_2 = 0x022,  P02_3 = 0x023,  P02_4 = 0x024,
    P03_0 = 0x030,  P03_1 = 0x031,  P03_2 = 0x032,  P03_3 = 0x033,  P03_4 = 0x034,
    P04_0 = 0x040,  P04_1 = 0x041,
    P05_0 = 0x050,  P05_1 = 0x051,  P05_2 = 0x052,  P05_3 = 0x053,  P05_4 = 0x054,
    P06_0 = 0x060,  P06_1 = 0x061,  P06_2 = 0x062,  P06_3 = 0x063,  P06_4 = 0x064,  P06_5 = 0x065,  P06_6 = 0x066,  P06_7 = 0x067,
    P07_0 = 0x070,  P07_1 = 0x071,  P07_2 = 0x072,  P07_3 = 0x073,  P07_4 = 0x074,  P07_5 = 0x075,  P07_6 = 0x076,  P07_7 = 0x077,
    P08_0 = 0x080,  P08_1 = 0x081,  P08_2 = 0x082,  P08_3 = 0x083,
    P09_0 = 0x090,  P09_1 = 0x091,
    P10_0 = 0x0A0,  P10_1 = 0x0A1,  P10_2 = 0x0A2,  P10_3 = 0x0A3,  P10_4 = 0x0A4,
    P11_0 = 0x0B0,  P11_1 = 0x0B1,  P11_2 = 0x0B2,
    P12_0 = 0x0C0,  P12_1 = 0x0C1,  P12_2 = 0x0C2,  P12_3 = 0x0C3,  P12_4 = 0x0C4,  P12_5 = 0x0C5,
    P13_0 = 0x0D0,  P13_1 = 0x0D1,  P13_2 = 0x0D2,  P13_3 = 0x0D3,  P13_4 = 0x0D4,  P13_5 = 0x0D5,  P13_6 = 0x0D6,  P13_7 = 0x0D7,
    P14_0 = 0x0E0,  P14_1 = 0x0E1,                                  P14_4 = 0x0E4,  P14_5 = 0x0E5,
    P15_0 = 0x0F0,  P15_1 = 0x0F1,  P15_2 = 0x0F2,  P15_3 = 0x0F3,

    P17_0 = 0x110,  P17_1 = 0x111,  P17_2 = 0x112,  P17_3 = 0x113,  P17_4 = 0x114,
    P18_0 = 0x120,  P18_1 = 0x121,  P18_2 = 0x122,  P18_3 = 0x123,  P18_4 = 0x124,  P18_5 = 0x125,  P18_6 = 0x126,  P18_7 = 0x127,
    P19_0 = 0x130,  P19_1 = 0x131,  P19_2 = 0x132,  P19_3 = 0x133,  P19_4 = 0x134,
    P20_0 = 0x140,  P20_1 = 0x141,  P20_2 = 0x142,  P20_3 = 0x143,
    P21_0 = 0x150,  P21_1 = 0x151,  P21_2 = 0x152,  P21_3 = 0x153,                  P21_5 = 0x155,  P21_6 = 0x156,
                    P22_1 = 0x161,  P22_2 = 0x162,  P22_3 = 0x163,  P22_4 = 0x164,  P22_5 = 0x165,  P22_6 = 0x166,
    P23_0 = 0x170,  P23_1 = 0x171,  P23_2 = 0x172,  P23_3 = 0x173,  P23_4 = 0x174,  P23_5 = 0x175,  P23_6 = 0x176,  P23_7 = 0x177,
    PIN_NULL = 0x1FF //无效引脚
}GPIO_Name_t;


/* 中断模式枚举 */
typedef enum
{
  LQ_GPIO_INTR_DISABLE  = 0x00,         //0x00ul禁止中断0x00ul
  LQ_GPIO_INTR_RISING   = 0x01,         //上升沿触发
  LQ_GPIO_INTR_FALLING  = 0x02,         //下降沿触发
  LQ_GPIO_INTR_BOTH     = 0x03          //跳边沿触发

}GPIO_ExitMode_t;

void LQ_GPIO_Init_Config(GPIO_Name_t pin, GPIO_MODE_t dir);
void LQ_Pin_Write(GPIO_Name_t pin, uint8_t dir);
void LQ_Pin_Inv(GPIO_Name_t pin);
uint32_t LQ_Pin_Read_Out(GPIO_Name_t pin);
uint32_t LQ_Pin_Read_In(GPIO_Name_t pin);

void LQ_GPIO_Exit_InitConfig(GPIO_Name_t pin, GPIO_ExitMode_t mode);
void LQ_GPIO_ClearInterrupt(GPIO_Name_t pin);
uint32_t LQ_GPIO_GetInterruptStatusMasked(GPIO_Name_t pin);


/*******************************************************************************
 *                     GPIO中断回调功能 (V2.0新增)
 * 功能说明: 以端口为单位注册回调，回调中传入端口号和中断引脚掩码，
 *           用户在回调中自行查询哪个引脚触发
 ******************************************************************************/

/* 端口级回调函数类型定义
 * 参数 port:       触发中断的端口号
 * 参数 pinIntrMask: 触发中断的引脚掩码, bit0~bit7 对应 pin0~pin7
 * 使用示例:
 *   void MyPortCallback(uint8_t port, uint32_t pinIntrMask)
 *   {
 *       if (pinIntrMask & (1 << 0)) { /!* pin0 触发 *!/ }
 *       if (pinIntrMask & (1 << 1)) { /!* pin1 触发 *!/ }
 *   }
 */
typedef void (*GPIO_PortCallbackFunc_t)(uint32_t pinIntrMask);

/* 端口枚举 - 对应GPIO端口编号 */
typedef enum {
    GPIO_PORT_0  = 0,   GPIO_PORT_1  = 1,   GPIO_PORT_2  = 2,   GPIO_PORT_3  = 3,
    GPIO_PORT_4  = 4,   GPIO_PORT_5  = 5,   GPIO_PORT_6  = 6,   GPIO_PORT_7  = 7,
    GPIO_PORT_8  = 8,   GPIO_PORT_9  = 9,   GPIO_PORT_10 = 10,  GPIO_PORT_11 = 11,
    GPIO_PORT_12 = 12,  GPIO_PORT_13 = 13,  GPIO_PORT_14 = 14,  GPIO_PORT_15 = 15,
    GPIO_PORT_17 = 17,  GPIO_PORT_18 = 18,  GPIO_PORT_19 = 19,  GPIO_PORT_20 = 20,
    GPIO_PORT_21 = 21,  GPIO_PORT_22 = 22,  GPIO_PORT_23 = 23,
} GPIO_Port_t;

/* GPIO中断默认CPU中断索引配置 */
#define LQ_GPIO_DEFAULT_CPU_INT_IDX    CPUIntIdx3_IRQn

/* 端口回调管理结构体 */
typedef struct {
    GPIO_PortCallbackFunc_t callback;   /* 端口级回调函数 */
    uint8_t                 portInitialized; /* 端口中断是否已初始化标志 */
    IRQn_Type               cpuIntIdx;  /* 该端口使用的CPU中断索引 */
} GPIO_PortCallback_t;

/*******************************************************************************
 *  函数名称：LQ_GPIO_Exit_Init
 *  功能说明：初始化GPIO外部中断(支持端口级回调和优先级设置)
 *  参数说明：pin      - GPIO引脚枚举量
 *            mode     - 中断触发模式(上升沿/下降沿/双边沿)
 *            callback - 端口回调函数指针(回调参数: 端口号, 引脚中断掩码)
 *            priority - 中断优先级(0最高, 7最低, 建议0-3)
 *  函数返回：无
 *  备    注：同一端口多次调用只初始化一次端口中断,回调以端口为单位
 *  使用示例：
 *    void MyCallback(uint8_t port, uint32_t pinMask) {
 *        if (pinMask & 1<<0) { /!* pin0触发 *!/ }
 *    }
 *    LQ_GPIO_Exit_Init(P21_5, LQ_GPIO_INTR_FALLING, MyCallback, 2);
 ******************************************************************************/
void LQ_GPIO_Exit_Init(GPIO_Name_t pin, GPIO_ExitMode_t mode, GPIO_PortCallbackFunc_t callback, uint8_t priority);

/*******************************************************************************
 *  函数名称：LQ_GPIO_Exit_SetCallback
 *  功能说明：设置/更新端口的中断回调函数
 *  参数说明：port    - GPIO端口号
 *            callback - 回调函数指针(传NULL则禁用该端口回调)
 *  函数返回：无
 *  备    注：可在初始化后动态更换回调函数
 ******************************************************************************/
void LQ_GPIO_Exit_SetCallback(GPIO_Port_t port, GPIO_PortCallbackFunc_t callback);

/*******************************************************************************
 *  函数名称：LQ_GPIO_Exit_GetCallback
 *  功能说明：获取端口当前注册的回调函数
 *  参数说明：port - GPIO端口号
 *  函数返回：回调函数指针
 ******************************************************************************/
GPIO_PortCallbackFunc_t LQ_GPIO_Exit_GetCallback(GPIO_Port_t port);

/*******************************************************************************
 *  函数名称：LQ_GPIO_Exit_SetPriority
 *  功能说明：设置GPIO端口的中断优先级
 *  参数说明：port     - GPIO端口号
 *            priority - 中断优先级(0最高, 7最低)
 *  函数返回：无
 ******************************************************************************/
void LQ_GPIO_Exit_SetPriority(GPIO_Port_t port, uint8_t priority);

/*******************************************************************************
 *  函数名称：LQ_GPIO_Exit_Enable
 *  功能说明：使能GPIO引脚中断
 *  参数说明：pin - GPIO引脚枚举量
 *  函数返回：无
 ******************************************************************************/
void LQ_GPIO_Exit_Enable(GPIO_Name_t pin);

/*******************************************************************************
 *  函数名称：LQ_GPIO_Exit_Disable
 *  功能说明：禁用GPIO引脚中断
 *  参数说明：pin - GPIO引脚枚举量
 *  函数返回：无
 ******************************************************************************/
void LQ_GPIO_Exit_Disable(GPIO_Name_t pin);

/*******************************************************************************
 *  函数名称：LQ_GPIO_GetPortIRQn
 *  功能说明：获取GPIO端口对应的中断号
 *  参数说明：port - GPIO端口号
 *  函数返回：系统中断号
 ******************************************************************************/
uint16_t LQ_GPIO_GetPortIRQn(GPIO_Port_t port);

/*******************************************************************************
 *                     GPIO中断回调API测试函数
 ******************************************************************************/

/*******************************************************************************
 *  函数名称：Test_GPIO_Exit_Callback
 *  功能说明：GPIO中断回调功能完整测试入口
 *  参数说明：无
 *  函数返回：无
 *  备    注：测试所有新增API，包括初始化、回调注册、优先级设置、使能/禁用
 ******************************************************************************/
void Test_GPIO_Exit_Callback(void);

#endif

