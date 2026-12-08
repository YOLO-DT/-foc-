/*
*******************************************************************************
* @file      foc_pwm_adc.c
* @brief     FOC控制 - FOC PWM与ADC采样驱动
* @author   chiusir@vip.163.com
* @copyright  版权所有 (C) 2025-2026 北京龙邱科技有限公司
* @website    http://www.lqist.cn
* @taobao     http://longqiu.taobao.com
*
* @description 龙邱科技 CYT2BL3转髋FOC
*
* 开发环境配置:
*   - 使用环境 : IAR Systems 9.40.1
*   - 目标芯片 : CYT2BL3
*   - 外部晶振 : 16.000MHz
*   - 系统PLL  : 160MHz 
*
* @version 5.0 (简化测试版) - 使用统一CAN驱动
* @date    2026.05.21
*******************************************************************************
*/

/*============================================================================
【重要说明：】调试必须用学生电源，或者有过流保护的电源，以防参数不佳烧坏电机或者驱动板；
后期可以通过占空比限幅进行输出控制（位于foc_pwm_adc.h中，limitduty默认是0.8<80%>）；
或者限制电流大小，实现精确控制。
============================================================================*/
/*============================================================================
# 北京龙邱智能科技有限公司——转髋内部测试工程说明
本工程基于 **T2G_Sample_Driver_Library_8.5.0** 基础库文件开发，
完成转髋机构相关驱动与控制功能实现，硬件及功能配置如下：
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
- C相：P18.6 / P18.7-->C：红色线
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
- 输出轴：SPI（P6.0~P6.3）(背面U10)   V6单板编码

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
K1:正向加速/反向减速，位置加半圈--或者反转
K2:正向减速/反向加速，位置减半圈--或者反转
K1+K2:速度--位置模式切换
============================================================================*/

#include "allheader.h"          // 公共头文件包含声明

/*============================================================================
* 全局变量
*============================================================================*/
volatile uint16_t g_adc_a_result = 0;    // ADC A相电流采样结果/母线电压采样
volatile uint16_t g_adc_b_result = 0;    // ADC B相电流采样结果/母线电压采样
volatile uint16_t g_adc_c_result = 0;    // ADC C相电流采样结果/母线电压采样
volatile uint8_t  g_adc_done_flag = 0;   // ADC转换完成标志：0未完成，1已完成
volatile uint8_t  g_pwm_mid_irq_flag = 0;// PWM中点中断标志
volatile uint32_t g_pwm_irq_count = 0;   // PWM中断计数，用于调试/控制周期计数
volatile uint32_t g_adc_trigger_count = 0;// ADC触发计数，用于PWM触发采样调试
volatile uint32_t g_system_tick_1ms = 0; // 系统毫秒时间
uint16_t system_tick_1ms_cnt = 0;
uint16_t ledcnt = 0;                     // LED闪烁计数

// 全局变量 - PWM/ADC调试
volatile int g_need_print = 0;
uint32_t g_pwm_cnt_debug = 0;
uint32_t g_pwm_period_debug = 0;

/*============================================================================
* 函数 foc_get_adc_a/b/c
* 功能：获取三相ADC采样结果，返回12位采样值
* 参数：无
* 返回：uint16_t - ADC采样12位结果，范围0~4095
* 备注：使用PASS0_SAR0作为ADC，通道CH[x]对应采样通道
*============================================================================*/
uint16_t foc_get_adc_a(void) { 
    // 读取CH5采样结果，&0x0FFF提取12位ADC值
    return PASS0_SAR0->CH[5].unRESULT.stcField.u16RESULT & 0x0FFF; 
}
uint16_t foc_get_adc_b(void) { 
    return PASS0_SAR0->CH[6].unRESULT.stcField.u16RESULT & 0x0FFF; 
}
uint16_t foc_get_adc_c(void) { 
    return PASS0_SAR0->CH[10].unRESULT.stcField.u16RESULT & 0x0FFF; 
}

// ADC采样完成标志：CH5=bit6, CH6=bit8, CH10=bit10，用于判断采样完成
#define RESULT_VALID_ALL  ((1U << 6) | (1U << 8) | (1U << 10))

