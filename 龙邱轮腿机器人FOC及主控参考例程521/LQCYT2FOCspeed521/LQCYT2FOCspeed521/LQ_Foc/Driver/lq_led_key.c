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
*****************************************************************************/
#include "allheader.h"

/**
 * @brief  LED1引脚配置参数（用户指示灯1）
 * @note   配置为推挽输出模式，初始电平低（灭），禁用输入功能
 */
cy_stc_gpio_pin_config_t user_led1_port_pin_cfg =
{
    .outVal    = 0ul,                      // 初始输出电平：0（低电平，LED灭）
    .driveMode = CY_GPIO_DM_STRONG_IN_OFF, // 驱动模式：强推挽输出+输入禁用（//输出口）
    .hsiom     = LED1_PIN_MUX,             // 引脚复用配置：LED1对应的复用功能（如GPIO模式）
    .intEdge   = 0ul,                      // 中断触发沿：禁用（输出引脚无需中断）
    .intMask   = 0ul,                      // 中断掩码：禁用（输出引脚无需中断）
    .vtrip     = 0ul,                      // 电压阈值：默认值（输出引脚无效）
    .slewRate  = 0ul,                      // 压摆率：默认值（普通输出无需调速）
    .driveSel  = 0ul,                      // 驱动能力选择：默认（0=2mA，满足LED驱动）
};

/**
 * @brief  LED2引脚配置参数（用户指示灯2）
 * @note   配置与LED1完全一致，仅引脚复用参数不同
 */
cy_stc_gpio_pin_config_t user_led2_port_pin_cfg =
{
    .outVal    = 0ul,                      // 初始输出电平：0（低电平，LED灭）
    .driveMode = CY_GPIO_DM_STRONG_IN_OFF, // 驱动模式：强推挽输出+输入禁用（//输出口）
    .hsiom     = LED2_PIN_MUX,             // 引脚复用配置：LED2对应的复用功能
    .intEdge   = 0ul,                      // 中断触发沿：禁用
    .intMask   = 0ul,                      // 中断掩码：禁用
    .vtrip     = 0ul,                      // 电压阈值：默认值
    .slewRate  = 0ul,                      // 压摆率：默认值
    .driveSel  = 0ul,                      // 驱动能力选择：默认
};

/**
 * @brief  KEY1引脚配置参数（用户按键1）
 * @note   配置为高阻输入模式，禁用中断，仅用于电平检测
 */
cy_stc_gpio_pin_config_t user_key1_port_pin_cfg =
{
    .outVal    = 0ul,                      // 初始输出电平：无效（输入引脚忽略）
    .driveMode = CY_GPIO_DM_HIGHZ,         // 驱动模式：高阻输入（//输入口）
    .hsiom     = KEY1_PIN_MUX,             // 引脚复用配置：KEY1对应的复用功能（GPIO模式）
    .intEdge   = 0ul,                      // 中断触发沿：禁用（轮询方式检测按键）
    .intMask   = 0ul,                      // 中断掩码：禁用
    .vtrip     = 0ul,                      // 电压阈值：默认值（数字输入）
    .slewRate  = 0ul,                      // 压摆率：无效（输入引脚）
    .driveSel  = 0ul,                      // 驱动能力：无效（输入引脚）
};

/**
 * @brief  KEY2引脚配置参数（用户按键2）
 * @note   配置与KEY1完全一致，仅引脚复用参数不同
 */
cy_stc_gpio_pin_config_t user_key2_port_pin_cfg =
{
    .outVal    = 0ul,                      // 初始输出电平：无效（输入引脚忽略）
    .driveMode = CY_GPIO_DM_HIGHZ,         // 驱动模式：高阻输入（//输入口）
    .hsiom     = KEY2_PIN_MUX,             // 引脚复用配置：KEY2对应的复用功能
    .intEdge   = 0ul,                      // 中断触发沿：禁用
    .intMask   = 0ul,                      // 中断掩码：禁用
    .vtrip     = 0ul,                      // 电压阈值：默认值
    .slewRate  = 0ul,                      // 压摆率：无效
    .driveSel  = 0ul,                      // 驱动能力：无效
};

/**
 * @brief  LED和按键引脚初始化函数
 * @param  无
 * @retval 无
 * @note   1. 初始化顺序：LED1 → LED2 → KEY1 → KEY2
 *         2. 核心API：Cy_GPIO_Pin_Init（PDL库标准GPIO初始化函数）
 *         3. 配置生效：调用后引脚立即进入配置的工作模式（LED灭、按键高阻输入）
 *         4. 适用场景：工程初始化阶段（main函数开头）调用，仅需初始化一次
 */
void led_key_init(void)
{  
    // 重新确认LED1的复用配置（防止宏定义变更导致配置失效）
    user_led1_port_pin_cfg.hsiom = LED1_PIN_MUX;
    // 初始化LED1引脚：指定端口、引脚号、配置参数（//LED口初始化）
    Cy_GPIO_Pin_Init(LED1_PORT, LED1_PIN, &user_led1_port_pin_cfg); 
    
    // 重新确认LED2的复用配置
    user_led2_port_pin_cfg.hsiom = LED2_PIN_MUX;
    // 初始化LED2引脚（//LED口初始化）
    Cy_GPIO_Pin_Init(LED2_PORT, LED2_PIN, &user_led2_port_pin_cfg); 
    
    // 初始化KEY1引脚：高阻输入模式（//KEY1）
    Cy_GPIO_Pin_Init( KEY1_PORT, KEY1_PIN, &user_key1_port_pin_cfg);
    
    // 初始化KEY2引脚：高阻输入模式（//KEY2）
    Cy_GPIO_Pin_Init(KEY2_PORT, KEY2_PIN, &user_key2_port_pin_cfg); 
}



/* [] END OF FILE */
