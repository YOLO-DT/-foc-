/**
******************************************************************************
* @file           : lq_adc.c 
* @brief          : 龙邱CYT2BL3系列ADC驱动（SAR ADC）
* @author         : 北京龙邱智能科技有限公司
* @date           : 2026-03-10
* @attention      : 
*                   1. 适配CYT2BL3 PASS SAR ADC（SAR0/1/2）
*                   2. 支持12位分辨率，软件触发，轮询读取
*                   3. 单例模式初始化时钟，避免重复配置
******************************************************************************
*/
#include "allheader.h"

/*============================================================================
* ADC硬件配置参数（根据硬件电路调整）
*============================================================================*/
#define ADC_CLK               PCLK_PASS0_CLOCK_SAR0 // ADC时钟源：PASS0_SAR0外设时钟
#define ADC_DIVIDER_IDX       0u                    // 16位分频器索引：第0组分频器
#define ADC_DIVIDER_VAL       5u                    // 分频系数：输入时钟/5 = ADC工作时钟
#define ADC_SAMPLE_TIME       60u                   // 采样时间：60个ADC时钟周期（平衡速度与精度）

#define ADC_INSTANCE_COUNT    3u                    // ADC实例数量（SAR0/1/2）
#define ADC_RESOLUTION        4095u                 // 12位ADC最大值（0-4095，对应0~Vref）

/*============================================================================
* ADC实例映射表（硬件寄存器地址映射）
*============================================================================*/
static volatile stc_PASS_SAR_t *const adc_instance_table[ADC_INSTANCE_COUNT] =
{
  PASS0_SAR0, /* 索引0: ADC0 - 负责电机电流检测（高优先级） */
  PASS0_SAR1, /* 索引1: ADC1 - 负责母线/采样电阻电压采样 */
  PASS0_SAR2  /* 索引2: ADC2 - 负责温度/霍尔等传感器采集 */
};

/*============================================================================
* 全局状态变量（单例模式控制）
*============================================================================*/
static bool g_clock_initialized = false; // ADC时钟初始化标志（false=未初始化，true=已初始化）

/**
* @brief 解析统一ADC通道编号
* @details 将组合的通道编号（ADC编号+通道号）解析为具体的SAR实例和通道号
*          统一通道格式：高8位=ADC编号(0-2)，低8位=通道号(0-15)
* 
* @param unified_ch  组合的ADC通道编号（如0x0005=ADC0_CH5，0x0104=ADC1_CH4）
* @param p_sar       输出参数：指向对应SAR实例的指针（PASS0_SAR0/1/2）
* @param p_ch_num    输出参数：具体的ADC通道号（0-15）
* 
* @retval true  解析成功（有效通道）
* @retval false 解析失败（无效ADC编号）
* 
* @note 防御性编程：
*       - 检查ADC编号是否超出实例数量
*       - 输出参数通过指针返回，避免全局变量依赖
*/
__attribute__((always_inline)) static inline bool parse_unified_channel(adc_unified_ch_enum unified_ch,
                                                                        volatile stc_PASS_SAR_t **p_sar,
                                                                        uint8_t *p_ch_num)
{
  // 拆分高8位（ADC编号）和低8位（通道号）
  uint8_t adc_num = (uint8_t)(unified_ch >> 8);
  uint8_t ch_num = (uint8_t)(unified_ch & 0xFF);
  
  // 检查ADC编号有效性
  if (adc_num >= ADC_INSTANCE_COUNT)
  {
    return false; /* 无效ADC编号（超出0-2范围），返回失败 */
  }
  
  // 赋值输出参数
  *p_sar = adc_instance_table[adc_num];
  *p_ch_num = ch_num;
  
  return true; 
}