/*============================================================================
* 函数 PWM_Mid_Point_Handler
* 功能：PWM中点中断处理函数
*          1. 清除中断标志
*          2. 触发ADC采样
*          3. 读取ADC采样结果
*          4. 执行FOC控制
*          5. 处理PWM中断标志和LED闪烁
* 参数：无
* 返回：无
* 备注：在中断服务程序中调用，需注意实时性
*============================================================================*/
void PWM_Mid_Point_Handler(void)
{
    // 1. 读取并清除PWM中断标志
    uint32_t intr_status = MOTOR_T_TCPWM_TIMER->unINTR.u32Register;
    MOTOR_T_TCPWM_TIMER->unINTR.u32Register = intr_status;        

    // 3. 触发ADC 5/6/10通道采样，写0x01启动转换    
    // 4. 等待ADC转换完成，BUSY为0表示完成，读取通道采样
    //while (PASS0_SAR0->unSTATUS.stcField.u1BUSY){;}    
    // 5. 读取ADC采样结果，保存到全局变量    
    PASS0_SAR0->CH[5].unTR_CMD.u32Register = 0x01;
    while (PASS0_SAR0->CH[5].unRESULT.stcField.u1VALID_MIR == 0);
    g_adc_a_result = PASS0_SAR0->CH[5].unRESULT.stcField.u16RESULT & 0x0FFF;
    
    PASS0_SAR0->CH[6].unTR_CMD.u32Register = 0x01;      
    while (PASS0_SAR0->CH[6].unRESULT.stcField.u1VALID_MIR == 0);
    g_adc_b_result = PASS0_SAR0->CH[6].unRESULT.stcField.u16RESULT & 0x0FFF; 
    
    PASS0_SAR0->CH[10].unTR_CMD.u32Register = 0x01; 
    while (PASS0_SAR0->CH[10].unRESULT.stcField.u1VALID_MIR == 0);
    g_adc_c_result = PASS0_SAR0->CH[10].unRESULT.stcField.u16RESULT & 0x0FFF; 
     
    // 6. 中断标志为PWM中断，CC0_MATCH时触发，用于采样
    // 6. LED2闪烁：每5000次中断翻转一次，用于调试
    if (++ledcnt >= 5000) { 
      g_pwm_cnt_debug = TCPWM0_GRP0_CNT50->unCOUNTER.u32Register;//读取PWM计数器
      g_pwm_period_debug = TCPWM0_GRP0_CNT50->unPERIOD.u32Register;//读取PWM周期
      g_need_print = 1;
      ledcnt = 0; 
      Cy_GPIO_Inv(LED2_PORT, LED2_PIN); // 翻转LED2
    }
    ++system_tick_1ms_cnt;
    if(system_tick_1ms_cnt>20)
    {
      system_tick_1ms_cnt=0;
      ++g_system_tick_1ms;
    }
    // 7. 执行FOC控制算法，在中断中调用foc_update
    foc_update();
}

/*============================================================================
* 函数 pwm_interrupt_init
* 功能：初始化PWM中断
*          1. 配置PWM中断使能位和触发源
*          2. 初始化系统中断
*          3. 设置中断优先级
* 参数：无
* 返回：无
* 备注：需在PWM启动前调用
*============================================================================*/
void pwm_interrupt_init(void)
{
    // 1. 配置TCPWM中断使能，bit0=中断使能，bit1=CC0匹配中断使能
    MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register = 0x02;  

    // 2. 初始化系统中断配置
    cy_stc_sysint_irq_t irq_cfg = {
        .sysIntSrc  = (cy_en_intr_t)((uint32_t)MOTOR_TCPWM_ISR_CHANNEL), // 中断源
        .intIdx     = CPUIntIdx2_IRQn,                                  // 中断索引
        .isEnabled  = true,                                             // 使能中断
    };
    
    // 3. 初始化系统中断
    Cy_SysInt_InitIRQ(&irq_cfg);
    // 4. 设置中断向量
    Cy_SysInt_SetSystemIrqVector(irq_cfg.sysIntSrc, PWM_Mid_Point_Handler);
    // 5. 设置中断优先级为1（数值越大优先级越低）
    NVIC_SetPriority(CPUIntIdx2_IRQn, 1);
    // 6. 清除中断标志
    NVIC_ClearPendingIRQ(CPUIntIdx2_IRQn);
    // 7. 使能NVIC中断
    NVIC_EnableIRQ(CPUIntIdx2_IRQn);
    // 8. 全局使能中断
    __enable_irq();
    
    // 9. 调试打印中断配置
    //lq_printf("\n [PWM] INTR_MASK=0x%08X", MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register);
}

