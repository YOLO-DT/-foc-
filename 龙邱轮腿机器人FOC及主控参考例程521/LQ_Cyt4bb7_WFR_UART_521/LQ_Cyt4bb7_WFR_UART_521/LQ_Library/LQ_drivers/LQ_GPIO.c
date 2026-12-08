/*******************************************************************************
 * @file                LQ_GPIO.c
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

#include "include.h"
#include "cyt4bb7cee.h"

/*外部中断服务函数*/
void Test_PortHandler(void)
{
    /* If falling edge detected */
    if (LQ_GPIO_GetInterruptStatusMasked(P21_5) != 0ul)
    {
        LQ_GPIO_ClearInterrupt(P21_5);

        /* Toggle LED */
        LED_Ctrl(LED0, RVS);
    }
//    /* If falling edge detected */
//    if (LQ_GPIO_GetInterruptStatusMasked(P17_1) != 0ul)  //摄像头场中断
//    {
//        // task_heartbeat();
//        LQ_GPIO_ClearInterrupt(P17_1);
//    }
    /* If falling edge detected */
    if (LQ_GPIO_GetInterruptStatusMasked(P17_3) != 0ul)
    {
        LQ_GPIO_ClearInterrupt(P17_3);
    }
}

/*************************************************************************
*  函数名称：LQ_GPIO_Init_Config
*  功能说明：初始化GPIO引脚
*  参数说明：pin：GPIO引脚枚举量
*            dir：GPIO引脚模式（输入/输出/模拟等）
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：支持多种GPIO模式配置，见GPIO_MODE_t枚举
*************************************************************************/
void LQ_GPIO_Init_Config(GPIO_Name_t pin, GPIO_MODE_t dir)
{
  cy_stc_gpio_pin_config_t gpio_init_cfg = {0u};

  uint16_t port = (uint16_t)PIN_GetModule(pin);    /*获取GPIO端口*/
  uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);  /*获取GPIO引脚*/
  /*配置结构体*/
  {
      gpio_init_cfg.outVal = 0x00;                                   //引脚输出状态,默认为0
      gpio_init_cfg.hsiom = (en_hsiom_sel_t)0;                       //高速IO矩阵      P10_1_GPIO
      gpio_init_cfg.driveSel = 1;                                    //驱动能力
  }

  switch(dir)
  {
    case GPIO_ANALOG:      gpio_init_cfg.driveMode = CY_GPIO_DM_ANALOG;                    break;
    case GPIO_OUT_PP_UP:   gpio_init_cfg.driveMode = CY_GPIO_DM_PULLUP_IN_OFF;             break;
    case GPIO_OUT_PP_DOWN: gpio_init_cfg.driveMode = CY_GPIO_DM_PULLDOWN_IN_OFF;           break;
    case GPIO_OUT_OD_LOW:  gpio_init_cfg.driveMode = CY_GPIO_DM_OD_DRIVESLOW_IN_OFF;       break;
    case GPIO_OUT_OD_HIGH: gpio_init_cfg.driveMode = CY_GPIO_DM_OD_DRIVESHIGH_IN_OFF;      break;
    case GPIO_OUT_STRONG:  gpio_init_cfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;             break;
    case GPIO_OUT_UP_DOWN: gpio_init_cfg.driveMode = CY_GPIO_DM_PULLUP_DOWN_IN_OFF;        break;
    case GPIO_IN_HIGHZ:    gpio_init_cfg.driveMode = CY_GPIO_DM_HIGHZ;                     break;
    case GPIO_IN_UP:       gpio_init_cfg.driveMode = CY_GPIO_DM_PULLUP;                    break;
    case GPIO_IN_DOWN:     gpio_init_cfg.driveMode = CY_GPIO_DM_PULLDOWN;                  break;
    case GPIO_IN_OD_LOW:   gpio_init_cfg.driveMode = CY_GPIO_DM_OD_DRIVESLOW;              break;
    case GPIO_IN_OD_HIGH:  gpio_init_cfg.driveMode = CY_GPIO_DM_OD_DRIVESHIGH;             break;
    case GPIO_IN_STRONG:   gpio_init_cfg.driveMode = CY_GPIO_DM_STRONG;                    break;
    case GPIO_IN_UP_DOWN:  gpio_init_cfg.driveMode = CY_GPIO_DM_PULLUP_DOWN;               break;
  }
  Cy_GPIO_Pin_Init((&GPIO->PRT[port]), pin_num, &gpio_init_cfg);
}

