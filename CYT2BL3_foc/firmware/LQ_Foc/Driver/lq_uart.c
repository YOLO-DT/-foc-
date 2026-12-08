
/******************************************************************************
* @file    lq_uart_printf.h
* @brief   UART外设底层初始化（GPIO/时钟/中断）
* @author  北京龙邱智能科技有限公司 chiusir
 * @note   1. GPIO配置：TX推挽输出，RX高阻输入
 *         2. 时钟配置：80MHz源时钟分频得到921600波特率
 *         3. 中断配置：绑定SCB5中断到CPUIntIdx1，注册中断服务函数
* @version 1.1
* @date    2026.03.22
******************************************************************************/

#include "allheader.h"




/**
 * @brief UART接收中断掩码
 * @note  使能关键接收中断，屏蔽非必要中断
 */
#define E_UART_RX_INTR_FACTER     (                              \
CY_SCB_UART_RX_TRIGGER      |   /* 接收FIFO触发中断 */   \
  /*CY_SCB_UART_RX_NOT_EMPTY    | */\
    /*CY_SCB_UART_RX_FULL         | */\
      CY_SCB_UART_RX_OVERFLOW     |   /* 接收溢出中断 */   \
        CY_SCB_UART_RX_UNDERFLOW    |   /* 接收下溢中断 */   \
          CY_SCB_UART_RX_ERR_FRAME    |   /* 帧错误中断 */   \
            CY_SCB_UART_RX_ERR_PARITY   |   /* 奇偶校验错误中断 */   \
              CY_SCB_UART_RX_BREAK_DETECT |   /* 断点检测中断 */   \
                0                               \
                  )

/**
 * @brief UART发送中断掩码
 * @note  使能关键发送中断，屏蔽非必要中断
 */
#define E_UART_TX_INTR_FACTER     (                              \
CY_SCB_UART_TX_TRIGGER      |   /* 发送FIFO触发中断 */   \
  /*CY_SCB_UART_TX_NOT_FULL     | */\
    /*CY_SCB_UART_TX_EMPTY        | */\
      CY_SCB_UART_TX_OVERFLOW     |   /* 发送溢出中断 */   \
        /*CY_SCB_UART_TX_UNDERFLOW    | */\
          CY_SCB_UART_TX_DONE         |   /* 发送完成中断 */   \
            /*CY_SCB_UART_TX_NACK         | */\
              /*CY_SCB_UART_TX_ARB_LOST     | */\
                0                               \
                  )

/************************** 函数声明 **************************/
/* Local Functions Declaration：本地函数声明 */
void Peripheral_Initialization(uint32_t baud);  // 外设初始化（GPIO/时钟/中断）
void Scb_UART_IntrISR(void);           // UART中断服务函数
void Scb_UART_Event(uint32_t locEvents);// UART事件处理函数
void Term_Input(void);                 // 终端输入处理函数

/************************** 全局变量 **************************/
/* SCB - UART Configuration：UART配置结构体 */
cy_stc_scb_uart_context_t   g_stc_uart_context;  // UART上下文（PDL库内部使用）

/**
 * @brief UART核心配置结构体
 * @note  标准UART配置：8N1（8位数据位、无校验、1位停止位），中断模式
 */
cy_stc_scb_uart_config_t    g_stc_uart_config = {
  .uartMode                   = CY_SCB_UART_STANDARD,          // UART模式：标准UART
  .oversample                 = 1,                             // 过采样倍数：1（实际在初始化中调整为16）
  .dataWidth                  = 8,                             // 数据位宽度：8位
  .enableMsbFirst             = false,                         // 数据传输顺序：LSB先行
  .stopBits                   = CY_SCB_UART_STOP_BITS_1,       // 停止位：1位
  .parity                     = CY_SCB_UART_PARITY_NONE,       // 奇偶校验：无校验
  .enableInputFilter          = false,                         // 输入滤波：禁用
  .dropOnParityError          = false,                         // 奇偶错误时丢弃数据：禁用
  .dropOnFrameError           = false,                         // 帧错误时丢弃数据：禁用
  .enableMutliProcessorMode   = false,                         // 多处理器模式：禁用
  .receiverAddress            = 0,                             // 接收地址：0（多处理器模式无效）
  .receiverAddressMask        = 0,                             // 接收地址掩码：0
  .acceptAddrInFifo           = false,                         // FIFO中接收地址：禁用
  .irdaInvertRx               = false,                         // IRDA反转RX：禁用
  .irdaEnableLowPowerReceiver = false,                         // IRDA低功耗接收：禁用
  .smartCardRetryOnNack       = false,                         // 智能卡NACK重试：禁用
  .enableCts                  = false,                         // CTS流控：禁用
  .ctsPolarity                = CY_SCB_UART_ACTIVE_LOW,        // CTS极性：低电平有效（禁用）
  .rtsRxFifoLevel             = 0,                             // RTS触发FIFO级别：0（禁用）
  .rtsPolarity                = CY_SCB_UART_ACTIVE_LOW,        // RTS极性：低电平有效（禁用）
  .breakWidth                 = 0,                             // 断点宽度：0
  .rxFifoTriggerLevel         = 0,                             // 接收FIFO触发级别：0
  .rxFifoIntEnableMask        = E_UART_RX_INTR_FACTER,         // 接收中断掩码：使用预定义配置
  .txFifoTriggerLevel         = 0,                             // 发送FIFO触发级别：0
  .txFifoIntEnableMask        = E_UART_TX_INTR_FACTER          // 发送中断掩码：使用预定义配置
};