/*============================================================================
* 函数 foc_pwm_init
* 功能：初始化FOC PWM
*          1. 配置PWM引脚
*          2. 配置PWM时钟
*          3. 配置PWM参数（死区、计数模式等）
*          4. 初始化并启用PWM
*          5. 清零PWM计数器，设置中断
* 参数：period - PWM周期值
* 返回：无
* 备注：需在ADC初始化前调用
*============================================================================*/
void foc_pwm_init(uint16_t period)
{
    // 1. 配置PWM引脚结构体
    cy_stc_gpio_pin_config_t pwm_pin_config = {0};
    pwm_pin_config.driveMode = CY_GPIO_DM_STRONG;  // 强驱动输出模式
    
    // 2. 配置A相PWM引脚
    pwm_pin_config.hsiom = MOTOR_A_PIN_HSIOM_H;
    Cy_GPIO_Pin_Init(MOTOR_A_PORT_H, MOTOR_A_PIN_H, &pwm_pin_config);
    pwm_pin_config.hsiom = MOTOR_A_PIN_HSIOM_L;
    Cy_GPIO_Pin_Init(MOTOR_A_PORT_L, MOTOR_A_PIN_L, &pwm_pin_config);
    
    // 3. 配置B相PWM引脚
    pwm_pin_config.hsiom = MOTOR_B_PIN_HSIOM_H;
    Cy_GPIO_Pin_Init(MOTOR_B_PORT_H, MOTOR_B_PIN_H, &pwm_pin_config);
    pwm_pin_config.hsiom = MOTOR_B_PIN_HSIOM_L;
    Cy_GPIO_Pin_Init(MOTOR_B_PORT_L, MOTOR_B_PIN_L, &pwm_pin_config);
    
    // 4. 配置C相PWM引脚
    pwm_pin_config.hsiom = MOTOR_C_PIN_HSIOM_H;
    Cy_GPIO_Pin_Init(MOTOR_C_PORT_H, MOTOR_C_PIN_H, &pwm_pin_config);
    pwm_pin_config.hsiom = MOTOR_C_PIN_HSIOM_L;
    Cy_GPIO_Pin_Init(MOTOR_C_PORT_L, MOTOR_C_PIN_L, &pwm_pin_config);
    
    // 5. PWM时钟配置：分频器2，分频系数1=2，160/2=80MHz
    Cy_SysClk_PeriphSetDivider(CY_SYSCLK_DIV_16_BIT, 2, 1);//160/2=80MHZ
    Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_16_BIT, 2);
    // 为A/B/C/T相PWM分配时钟分频器
    Cy_SysClk_PeriphAssignDivider(MOTOR_A_TCPWM_CLOCK, CY_SYSCLK_DIV_16_BIT, 2);
    Cy_SysClk_PeriphAssignDivider(MOTOR_B_TCPWM_CLOCK, CY_SYSCLK_DIV_16_BIT, 2);
    Cy_SysClk_PeriphAssignDivider(MOTOR_C_TCPWM_CLOCK, CY_SYSCLK_DIV_16_BIT, 2);
    Cy_SysClk_PeriphAssignDivider(MOTOR_T_TCPWM_CLOCK, CY_SYSCLK_DIV_16_BIT, 2);
    
    // 6. 配置PWM参数结构体
    cy_stc_tcpwm_pwm_config_t tcpwm_pwm_config ;
    tcpwm_pwm_config.pwmMode = CY_TCPWM_PWM_MODE_DEADTIME;          // 带死区互补PWM模式
    tcpwm_pwm_config.countDirection = CY_TCPWM_COUNTER_COUNT_UP;    // 向上计数模式
    tcpwm_pwm_config.cc0MatchMode = CY_TCPWM_PWM_TR_CTRL2_SET;      // CC0匹配时输出置高
    tcpwm_pwm_config.cc1MatchMode = CY_TCPWM_PWM_TR_CTRL2_CLEAR;    // CC1匹配时输出清零
    tcpwm_pwm_config.overflowMode = CY_TCPWM_PWM_TR_CTRL2_CLEAR;    // 溢出时输出清零
    tcpwm_pwm_config.deadTime = PWM_DEAD_TIME;                      // 死区时间，防止上下桥直通
    tcpwm_pwm_config.deadTimeComp = PWM_DEAD_TIME;                  // 死区补偿时间
    tcpwm_pwm_config.runMode = CY_TCPWM_PWM_CONTINUOUS;             // 连续运行模式
    tcpwm_pwm_config.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_1;   // 时钟预分频1
    tcpwm_pwm_config.period = (period - 1);                         // PWM周期值
    tcpwm_pwm_config.compare0 = PWM_TIMER_PERIOD_HALF;              // CC0比较值，中点触发
    tcpwm_pwm_config.compare1 = 0;                                  // CC1比较值
    tcpwm_pwm_config.enableCompare0Swap = true;                     // 使能CC0交换输出
    tcpwm_pwm_config.enableCompare1Swap = true;                     // 使能CC1交换输出
    tcpwm_pwm_config.killMode = CY_TCPWM_PWM_STOP_ON_KILL;          // 故障时停止PWM
    tcpwm_pwm_config.countInputMode = CY_TCPWM_INPUT_LEVEL;         // 计数输入模式
    tcpwm_pwm_config.countInput = 1uL;                              // 计数输入信号
    tcpwm_pwm_config.interruptSources = CY_TCPWM_INT_NONE;          // 不使能中断
    
    // 7. 初始化并启用A/B/C相PWM
    Cy_Tcpwm_Pwm_Init(MOTOR_A_TCPWM_TIMER, &tcpwm_pwm_config);
    Cy_Tcpwm_Pwm_Enable(MOTOR_A_TCPWM_TIMER);    
    Cy_Tcpwm_Pwm_Init(MOTOR_B_TCPWM_TIMER, &tcpwm_pwm_config);
    Cy_Tcpwm_Pwm_Enable(MOTOR_B_TCPWM_TIMER);
    Cy_Tcpwm_Pwm_Init(MOTOR_C_TCPWM_TIMER, &tcpwm_pwm_config);
    Cy_Tcpwm_Pwm_Enable(MOTOR_C_TCPWM_TIMER);
    
    // 8. 初始化T相PWM，用于触发ADC中断
    tcpwm_pwm_config.interruptSources = CY_TCPWM_INT_ON_CC;
    Cy_Tcpwm_Pwm_Init(MOTOR_T_TCPWM_TIMER, &tcpwm_pwm_config);
    Cy_Tcpwm_Pwm_Enable(MOTOR_T_TCPWM_TIMER);
  
    /* ===================== 9. 清零PWM计数器 ===================== */
    /* 说明：
    - PWM时钟为80MHz
    - 使用中心对齐计数，需清零计数器
    - 防止上电计数异常
    - 实际控制周期为0
    */
    *(volatile uint32_t *)(MOTOR_A_TCPWM_TIMER + 0x08) = 0;  // 清零A相PWM计数器，0x08=CNT寄存器
    *(volatile uint32_t *)(MOTOR_B_TCPWM_TIMER + 0x08) = 0;  // 清零B相PWM计数器
    *(volatile uint32_t *)(MOTOR_C_TCPWM_TIMER + 0x08) = 0;  // 清零C相PWM计数器
    *(volatile uint32_t *)(MOTOR_T_TCPWM_TIMER + 0x08) = 0;  // 清零T相PWM计数器

    // 调试打印PWM配置
    lq_printf("\n [PWM] PERIOD=%d, CC0=%d", period - 1, PWM_TIMER_PERIOD_HALF);
}