/*************************************************************************
*  函数名称：LQ_GPIO_Exit_InitConfig
*  功能说明：初始化GPIO为外部中断模式
*  参数说明：pin：GPIO引脚枚举量
*            mode：中断触发模式（上升沿/下降沿/双边沿等）
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：配置引脚为高阻态输入，使能外部中断，中断优先级为3
*************************************************************************/
void LQ_GPIO_Exit_InitConfig(GPIO_Name_t pin, GPIO_ExitMode_t mode)
{
  cy_stc_gpio_pin_config_t gpio_exint_cfg = {0u};
  cy_stc_sysint_irq_t      gpio_irq_cfg;

  uint16_t port = (uint16_t)PIN_GetModule(pin);    /*获取GPIO端口*/
  uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);  /*获取GPIO引脚*/

  uint16_t gpio_irqn = ioss_interrupts_gpio_dpslp_0_IRQn + port;
   /* GPIO初始化结构体配置 */
  {
      gpio_exint_cfg.outVal    = 0ul;
      gpio_exint_cfg.driveMode = CY_GPIO_DM_HIGHZ;
      gpio_exint_cfg.hsiom     = (en_hsiom_sel_t)0;
      gpio_exint_cfg.intEdge   = mode;
      gpio_exint_cfg.intMask   = 1ul;
  }
  Cy_GPIO_Pin_Init((&GPIO->PRT[port]), pin_num, &gpio_exint_cfg);

  /* 设置GPIO中断 */
  {
      gpio_irq_cfg.sysIntSrc  = (cy_en_intr_t)gpio_irqn;
      gpio_irq_cfg.intIdx     = CPUIntIdx3_IRQn;
      gpio_irq_cfg.isEnabled  = true;
  }
  Cy_SysInt_InitIRQ(&gpio_irq_cfg);
  Cy_SysInt_SetSystemIrqVector(gpio_irq_cfg.sysIntSrc, Test_PortHandler);

  NVIC_SetPriority(gpio_irq_cfg.intIdx, 3ul);  // 中断优先级 默认3，可自由修改
  NVIC_EnableIRQ(gpio_irq_cfg.intIdx);
}

/*************************************************************************
*  函数名称：LQ_Pin_Write(GPIO_Name_t pin, dir)
*  功能说明：配置GPIO引脚输出电平
*  参数说明：pin：GPIO引脚枚举量
*            dir：高低电平（0=低电平，1=高电平）
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：仅适用于输出模式的引脚
*************************************************************************/
void LQ_Pin_Write(GPIO_Name_t pin, uint8_t dir)
{
  /*获取GPIO端口*/
  uint32_t port = (uint32_t)PIN_GetModule(pin);
  /*获取GPIO引脚*/
  uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);

  Cy_GPIO_Write((&GPIO->PRT[port]),pin_num,dir);
}

/*************************************************************************
*  函数名称：LQ_Pin_Inv
*  功能说明：翻转GPIO引脚输出电平
*  参数说明：pin：GPIO引脚枚举量
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：高电平变低电平，低电平变高电平
*************************************************************************/
void LQ_Pin_Inv(GPIO_Name_t pin)
{
  /*获取GPIO端口*/
  uint32_t port = (uint16_t)PIN_GetModule(pin);
  /*获取GPIO引脚*/
  uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);

  // Cy_GPIO_Inv(PORT_num, pin_num);
  Cy_GPIO_Inv((&GPIO->PRT[port]),pin_num);
}

/*************************************************************************
*  函数名称：LQ_Pin_Read_In
*  功能说明：读取GPIO输入引脚的电平状态
*  参数说明：pin：GPIO引脚枚举量
*  函数返回：引脚电平状态（0=低电平，1=高电平）
*  修改时间：2026年03月18日
*  备    注：仅适用于输入模式的引脚
*************************************************************************/
uint32_t LQ_Pin_Read_In(GPIO_Name_t pin)
{
  /*获取GPIO端口*/
  uint32_t port = (uint32_t)PIN_GetModule(pin);
  /*获取GPIO引脚*/
  uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);

  return Cy_GPIO_Read((&GPIO->PRT[port]),pin_num);
}