/**
* @brief ADC时钟初始化函数（单例模式）
* @details 功能说明：
*         - 使用静态全局变量g_clock_initialized实现"只执行一次"逻辑
*         - 配置16位分频器，将系统外设时钟分频5倍后提供给ADC
*         - 分频计算：输入时钟频率 / 5 = ADC工作时钟频率
*         - ADC推荐工作时钟：1-20MHz（分频后满足噪声/速度平衡）
* 
* @note 设计模式：单例模式（懒加载）
*       - 首次调用：完整配置时钟并标记为已初始化
*       - 后续调用：检查标志位，直接返回（避免重复配置）
*       - 多通道初始化场景下可节省99%的时钟配置时间
* 
* @example 时间线示例：
*       - 第一次调用adc_init2(ADC0_CH5) → 配置时钟（耗时~10us）
*       - 第二次调用adc_init2(ADC1_CH4) → 直接返回（耗时~0us）
*       - 第三次调用adc_init2(ADC2_CH0) → 直接返回（耗时~0us）
* 
* @note 硬件约束：
*       - CYT2BL3的16位分频器支持1-65535分频
*       - 分频器使能后立即生效，无需额外等待
*/
static void adc_clock_init(void)
{
  /* 单例模式检查：已初始化则直接返回 */
  if (g_clock_initialized)
  {
    return;  /* 去重优化：避免重复配置时钟寄存器 */
  }
  
  /* 步骤1：分配时钟源到16位分频器0 */
  // 将PASS0_SAR0的时钟连接到第0组16位分频器输入
  Cy_SysClk_PeriphAssignDivider(ADC_CLK, CY_SYSCLK_DIV_16_BIT, ADC_DIVIDER_IDX);
  
  /* 步骤2：配置分频系数为5 */
  // 分频系数=5 → 输入时钟/5 = ADC工作时钟（降低ADC噪声，提高采样稳定性）
  Cy_SysClk_PeriphSetDivider(CY_SYSCLK_DIV_16_BIT, ADC_DIVIDER_IDX, ADC_DIVIDER_VAL);
  
  /* 步骤3：使能分频器，时钟配置生效 */
  Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_16_BIT, ADC_DIVIDER_IDX);
  
  /* 步骤4：标记时钟已初始化，后续调用跳过配置 */
  g_clock_initialized = true;
}

