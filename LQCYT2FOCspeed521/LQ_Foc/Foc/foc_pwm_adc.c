/*
*******************************************************************************
* @file      foc_pwm_adc.c
* @brief      FOC控制   FOC PWM中点触发ADC驱动
* @author   chiusir@vip.163.com
* @copyright  版权所有 (C) 2025-2026 北京龙邱科技有限公司
* @website    http://www.lqist.cn
* @taobao     http://longqiu.taobao.com
*
* @description 龙邱科技 CYT2BL3轮腿FOC
*
* 开发环境配置:
*   - 使用环境 : IAR Systems 9.40.1
*   - 目标芯片 : CYT2BL3
*   - 外置晶振 : 16.000MHz
*   - 系统PLL  : 160MHz 
*
* @version 5.0 (简化测试版) - 使用统一CAN驱动
* @date    2026.05.21
*******************************************************************************
*/

/*============================================================================
【重要说明：】调试必须用学生电源，或者有过流保护的电源，以防参数不佳烧坏电机或者驱动板，
后期可以通过占空比限幅进行输出控制（位于foc_pwm_adc.h中，limitduty默认是0.8<80%>）
或者限制电流大小，实现精确控制。
============================================================================*/
/*============================================================================
# 北京龙邱智能科技有限公司——轮腿内部测试工程说明
本工程基于 **T2G_Sample_Driver_Library_8.5.0** 基础库文件开发，
完成轮腿机构相关驱动与控制功能实现，硬件及功能配置如下：
驱动板型号：LQ-CYT2FOC-V3/V6
## 一、主控单片机
- 型号：CYT2BL3
- 时钟：16MHz 无源晶振
- cm0主频：160MHz;
- cm4主频：160MHz
- 外设总线时钟：80MHz

## 二、电机参数
- 结构：12槽14极
- 极对数：P=7
- 减速比：i=1:7

## 三、PWM 配置
- 模式：中心对齐
- 频率：20kHz
- 引脚分配：           驱动板：
- A相：P14.0 / P14.1-->A：蓝色线
- B相：P18.4 / P18.5-->B：黑色线
- C相：P18.6 / P18.7-->C：红色线线
- 控制方式：上下桥独立驱动，带死区保护

## 四、电流采样
- 采样相：U相-P6.5、W相-P6.6
- 采样电阻：5mΩ(V3版默认1毫欧，改为5毫欧)
- 运放：INA240A1 20倍放大
- 采样引脚：P6.6、P6.6
- 重构方式：单电阻重构 V 相电流

## 五、母线电压检测
- 采样引脚：P7.2
- 分压比例：11倍
- ADC 配置：参考电压3.3V，12位采样

## 六、编码器
- 型号：双 AS5047P
- 分辨率：14位角度
- 通信接口：
- 电机端：SPI（P13.0~P13.3）(CYT2BL3背面U9)
- 输出轴：SPI（P6.0~P6.3）(背面U10)   V6单磁编

## 七、通信接口
- 通信方式：CANFD
- 端口：CANFD0-- 8.0 / 8.1 （主控）
- 端口：CANFD1--0.2 /0.3（备用/不用）
- 仲裁段：500KHz
- 数据段：2或者5MHz

## 八、调试串口 使用SCB5         
- 引脚：P7.0、P7.1             
- 波特率：默认 460800 波特率太低，可能有噪声

## 九、按键        
- 引脚：K1--P0.0             
- 引脚：K2--P0.0             

## 十、LED
- 引脚：LED1--P18.1
- 引脚：LED2--P18.3
============================================================================
【按键操作方法:】
K1:正向加速/反向减速，位置加半圈--或者反之
K2:正向减速/反向加速，位置减版权--或者反之
K1+K2:速度--位置模式切换
============================================================================*/

#include "allheader.h"          // 基础定义头文件（如数据类型、通用宏）

/*============================================================================
* 全局变量
*============================================================================*/
volatile uint16_t g_adc_a_result = 0;    // ADC A通道原始采样值（如相电流/电压）
volatile uint16_t g_adc_b_result = 0;    // ADC B通道原始采样值（如相电流/电压）
volatile uint16_t g_adc_c_result = 0;    // ADC C通道原始采样值（如电池电压）
volatile uint8_t  g_adc_done_flag = 0;   // ADC采样完成标志（0：未完成，1：完成）
volatile uint8_t  g_pwm_mid_irq_flag = 0;// PWM中点中断触发标志
volatile uint32_t g_pwm_irq_count = 0;   // PWM中断总计数（用于调试/统计中断频率）
volatile uint32_t g_adc_trigger_count = 0;// ADC触发总计数（匹配PWM中点触发次数）
volatile uint32_t g_system_tick_1ms = 0; // 系统毫秒时钟
uint16_t system_tick_1ms_cnt = 0;
uint16_t ledcnt = 0;                     // LED闪烁计数变量