/*============================================================================
* 函数 foc_adc_init
* 功能：初始化ADC
*          1. 配置ADC时钟
*          2. 初始化ADC模块
*          3. 配置ADC通道5/6/10
*          4. 使能ADC通道
* 参数：无
* 返回：无
* 备注：需在PWM初始化后调用
*============================================================================*/
void foc_adc_init(void)
{
    // 1. ADC时钟配置，160MHz
    Cy_SysClk_PeriphAssignDivider(PCLK_PASS0_CLOCK_SAR0, CY_SYSCLK_DIV_16_BIT, 0u);  
   
    // ADC时钟 = 160MHz /(7+1)=20MHz
    Cy_SysClk_PeriphSetDivider(CY_SYSCLK_DIV_16_BIT, 0u, 7u);  
    Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_16_BIT, 0u);
  
    // 2. ADC模块初始化
    cy_stc_adc_config_t adc_cfg = {
        .preconditionTime = 0u,                  // 预处理时间
        .powerupTime = 0u,                       // 上电时间
        .enableIdlePowerDown = false,            // 空闲掉电
        .msbStretchMode = CY_ADC_MSB_STRETCH_MODE_1CYCLE, // MSB拉伸1周期
        .enableHalfLsbConv = 0u,                 // 半LSB转换
        .sarMuxEnable = true,                    // 使能SAR多路复用
        .adcEnable = true,                       // 使能ADC
        .sarIpEnable = true,                     // 使能SAR IP
    };
    Cy_Adc_Init(PASS0_SAR0, &adc_cfg);
  
    // 3. ADC通道配置
    cy_stc_adc_channel_config_t ch_cfg;  // ADC通道配置结构体
    ch_cfg.channelPriority = 0;                  // 通道优先级0
    ch_cfg.preenptionType = CY_ADC_PREEMPTION_FINISH_RESUME; // 抢占类型：完成后恢复
    ch_cfg.isGroupEnd = true;                    // 组结束标志
    ch_cfg.doneLevel = CY_ADC_DONE_LEVEL_PULSE;  // 完成信号为脉冲
    ch_cfg.portAddress = CY_ADC_PORT_ADDRESS_SARMUX0; // 端口地址SAR MUX0
    ch_cfg.extMuxSelect = 0;                     // 外部MUX选择
    ch_cfg.extMuxEnable = true;                  // 使能外部MUX
    ch_cfg.preconditionMode = CY_ADC_PRECONDITION_MODE_OFF; // 预处理模式关闭
    ch_cfg.overlapDiagMode = CY_ADC_OVERLAP_DIAG_MODE_OFF;   // 重叠诊断关闭
    ch_cfg.sampleTime = FOC_ADC_SAMPLE_TIME;         // 采样时间
    ch_cfg.calibrationValueSelect = CY_ADC_CALIBRATION_VALUE_REGULAR; // 校准值选择
    ch_cfg.postProcessingMode = CY_ADC_POST_PROCESSING_MODE_NONE; // 后处理模式
    ch_cfg.resultAlignment = CY_ADC_RESULT_ALIGNMENT_RIGHT;    // 结果右对齐
    ch_cfg.signExtention = CY_ADC_SIGN_EXTENTION_UNSIGNED;     // 无符号，范围0~4095
    ch_cfg.averageCount = 0;                     // 平均次数
    ch_cfg.rightShift = 0;                       // 右移0位
    ch_cfg.rangeDetectionMode = CY_ADC_RANGE_DETECTION_MODE_INSIDE_RANGE; // 范围检测
    ch_cfg.rangeDetectionLoThreshold = 0x0000;   // 下限阈值0
    ch_cfg.rangeDetectionHiThreshold = 0x0FFF;   // 上限阈值4095
    ch_cfg.triggerSelection = CY_ADC_TRIGGER_OFF;  // 触发选择关闭，使用软件触发
  
    // 4. 初始化通道5，对应AN5
    ch_cfg.pinAddress = CY_ADC_PIN_ADDRESS_AN5;
    Cy_Adc_Channel_Init(&PASS0_SAR0->CH[5], &ch_cfg);
    Cy_Adc_Channel_Enable(&PASS0_SAR0->CH[5]);
  
    // 5. 初始化通道6，对应AN6
    ch_cfg.pinAddress = CY_ADC_PIN_ADDRESS_AN6;
    Cy_Adc_Channel_Init(&PASS0_SAR0->CH[6], &ch_cfg);
    Cy_Adc_Channel_Enable(&PASS0_SAR0->CH[6]);
  
    // 6. 初始化通道10，对应AN10
    ch_cfg.pinAddress = CY_ADC_PIN_ADDRESS_AN10;
    Cy_Adc_Channel_Init(&PASS0_SAR0->CH[10], &ch_cfg);
    Cy_Adc_Channel_Enable(&PASS0_SAR0->CH[10]);
  
    // 调试打印ADC初始化完成
    //lq_printf("\n [ADC] CH5/6/10 初始化完成");
}