/**
* @brief ADC通道初始化函数（支持统一通道编号）
* @details 初始化指定的ADC通道，包含时钟配置、寄存器复位、参数配置
*          采用"按需初始化"策略：仅初始化使用的通道，节省资源
* 
* @param unified_ch  组合的ADC通道编号（如0x0005=ADC0_CH5）
* 
* @retval 无
* 
* @note 初始化流程：
*       1. 解析通道编号 → 2. 初始化时钟（单例） → 3. 复位通道 → 4. 配置全局参数 → 
*       5. 配置通道参数 → 6. 使能通道 → 7. 触发首次转换
* 
* @note 关键配置说明：
*       - 触发方式：软件触发（手动控制采样时机）
*       - 采样时间：60个ADC时钟（足够的采样保持时间，提高精度）
*       - 结果格式：12位无符号，右对齐（0-4095对应0~Vref）
*       - 中断：全部禁用（轮询读取，降低中断开销）
*/
void adc_init2(adc_unified_ch_enum unified_ch)
{
  volatile stc_PASS_SAR_t *sar;  // 指向SAR实例的指针
  uint8_t ch_num;                // 具体的通道号
  
  /* 步骤1：解析通道编号（无效通道直接返回） */
  if (!parse_unified_channel(unified_ch, &sar, &ch_num))
  {
    return;
  }
  
  /* 步骤2：初始化ADC时钟（单例模式，仅首次执行） */
  adc_clock_init();
  
  /* 步骤3：复位通道配置（清除原有配置，避免脏数据） */
  Cy_Adc_Channel_DeInit(&sar->CH[ch_num]);
  
  /* 步骤4：配置ADC全局参数（外设级配置，影响整个SAR实例） */
  const cy_stc_adc_config_t adcConfig =
  {
    .preconditionTime = 0u,                           /* 预条件时间：关闭（减少初始化延迟） */
    .powerupTime = 0u,                                /* 上电时间：关闭（假设外设已上电） */
    .enableIdlePowerDown = false,                     /* 空闲时不掉电（保持快速响应） */
    .msbStretchMode = CY_ADC_MSB_STRETCH_MODE_1CYCLE, /* MSB拉伸：1个周期（标准模式） */
    .enableHalfLsbConv = 0u,                          /* 禁用半LSB转换（12位标准精度） */
    .sarMuxEnable = true,                             /* 使能SAR多路复用器（支持多通道切换） */
    .adcEnable = true,                                /* 使能ADC外设核心 */
    .sarIpEnable = true,                              /* 使能SAR IP核（功能使能） */
  };
  
  /* 步骤5：配置ADC通道参数（通道级配置，仅影响当前通道） */
  const cy_stc_adc_channel_config_t adcChannelConfig =
  {
    /* 触发和优先级配置 */
    .triggerSelection = CY_ADC_TRIGGER_OFF,            /* 触发方式：软件触发（手动START位触发） */
    .channelPriority = 0,                              /* 通道优先级：0（最高优先级） */
    .preenptionType = CY_ADC_PREEMPTION_FINISH_RESUME, /* 抢占类型：完成当前转换后恢复 */
    .isGroupEnd = true,                                /* 组结束标志：当前通道为独立组 */
    .doneLevel = CY_ADC_DONE_LEVEL_PULSE,              /* 完成信号：脉冲形式（单次触发） */
    
    /* 引脚和MUX配置 */
    .pinAddress = (cy_en_adc_pin_address_t)ch_num, /* 引脚地址：对应通道号的硬件引脚 */
    .portAddress = CY_ADC_PORT_ADDRESS_SARMUX0,    /* 端口地址：使用内部SARMUX0 */
    .extMuxSelect = 0,                             /* 外部MUX选择：禁用（仅内部MUX） */
    .extMuxEnable = true,                          /* 使能MUX（通道切换功能） */
    
    /* 采样和诊断配置 */
    .preconditionMode = CY_ADC_PRECONDITION_MODE_OFF, /* 预条件模式：关闭（快速采样） */
    .overlapDiagMode = CY_ADC_OVERLAP_DIAG_MODE_OFF,  /* 重叠诊断：关闭（提高采样速度） */
    .sampleTime = ADC_SAMPLE_TIME,                    /* 采样时间：60个ADC时钟周期 */
    
    /* 校准和后处理配置 */
    .calibrationValueSelect = CY_ADC_CALIBRATION_VALUE_REGULAR, /* 校准值：使用出厂校准值 */
    .postProcessingMode = CY_ADC_POST_PROCESSING_MODE_NONE,     /* 后处理：无（原始数据输出） */
    .resultAlignment = CY_ADC_RESULT_ALIGNMENT_RIGHT,           /* 结果对齐：右对齐（低位有效） */
    .signExtention = CY_ADC_SIGN_EXTENTION_UNSIGNED,            /* 符号扩展：无符号（0-4095） */
    .averageCount = 0,                                          /* 平均次数：0（单次采样） */
    .rightShift = 0,                                            /* 右移位数：0（保留12位精度） */
    
    /* 范围检测配置 */
    .rangeDetectionMode = CY_ADC_RANGE_DETECTION_MODE_INSIDE_RANGE, /* 范围检测：内部范围 */
    .rangeDetectionLoThreshold = 0x0000,                            /* 下限阈值：0 */
    .rangeDetectionHiThreshold = ADC_RESOLUTION,                    /* 上限阈值：4095 */
    
    /* 中断掩码配置（全部禁用，轮询读取） */
    .mask.grpDone = false,      /* 组完成中断：禁用 */
    .mask.grpCancelled = false, /* 组取消中断：禁用 */
    .mask.grpOverflow = false,  /* 组溢出中断：禁用 */
    .mask.chRange = false,      /* 通道范围中断：禁用 */
    .mask.chPulse = false,      /* 通道脉冲中断：禁用 */
    .mask.chOverflow = false,   /* 通道溢出中断：禁用 */
  };
  
  /* 步骤6：应用配置 */
  Cy_Adc_Init(sar, &adcConfig);                              // 初始化SAR实例
  Cy_Adc_Channel_Init(&sar->CH[ch_num], &adcChannelConfig);  // 初始化指定通道
  
  /* 步骤7：使能通道并触发首次转换 */
  Cy_Adc_Channel_Enable(&sar->CH[ch_num]); // 使能通道
  Cy_Adc_Channel_SoftwareTrigger(&sar->CH[ch_num]); // 触发首次转换
}

