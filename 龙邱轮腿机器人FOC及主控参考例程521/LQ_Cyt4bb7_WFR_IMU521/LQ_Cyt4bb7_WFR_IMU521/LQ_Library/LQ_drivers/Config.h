/*******************************************************************************
 * @file                Config.h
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
 *   - 内存分配 ：CM0+ (512K Flash + 128K RAM)，CM7_0 (2M Flash + 384K RAM)，CM7_1 (1.6M Flash + 256K RAM)
 *                Flash (Main)	4 MB (4160 KB)	实际物理空间通常为 4MB (0x00000000 - 0x003FFFFF)。
 *                SRAM	768 KB	物理地址范围通常为 0x28000000 起始。
 *                Work Flash	128 KB	用于模拟 EEPROM (Em_EEPROM)。
 *                SFlash	16 KB	用于存储配置、密钥等。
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

#ifndef __CONFIG_H_
#define __CONFIG_H_

/* __CONFIG_H_ */
#include "include.h"
// #include "stdint.h"
// #include "cy_scb_common.h"
// #include "cyt4bb7cee.h"
// #include "cyip_scb_v2.h"

/* ==================== 关于母板选择，主要区分按键和拨码开关IO,双路驱动 ===================*/
//#define  BOARD_MINI_MBV2    //MINI母板，按键0/1/2分别对应P11_0/P11_1/P11_2；拨码开关0/1分别对应P13_5/P13_6
//GENERAL通用母板，按键0/1/2/4分别对应P11_0/P11_1/P11_2；拨码开关0/1分别对应

/* ===========================  printf 用哪个串口输出选择宏定义 ===========================*/
#define Debug_Printf       (UART7)           //  核心板下载调试串口，自定义
#define Debug_UART_RX      (UART7_RX_P23_0)
#define Debug_UART_TX      (UART7_TX_P23_1)
#define Debug_UART_rate    (115200ul)

/* =================  屏幕型号选择，6选1，使用哪款屏幕则取消哪款屏幕的注释  ================*/
//#define TFT180       // 龙邱TFT只能用软件SPI，屏幕接口与母版硬件SPI不对应
//#define TFT200

//#define OLED096
//#define IPS114
//#define IPS130
//#define IPS154
#define IPS200

/* ===========================  一般用户无需关心以下内容  ================================= */
/**
 * @file    linker_directives.icf  by LongQiu
 * @brief   Linker Configuration for CYT4BB7 (Traveo II)
 * 
 *          MEMORY LAYOUT (Silicon Mode):
 *          - Flash Total: 4160 KB
 *            * CM0+ : 0x10000000, 512 KB
 *            * CM7_0: 0x10080000, 2048 KB
 *            * CM7_1: 0x10280000, 1600 KB
 *          - SRAM Total: 768 KB
 *            * CM0+ : 0x28000000, 128 KB
 *            * CM7_0: 0x28020000, 384 KB
 *            * CM7_1: 0x28100000, 256 KB
 * 
 *          STACK/HEAP SETTINGS:
 *          - CM0+  : Heap=2KB, Stack=4KB
 *          - CM7   : Heap=4KB, Stack=8KB
 *          - Note: Stack sizes are aligned to 8-byte boundary for ECC compatibility.
 * 
 *          TCM:
 *          - CM7 ITCM/DTCM: 16 KB each (aligned to ECC width)
 * 
 * @note    This configuration supports both _LINK_flash_ and _LINK_sram_ modes.
 */

/* ========= CYT tcpwm模块、SCB模块的部分公共声明或宏定义，用户一般无需关心！！！ ==========*/
/*
 * TCPWM模块时钟分频器资源分配
 * 为了避免不同模块间的时钟配置冲突，为各功能分配独立的分频器编号
   外设高速时钟使能，选择合适的分频器编号，避免冲突
     ===========================================================
     | Name     | Description                                  |
     |----------|----------------------------------------------|
     | CLK_HF0  | CPUSS (Memories, CLK_SLOW, Peripherals)      |
     | CLK_HF1  | CPUSS (Cortex-M7 CPU 0, 1)                   |
     | CLK_HF2  | CAN FD, LIN, TCPWM, SCB, SAR                 |
     | CLK_HF3  | Event Generator                              |
     | CLK_HF4  | Ethernet Internal Clock                      |
     | CLK_HF5  | Audio Subsystem (I2S), Ethernet TSU          |
     | CLK_HF6  | SDHC Interface, SMIF                         |
     ===========================================================
    CLK_HFx下的每个通道可以绑定一个分频器，每个分频器的编号范围为0~15
    CY_SYSCLK_DIV_8_BIT    = 0u 有 16 个分频器号可用, 每个通道可绑定一个
    CY_SYSCLK_DIV_16_BIT   = 1u 有 17 个分频器号可用
    CY_SYSCLK_DIV_24_5_BIT = 3u 有 16 个分频器号可用

！！！如果选择了相同的分频器，分频器编号不能相同，否则会冲突，后初始化覆盖前初始化的！！！

 */