/*============================================================================
 * 函数 trigger_router_init
 * 功能：初始化触发路由
 *          配置TCPWM触发源连接到ADC触发输入
 * 参数：无
 * 返回：无
 * 备注：当前未使用硬件触发，使用软件触发ADC
 *============================================================================*/
void trigger_router_init(void)
{
    cy_en_trigmux_status_t status;    
    
    // 连接TCPWM触发源到ADC 5通道
    status = Cy_TrigMux_Connect(
        TRIG_IN_MUX_4_TCPWM_16_TR_OUT050,  // TCPWM触发源
        TRIG_OUT_MUX_6_PASS_GEN_TR_IN5,    // ADC 5通道触发输入
        0, TRIGGER_TYPE_EDGE, 0            // 边沿触发
    );
    // 连接TCPWM触发源到ADC 6通道
    status = Cy_TrigMux_Connect(
        TRIG_IN_MUX_4_TCPWM_16_TR_OUT050,
        TRIG_OUT_MUX_6_PASS_GEN_TR_IN6,
        0, TRIGGER_TYPE_EDGE, 0
    );
    // 连接TCPWM触发源到ADC 10通道
    status = Cy_TrigMux_Connect(
        TRIG_IN_MUX_4_TCPWM_16_TR_OUT050,
        TRIG_OUT_MUX_6_PASS_GEN_TR_IN10,
        0, TRIGGER_TYPE_EDGE, 0
    );
    // 调试打印触发路由状态
    lq_printf("\n [TR] GEN_TR_IN6 status=%d", status);
    lq_printf("\n [TR] 触发路由配置完成");    
}