/**
* @brief 读取ADC原始值（12位无符号）
* @details 软件触发ADC转换，轮询等待完成，返回原始采样值
*          转换流程：触发转换 → 等待BUSY位清零 → 读取结果寄存器
* 
* @param unified_ch  组合的ADC通道编号（如0x0005=ADC0_CH5）
* 
* @retval uint16_t  ADC原始值（0-4095），无效通道返回0
* 
* @note 实时性说明：
*       - 轮询等待转换完成，阻塞式读取
*       - 转换时间 = 采样时间(60) + 转换时间(12) = 72个ADC时钟周期
*       - 若ADC时钟=20MHz，单次转换耗时≈3.6us
*/
uint16_t read_adc_value(adc_unified_ch_enum unified_ch)
{
  volatile stc_PASS_SAR_t *sar;
  uint8_t ch_num;
  
  /* 解析通道编号（无效通道返回0） */
  if (!parse_unified_channel(unified_ch, &sar, &ch_num))
  {
    return 0; /* 无效通道，返回0 */
  }
  
  /* 软件触发ADC转换（置位START位） */
  sar->CH[ch_num].unTR_CMD.stcField.u1START = 1ul;
  
  /* 轮询等待转换完成（BUSY位清零） */
  while (sar->unSTATUS.stcField.u1BUSY)
  {
  }
  
  /* 读取并返回转换结果（12位无符号值） */
  return sar->CH[ch_num].unRESULT.stcField.u16RESULT;
}

/**
* @brief 读取ADC电压值（浮点型）
* @details 将ADC原始值转换为实际电压值，支持参考电压和分压比配置
*          计算公式：电压 = (ADC值 * 参考电压 * 分压比) / 4095
* 
* @param unified_ch  组合的ADC通道编号
* @param vref        ADC参考电压（单位：V，如3.3V）
* @param div_ratio   分压比（如分压电路10:1则为10.0f）
* 
* @retval float  实际电压值（单位：V）
* 
* @note 精度说明：
*       - 浮点运算存在微小精度损失
*       - 适合对精度要求不高的场景（如显示、监控）
*/
float read_adc_voltage(adc_unified_ch_enum unified_ch, float vref, float div_ratio)
{
  uint16_t adc_val = read_adc_value(unified_ch);
  
  return ((float)adc_val * vref * div_ratio / 4095.0f);
}

/**
* @brief 读取ADC电压值（定点数）
* @details 整数运算版电压转换，避免浮点运算开销，提高执行效率
*          计算公式：电压 = (ADC值 * 参考电压 * 分压比) / 4095
*          推荐参考电压单位：mV（如3300=3.3V），结果单位：mV
* 
* @param unified_ch  组合的ADC通道编号
* @param vref        ADC参考电压（如3300=3.3V）
* @param div_ratio   分压比（如分压电路10:1则为10）
* 
* @retval uint32_t  实际电压值（单位：mV，需根据输入单位调整）
* 
* @note 性能优化：
*       - 全部使用整数运算，无浮点开销
*       - 适合实时性要求高的场景（如电机控制、闭环调节）
*/
uint32_t read_adc_voltage_fixed(adc_unified_ch_enum unified_ch, uint32_t vref, uint32_t div_ratio)
{
  /* 读取ADC原始值（调用优化后的read_adc_value函数） */
  uint16_t adc_val = read_adc_value(unified_ch);
  
  return ((uint32_t)adc_val * vref * div_ratio / ADC_RESOLUTION);
}

/**
* @brief 读取电池电压（校准版）
* @details 读取电池电压ADC值并进行校准，返回校准后的电压值
*          校准公式：校准值 = 原始值 * 43 / 50（硬件校准系数）
* 
* @retval uint16_t  校准后的电池电压值（单位：0.01V，如320=3.20V）
* 
* @note 硬件适配：
*       - 43/50为特定硬件的校准系数，需根据实际电路调整
*       - 返回值单位为0.01V，便于整数处理和显示
*/
uint16_t read_bat_vol(void)
{
  uint16_t res = 0;
  
  res = read_adc_value(BAT_VOL_ADC_CH);
  
  /* 硬件校准：乘以43/50（整数运算，避免浮点） */
  res = (uint16_t)((float)res * 43 / 50);
  
  return res; /* 返回校准后的电池电压值（单位：0.01V） */
}

/**
* @brief 读取电机电流（占位函数）
* @details 预留电机电流检测接口，待实现
* 
* @param current_1  输出参数：电流1值（单位：A）
* @param current_2  输出参数：电流2值（单位：A）
* 
* @retval uint16_t  状态码（0=成功，非0=失败）
* 
* @note 待实现功能：
*       - 电流采样电路校准
*       - 差分采样处理
*       - 零点漂移补偿
*/
uint16_t adc_get_current(float* current_1 , float* current_2)
{
  return 0;
}