/* TCPWM分频器类型定义 */
#define TCPWM_DIVIDER_TYPE           (CY_SYSCLK_DIV_16_BIT)    // 使用16位分频器

/* ADC分频器类型定义 */
#define ADC_DIVIDER_TYPE             (CY_SYSCLK_DIV_16_BIT)    // 使用16位分频器

/* SCB分频器类型定义 */
#define SCB_DIVIDER_TYPE             (CY_SYSCLK_DIV_24_5_BIT)  // 使用24.5位分频器

/* CAN分频器类型定义 */
#define CAN_DIVIDER_TYPE             (CY_SYSCLK_DIV_8_BIT)     // 使用8位分频器

/* 分频器编号枚举 */
typedef enum
{
  DIV_8_BIT_0  = 0u,
  DIV_8_BIT_1  ,
  DIV_8_BIT_2  ,
  DIV_8_BIT_3  ,
  DIV_8_BIT_4  ,
  DIV_8_BIT_5  ,
  DIV_8_BIT_6  ,
  DIV_8_BIT_7  ,
  DIV_8_BIT_8  ,
  DIV_8_BIT_9  ,
  DIV_8_BIT_10 ,
  DIV_8_BIT_11 ,
  DIV_8_BIT_12 ,
  DIV_8_BIT_13 ,
  DIV_8_BIT_14 ,
  DIV_8_BIT_15
}cy_clk_div8_t;

typedef enum
{
  DIV_16_BIT_0  = 0u,
  DIV_16_BIT_1  ,
  DIV_16_BIT_2  ,
  DIV_16_BIT_3  ,
  DIV_16_BIT_4  ,
  DIV_16_BIT_5  ,
  DIV_16_BIT_6  ,
  DIV_16_BIT_7  ,
  DIV_16_BIT_8  ,
  DIV_16_BIT_9  ,
  DIV_16_BIT_10 ,
  DIV_16_BIT_11 ,
  DIV_16_BIT_12 ,
  DIV_16_BIT_13 ,
  DIV_16_BIT_14 ,
  DIV_16_BIT_15 ,
  DIV_16_BIT_16
}cy_clk_div16_t;

typedef enum
{
  DIV_24_5_BIT_0  = 0u,
  DIV_24_5_BIT_1  ,
  DIV_24_5_BIT_2  ,
  DIV_24_5_BIT_3  ,
  DIV_24_5_BIT_4  ,
  DIV_24_5_BIT_5  ,
  DIV_24_5_BIT_6  ,
  DIV_24_5_BIT_7  ,
  DIV_24_5_BIT_8  ,
  DIV_24_5_BIT_9  ,
  DIV_24_5_BIT_10 ,
  DIV_24_5_BIT_11 ,
  DIV_24_5_BIT_12 ,
  DIV_24_5_BIT_13 ,
  DIV_24_5_BIT_14 ,
  DIV_24_5_BIT_15
}cy_clk_div24_5_t;

/* TCPWM外设的时钟源或分频器编号定义（16位分频器）（80MHz时钟 PERI时钟源） */
#define TCPWM_DIVIDER_PWM_NUM          (DIV_16_BIT_0)   // PWM    模块使用分频器0
#define TCPWM_DIVIDER_TIMER_NUM        (DIV_16_BIT_1)   // Timer  模块使用分频器1
#define TCPWM_DIVIDER_COUNTER_NUM      (DIV_16_BIT_2)   // Counter模块使用分频器2

/* ADC外设的时钟源或分频器编号定义（16位分频器）（80MHz时钟 PERI时钟源） */
#define ADC_CLKDIV_NUM                 (DIV_16_BIT_3)   // ADC    模块使用分频器3

/* TCPWM时钟分频值定, 用于TIMER/COUNTER/PWMD等 */
#define TCPWM_DIVIDER_PWM_VALUE        (0u)   // PWM    @PERI_FREQ: 80MHz / (0+1) = 80MHz
#define TCPWM_DIVIDER_TIMER_VALUE      (79u)  // Timer  @PERI_FREQ: 80MHz / (79+1)= 1MHz (1us分辨率)
#define TCPWM_DIVIDER_COUNTER_VALUE    (7u)   // Counter@PERI_FREQ: 80MHz / (7+1) = 10MHz

/* CAN外设的时钟源或分频器编号定义（8位分频器）（80MHz时钟 PERI时钟源） */
#define CAN_CLKDIV_NUM                 (DIV_8_BIT_0)   // CAN 模块使用分频器

/* SCB外设的时钟源,由于SCB被UART/SPI/I2C独占一个模块，因此11个通道不会重复，使用SCB号作为分频器号 */
extern  uint8_t SCBx_Clk[11] ;

/* SCB时钟分频器对应编号 */
extern  volatile stc_SCB_t *SCB_x[11];

/* cy系统核心初始化 */
void Sys_core_init(void);
int16_t limit_int16(int16_t value, int16_t min, int16_t max);
int32_t limit_int32(int32_t value, int32_t min, int32_t max);
#endif /* __CONFIG_H_ */
