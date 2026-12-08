/**
******************************************************************************
* @file           : lq_as5047p.c 
* @brief          : CYT2BL3 SPI驱动（适配AS5047P磁编码器）
* @author         : 北京龙邱智能科技有限公司
* @date           : 2026-03-10
* @attention      : 
* 1. 适配CYT2B系列SCB SPI外设，支持双路SPI（SCB3/SCB4）驱动双AS5047P编码器
* 2. 波特率计算：SCB外设时钟 / 过采样倍数（典型配置：40MHz/8=5MHz）
* 3. 通信协议：Motorola SPI，CPOL=0/CPHA=1，MSB先行，16位数据位宽
* 4. AS5047P片选低电平有效，SPI通信速率≤10MHz（推荐8MHz）
******************************************************************************
*/
#include "allheader.h"

/**
* @brief SPI引脚配置结构体
* @note  通用引脚配置模板，运行时动态更新驱动模式/引脚复用功能
*        适配CYT2B GPIO引脚配置规范，所有参数默认值可通过寄存器手册查询
*/
static cy_stc_gpio_pin_config_t SPI_port_pin_cfg =
{
  .outVal = 0ul,           // 初始输出电平：低电平（片选/时钟/数据默认低）
  .driveMode = 0ul,        // 驱动模式：运行时动态更新（输入=高阻，输出=强驱）
  .hsiom = HSIOM_SEL_GPIO, // 引脚复用：运行时绑定SPI功能（默认GPIO，避免误触发）
  .intEdge = 0ul,          // 中断触发沿：禁用（SPI通信无需GPIO中断）
  .intMask = 0ul,          // 中断掩码：禁用
  .vtrip = 0ul,            // 电压阈值：默认（CMOS电平）
  .slewRate = 0ul,         // 压摆率：默认（低速，降低EMI）
  .driveSel = 0ul,         // 驱动能力：默认2mA（SPI通信足够）
};

/**
* @brief SCB SPI核心配置结构体
* @note  适配AS5047P编码器的SPI通信参数，主模式配置
*/
static const cy_stc_scb_spi_config_t SCB_SPI_cfg =
{
  .spiMode = CY_SCB_SPI_MASTER,        /*** 工作模式：SPI主设备（MCU为主，编码器为从） ***/
  .subMode = CY_SCB_SPI_MOTOROLA,      /*** 通信子模式：Motorola标准SPI（AS5047P兼容） ***/
  .sclkMode = CY_SCB_SPI_CPHA1_CPOL0,  /*** 时钟极性/相位：
  - CPOL=0：SCLK空闲时低电平
  - CPHA=1：第二个时钟沿采样（AS5047P推荐）
  注：代码注释"CPHA=0"为笔误，实际是CPHA=1 ***/
  .oversample = SCB_SPI_OVERSAMPLING,  /*** 过采样倍数：
  波特率 = SCB外设时钟 / 过采样倍数
  典型值8，对应5MHz波特率（40MHz/8） ***/
  .rxDataWidth = 16ul,                 /*** 接收数据宽度：16位（AS5047P通信位宽） ***/
  .txDataWidth = 16ul,                 /*** 发送数据宽度：16位（与接收位宽一致） ***/
  .enableMsbFirst = true,              /*** 数据传输顺序：MSB先行（AS5047P强制要求） ***/
  .enableFreeRunSclk = false,          /*** 时钟模式：仅传输时产生SCLK（避免无效时钟干扰） ***/
  .enableInputFilter = false,          /*** 输入滤波：禁用（5MHz波特率下无需滤波） ***/
  .enableMisoLateSample = true,        /*** MISO延迟采样：使能（半个时钟周期采样，提升稳定性） ***/
  .enableTransferSeperation = true,    /*** 传输分隔：使能（每次传输后释放SS，兼容多从机） ***/
  .ssPolarity0 = false,                /*** SS0极性：低电平有效（AS5047P片选低有效） ***/
  .ssPolarity1 = false,                /*** SS1极性：低电平有效（预留，未使用） ***/
  .ssPolarity2 = false,                /*** SS2极性：低电平有效（预留，未使用） ***/
  .ssPolarity3 = false,                /*** SS3极性：低电平有效（预留，未使用） ***/
  .enableWakeFromSleep = false,        /*** 休眠唤醒：禁用（编码器通信无需低功耗唤醒） ***/
  .rxFifoTriggerLevel = 1ul,           /*** RX FIFO触发阈值：1个数据（接收到即处理） ***/
  .rxFifoIntEnableMask = 1ul,          /*** RX FIFO中断掩码：使能（轮询方式未用到，预留） ***/
  .txFifoTriggerLevel = 0ul,           /*** TX FIFO触发阈值：0个数据（无数据即触发） ***/
  .txFifoIntEnableMask = 0ul,          /*** TX FIFO中断掩码：禁用（轮询方式传输） ***/
  .masterSlaveIntEnableMask = 0ul,     /*** 主从模式中断掩码：禁用 ***/
  .enableSpiDoneInterrupt = false,     /*** SPI完成中断：禁用（轮询等待传输完成） ***/
  .enableSpiBusErrorInterrupt = false, /*** 总线错误中断：禁用（简化逻辑，未处理错误） ***/
};

