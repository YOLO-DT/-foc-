/******************************************************************************
* @file    gpio_led_key.h
* @brief   FOC控制 - GPIO LED/按键驱动头文件
* @author  chiusir
* @note    1. 适配新引脚配置结构体，统一管理GPIO端口/引脚/配置参数
*          2. 新增位置环PID结构体，支持位置/速度/停止/校准模式切换
*          3. 优化超低速锁定逻辑，按键操作防误触发
*          4. 移除foc_update中冗余打印，所有状态输出集中到foc_print_status
* @version 3.1
* @date    2026.03.21
******************************************************************************/
#ifndef _LQ_LED_KEY_H_
#define _LQ_LED_KEY_H_


#include "allheader.h"


/* ============================ 引脚宏定义 ============================ */
// LED1引脚配置（状态指示：运行模式）
#define LED1_PORT                    GPIO_PRT18
#define LED1_PIN                     1
#define LED1_PIN_MUX                 P18_1_GPIO

// LED2引脚配置（状态指示：故障/校准）
#define LED2_PORT                    GPIO_PRT18
#define LED2_PIN                     3
#define LED2_PIN_MUX                 P18_3_GPIO

/* ============================ 按键状态宏定义 ============================ */
#define KEY_PRESSED                  0   // 按键按下（低电平）
#define KEY_RELEASED                 1   // 按键释放（高电平）

/* ============================ 按键调节参数宏定义 ============================ */
// 需提前定义的全局/宏变量（放在函数外）
#define KEY_SPEED_STEP               2       // 速度调节步长（RPM）
#define KEY_SPEED_LIMIT              100     // 速度调节上限（RPM）
#define KEY_POS_STEP                 6       // 位置调节步长（编码器值）
#define KEY_POS_LIMIT                100     // 位置调节上限（编码器值）

/* ============================ 引脚配置结构体 ============================ */
/**
 * @brief 端口配置结构体（统一管理GPIO引脚参数）
 * @note  封装端口寄存器、引脚号、PDL标准配置结构体，便于批量初始化/管理
 */
typedef struct
{
    volatile stc_GPIO_PRT_t* portReg;  // GPIO端口寄存器指针（如GPIO_PRT0）
    uint8_t pinNum;                    // 引脚编号（0~15，端口内唯一）
    cy_stc_gpio_pin_config_t cfg;      // PDL库标准GPIO引脚配置结构体
} stc_pin_config;

/* ============================ 函数声明 ============================ */
/**
 * @brief LED/按键引脚初始化函数
 * @param  无
 * @retval 无
 * @note   初始化所有LED/按键引脚为配置的默认状态，仅需调用一次
 */
void led_key_init(void);

/* ============================ 快捷操作宏（示例） ============================ */
// LED状态快捷操作
#define LED1_TOGGLE()    Cy_GPIO_Inv(LED1_PORT, LED1_PIN)  // LED1状态反转
#define LED1_ON()        Cy_GPIO_Clr(LED1_PORT, LED1_PIN)  // LED1点亮（低电平有效）
#define LED1_OFF()       Cy_GPIO_Set(LED1_PORT, LED1_PIN)  // LED1熄灭（高电平有效）
#define LED2_TOGGLE()    Cy_GPIO_Inv(LED2_PORT, LED2_PIN)  // LED2状态反转
#define LED2_ON()        Cy_GPIO_Clr(LED2_PORT, LED2_PIN)  // LED2点亮
#define LED2_OFF()       Cy_GPIO_Set(LED2_PORT, LED2_PIN)  // LED2熄灭

// 按键状态快捷读取
#define KEY1_READ()      Cy_GPIO_Read(KEY1_PORT, KEY1_PIN)  // 读取KEY1电平
#define KEY2_READ()      Cy_GPIO_Read(KEY2_PORT, KEY2_PIN)  // 读取KEY2电平
#define KEY1_IS_PRESSED() (KEY1_READ() == KEY_PRESSED)      // KEY1是否按下
#define KEY2_IS_PRESSED() (KEY2_READ() == KEY_PRESSED)      // KEY2是否按下

#endif /* _LQ_LED_KEY_H_ */