// 全局变量 - PWM/ADC诊断
volatile int g_need_print = 0;
uint32_t g_pwm_cnt_debug = 0;
uint32_t g_pwm_period_debug = 0;

/*============================================================================
* 函数名称：foc_get_adc_a/b/c
* 函数功能：读取指定ADC通道的原始采样值（仅保留12位有效数据）
* 返 回 值：uint16_t - ADC通道12位原始采样值（0~4095）
* 备    注：PASS0_SAR0为ADC模块基地址，CH[x]对应不同通道寄存器
*============================================================================*/
uint16_t foc_get_adc_a(void) { 
    // 读取CH5通道结果寄存器，&0x0FFF保留低12位（ADC为12位精度）
    return PASS0_SAR0->CH[5].unRESULT.stcField.u16RESULT & 0x0FFF; 
}
uint16_t foc_get_adc_b(void) { 
    return PASS0_SAR0->CH[6].unRESULT.stcField.u16RESULT & 0x0FFF; 
}
uint16_t foc_get_adc_c(void) { 
    return PASS0_SAR0->CH[10].unRESULT.stcField.u16RESULT & 0x0FFF; 
}

// 定义ADC通道完成标志掩码（CH5=bit6, CH6=bit8, CH10=bit10，需根据硬件手册确认）
#define RESULT_VALID_ALL  ((1U << 6) | (1U << 8) | (1U << 10))

/*============================================================================
* 函数名称：PWM_Mid_Point_Handler
* 函数功能：PWM中点中断服务函数（核心）
*          1. 清除中断标志
*          2. 软件触发ADC三相采样
*          3. 等待ADC采样完成并读取结果
*          4. 更新FOC控制参数
*          5. 处理PWM中点标志和LED状态
* 输    入：无
* 输    出：无
* 备    注：中断优先级高，需精简操作避免阻塞
*============================================================================*/
void PWM_Mid_Point_Handler(void)
{
    // 1. 读取并清除PWM中断状态（写回相同值清除中断标志）
    uint32_t intr_status = MOTOR_T_TCPWM_TIMER->unINTR.u32Register;
    MOTOR_T_TCPWM_TIMER->unINTR.u32Register = intr_status;        

    // 3. 软件触发ADC 5/6/10通道采样（写0x01触发单次转换）    
    // 4. 等待ADC采样完成（BUSY位为0表示所有通道转换完成）
    //while (PASS0_SAR0->unSTATUS.stcField.u1BUSY){;}    
    // 5. 读取ADC采样结果并保存到全局变量    
    PASS0_SAR0->CH[5].unTR_CMD.u32Register = 0x01;
    while (PASS0_SAR0->CH[5].unRESULT.stcField.u1VALID_MIR == 0);
    g_adc_a_result = PASS0_SAR0->CH[5].unRESULT.stcField.u16RESULT & 0x0FFF;
    
    PASS0_SAR0->CH[6].unTR_CMD.u32Register = 0x01;      
    while (PASS0_SAR0->CH[6].unRESULT.stcField.u1VALID_MIR == 0);
    g_adc_b_result = PASS0_SAR0->CH[6].unRESULT.stcField.u16RESULT & 0x0FFF; 
    
    PASS0_SAR0->CH[10].unTR_CMD.u32Register = 0x01; 
    while (PASS0_SAR0->CH[10].unRESULT.stcField.u1VALID_MIR == 0);
    g_adc_c_result = PASS0_SAR0->CH[10].unRESULT.stcField.u16RESULT & 0x0FFF; 
     
    // 6. 判断是否为PWM中点中断（CC0_MATCH），调试用，正式运行时可以删除
    // 6. LED2闪烁（每5000次中断翻转一次，用于指示程序运行状态），调试用，正式运行时可以删除
    if (++ledcnt >= 5000) { 
      g_pwm_cnt_debug = TCPWM0_GRP0_CNT50->unCOUNTER.u32Register;//查看中断触发的脉冲数量，
      g_pwm_period_debug = TCPWM0_GRP0_CNT50->unPERIOD.u32Register;//周期数
      g_need_print = 1;
      ledcnt = 0; 
      Cy_GPIO_Inv(LED2_PORT, LED2_PIN); // 翻转LED2引脚电平
    }
    ++system_tick_1ms_cnt;
    if(system_tick_1ms_cnt>=20)
    {
      system_tick_1ms_cnt=0;
      ++g_system_tick_1ms;
    }
    // 7. 更新FOC算法参数（如电流环、电压环、位置环、故障诊断等计算）
    foc_update();
}