/**
* @brief 配置24.5位分数分频器（SCB SPI外设时钟）
* @param targetFreq  目标频率（SCB外设时钟，如40MHz）
* @param sourceFreq  源时钟频率（如CPU主频96MHz）
* @param divNum      分频器编号（DIVIDER_NO_1）
* @note  分数分频器精度更高，避免整数分频的频率误差，提升SPI通信稳定性
*/
void SetPeripheFracDiv24_5(uint64_t targetFreq, uint64_t sourceFreq, uint8_t divNum)
{
  // 计算分频系数：(源时钟 << 5) / 目标频率 → 24位整数+5位小数
  uint64_t temp = ((uint64_t)sourceFreq << 5ull);
  uint32_t divSetting = (uint32_t)(temp / targetFreq);
  
  // 配置分频器：整数部分=(divSetting>>5)-1，小数部分=divSetting&0x1F
  Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, divNum,
                                 (((divSetting >> 5ul) & 0x00000FFFul) - 1ul),
                                 (divSetting & 0x0000001Ful));
}

/**
* @brief 编码器SPI外设初始化（SCB3/SCB4）
* @note  1. 配置SPI引脚复用、驱动模式
*        2. 初始化SCB3（电机轴编码器）、SCB4（输出轴编码器）
*        3. 使能SPI外设，设置默认从机选择（SS0）
*/
void AS5047P_SCB3_Init(void)
{
  // -------------------------- SCB3 SPI引脚配置（电机轴编码器） --------------------------
  // 分配SCB3外设时钟到分频器DIVIDER_NO_1
  Cy_SysClk_PeriphAssignDivider(PCLK_SCB3_CLOCK, CY_SYSCLK_DIV_24_5_BIT, DIVIDER_NO_1);  
  
  // 配置24.5位分频器，生成SCB外设时钟（如96MHz→40MHz）
  SetPeripheFracDiv24_5(SCB_SPI_CLOCK_FREQ, SOURCE_CLOCK_FRQ, DIVIDER_NO_1);
  Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_24_5_BIT, 1u); // 使能分频器
  
  // SCB3 MISO（P13_0）：输入，高阻模式
  SPI_port_pin_cfg.driveMode = CY_GPIO_DM_HIGHZ;
  SPI_port_pin_cfg.hsiom = P13_0_SCB3_SPI_MISO;
  Cy_GPIO_Pin_Init(GPIO_PRT13, 0, &SPI_port_pin_cfg);
  
  // SCB3 MOSI（P13_1）：输出，强驱模式（输入禁用）
  SPI_port_pin_cfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
  SPI_port_pin_cfg.hsiom = P13_1_SCB3_SPI_MOSI;
  Cy_GPIO_Pin_Init(GPIO_PRT13, 1, &SPI_port_pin_cfg);
  
  // SCB3 SCLK（P13_2）：输出，强驱模式（输入禁用）
  SPI_port_pin_cfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
  SPI_port_pin_cfg.hsiom = P13_2_SCB3_SPI_CLK;
  Cy_GPIO_Pin_Init(GPIO_PRT13, 2, &SPI_port_pin_cfg);
  
  // SCB3 SS0（P13_3）：输出，强驱模式（输入禁用）
  SPI_port_pin_cfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
  SPI_port_pin_cfg.hsiom = P13_3_SCB3_SPI_SELECT0;
  Cy_GPIO_Pin_Init(GPIO_PRT13, 3, &SPI_port_pin_cfg);    
  
  // -------------------------- SPI外设初始化 --------------------------
  Cy_SCB_SPI_DeInit(SCB3);
  Cy_SCB_SPI_Init(SCB3, &SCB_SPI_cfg, NULL); // 初始化SCB3  
  Cy_SCB_SPI_SetActiveSlaveSelect(SCB3, 0ul); // SCB3默认选择SS0  
  Cy_SCB_SPI_Enable(SCB3); // 使能SCB3 SPI  
}