/*************************************************************************
*  函数名称：LQ_Pin_Read_Out
*  功能说明：读取GPIO输出引脚的输出电平状态
*  参数说明：pin：GPIO引脚枚举量
*  函数返回：引脚电平状态（0=低电平，1=高电平）
*  修改时间：2026年03月18日
*  备    注：读取的是输出寄存器的值，而非实际引脚上的电平
*************************************************************************/
uint32_t LQ_Pin_Read_Out(GPIO_Name_t pin)
{
  /*获取GPIO端口*/
  uint32_t port = (uint32_t)PIN_GetModule(pin);
  /*获取GPIO引脚*/
  uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);

  return Cy_GPIO_ReadOut((&GPIO->PRT[port]),pin_num);
}

/*************************************************************************
*  函数名称：LQ_GPIO_ClearInterrupt
*  功能说明：清除GPIO外部中断标志位
*  参数说明：pin：GPIO引脚枚举量
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：在中断服务函数中调用，清除中断标志以便下次中断触发
*************************************************************************/
void LQ_GPIO_ClearInterrupt(GPIO_Name_t pin)
{
  /*获取GPIO端口*/
  uint16_t port = (uint16_t)PIN_GetModule(pin);
  /*获取GPIO引脚*/
  uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);
  Cy_GPIO_ClearInterrupt((&GPIO->PRT[port]), pin_num);
}

/*************************************************************************
*  函数名称：LQ_GPIO_GetInterruptStatusMasked
*  功能说明：获取GPIO引脚的中断状态
*  参数说明：pin：GPIO引脚枚举量
*  函数返回：中断状态（0=未检测到引脚中断或未转发到CPU中断控制器，1=检测到引脚中断并转发到CPU中断控制器）
*  修改时间：2026年03月18日
*  备    注：用于查询特定引脚是否触发了中断
*************************************************************************/
uint32_t LQ_GPIO_GetInterruptStatusMasked(GPIO_Name_t pin)
{
  /*获取GPIO端口*/
  uint16_t port = (uint16_t)PIN_GetModule(pin);
  /*获取GPIO引脚*/
  uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);
  return Cy_GPIO_GetInterruptStatusMasked((&GPIO->PRT[port]), pin_num);
}


/*******************************************************************************
 *                     GPIO中断回调功能实现 (V2.0新增)
 ******************************************************************************/

/* 端口回调管理表 - 支持所有端口(0-31) */
static GPIO_PortCallback_t g_gpioPortCallbacks[32] = {0};

/* 端口中断服务函数分发器 - 内部使用
 * 直接读取端口INTR_MASKED寄存器获取所有触发引脚，
 * 清除中断后调用端口级回调，由用户在回调中查询具体引脚
 */
static void GPIO_Port_IRQHandler_Internal(uint16_t port)
{
    volatile stc_GPIO_PRT_t* portBase = &GPIO->PRT[port];

    /* 读取端口级中断掩码状态，一次获取所有触发引脚 */
    uint32_t intrMasked = portBase->unINTR_MASKED.u32Register;

    /* 清除所有已触发的引脚中断 */
    portBase->unINTR.u32Register = intrMasked;

    /* 调用用户注册的端口回调 */
    if (g_gpioPortCallbacks[port].callback != NULL)
    {
        g_gpioPortCallbacks[port].callback(intrMasked);
    }
}

/* 各端口中断服务函数 */
static void GPIO_IRQHandler_Port0(void)  { GPIO_Port_IRQHandler_Internal(0);  }
static void GPIO_IRQHandler_Port1(void)  { GPIO_Port_IRQHandler_Internal(1);  }
static void GPIO_IRQHandler_Port2(void)  { GPIO_Port_IRQHandler_Internal(2);  }
static void GPIO_IRQHandler_Port3(void)  { GPIO_Port_IRQHandler_Internal(3);  }
static void GPIO_IRQHandler_Port4(void)  { GPIO_Port_IRQHandler_Internal(4);  }
static void GPIO_IRQHandler_Port5(void)  { GPIO_Port_IRQHandler_Internal(5);  }
static void GPIO_IRQHandler_Port6(void)  { GPIO_Port_IRQHandler_Internal(6);  }
static void GPIO_IRQHandler_Port7(void)  { GPIO_Port_IRQHandler_Internal(7);  }
static void GPIO_IRQHandler_Port8(void)  { GPIO_Port_IRQHandler_Internal(8);  }
static void GPIO_IRQHandler_Port9(void)  { GPIO_Port_IRQHandler_Internal(9);  }
static void GPIO_IRQHandler_Port10(void) { GPIO_Port_IRQHandler_Internal(10); }
static void GPIO_IRQHandler_Port11(void) { GPIO_Port_IRQHandler_Internal(11); }
static void GPIO_IRQHandler_Port12(void) { GPIO_Port_IRQHandler_Internal(12); }
static void GPIO_IRQHandler_Port13(void) { GPIO_Port_IRQHandler_Internal(13); }
static void GPIO_IRQHandler_Port14(void) { GPIO_Port_IRQHandler_Internal(14); }
static void GPIO_IRQHandler_Port15(void) { GPIO_Port_IRQHandler_Internal(15); }
static void GPIO_IRQHandler_Port17(void) { GPIO_Port_IRQHandler_Internal(17); }
static void GPIO_IRQHandler_Port18(void) { GPIO_Port_IRQHandler_Internal(18); }
static void GPIO_IRQHandler_Port19(void) { GPIO_Port_IRQHandler_Internal(19); }
static void GPIO_IRQHandler_Port20(void) { GPIO_Port_IRQHandler_Internal(20); }
static void GPIO_IRQHandler_Port21(void) { GPIO_Port_IRQHandler_Internal(21); }
static void GPIO_IRQHandler_Port22(void) { GPIO_Port_IRQHandler_Internal(22); }
static void GPIO_IRQHandler_Port23(void) { GPIO_Port_IRQHandler_Internal(23); }