/*============================================================================
* 函数名称：pwm_interrupt_init
* 函数功能：初始化PWM中断配置
*          1. 使能PWM中断掩码（溢出+比较匹配）
*          2. 配置系统中断控制器
*          3. 设置中断优先级并使能中断
* 输    入：无
* 输    出：无
*============================================================================*/
void pwm_interrupt_init(void)
{
    // 1. 使能TCPWM模块中断（bit0=溢出中断，bit1=比较匹配中断）
    MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register = 0x02;  

    // 2. 配置系统中断结构体
    cy_stc_sysint_irq_t irq_cfg = {
        .sysIntSrc  = (cy_en_intr_t)((uint32_t)MOTOR_TCPWM_ISR_CHANNEL), // 中断源
        .intIdx     = CPUIntIdx2_IRQn,                                  // 中断索引
        .isEnabled  = true,                                             // 使能中断
    };
    
    // 3. 初始化系统中断
    Cy_SysInt_InitIRQ(&irq_cfg);
    // 4. 绑定中断服务函数
    Cy_SysInt_SetSystemIrqVector(irq_cfg.sysIntSrc, PWM_Mid_Point_Handler);
    // 5. 设置中断优先级（1为较高优先级，0最高）
    NVIC_SetPriority(CPUIntIdx2_IRQn, 1);
    // 6. 清除挂起的中断标志
    NVIC_ClearPendingIRQ(CPUIntIdx2_IRQn);
    // 7. 使能NVIC中断
    NVIC_EnableIRQ(CPUIntIdx2_IRQn);
    // 8. 全局使能中断
    __enable_irq();
    
    // 9. 打印中断掩码配置（调试用）
    //lq_printf("\n [PWM] INTR_MASK=0x%08X", MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register);
}