/*============================================================================
* 函数 foc_pwm_start
* 功能：启动PWM
*          1. 使能PWM时钟
*          2. 清零计数器
*          3. 启动PWM
*          4. 触发软件启动
* 参数：无
* 返回：无
* 备注：需在PWM初始化后调用
*============================================================================*/
void foc_pwm_start(void)
{
    // 1. 清除PWM使能位，bit31=ENABLE使能位
    MOTOR_A_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_B_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_C_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_T_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;    
    
    // 2. 清零PWM计数器
    MOTOR_A_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    MOTOR_B_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    MOTOR_C_TCPWM_TIMER->unCOUNTER.u32Register = 0;
    MOTOR_T_TCPWM_TIMER->unCOUNTER.u32Register = 0;    
    
    // 3. 使能PWM时钟，启动PWM
    __disable_irq();
    MOTOR_A_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    MOTOR_B_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    MOTOR_C_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    MOTOR_T_TCPWM_TIMER->unCTRL.u32Register |= 0x80000000;
    __enable_irq();
  
    // 4. 软件启动PWM，0x10=SW_START
    MOTOR_A_TCPWM_TIMER->unTR_CMD.u32Register = 0x00000010;
    MOTOR_B_TCPWM_TIMER->unTR_CMD.u32Register = 0x00000010;
    MOTOR_C_TCPWM_TIMER->unTR_CMD.u32Register = 0x00000010;
    MOTOR_T_TCPWM_TIMER->unTR_CMD.u32Register = 0x00000010;
  
    // 5. 调试打印PWM启动状态
    lq_printf("\n [PWM] CTRL=0x%08X, COUNTER=%u", 
              MOTOR_T_TCPWM_TIMER->unCTRL.u32Register,
              MOTOR_T_TCPWM_TIMER->unCOUNTER.u32Register);
    lq_printf("\n [PWM] INTR=0x%08X, INTR_MASK=0x%08X", 
              MOTOR_T_TCPWM_TIMER->unINTR.u32Register,
              MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register);
  
    lq_printf("\n [PWM] 启动完成");
}