/* 端口中断服务函数指针表 */
static const cy_systemIntr_Handler g_portHandlers[24] = {
    GPIO_IRQHandler_Port0,  GPIO_IRQHandler_Port1,  GPIO_IRQHandler_Port2,  GPIO_IRQHandler_Port3,
    GPIO_IRQHandler_Port4,  GPIO_IRQHandler_Port5,  GPIO_IRQHandler_Port6,  GPIO_IRQHandler_Port7,
    GPIO_IRQHandler_Port8,  GPIO_IRQHandler_Port9,  GPIO_IRQHandler_Port10, GPIO_IRQHandler_Port11,
    GPIO_IRQHandler_Port12, GPIO_IRQHandler_Port13, GPIO_IRQHandler_Port14, GPIO_IRQHandler_Port15,
    NULL,                   /* Port 16 不存在 */
    GPIO_IRQHandler_Port17, GPIO_IRQHandler_Port18, GPIO_IRQHandler_Port19, GPIO_IRQHandler_Port20,
    GPIO_IRQHandler_Port21, GPIO_IRQHandler_Port22, GPIO_IRQHandler_Port23
};

/*************************************************************************
*  函数名称：LQ_GPIO_GetPortIRQn
*  功能说明：获取GPIO端口对应的中断号
*  参数说明：port - GPIO端口号
*  函数返回：系统中断号
*************************************************************************/
uint16_t LQ_GPIO_GetPortIRQn(GPIO_Port_t port)
{
    return (ioss_interrupts_gpio_dpslp_0_IRQn + (uint8_t)port);
}