/* Local Variables：本地缓冲区变量 */
uint8_t                     g_uart_out_data[128];                       // 终端打印TX缓冲区（128字节）
uint8_t                     g_uart_in_data[128];                        // UART接收临时缓冲区（128字节）
uint8_t                     g_uart_rx_ring[E_UART_RING_BUF_SIZE] = {0}; // UART接收环形缓冲区（512字节）
uint8_t                     g_uart_user_buf[E_UART_USER_BUF_SIZE]={'L','o','n','g','Q','i','u','\n'}; // 用户缓冲区（初始值：LongQiu\n）

//==============================================================================

/**
 * @brief UART初始化入口函数
 * @param baud 波特率（如921600、115200等）
 * @retval 无
 * @note   初始化流程：外设配置 → UART复位/初始化 → 中断使能 → 接收启动
 */
void uart_init(uint32_t baud)
{  
  //=========================================================================
  /* 步骤1：初始化UART相关外设（GPIO/时钟/中断） */
  Peripheral_Initialization(baud);
  
  /* 步骤2：复位并初始化UART外设 */
  Cy_SCB_UART_DeInit(UART_TYPE);                          // 复位UART外设（清除原有配置）
  Cy_SCB_UART_Init(UART_TYPE, &g_stc_uart_config, &g_stc_uart_context); // 初始化UART
  // 注册UART事件回调函数
  Cy_SCB_UART_RegisterCallback(UART_TYPE, (scb_uart_handle_events_t)Scb_UART_Event, &g_stc_uart_context);
  // 启动UART接收环形缓冲区
  Cy_SCB_UART_StartRingBuffer(UART_TYPE, (void *)g_uart_rx_ring, E_UART_RING_BUF_SIZE, &g_stc_uart_context);
  Cy_SCB_UART_Enable(UART_TYPE);                          // 使能UART外设
  
  /* 步骤3：使能UART中断（NVIC级） */
  NVIC_EnableIRQ(CPUIntIdx1_IRQn);
  
  /* 步骤4：启动UART接收（阈值8字节） */
  /* UART Echo Test (High-Level)                                            */
  /* (3) Interrupt & Receive by threshold byte unit (E_UART_RECV_THRESHOLD) */
  Cy_SCB_UART_Receive(UART_TYPE, g_uart_in_data, E_UART_RECV_THRESHOLD, &g_stc_uart_context);    
}

//=============================================================================

/**
 * @brief UART外设底层初始化（GPIO/时钟/中断）
 * @param baud 波特率（如921600、115200等）
 * @retval 无
 * @note   1. GPIO配置：TX推挽输出，RX高阻输入
 *         2. 时钟配置：根据传入的波特率自动计算分频系数
 *         3. 中断配置：绑定SCB5中断到CPUIntIdx1，注册中断服务函数
 */