void AS5047P_SCB4_Init(void)
{
  // -------------------------- SCB4 SPI引脚配置（电机轴编码器） --------------------------
  // 分配SCB4外设时钟到分频器DIVIDER_NO_1  
  Cy_SysClk_PeriphAssignDivider(PCLK_SCB4_CLOCK, CY_SYSCLK_DIV_24_5_BIT, DIVIDER_NO_1);
  
  // 配置24.5位分频器，生成SCB外设时钟（如96MHz→40MHz）
  SetPeripheFracDiv24_5(SCB_SPI_CLOCK_FREQ, SOURCE_CLOCK_FRQ, DIVIDER_NO_1);
  Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_24_5_BIT, 1u); // 使能分频器
    
  // -------------------------- SCB4 SPI引脚配置（输出轴编码器） --------------------------
  // SCB4 MISO（P6_0）：输入，高阻模式
  SPI_port_pin_cfg.driveMode = CY_GPIO_DM_HIGHZ;
  SPI_port_pin_cfg.hsiom = P6_0_SCB4_SPI_MISO;
  Cy_GPIO_Pin_Init(GPIO_PRT6, 0, &SPI_port_pin_cfg);
  
  // SCB4 MOSI（P6_1）：输出，强驱模式（输入禁用）
  SPI_port_pin_cfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
  SPI_port_pin_cfg.hsiom = P6_1_SCB4_SPI_MOSI;
  Cy_GPIO_Pin_Init(GPIO_PRT6, 1, &SPI_port_pin_cfg);
  
  // SCB4 SCLK（P6_2）：输出，强驱模式（输入禁用）
  SPI_port_pin_cfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
  SPI_port_pin_cfg.hsiom = P6_2_SCB4_SPI_CLK;
  Cy_GPIO_Pin_Init(GPIO_PRT6, 2, &SPI_port_pin_cfg);
  
  // SCB4 SS0（P6_3）：输出，强驱模式（输入禁用）
  SPI_port_pin_cfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
  SPI_port_pin_cfg.hsiom = P6_3_SCB4_SPI_SELECT0;
  Cy_GPIO_Pin_Init(GPIO_PRT6, 3, &SPI_port_pin_cfg);
  
  // -------------------------- SPI外设初始化 --------------------------  
  Cy_SCB_SPI_DeInit(SCB4);  
  Cy_SCB_SPI_Init(SCB4, &SCB_SPI_cfg, NULL); // 初始化SCB4   
  Cy_SCB_SPI_SetActiveSlaveSelect(SCB4, 0ul); // SCB4默认选择SS0  
  Cy_SCB_SPI_Enable(SCB4); // 使能SCB4 SPI
}