/*============================================================================
* 函数名称：foc_pwm_init
* 函数功能：初始化FOC三相PWM驱动
*          1. 配置PWM引脚模式
*          2. 配置PWM时钟分频
*          3. 配置PWM基本参数（死区、周期、比较值等）
*          4. 初始化并使能PWM模块
*          5. 同步清零PWM计数器（保证三相同步）
* 输    入：period - PWM周期值（计数最大值）
* 输    出：无
*============================================================================*/
void foc_pwm_init(uint16_t period)
{
    // 1. 初始化PWM引脚配置结构体
    cy_stc_gpio_pin_config_t pwm_pin_config = {0};
    pwm_pin_config.driveMode = CY_GPIO_DM_STRONG;  // 强驱动模式（提高驱动能力）
    
    // 2. 配置A相PWM高低侧引脚
    pwm_pin_config.hsiom = MOTOR_A_PIN_HSIOM_H;
    Cy_GPIO_Pin_Init(MOTOR_A_PORT_H, MOTOR_A_PIN_H, &pwm_pin_config);
    pwm_pin_config.hsiom = MOTOR_A_PIN_HSIOM_L;
    Cy_GPIO_Pin_Init(MOTOR_A_PORT_L, MOTOR_A_PIN_L, &pwm_pin_config);
    
    // 3. 配置B相PWM高低侧引脚
    pwm_pin_config.hsiom = MOTOR_B_PIN_HSIOM_H;
    Cy_GPIO_Pin_Init(MOTOR_B_PORT_H, MOTOR_B_PIN_H, &pwm_pin_config);
    pwm_pin_config.hsiom = MOTOR_B_PIN_HSIOM_L;
    Cy_GPIO_Pin_Init(MOTOR_B_PORT_L, MOTOR_B_PIN_L, &pwm_pin_config);
    
    // 4. 配置C相PWM高低侧引脚
    pwm_pin_config.hsiom = MOTOR_C_PIN_HSIOM_H;
    Cy_GPIO_Pin_Init(MOTOR_C_PORT_H, MOTOR_C_PIN_H, &pwm_pin_config);
    pwm_pin_config.hsiom = MOTOR_C_PIN_HSIOM_L;
    Cy_GPIO_Pin_Init(MOTOR_C_PORT_L, MOTOR_C_PIN_L, &pwm_pin_config);
    
    // 5. PWM时钟配置（分频器2，分频系数1=2分频）
    Cy_SysClk_PeriphSetDivider(CY_SYSCLK_DIV_16_BIT, 2, 1);//160/2=80MHZ
    Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_16_BIT, 2);
    // 为A/B/C/T相PWM分配时钟分频器
    Cy_SysClk_PeriphAssignDivider(MOTOR_A_TCPWM_CLOCK, CY_SYSCLK_DIV_16_BIT, 2);
    Cy_SysClk_PeriphAssignDivider(MOTOR_B_TCPWM_CLOCK, CY_SYSCLK_DIV_16_BIT, 2);
    Cy_SysClk_PeriphAssignDivider(MOTOR_C_TCPWM_CLOCK, CY_SYSCLK_DIV_16_BIT, 2);
    Cy_SysClk_PeriphAssignDivider(MOTOR_T_TCPWM_CLOCK, CY_SYSCLK_DIV_16_BIT, 2);
    
    // 6. 初始化PWM配置结构体
    cy_stc_tcpwm_pwm_config_t tcpwm_pwm_config ;
    tcpwm_pwm_config.pwmMode = CY_TCPWM_PWM_MODE_DEADTIME;          // 死区模式（防止上下桥臂直通）
    tcpwm_pwm_config.countDirection = CY_TCPWM_COUNTER_COUNT_UP;    // 向上计数模式
    tcpwm_pwm_config.cc0MatchMode = CY_TCPWM_PWM_TR_CTRL2_SET;      // CC0匹配时置位输出
    tcpwm_pwm_config.cc1MatchMode = CY_TCPWM_PWM_TR_CTRL2_CLEAR;    // CC1匹配时清零输出
    tcpwm_pwm_config.overflowMode = CY_TCPWM_PWM_TR_CTRL2_CLEAR;    // 溢出时清零输出
    tcpwm_pwm_config.deadTime = PWM_DEAD_TIME;                      // 死区时间（防止上下桥臂同时导通）
    tcpwm_pwm_config.deadTimeComp = PWM_DEAD_TIME;                  // 死区补偿时间
    tcpwm_pwm_config.runMode = CY_TCPWM_PWM_CONTINUOUS;             // 连续运行模式
    tcpwm_pwm_config.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_1;   // 时钟预分频（1分频）
    tcpwm_pwm_config.period = (period - 1);                         // PWM周期（计数最大值）
    tcpwm_pwm_config.compare0 = PWM_TIMER_PERIOD_HALF;              // CC0比较值（中点）
    tcpwm_pwm_config.compare1 = 0;                                  // CC1比较值
    tcpwm_pwm_config.enableCompare0Swap = true;                     // 使能CC0缓冲交换（防止毛刺）
    tcpwm_pwm_config.enableCompare1Swap = true;                     // 使能CC1缓冲交换
    tcpwm_pwm_config.killMode = CY_TCPWM_PWM_STOP_ON_KILL;          // 故障时停止PWM输出
    tcpwm_pwm_config.countInputMode = CY_TCPWM_INPUT_LEVEL;         // 计数输入电平模式
    tcpwm_pwm_config.countInput = 1uL;                              // 计数输入高电平有效
    tcpwm_pwm_config.interruptSources = CY_TCPWM_INT_NONE;          // 初始禁用中断
    
    // 7. 初始化并使能A/B/C相PWM（无中断）
    Cy_Tcpwm_Pwm_Init(MOTOR_A_TCPWM_TIMER, &tcpwm_pwm_config);
    Cy_Tcpwm_Pwm_Enable(MOTOR_A_TCPWM_TIMER);    
    Cy_Tcpwm_Pwm_Init(MOTOR_B_TCPWM_TIMER, &tcpwm_pwm_config);
    Cy_Tcpwm_Pwm_Enable(MOTOR_B_TCPWM_TIMER);
    Cy_Tcpwm_Pwm_Init(MOTOR_C_TCPWM_TIMER, &tcpwm_pwm_config);
    Cy_Tcpwm_Pwm_Enable(MOTOR_C_TCPWM_TIMER);
    
    // 8. 配置T相PWM（触发相），使能比较匹配中断
    tcpwm_pwm_config.interruptSources = CY_TCPWM_INT_ON_CC;
    Cy_Tcpwm_Pwm_Init(MOTOR_T_TCPWM_TIMER, &tcpwm_pwm_config);
    Cy_Tcpwm_Pwm_Enable(MOTOR_T_TCPWM_TIMER);
  
    /* ===================== 9. 计数器同步清零 ===================== */
    /* 同步原理：
    - 三相PWM共享同一时钟源（80MHz）
    - 初始化时可能存在微小时间差（导致相位偏移）
    - 手动清零计数器，确保三相从0开始计数
    - 实现三相同步启动，相位差为0
    */
    *(volatile uint32_t *)(MOTOR_A_TCPWM_TIMER + 0x08) = 0;  // 清零A相计数器（0x08=CNT寄存器偏移）
    *(volatile uint32_t *)(MOTOR_B_TCPWM_TIMER + 0x08) = 0;  // 清零B相计数器
    *(volatile uint32_t *)(MOTOR_C_TCPWM_TIMER + 0x08) = 0;  // 清零C相计数器
    *(volatile uint32_t *)(MOTOR_T_TCPWM_TIMER + 0x08) = 0;  // 清零T相计数器

    // 打印PWM配置参数（调试用）
    lq_printf("\n [PWM] PERIOD=%d, CC0=%d", period - 1, PWM_TIMER_PERIOD_HALF);
}