/*
 * PWM中断安全启动
 * 先启动PWM，再开启中断，避免上电异常
 */

void safe_pwm_interrupt_start(void)
{
  // 1. 初始化PWM周期
  foc_pwm_init((uint32_t)(SOURCE_CLOCK_FRQ / FOC_MAIN_FREQ));

  // 2. 设置占空比为50%初始值
  foc_duty_set(0.5f, 0.5f, 0.5f);

  // 3. 清零电流环和电压环
  foc.current.iq_ref = 0.0f;
  foc.current.id_ref = 0.0f;
  foc.voltage.ud = 0.0f;
  foc.voltage.uq = 0.0f;

  // 4. 启动PWM
  foc_pwm_start();

  // 5. 等待PWM稳定，至少1个周期
  sys_time_delay_us(100);  // 100us > 50us (PWM周期)

  // 6. 初始化中断
  pwm_interrupt_init();

  // 7. 打印中断状态
  uint32_t pwm_intr = MOTOR_T_TCPWM_TIMER->unINTR.u32Register;
  lq_printf("\n [PWM] Interrupt started, INTR=0x%X", pwm_intr);
}

/*============================================================================
* 函数 foc_pwm_stop
* 功能：停止PWM
*          清除A/B/C/T相PWM使能位
* 参数：无
* 返回：无
* 备注：无
*============================================================================*/
void foc_pwm_stop(void)
{
    MOTOR_A_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_B_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_C_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_T_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
}

/*============================================================================
* 函数 foc_duty_set
* 功能：设置PWM占空比
*          1. 占空比限幅在-1.0 ~ 1.0，并通过limitduty限制
*          2. 将占空比转换为CC0/CC1比较值
*          3. 更新PWM比较值，触发SW_UPDATE
* 参数：a_duty/b_duty/c_duty - 占空比，-1.0=100%反向，1.0=100%正向
* 返回：无
* 备注：无
*============================================================================*/
void foc_duty_set(float a_duty, float b_duty, float c_duty)
{
    // 1. 占空比限幅，防止超出PWM范围
    a_duty = fmaxf(-limitduty, fminf(limitduty, a_duty));
    b_duty = fmaxf(-limitduty, fminf(limitduty, b_duty));
    c_duty = fmaxf(-limitduty, fminf(limitduty, c_duty));
  
    // 2. 计算A相CC0/CC1比较值并更新
    uint32_t cc = (uint32_t)(PWM_TIMER_PERIOD_HALF * (1.0f - a_duty));
    MOTOR_A_TCPWM_TIMER->unCC0_BUFF.u32Register = cc;
    MOTOR_A_TCPWM_TIMER->unCC1_BUFF.u32Register = PWM_TIMER_PERIOD - cc;
  
    // 3. 计算B相CC0/CC1比较值并更新
    cc = (uint32_t)(PWM_TIMER_PERIOD_HALF * (1.0f - b_duty));
    MOTOR_B_TCPWM_TIMER->unCC0_BUFF.u32Register = cc;
    MOTOR_B_TCPWM_TIMER->unCC1_BUFF.u32Register = PWM_TIMER_PERIOD - cc;
  
    // 4. 计算C相CC0/CC1比较值并更新
    cc = (uint32_t)(PWM_TIMER_PERIOD_HALF * (1.0f - c_duty));
    MOTOR_C_TCPWM_TIMER->unCC0_BUFF.u32Register = cc;
    MOTOR_C_TCPWM_TIMER->unCC1_BUFF.u32Register = PWM_TIMER_PERIOD - cc;
  
    // 5. 更新PWM比较值，触发SW_UPDATE
    MOTOR_A_TCPWM_TIMER->unTR_CMD.u32Register |= 1u;
    MOTOR_B_TCPWM_TIMER->unTR_CMD.u32Register |= 1u;
    MOTOR_C_TCPWM_TIMER->unTR_CMD.u32Register |= 1u;
}