/*************************************************************************
*  函数名称：LQ_GPIO_Exit_Init
*  功能说明：初始化GPIO外部中断(支持端口级回调和优先级设置)
*  参数说明：pin      - GPIO引脚枚举量
*            mode     - 中断触发模式
*            callback - 端口回调函数指针(回调参数: 端口号, 引脚中断掩码)
*            priority - 中断优先级(0-7)
*  函数返回：无
*************************************************************************/
void LQ_GPIO_Exit_Init(GPIO_Name_t pin, GPIO_ExitMode_t mode, GPIO_PortCallbackFunc_t callback, uint8_t priority)
{
    cy_stc_gpio_pin_config_t gpio_exint_cfg = {0u};
    cy_stc_sysint_irq_t gpio_irq_cfg;

    uint16_t port = (uint16_t)PIN_GetModule(pin);
    uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);
    /* 直接计算系统中断号，避免函数调用 */
    uint16_t gpio_irqn = ioss_interrupts_gpio_dpslp_0_IRQn + port;

    /* 1. GPIO引脚配置 */
    {
//      if(LQ_GPIO_INTR_RISING == mode)        gpio_exint_cfg.driveMode = CY_GPIO_DM_PULLDOWN;   // 上升沿触发 下拉输入
//      else if(LQ_GPIO_INTR_FALLING == mode)  gpio_exint_cfg.driveMode = CY_GPIO_DM_PULLUP;     // 下降沿触发 上拉输入
//      else if(LQ_GPIO_INTR_BOTH == mode)     gpio_exint_cfg.driveMode = CY_GPIO_DM_HIGHZ;      // 跳变沿触发
        gpio_exint_cfg.outVal    = 0ul;
        gpio_exint_cfg.driveMode = CY_GPIO_DM_HIGHZ;
        gpio_exint_cfg.hsiom     = (en_hsiom_sel_t)0;
        gpio_exint_cfg.intEdge   = mode;
        gpio_exint_cfg.intMask   = 1ul;
    }
    Cy_GPIO_Pin_Init(&GPIO->PRT[port], pin_num, &gpio_exint_cfg);

    /* 2. 注册端口回调函数 */
    g_gpioPortCallbacks[port].callback = callback;

    /* 3. 首次初始化端口中断 */
    if (g_gpioPortCallbacks[port].portInitialized == 0)
    {
        /* 使用默认CPU中断索引 */
        IRQn_Type cpuIntIdx = LQ_GPIO_DEFAULT_CPU_INT_IDX;
        g_gpioPortCallbacks[port].cpuIntIdx = cpuIntIdx;

        /* 配置系统中断 */
        gpio_irq_cfg.sysIntSrc = (cy_en_intr_t)gpio_irqn;
        gpio_irq_cfg.intIdx    = cpuIntIdx;
        gpio_irq_cfg.isEnabled = true;

        Cy_SysInt_InitIRQ(&gpio_irq_cfg);

        /* 注册端口中断服务函数 */
        if (g_portHandlers[port] != NULL)
        {
            Cy_SysInt_SetSystemIrqVector(gpio_irq_cfg.sysIntSrc, g_portHandlers[port]);
        }

        /* 设置中断优先级 */
        NVIC_SetPriority(cpuIntIdx, (uint32_t)(priority & 0x07));
        NVIC_EnableIRQ(cpuIntIdx);

        g_gpioPortCallbacks[port].portInitialized = 1;
    }
}

/*************************************************************************
*  函数名称：LQ_GPIO_Exit_SetCallback
*  功能说明：设置/更新端口的中断回调函数
*  参数说明：port    - GPIO端口号
*            callback - 回调函数指针
*  函数返回：无
*************************************************************************/
void LQ_GPIO_Exit_SetCallback(GPIO_Port_t port, GPIO_PortCallbackFunc_t callback)
{
    g_gpioPortCallbacks[port].callback = callback;
}

/*************************************************************************
*  函数名称：LQ_GPIO_Exit_GetCallback
*  功能说明：获取端口当前注册的回调函数
*  参数说明：port - GPIO端口号
*  函数返回：回调函数指针
*************************************************************************/
GPIO_PortCallbackFunc_t LQ_GPIO_Exit_GetCallback(GPIO_Port_t port)
{
    return g_gpioPortCallbacks[port].callback;
}

/*************************************************************************
*  函数名称：LQ_GPIO_Exit_SetPriority
*  功能说明：设置GPIO端口的中断优先级
*  参数说明：port     - GPIO端口号
*            priority - 中断优先级(0最高, 7最低)
*  函数返回：无
*************************************************************************/
void LQ_GPIO_Exit_SetPriority(GPIO_Port_t port, uint8_t priority)
{
    IRQn_Type cpuIntIdx = g_gpioPortCallbacks[port].cpuIntIdx;

    if (cpuIntIdx != 0)
    {
        NVIC_SetPriority(cpuIntIdx, (uint32_t)(priority & 0x07));
    }
}

/*************************************************************************
*  函数名称：LQ_GPIO_Exit_Enable
*  功能说明：使能GPIO引脚中断
*  参数说明：pin - GPIO引脚枚举量
*  函数返回：无
*************************************************************************/
void LQ_GPIO_Exit_Enable(GPIO_Name_t pin)
{
    uint16_t port = (uint16_t)PIN_GetModule(pin);
    uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);

    /* 直接设置中断掩码使能引脚中断 */
    Cy_GPIO_SetInterruptMask(&GPIO->PRT[port], pin_num, 1ul);
}

/*************************************************************************
*  函数名称：LQ_GPIO_Exit_Disable
*  功能说明：禁用GPIO引脚中断
*  参数说明：pin - GPIO引脚枚举量
*  函数返回：无
*************************************************************************/
void LQ_GPIO_Exit_Disable(GPIO_Name_t pin)
{
    uint16_t port = (uint16_t)PIN_GetModule(pin);
    uint32_t pin_num = (uint32_t)PIN_GetIndex(pin);

    /* 直接清除中断掩码禁用引脚中断 */
    Cy_GPIO_SetInterruptMask(&GPIO->PRT[port], pin_num, 0ul);
}