/*============================================================================
* 函数名称：foc_adc_init
* 函数功能：初始化ADC模块（5/6/10通道）
*          1. 配置ADC时钟分频
*          2. 初始化ADC模块全局参数
*          3. 配置ADC通道参数（软件触发、采样时间等）
*          4. 使能指定ADC通道
* 输    入：无
* 输    出：无
*============================================================================*/
void foc_adc_init(void)
{
    // 1. ADC时钟配置,160MHz
    Cy_SysClk_PeriphAssignDivider(PCLK_PASS0_CLOCK_SAR0, CY_SYSCLK_DIV_16_BIT, 0u);  
   
    // ADC时钟 = 160MHz /(7+1)=20MHz
    Cy_SysClk_PeriphSetDivider(CY_SYSCLK_DIV_16_BIT, 0u, 7u);  
    Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_16_BIT, 0u);
  
    // 2. ADC模块全局配置
    cy_stc_adc_config_t adc_cfg = {
        .preconditionTime = 0u,                  // 预充电时间（禁用）
        .powerupTime = 0u,                       // 上电时间（禁用）
        .enableIdlePowerDown = false,            // 禁用空闲掉电
        .msbStretchMode = CY_ADC_MSB_STRETCH_MODE_1CYCLE, // MSB拉伸1个周期
        .enableHalfLsbConv = 0u,                 // 禁用半LSB转换
        .sarMuxEnable = true,                    // 使能SAR多路选择器
        .adcEnable = true,                       // 使能ADC模块
        .sarIpEnable = true,                     // 使能SAR IP核
    };
    Cy_Adc_Init(PASS0_SAR0, &adc_cfg);
  
    // 3. ADC通道配置（软件触发模式）
    cy_stc_adc_channel_config_t ch_cfg;  // 清零初始化通道配置结构体
    ch_cfg.channelPriority = 0;                  // 通道优先级（0最高）
    ch_cfg.preenptionType = CY_ADC_PREEMPTION_FINISH_RESUME; // 抢占类型：完成后恢复
    ch_cfg.isGroupEnd = true;                    // 组结束标志（单通道为一组）
    ch_cfg.doneLevel = CY_ADC_DONE_LEVEL_PULSE;  // 完成标志为脉冲模式
    ch_cfg.portAddress = CY_ADC_PORT_ADDRESS_SARMUX0; // 端口地址：SAR MUX0
    ch_cfg.extMuxSelect = 0;                     // 外部MUX选择（禁用）
    ch_cfg.extMuxEnable = true;                  // 使能外部MUX
    ch_cfg.preconditionMode = CY_ADC_PRECONDITION_MODE_OFF; // 禁用预条件模式
    ch_cfg.overlapDiagMode = CY_ADC_OVERLAP_DIAG_MODE_OFF;   // 禁用重叠诊断
    ch_cfg.sampleTime = FOC_ADC_SAMPLE_TIME;         // 采样时间（宏定义为9）
    ch_cfg.calibrationValueSelect = CY_ADC_CALIBRATION_VALUE_REGULAR; // 常规校准值
    ch_cfg.postProcessingMode = CY_ADC_POST_PROCESSING_MODE_NONE; // 禁用后处理
    ch_cfg.resultAlignment = CY_ADC_RESULT_ALIGNMENT_RIGHT;    // 结果右对齐
    ch_cfg.signExtention = CY_ADC_SIGN_EXTENTION_UNSIGNED;     // 无符号扩展（0~4095）
    ch_cfg.averageCount = 0;                     // 禁用平均采样
    ch_cfg.rightShift = 0;                       // 结果右移位数（0）
    ch_cfg.rangeDetectionMode = CY_ADC_RANGE_DETECTION_MODE_INSIDE_RANGE; // 范围检测：内部
    ch_cfg.rangeDetectionLoThreshold = 0x0000;   // 下限阈值（0）
    ch_cfg.rangeDetectionHiThreshold = 0x0FFF;   // 上限阈值（4095）
    ch_cfg.triggerSelection = CY_ADC_TRIGGER_OFF;  // 软件触发模式（禁用硬件触发）
  
    // 4. 初始化并使能5通道（AN5）
    ch_cfg.pinAddress = CY_ADC_PIN_ADDRESS_AN5;
    Cy_Adc_Channel_Init(&PASS0_SAR0->CH[5], &ch_cfg);
    Cy_Adc_Channel_Enable(&PASS0_SAR0->CH[5]);
  
    // 5. 初始化并使能6通道（AN6）
    ch_cfg.pinAddress = CY_ADC_PIN_ADDRESS_AN6;
    Cy_Adc_Channel_Init(&PASS0_SAR0->CH[6], &ch_cfg);
    Cy_Adc_Channel_Enable(&PASS0_SAR0->CH[6]);
  
    // 6. 初始化并使能10通道（AN10）
    ch_cfg.pinAddress = CY_ADC_PIN_ADDRESS_AN10;
    Cy_Adc_Channel_Init(&PASS0_SAR0->CH[10], &ch_cfg);
    Cy_Adc_Channel_Enable(&PASS0_SAR0->CH[10]);
  
    // 打印ADC初始化信息（调试用）
    //lq_printf("\n [ADC] CH5/6/10 已配置");
}