/**
* @brief 读取SCB3对应编码器数据（电机轴--单片机背面那个磁编）
* @param addr  读取地址（AS5047P寄存器地址，如0x3FFF读取角度）
* @retval uint16_t 读取到的16位数据（高14位为有效角度，低2位为状态）
* @note   AS5047P通信流程：先写地址→清空FIFO→写空数据→读取返回值
*/
uint16_t as5047p_scb3_read_data(uint16_t addr)
{
  // 第一步：发送读取地址（触发编码器返回对应数据）
  Cy_SCB_WriteTxFifo(SCB3, addr);
  // 等待TX传输完成 + RX接收到数据
  while (Cy_SCB_IsTxComplete(SCB3) == 0)
    while (Cy_SCB_SPI_GetNumInRxFifo(SCB3) == 0)
      ;
  Cy_SCB_SPI_ClearRxFifo(SCB3); // 清空RX FIFO（地址传输的返回值无效）
  
  // 第二步：发送空数据，读取编码器有效数据
  Cy_SCB_WriteTxFifo(SCB3, 0);
  // 等待TX传输完成 + RX接收到数据
  while (Cy_SCB_IsTxComplete(SCB3) == 0)
    while (Cy_SCB_SPI_GetNumInRxFifo(SCB3) == 0)
      ;
  // 返回读取到的16位数据（AS5047P角度数据在高14位）
  return (uint16_t)(SCB3->unRX_FIFO_RD.u32Register);
}

/**
* @brief 读取SCB4对应编码器数据（输出轴--另外一个磁编）
* @param addr  读取地址（AS5047P寄存器地址）
* @retval uint16_t 读取到的16位数据
* @note   逻辑与encoder_spi_read_data一致，仅外设为SCB4，适配安装位置差异
*/
uint16_t as5047p_scb4_read_data(uint16_t addr)
{
  // 第一步：发送读取地址
  Cy_SCB_WriteTxFifo(SCB4, addr);
  // 等待TX传输完成 + RX接收到数据
  while (Cy_SCB_IsTxComplete(SCB4) == 0)
    while (Cy_SCB_SPI_GetNumInRxFifo(SCB4) == 0)
      ;
  Cy_SCB_SPI_ClearRxFifo(SCB4); // 清空无效返回值
  
  // 第二步：发送空数据，读取有效数据
  Cy_SCB_WriteTxFifo(SCB4, 0);
  while (Cy_SCB_IsTxComplete(SCB4) == 0) // 等待TX传输完成
    ;
  while (Cy_SCB_SPI_GetNumInRxFifo(SCB4) == 0) // 等待RX接收到数据
    ;
  // 返回读取到的16位数据
  return (uint16_t)(SCB4->unRX_FIFO_RD.u32Register);
}

/**
 * @brief 获取出轴角度（rad）
 * @return 出轴累积角度
 */
float get_output_shaft_angle(void)
{
  static float last_angle = 0.0f;
  static uint32_t total_turns = 0;
  float current_angle;
  float angle_diff;
  uint16_t raw_data;
  
  // 读取出轴编码器
  raw_data = as5047p_scb4_read_data(0xFFFF) & 0x3FFF;
  
  // 转换为弧度（14位：0-16383 对应 0-2π）
  current_angle = (float)raw_data / 16384.0f * 6.283185307f;
  
  // 检测过零点（计算圈数）
  angle_diff = current_angle - last_angle;
  
  if (angle_diff > 3.14f)  // 正向过零（跳变 > π）
  {
    total_turns--;
  }
  else if (angle_diff < -3.14f)  // 负向过零（跳变 < -π）
  {
    total_turns++;
  }
  
  // 计算累积角度
  float cum_angle = current_angle + total_turns * 6.283185307f;
  
  // 保存当前值
  last_angle = current_angle;
  
  return cum_angle;
}


    // 读取编码器原始数据，打印调试信息
//  lq_printf("\n [Encoder]: MotorShaft=%05d,OUT=%05d! ",
//           as5047p_scb3_read_data(0xFFFF) & 0x3fff,
//           as5047p_scb4_read_data(0xFFFF) & 0x3fff);