/*******************************************************************************
 *                     GPIO中断回调API测试函数
 ******************************************************************************/

/* P11端口回调 - KEY0/KEY1/KEY2共用，在回调中查询具体引脚 */
static void Test_GPIO_Port11_Callback(uint32_t pinIntrMask)
{
    /* pin0 = KEY0 */
    if (pinIntrMask & (1 << 0))
    {
        LED_Ctrl(LED0, RVS);  /* 翻转LED0 */
    }
    /* pin1 = KEY1 */
    if (pinIntrMask & (1 << 1))
    {
        LED_Ctrl(LED1, RVS);  /* 翻转LED1 */
    }
    /* pin2 = KEY2 */
    if (pinIntrMask & (1 << 2))
    {
        LED_Ctrl(LED2, RVS);  /* 翻转LED2 */
    }
}

/* P21端口回调 - P21_5按键 */
static void Test_GPIO_Port21_Callback(uint32_t pinIntrMask)
{
    /* pin5 = P21_5 */
    if (pinIntrMask & (1 << 5))
    {
        LED_Ctrl(LED0, RVS);  /* 翻转LED0 */
    }
}

/* P17端口回调 - 摄像头场中断等 */
static void Test_GPIO_Port17_Callback(uint32_t pinIntrMask)
{
    /* pin1 = P17_1 摄像场中断 */
    if (pinIntrMask & (1 << 1))
    {
        /* 摄像场中断处理 */
    }
    /* pin3 = P17_3 */
    if (pinIntrMask & (1 << 3))
    {
        /* P17_3中断处理 */
    }
}

/*************************************************************************
*  函数名称：Test_GPIO_Exit_Callback
*  功能说明：GPIO中断回调功能测试入口函数
*  参数说明：无
*  函数返回：无
*  备    注：以端口为单位注册回调，回调中查询具体引脚
*            - KEY0(P11_0): 下降沿触发，优先级2
*            - KEY1(P11_1): 下降沿触发，优先级2
*            - KEY2(P11_2): 下降沿触发，优先级2
*************************************************************************/
void Test_GPIO_Exit_Callback(void)
{
    /*============================================
     * 测试1: P11端口三个按键，共用一个端口回调
     *============================================*/
    /* KEY0(P11_0) - 下降沿触发，注册P11端口回调 */
    LQ_GPIO_Exit_Init(P11_0, LQ_GPIO_INTR_FALLING, Test_GPIO_Port11_Callback, 2);
    /* KEY1(P11_1) - 同端口，仅配置引脚，端口中断已初始化 */
    LQ_GPIO_Exit_Init(P11_1, LQ_GPIO_INTR_FALLING, Test_GPIO_Port11_Callback, 2);
    /* KEY2(P11_2) - 同端口，仅配置引脚 */
    LQ_GPIO_Exit_Init(P11_2, LQ_GPIO_INTR_FALLING, Test_GPIO_Port11_Callback, 2);

    /*============================================
     * 测试2: P21端口独立回调
     *============================================*/
    LQ_GPIO_Exit_Init(P21_5, LQ_GPIO_INTR_FALLING, Test_GPIO_Port21_Callback, 2);

    /*============================================
     * 测试3: P17端口 - 摄像头场中断等
     *============================================*/
//    LQ_GPIO_Exit_Init(P17_1, LQ_GPIO_INTR_FALLING, Test_GPIO_Port17_Callback, 3);
//    LQ_GPIO_Exit_Init(P17_3, LQ_GPIO_INTR_FALLING, Test_GPIO_Port17_Callback, 3);

    /*============================================
     * 测试4: 动态修改回调函数
     *============================================*/
    /* 替换P21端口回调函数 */
    LQ_GPIO_Exit_SetCallback(GPIO_PORT_21, Test_GPIO_Port21_Callback);

    /*============================================
     * 测试5: 动态修改优先级
     *============================================*/
    LQ_GPIO_Exit_SetPriority(GPIO_PORT_11, 2);

    /*============================================
     * 测试6: 动态使能/禁用中断
     *============================================*/
    LQ_GPIO_Exit_Disable(P11_1);   /* 暂时禁用KEY1 */
    LQ_GPIO_Exit_Enable(P11_1);    /* 重新使能KEY1 */
}