/*============================================================================
* 函数 foc_pwm_disable
* 功能：禁用PWM，同时关闭ADC触发和PWM输出
*          1. 关闭PWM中断
*          2. 停止PWM输出
*          3. 清除中断标志
*          4. 设置PWM为50%占空比，防止异常
*          5. 延迟等待稳定
* 参数：无
* 返回：无
* 备注：用于安全停止PWM
*============================================================================*/
void foc_pwm_disable(void)
{
    // 1. 关闭PWM中断
    NVIC_DisableIRQ(CPUIntIdx2_IRQn);
    MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register = 0;
  
    // 2. 停止PWM输出
    MOTOR_A_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_B_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_C_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
    MOTOR_T_TCPWM_TIMER->unCTRL.u32Register &= ~0x80000000;
  
    // 3. 清除中断标志
    MOTOR_T_TCPWM_TIMER->unINTR.u32Register = 0x07;
  
    // 4. 设置PWM为50%占空比，防止上下桥直通
    uint16_t half = 4000;
    MOTOR_A_TCPWM_TIMER->unCC0.u32Register = half;
    MOTOR_A_TCPWM_TIMER->unCC1.u32Register = PWM_TIMER_PERIOD - half;
    MOTOR_B_TCPWM_TIMER->unCC0.u32Register = half;
    MOTOR_B_TCPWM_TIMER->unCC1.u32Register = PWM_TIMER_PERIOD - half;
    MOTOR_C_TCPWM_TIMER->unCC0.u32Register = half;
    MOTOR_C_TCPWM_TIMER->unCC1.u32Register = PWM_TIMER_PERIOD - half;
    MOTOR_T_TCPWM_TIMER->unCC0.u32Register = half;
  
    // 5. 延迟等待稳定
    Cy_SysTick_DelayInUs(100);
  
    lq_printf("\n [PWM] 已关闭");
}

/*============================================================================
* 函数 foc_pwm_enable
* 功能：使能PWM，同时开启ADC触发和PWM输出
*          1. 设置初始占空比50%
*          2. 清除中断标志
*          3. 使能PWM中断
*          4. 启动PWM计数器
* 参数：无
* 返回：无
* 备注：用于安全启动PWM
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
  
    // 3. 使能PWM中断，使能CC0匹配中断
    MOTOR_T_TCPWM_TIMER->unINTR_MASK.u32Register = 0x02;
    NVIC_ClearPendingIRQ(CPUIntIdx2_IRQn);
    NVIC_EnableIRQ(CPUIntIdx2_IRQn);
  
    // 4. 启动PWM计数器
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
  
    // 5. 软件启动PWM
    MOTOR_A_TCPWM_TIMER->unTR_CMD.u32Register = 0x10;
    MOTOR_B_TCPWM_TIMER->unTR_CMD.u32Register = 0x10;
    MOTOR_C_TCPWM_TIMER->unTR_CMD.u32Register = 0x10;
    MOTOR_T_TCPWM_TIMER->unTR_CMD.u32Register = 0x10;
    
    lq_printf("\n [PWM] 已使能");
}

/*============================================================================
* 函数 foc_adc_sw_trigger
* 功能：软件触发ADC采样
*          触发通道5/6/10采样
* 参数：无
* 返回：无
* 备注：无
*============================================================================*/
void foc_adc_sw_trigger(void)
{
    // 软件触发ADC采样通道
    PASS0_SAR0->CH[6].unTR_CMD.u32Register = 0x01;
    PASS0_SAR0->CH[5].unTR_CMD.u32Register = 0x01;
    PASS0_SAR0->CH[10].unTR_CMD.u32Register = 0x01;
    lq_printf("\n [ADC] 软件触发完成");
}