/*============================================================================
 * 函数名称：trigger_router_init
 * 函数功能：配置触发路由器（PWM触发ADC硬件采样）
 *          将TCPWM的触发输出连接到ADC的触发输入
 * 输    入：无
 * 输    出：无
 * 备    注：当前代码中未实际启用硬件触发（ADC仍为软件触发）
 *============================================================================*/
void trigger_router_init(void)
{
    cy_en_trigmux_status_t status;    
    
    // 连接TCPWM触发输出到ADC 5通道触发输入
    status = Cy_TrigMux_Connect(
        TRIG_IN_MUX_4_TCPWM_16_TR_OUT050,  // 触发输入源（TCPWM输出）
        TRIG_OUT_MUX_6_PASS_GEN_TR_IN5,    // 触发输出目标（ADC 5通道）
        0, TRIGGER_TYPE_EDGE, 0            // 边缘触发，优先级0
    );
    // 连接TCPWM触发输出到ADC 6通道触发输入
    status = Cy_TrigMux_Connect(
        TRIG_IN_MUX_4_TCPWM_16_TR_OUT050,
        TRIG_OUT_MUX_6_PASS_GEN_TR_IN6,
        0, TRIGGER_TYPE_EDGE, 0
    );
    // 连接TCPWM触发输出到ADC 10通道触发输入
    status = Cy_TrigMux_Connect(
        TRIG_IN_MUX_4_TCPWM_16_TR_OUT050,
        TRIG_OUT_MUX_6_PASS_GEN_TR_IN10,
        0, TRIGGER_TYPE_EDGE, 0
    );
    // 打印触发路由配置状态（调试用）
    lq_printf("\n [TR] GEN_TR_IN6 status=%d", status);
    lq_printf("\n [TR] 触发路由配置完成");    
}


/*============================================================================
* 函数名称：foc_pwm_start
* 函数功能：启动PWM输出（保证三相同步启动）
*          1. 先禁用所有PWM定时器
*          2. 清零计数器
*          3. 全局关中断后同步使能PWM
*          4. 发送启动触发信号
* 输    入：无
* 输    出：无
*============================================================================*/
void foc_pwm_start(void)
{
    // 1. 禁止所有PWM定时器（bit31=ENABLE位）
    MOTOR_A_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_B_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_C_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_T_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;    
    
    // 2. 清零所有PWM计数器
    MOTOR_A_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    MOTOR_B_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    MOTOR_C_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    MOTOR_T_TCPWM_TIMER->unCOUNTER.u32Register = 0;    
    
    // 3. 全局关中断，同步使能PWM（避免中断导致启动不同步）
    __disable_irq();
    MOTOR_A_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    MOTOR_B_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    MOTOR_C_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    MOTOR_T_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    __enable_irq();
  
    // 4. 发送启动触发信号（0x10=SW_START）
    MOTOR_A_TCPWM_TIMER->unTR_CMD.u32Register = 0x00000010;
    MOTOR_B_TCPWM_TIMER->unTR_CMD.u32Register = 0x00000010;
    MOTOR_C_TCPWM_TIMER->unTR_CMD.u32Register = 0x00000010;
    MOTOR_T_TCPWM_TIMER->unTR_CMD.u32Register = 0x00000010;
  
    // 5. 打印PWM状态（调试用）
    lq_printf("\n [PWM] CTRL=0x%08X, COUNTER=%u", 
              MOTOR_T_TCPWM_TIMER->unCTRL.u32Register,
              MOTOR_T_TCPWM_TIMER->unCOUNTER.u32Register);
    lq_printf("\n [PWM] INTR=0x%08X, INTR_MASK=0x%08X", 
              MOTOR_T_TCPWM_TIMER->unINTR.u32Register,
              MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register);
  
    lq_printf("\n [PWM] 启动完成");
}


