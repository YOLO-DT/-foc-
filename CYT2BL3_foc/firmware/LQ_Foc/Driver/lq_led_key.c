/******************************************************************************
* @file    gpio_led_key.h
* @brief   FOC控制 - GPIO LED/按键驱动头文件
* @author  chiusir
* @note    1. 本文件包含LED、按键等GPIO初始化配置
*          2. 按键用于PID调试、模式切换、速度/位置/停止/校准/手动控制
*          3. 按键消抖与状态机处理
*          4. 在foc_update中调用按键扫描，foc_print_status
* @version 3.1
* @date    2026.03.21
*****************************************************************************/
#include "allheader.h"

/**
 * @brief  LED1引脚配置结构体，对应LED1引脚
 * @note   用于初始化LED1为强驱动输出，默认输出低电平熄灭LED
 */
cy_stc_gpio_pin_config_t user_led1_port_pin_cfg =
{
    .outVal    = 0ul,                      // 初始输出电平为0，默认LED熄灭
    .driveMode = CY_GPIO_DM_STRONG_IN_OFF, // 强驱动输出模式，推挽输出//用于驱动LED
    .hsiom     = LED1_PIN_MUX,             // 选择LED1引脚复用功能为GPIO输出
    .intEdge   = 0ul,                      // 不使用中断边沿触发
    .intMask   = 0ul,                      // 不使用中断屏蔽
    .vtrip     = 0ul,                      // 输入阈值电压不使用
    .slewRate  = 0ul,                      // 压摆率不使用
    .driveSel  = 0ul,                      // 驱动能力选择0=2mA，适合LED
};

/**
 * @brief  LED2引脚配置结构体，对应LED2引脚
 * @note   与LED1类似，用于初始化LED2为强驱动输出
 */
cy_stc_gpio_pin_config_t user_led2_port_pin_cfg =
{
    .outVal    = 0ul,                      // 初始输出电平为0，默认LED熄灭
    .driveMode = CY_GPIO_DM_STRONG_IN_OFF, // 强驱动输出模式，推挽输出//用于驱动LED
    .hsiom     = LED2_PIN_MUX,             // 选择LED2引脚复用功能为GPIO输出
    .intEdge   = 0ul,                      // 不使用中断边沿触发
    .intMask   = 0ul,                      // 不使用中断屏蔽
    .vtrip     = 0ul,                      // 输入阈值电压不使用
    .slewRate  = 0ul,                      // 压摆率不使用
    .driveSel  = 0ul,                      // 驱动能力选择
};

/**
 * @brief  KEY1引脚配置结构体，对应按键1引脚
 * @note   用于初始化KEY1为高阻输入，用于按键检测
 */
cy_stc_gpio_pin_config_t user_key1_port_pin_cfg =
{
    .outVal    = 0ul,                      // 初始输出电平不使用，按键为输入
    .driveMode = CY_GPIO_DM_HIGHZ,         // 高阻输入模式，用于按键检测//按键输入
    .hsiom     = KEY1_PIN_MUX,             // 选择KEY1引脚复用功能为GPIO输入
    .intEdge   = 0ul,                      // 不使用中断边沿触发，采用轮询扫描
    .intMask   = 0ul,                      // 不使用中断屏蔽
    .vtrip     = 0ul,                      // 输入阈值电压不使用
    .slewRate  = 0ul,                      // 压摆率不使用
    .driveSel  = 0ul,                      // 驱动能力选择不使用
};

/**
 * @brief  KEY2引脚配置结构体，对应按键2引脚
 * @note   与KEY1类似，用于初始化KEY2为高阻输入
 */
cy_stc_gpio_pin_config_t user_key2_port_pin_cfg =
{
    .outVal    = 0ul,                      // 初始输出电平不使用，按键为输入
    .driveMode = CY_GPIO_DM_HIGHZ,         // 高阻输入模式，用于按键检测//按键输入
    .hsiom     = KEY2_PIN_MUX,             // 选择KEY2引脚复用功能为GPIO输入
    .intEdge   = 0ul,                      // 不使用中断边沿触发
    .intMask   = 0ul,                      // 不使用中断屏蔽
    .vtrip     = 0ul,                      // 输入阈值电压不使用
    .slewRate  = 0ul,                      // 压摆率不使用
    .driveSel  = 0ul,                      // 驱动能力选择不使用
};

/**
 * @brief  LED和按键GPIO初始化
 * @param  无
 * @retval 无
 * @note   1. 初始化LED1、LED2、KEY1、KEY2
 *         2. 使用Cy_GPIO_Pin_Init和PDL配置GPIO
 *         3. 注意LED为强驱动输出，按键为高阻输入
 *         4. 在main中调用一次即可
 */
void led_key_init(void)
{  
    // 配置LED1引脚复用功能
    user_led1_port_pin_cfg.hsiom = LED1_PIN_MUX;
    // 初始化LED1引脚，设置为输出//LED默认熄灭
    Cy_GPIO_Pin_Init(LED1_PORT, LED1_PIN, &user_led1_port_pin_cfg); 
    
    // 配置LED2引脚复用功能
    user_led2_port_pin_cfg.hsiom = LED2_PIN_MUX;
    // 初始化LED2引脚，设置为输出//LED默认熄灭
    Cy_GPIO_Pin_Init(LED2_PORT, LED2_PIN, &user_led2_port_pin_cfg); 
    
    // 初始化KEY1引脚，设置为输入//KEY1按键
    Cy_GPIO_Pin_Init( KEY1_PORT, KEY1_PIN, &user_key1_port_pin_cfg);
    
    // 初始化KEY2引脚，设置为输入//KEY2按键
    Cy_GPIO_Pin_Init(KEY2_PORT, KEY2_PIN, &user_key2_port_pin_cfg); 
}



/* [] END OF FILE */