void Peripheral_Initialization(uint32_t baud)
{
  cy_stc_gpio_pin_config_t    stc_port_pin_cfg_uart = {0};  // UART引脚配置结构体
  cy_stc_sysint_irq_t         stc_sysint_irq_cfg_uart;      // UART中断配置结构体
  
  /*-----------------------------*/
  /* 步骤1：UART引脚配置 */
  /*-----------------------------*/
  
  /* P7.0 -> scb[5].uart_rx：RX引脚配置为高阻输入 */
  stc_port_pin_cfg_uart.driveMode = CY_GPIO_DM_HIGHZ;
  stc_port_pin_cfg_uart.hsiom     = UART_RX_PIN_MUX;
  Cy_GPIO_Pin_Init(UART_RX_PORT, UART_RX_PIN, &stc_port_pin_cfg_uart);
  
  /* P7.1 -> scb[5].uart_tx：TX引脚配置为推挽输出 */
  stc_port_pin_cfg_uart.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
  stc_port_pin_cfg_uart.hsiom     = UART_TX_PIN_MUX;
  Cy_GPIO_Pin_Init(UART_TX_PORT, UART_TX_PIN, &stc_port_pin_cfg_uart);
  
  /*-----------------------------*/
  /* 步骤2：UART时钟配置 */
  /*-----------------------------*/
  
  /* 分配24.5位分数分频器给UART外设时钟 */
  Cy_SysClk_PeriphAssignDivider(UART_PCLK, CY_SYSCLK_DIV_24_5_BIT, 0u);
  
  /* 设置分频系数（根据当前核心时钟频率和传入的波特率自动适配） */
  uint32_t cpuFreq = SystemCoreClock;
  if(cpuFreq >= 150000000)  // CM4 ~160MHz
  {
    if(baud >= 921600)
    {
      // 160MHz / 21.6875 / 8 ≈ 921600（使用8倍过采样提高精度）
      Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 21u, 22u);
      g_stc_uart_config.oversample = 8;
    }
    else if(baud >= 460800)
    {
      // 160MHz / 21.6875 / 16 ≈ 460800
      Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 21u, 22u);
      g_stc_uart_config.oversample = 16;
    }
    else if(baud >= 230400)
    {
      // 160MHz / 43.40625 / 16 ≈ 230400
      Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 43u, 13u);
      g_stc_uart_config.oversample = 16;
    }
    else
    {
      // 160MHz / 86.40625 / 16 ≈ 115200
   //   Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 86u, 13u);
      Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 85u, 26u);
      g_stc_uart_config.oversample = 16;
    }
  }
  else  // CM0+ ~80MHz
  {
    if(baud >= 921600)
    {
      // 80MHz / 10.84375 / 8 ≈ 921600（使用8倍过采样提高精度）
      Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 10u, 27u);
      g_stc_uart_config.oversample = 8;
    }
    else if(baud >= 460800)
    {
      // 80MHz / 10.84375 / 16 ≈ 460800
      Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 10u, 27u);
      g_stc_uart_config.oversample = 16;
    }
    else if(baud >= 230400)
    {
      // 80MHz / 21.6875 / 16 ≈ 230400
      Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 21u, 22u);
      g_stc_uart_config.oversample = 16;
    }
    else
    {
      // 80MHz / 43.40625 / 16 ≈ 115200
      Cy_SysClk_PeriphSetFracDivider(CY_SYSCLK_DIV_24_5_BIT, 0u, 43u, 13u);
      g_stc_uart_config.oversample = 16;
    }
  }  
  
  /* 使能UART外设分频器 */
  Cy_SysClk_PeriphEnableDivider(CY_SYSCLK_DIV_24_5_BIT, 0u);
  
  /*-----------------------------------*/
  /* 步骤3：UART中断配置 */
  /*-----------------------------------*/
  
  /* Int1 -> UART_TYPE：绑定SCB5中断到CPUIntIdx1 */
  stc_sysint_irq_cfg_uart.sysIntSrc = UART_IRQN;    // 中断源：SCB5中断
  stc_sysint_irq_cfg_uart.intIdx    = CPUIntIdx1_IRQn; // 中断索引：CPUIntIdx1
  stc_sysint_irq_cfg_uart.isEnabled = true;         // 使能该中断配置
  Cy_SysInt_InitIRQ(&stc_sysint_irq_cfg_uart);      // 初始化中断
  // 注册UART中断服务函数
  Cy_SysInt_SetSystemIrqVector(stc_sysint_irq_cfg_uart.sysIntSrc, Scb_UART_IntrISR);
}

/**
 * @brief UART中断服务函数（ISR）
 * @param 无
 * @retval 无
 * @note   1. 中断模式下实现1字节回显功能
 *         2. 调用PDL库中断处理函数，清除NVIC挂起标志
 *         3. 仅在E_UART_ECHO_INTR_1BYTE定义时生效
 */