/*
 * PWM 和中断安全启动流程
 * 确保PWM和中断同步启动，避免中间状态
 */

void safe_pwm_interrupt_start(void)
{
  // 1. 确保PWM已初始化但未启动
  foc_pwm_init((uint32_t)(SOURCE_CLOCK_FRQ / FOC_MAIN_FREQ));

  // 2. 设置所有占空比为50%（中心点）
  foc_duty_set(0.5f, 0.5f, 0.5f);

  // 3. 清零所有状态
  foc.current.iq_ref = 0.0f;
  foc.current.id_ref = 0.0f;
  foc.voltage.ud = 0.0f;
  foc.voltage.uq = 0.0f;

  // 4. 启动PWM（但不启动中断）
  foc_pwm_start();

  // 5. 等待PWM稳定（至少1个周期）
  sys_time_delay_us(100);  // 100us > 50us (PWM周期)

  // 6. 启动中断
  pwm_interrupt_init();

  // 7. 确认中断已启动
  uint32_t pwm_intr = MOTOR_T_TCPWM_TIMER->unINTR.u32Register;
  lq_printf("\n [PWM] Interrupt started, INTR=0x%X", pwm_intr);
}

/*============================================================================
* 函数名称：foc_pwm_stop
* 函数功能：停止所有PWM输出
*          禁用A/B/C/T相PWM定时器ENABLE位
* 输    入：无
* 输    出：无
*============================================================================*/
void foc_pwm_stop(void)
{
    MOTOR_A_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_B_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_C_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_T_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
}

/*============================================================================
* 函数名称：foc_duty_set
* 函数功能：设置三相PWM占空比
*          1. 限制占空比范围（-1.0 ~ 1.0），可以通过limitduty定义限制幅值，防止烧坏驱动
*          2. 转换占空比为CC0/CC1比较值
*          3. 更新PWM缓冲寄存器并触发交换
* 输    入：a_duty/b_duty/c_duty - 三相占空比（-1.0=100%下桥臂，1.0=100%上桥臂）
* 输    出：无
*============================================================================*/
void foc_duty_set(float a_duty, float b_duty, float c_duty)
{
    // 1. 限制占空比范围（防止超出PWM调节范围）
    a_duty = fmaxf(-limitduty, fminf(limitduty, a_duty));
    b_duty = fmaxf(-limitduty, fminf(limitduty, b_duty));
    c_duty = fmaxf(-limitduty, fminf(limitduty, c_duty));
  
    // 2. 计算A相CC0/CC1值并更新缓冲寄存器
    uint32_t cc = (uint32_t)(PWM_TIMER_PERIOD_HALF * (1.0f - a_duty));
    MOTOR_A_TCPWM_TIMER->unCC0_BUFF.u32Register = cc;
    MOTOR_A_TCPWM_TIMER->unCC1_BUFF.u32Register = PWM_TIMER_PERIOD - cc;
  
    // 3. 计算B相CC0/CC1值并更新缓冲寄存器
    cc = (uint32_t)(PWM_TIMER_PERIOD_HALF * (1.0f - b_duty));
    MOTOR_B_TCPWM_TIMER->unCC0_BUFF.u32Register = cc;
    MOTOR_B_TCPWM_TIMER->unCC1_BUFF.u32Register = PWM_TIMER_PERIOD - cc;
  
    // 4. 计算C相CC0/CC1值并更新缓冲寄存器
    cc = (uint32_t)(PWM_TIMER_PERIOD_HALF * (1.0f - c_duty));
    MOTOR_C_TCPWM_TIMER->unCC0_BUFF.u32Register = cc;
    MOTOR_C_TCPWM_TIMER->unCC1_BUFF.u32Register = PWM_TIMER_PERIOD - cc;
  
    // 5. 触发PWM比较值交换（SW_UPDATE）
    MOTOR_A_TCPWM_TIMER->unTR_CMD.u32Register |= 1u;
    MOTOR_B_TCPWM_TIMER->unTR_CMD.u32Register |= 1u;
    MOTOR_C_TCPWM_TIMER->unTR_CMD.u32Register |= 1u;
}

/*============================================================================
* 函数名称：foc_pwm_disable
* 函数功能：完全禁用PWM（用于ADC测试，消除PWM干扰）
*          1. 禁用PWM中断
*          2. 停止PWM计数器
*          3. 清除中断标志
*          4. 设置PWM为50%占空比（零电压输出）
*          5. 延迟等待电平稳定
* 输    入：无
* 输    出：无
*============================================================================*/
void foc_pwm_disable(void)
{
    // 1. 禁用PWM中断
    NVIC_DisableIRQ(CPUIntIdx2_IRQn);
    MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register = 0;
  
    // 2. 停止PWM计数器
    MOTOR_A_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_B_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_C_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_T_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
  
    // 3. 清除所有中断标志
    MOTOR_T_TCPWM_TIMER->unINTR.u32Register = 0x07;
  
    // 4. 设置PWM输出为50%（零电压状态，上下桥臂均关断）
    uint16_t half = 4000;
    MOTOR_A_TCPWM_TIMER->unCC0.u32Register = half;
    MOTOR_A_TCPWM_TIMER->unCC1.u32Register = PWM_TIMER_PERIOD - half;
    MOTOR_B_TCPWM_TIMER->unCC0.u32Register = half;
    MOTOR_B_TCPWM_TIMER->unCC1.u32Register = PWM_TIMER_PERIOD - half;
    MOTOR_C_TCPWM_TIMER->unCC0.u32Register = half;
    MOTOR_C_TCPWM_TIMER->unCC1.u32Register = PWM_TIMER_PERIOD - half;
    MOTOR_T_TCPWM_TIMER->unCC0.u32Register = half;
  
    // 5. 延迟等待电平稳定（100us）
    Cy_SysTick_DelayInUs(100);
  
    lq_printf("\n [PWM] 已完全禁用，输出置零");
}

/*============================================================================
* 函数名称：foc_pwm_enable
* 函数功能：重新启用PWM（ADC测试后恢复）
*          1. 恢复初始占空比（50%）
*          2. 清除中断标志
*          3. 重新使能PWM中断
*          4. 同步启动PWM计数器
* 输    入：无
* 输    出：无
*============================================================================*/
void foc_pwm_enable(void)
{
    // 1. 设置初始占空比为50%
    uint16_t half = 4000;
    MOTOR_A_TCPWM_TIMER->unCC0.u32Register = half;
    MOTOR_A_TCPWM_TIMER->unCC1.u32Register = PWM_TIMER_PERIOD - half;
    MOTOR_B_TCPWM_TIMER->unCC0.u32Register = half;
    MOTOR_B_TCPWM_TIMER->unCC1.u32Register = PWM_TIMER_PERIOD - half;
    MOTOR_C_TCPWM_TIMER->unCC0.u32Register = half;
    MOTOR_C_TCPWM_TIMER->unCC1.u32Register = PWM_TIMER_PERIOD - half;
    MOTOR_T_TCPWM_TIMER->unCC0.u32Register = half;
    
    // 2. 清除中断标志
    MOTOR_T_TCPWM_TIMER->unINTR.u32Register = 0x07;
  
    // 3. 启用PWM中断（仅使能比较匹配中断）
    MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register = 0x02;
    NVIC_ClearPendingIRQ(CPUIntIdx2_IRQn);
    NVIC_EnableIRQ(CPUIntIdx2_IRQn);
  
    // 4. 清零计数器并同步启动PWM
    MOTOR_A_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    MOTOR_B_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    MOTOR_C_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    MOTOR_T_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    __disable_irq();
    MOTOR_A_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    MOTOR_B_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    MOTOR_C_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    MOTOR_T_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    __enable_irq();
  
    // 5. 发送启动触发信号
    MOTOR_A_TCPWM_TIMER->unTR_CMD.u32Register = 0x10;
    MOTOR_B_TCPWM_TIMER->unTR_CMD.u32Register = 0x10;
    MOTOR_C_TCPWM_TIMER->unTR_CMD.u32Register = 0x10;
    MOTOR_T_TCPWM_TIMER->unTR_CMD.u32Register = 0x10;
    
    lq_printf("\n [PWM] 已重新启用");
}

/*============================================================================
* 函数名称：foc_adc_sw_trigger
* 函数功能：软件触发ADC采样（用于ADC功能测试）
*          手动触发5/6/10通道单次转换
* 输    入：无
* 输    出：无
*============================================================================*/
void foc_adc_sw_trigger(void)
{
    // 软件触发ADC各通道采样
    PASS0_SAR0->CH[6].unTR_CMD.u32Register = 0x01;
    PASS0_SAR0->CH[5].unTR_CMD.u32Register = 0x01;
    PASS0_SAR0->CH[10].unTR_CMD.u32Register = 0x01;
    lq_printf("\n [ADC] 软件触发");
}