void Scb_UART_IntrISR(void)
{
#if defined(E_UART_ECHO_INTR_1BYTE)
  /* UART Echo Test (High-Level)            */
  /* (2) Interrupt & Receive by 1 byte unit */
  uint32_t num = Cy_SCB_UART_GetNumInRxFifo(UART_TYPE); // 获取接收FIFO中的字节数
  if (num != 0) {
    Cy_SCB_UART_Receive(UART_TYPE, &g_uart_in_data[0], num, &g_stc_uart_context); // 读取数据
    Cy_SCB_UART_Transmit(UART_TYPE, &g_uart_in_data[0], num, &g_stc_uart_context); // 回显数据
    Cy_SCB_SetRxFifoLevel(UART_TYPE, 0); // 重置接收FIFO级别
  }
#endif
  
  /* UART中断处理：调用PDL库底层中断处理函数 */
  Cy_SCB_UART_Interrupt(UART_TYPE, &g_stc_uart_context);
  NVIC_ClearPendingIRQ(CPUIntIdx1_IRQn); // 清除NVIC中断挂起标志
}

/**
 * @brief UART事件回调函数
 * @param locEvents 触发的UART事件（位掩码）
 * @retval 无
 * @note   处理UART各类事件（接收完成/发送完成/错误等）
 *         阈值模式下回显需定义E_UART_ECHO_INTR_THRESHOLD
 */
void Scb_UART_Event(uint32_t locEvents)
{
  switch (locEvents) {
    
  case CY_SCB_UART_TRANSMIT_IN_FIFO_EVENT:
    // 发送FIFO事件（预留）
    break;
    
  case CY_SCB_UART_TRANSMIT_DONE_EVENT:
    // 发送完成事件（预留）
    break;
    
  case CY_SCB_UART_RECEIVE_DONE_EVENT:
    // 接收完成事件（阈值8字节）
#if defined(E_UART_ECHO_INTR_THRESHOLD)
    /* UART Test (High-Level)                                                 */
    /* (3) Interrupt & Receive by threshold byte unit (E_UART_RECV_THRESHOLD) */
    Cy_SCB_UART_Transmit(UART_TYPE, &g_uart_in_data[0], E_UART_RECV_THRESHOLD, &g_stc_uart_context); // 回显数据
    Cy_SCB_UART_Receive(UART_TYPE, &g_uart_in_data[0], E_UART_RECV_THRESHOLD, &g_stc_uart_context);   // 重新启动接收
#endif
    /* 重新使能接收中断 */
    Cy_SCB_SetRxInterruptMask(UART_TYPE, g_stc_uart_config.rxFifoIntEnableMask);
    break;
    
  case CY_SCB_UART_RB_FULL_EVENT:
    // 环形缓冲区满事件（预留）
    break;
    
  case CY_SCB_UART_RECEIVE_ERR_EVENT:
    // 接收错误事件（预留）
    break;
    
  case CY_SCB_UART_TRANSMIT_ERR_EVENT:
    // 发送错误事件（预留）
    break;
    
  default:
    break;
  }
}

/**
 * @brief UART格式化打印函数（类似printf）
 * @param fmt 格式化字符串指针
 * @param ... 可变参数列表
 * @retval 无
 * @note   1. 基于vsprintf实现格式化输出
 *         2. 等待发送完成后再发送新数据，防止数据覆盖
 *         3. 输出缓冲区为g_uart_out_data[128]
 */
void lq_printf(void *fmt, ...)
{
  va_list arg;
  
  /* UART格式化输出 */
  va_start(arg, fmt);                                        // 初始化可变参数
  vsprintf((char*)&g_uart_out_data[0], (char*)fmt,arg);     // 格式化字符串到输出缓冲区
  while (Cy_SCB_UART_IsTxComplete(UART_TYPE) != true) {};   // 等待上一次发送完成
  Cy_SCB_UART_PutArray(UART_TYPE, g_uart_out_data, strlen((char *)g_uart_out_data)); // 发送数据
  va_end(arg);                                              // 释放可变参数
}

/**
 * @brief 终端输入处理函数（轮询模式）
 * @param 无
 * @retval 无
 * @note   1. 轮询检查接收FIFO中的数据
 *         2. 读取数据后立即回显，实现简单的终端交互
 *         3. 适合低频率输入处理，高频建议使用中断模式
 */
void Term_Input(void)
{
  uint32_t    rx_num;
  
  /* 检查接收FIFO中的数据量 */
  rx_num = Cy_SCB_UART_GetNumInRxFifo(UART_TYPE);
  if (0u == rx_num) return;
  
  /* 读取接收数据并回显 */
  Cy_SCB_UART_GetArray(UART_TYPE, g_uart_in_data, rx_num);  // 读取接收数据
  Cy_SCB_UART_PutArray(UART_TYPE, g_uart_in_data, rx_num);  // 回显数据
}



/* [] END OF FILE */
