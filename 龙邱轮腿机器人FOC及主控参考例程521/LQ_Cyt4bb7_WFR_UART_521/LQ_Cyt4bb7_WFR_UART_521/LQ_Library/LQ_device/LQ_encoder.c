/*******************************************************************************
 * @file                LQ_encoder.c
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
#include "LQ_counter.h"



/*************************************************************************
*  函数名称：void LQ_Dir_Encoder_Init(GPIO_TCP_t pinA, GPIO_Name_t dir)
*  功能说明：编码器初始化
*  参数说明：pinA：编码器A相引脚
             dir：编码器B相引脚（SDZ方向引脚）
*  函数返回：无
*  修改时间：2023年11月23日
*  备    注：
*************************************************************************/
void LQ_Dir_Encoder_Init(GPIO_TCP_t pinA, GPIO_Name_t dir)
{
  cy_stc_gpio_pin_config_t     tcpwm_trigpio_cfg  = {0};
  cy_stc_tcpwm_counter_config_t tcpwm_counter_cfg = {0};

  uint16_t port = (uint16_t)TCP_GetModule(pinA);
  uint32_t pin_num = (uint32_t)TCP_GetIndex(pinA);  /*获取GPIO引脚*/
  uint8_t group = (uint8_t)TCP_GetGroup(pinA);      /*获取PWM分组 */
  uint16_t chl = TCP_GetChl(pinA);                  /*获取PWM通道 */
  uint8_t N = TCP_GetN(pinA);                       /*互补输出    */

  volatile stc_TCPWM_GRP_CNT_t* TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[group].CNT[chl]);
  if(TCPWMx_GRPx_CNTx_PWM->unCTRL.stcField.u1ENABLED) // 检查当前通道是否已被占用
  {
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
    LQ_Debug_Printf(" TCPWM0_GRP[%d]_CNT[%d]Has been used !!! \r\n --> LQ_TMER.h-->GPIO_TCP_t [P%d_%d]\r\n",group,chl,port,pin_num);
    return;  // 通道已启用，说明有重复使用，返回错误
  }

  LQ_GPIO_Init_Config(dir, GPIO_IN_HIGHZ);  /*获取GPIO端口*/
  /*获取PWM时钟 与分组和通道有关*/
  uint32_t PCLK_TCPWM_Num;
  if (group == 0)     { PCLK_TCPWM_Num = PCLK_TCPWM0_CLOCKS0 + chl;}
  else if (group == 1){ PCLK_TCPWM_Num = PCLK_TCPWM0_CLOCKS256 + chl;}
  else if (group == 2){ PCLK_TCPWM_Num = PCLK_TCPWM0_CLOCKS512 + chl;}

  /*开启时钟*/
  Cy_SysClk_HfClkEnable(CY_SYSCLK_HFCLK_2); //开启时钟 CLK_HF2

  /*--------------------------------*/
  /* Clock Configuration for TCPWMs */
  /*--------------------------------*/
  /* Assign a programmable divider  for TCPWMx_GRPx_CNTx_PWM 为选定的IP块(如TCPWM或SCB)分配一个可编程分配器。*/
  Cy_SysClk_PeriphAssignDivider((en_clk_dst_t)PCLK_TCPWM_Num , TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_COUNTER_NUM);
  /*Counter 分频设置*/
  Cy_SysClk_PeriphSetDivider(
                             Cy_SysClk_GetClockGroup((en_clk_dst_t)PCLK_TCPWM_Num),
                             (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE,
                             TCPWM_DIVIDER_COUNTER_NUM,
                             TCPWM_DIVIDER_COUNTER_VALUE
                            );
  /*启用分频器*/
  Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)PCLK_TCPWM_Num), TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_COUNTER_NUM);

  tcpwm_trigpio_cfg.driveMode =  CY_GPIO_DM_STRONG;
  tcpwm_trigpio_cfg.hsiom     = (en_hsiom_sel_t)10;
  if(N == 1)  {
    tcpwm_trigpio_cfg.hsiom   = (en_hsiom_sel_t)11;
  }
  Cy_GPIO_Pin_Init((&GPIO->PRT[port]), pin_num, &tcpwm_trigpio_cfg);

   /** 定时器计数器配置结构体 **/
  {
    tcpwm_counter_cfg.period             = 0xFFFF;
    tcpwm_counter_cfg.clockPrescaler     = CY_TCPWM_PRESCALER_DIVBY_4;
    tcpwm_counter_cfg.runMode            = CY_TCPWM_COUNTER_CONTINUOUS;
    tcpwm_counter_cfg.countDirection     = CY_TCPWM_COUNTER_COUNT_UP;
    tcpwm_counter_cfg.compareOrCapture   = CY_TCPWM_COUNTER_MODE_COMPARE;
    tcpwm_counter_cfg.compare0           = 500u;
    tcpwm_counter_cfg.compare0_buff      = 32768uL;
    tcpwm_counter_cfg.compare1           = 16384uL;
    tcpwm_counter_cfg.compare1_buff      = 32768uL;
    tcpwm_counter_cfg.capture0InputMode  = CY_TCPWM_INPUT_LEVEL;
    tcpwm_counter_cfg.reloadInputMode    = CY_TCPWM_INPUT_LEVEL;
    tcpwm_counter_cfg.startInputMode     = CY_TCPWM_INPUT_LEVEL;
    tcpwm_counter_cfg.stopInputMode      = CY_TCPWM_INPUT_LEVEL;
    tcpwm_counter_cfg.capture1InputMode  = CY_TCPWM_INPUT_LEVEL;
    tcpwm_counter_cfg.countInputMode     = CY_TCPWM_INPUT_RISING_EDGE;
    tcpwm_counter_cfg.countInput         = 2uL;
    tcpwm_counter_cfg.trigger0EventCfg   = CY_TCPWM_COUNTER_OVERFLOW;
    tcpwm_counter_cfg.trigger1EventCfg   = CY_TCPWM_COUNTER_OVERFLOW;
  }

  Cy_Tcpwm_Counter_DeInit(TCPWMx_GRPx_CNTx_PWM);
  /* Initialize TCPWM0_GRPx_CNTx_COUNTER as Counter & Enable */
  Cy_Tcpwm_Counter_Init(TCPWMx_GRPx_CNTx_PWM, &tcpwm_counter_cfg);
  Cy_Tcpwm_Counter_Enable(TCPWMx_GRPx_CNTx_PWM);
  Cy_Tcpwm_TriggerStart(TCPWMx_GRPx_CNTx_PWM);
  /* Enable Interrupt */
  Cy_Tcpwm_Counter_SetCC0_IntrMask(TCPWMx_GRPx_CNTx_PWM);

}

/*************************************************************************
*  函数名称：void LQ_Qab_Encoder_Init(GPIO_TCP_t pinA, GPIO_TCP_t pinB)
*  功能说明：编码器初始化
*  参数说明：pinA：编码器A相引脚
            pinB：编码器B相引脚
*  函数返回：无
*  修改时间：2026年03月16日
*  备    注：
*************************************************************************/
void LQ_Qab_Encoder_Init(GPIO_TCP_t pinA, GPIO_TCP_t pinB)
{
      /* 初始化PIO端口和引脚号*/
    cy_stc_gpio_pin_config_t tcpwm_gpiopin_config = {0};
    cy_stc_tcpwm_quaddec_config_t  enc_quad_cfg;

    uint16_t GPIO_Port_A = (uint16_t)TCP_GetModule(pinA); /*获取GPIO端口*/
    uint16_t GPIO_Port_B = (uint16_t)TCP_GetModule(pinB); /*获取GPIO端口*/
    uint32_t GPIO_Pin_A = (uint32_t)TCP_GetIndex(pinA);   /*获取GPIO引脚*/
    uint32_t GPIO_Pin_B = (uint32_t)TCP_GetIndex(pinB);   /*获取GPIO引脚*/
    uint8_t groupA = (uint8_t)TCP_GetGroup(pinA);         /*获取TCPWM分组*/
    uint8_t groupB = (uint8_t)TCP_GetGroup(pinB);         /*获取TCPWM分组*/
    uint8_t ch_NA = TCP_GetN(pinA);                       /*互补通道计算，用于自动判断AB通道引脚初始化绑定通道？*/
    uint8_t ch_NB = TCP_GetN(pinB);
    uint16_t chlA = TCP_GetChl(pinA); /*获取TCPWM通道 通道对应后需的计数器 */

    /* 获取TCPWM对应时钟通道 */
    volatile stc_TCPWM_GRP_CNT_t* QAB_TCPWMx_GRPx_CNTx = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[groupA].CNT[chlA]);
    if(QAB_TCPWMx_GRPx_CNTx->unCTRL.stcField.u1ENABLED) // 检查当前通道是否已被占用
    {
      LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
      LQ_Debug_Printf(" TCPWM0_GRP[%d]_CNT[%d]Has been used !!! \r\n --> LQ_TMER.h-->GPIO_TCP_t [P%d_%d]\r\n",groupA,chlA,GPIO_Port_A,GPIO_Pin_A);
      return;  // 通道已启用，说明有重复使用，返回错误
    }
    uint32_t QAB_TCPWMx_CLOCK_num;    /*获取对应TCPPWM时钟通道 与分组和通道有关*/

    if (groupA == 0)     { QAB_TCPWMx_CLOCK_num = PCLK_TCPWM0_CLOCKS0 + chlA;}
    else if (groupA == 1){ QAB_TCPWMx_CLOCK_num = PCLK_TCPWM0_CLOCKS256 + chlA;}
    else if (groupA == 2){ QAB_TCPWMx_CLOCK_num = PCLK_TCPWM0_CLOCKS512 + chlA;}

    /* 确保两个引脚使用相同的TCPWM组 */
    if (groupA != groupB)  return; /* 错误处理：两个引脚必须在相同的TCPWM组中 */
    /* 初始化编码器引脚 */
    tcpwm_gpiopin_config.driveMode = CY_GPIO_DM_HIGHZ;
    tcpwm_gpiopin_config.hsiom = (en_hsiom_sel_t)(ch_NA == 1 ? 11 : 10);  /* N=1时使用HSIOM 11，否则使用10 */
    Cy_GPIO_Pin_Init((&GPIO->PRT[GPIO_Port_A]), GPIO_Pin_A, &tcpwm_gpiopin_config);

    tcpwm_gpiopin_config.hsiom = (en_hsiom_sel_t)(ch_NB == 1 ? 11 : 10);
    Cy_GPIO_Pin_Init((&GPIO->PRT[GPIO_Port_B]), GPIO_Pin_B, &tcpwm_gpiopin_config);


    /** 初始化编码器 时钟 开启时钟 CLK_HF2 外围PERI 固定80M **/
    Cy_SysClk_HfClkEnable(CY_SYSCLK_HFCLK_2);
    /* TCPWMx_GRPx_CNTx_PWM 为选定的IP块(如TCPWM或SCB)分配一个可编程分配器。*/
    Cy_SysClk_PeriphAssignDivider((en_clk_dst_t)QAB_TCPWMx_CLOCK_num, (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_COUNTER_NUM);
    /* Counter 分频设置 */
    Cy_SysClk_PeriphSetDivider(
                               Cy_SysClk_GetClockGroup((en_clk_dst_t)QAB_TCPWMx_CLOCK_num),
                               (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE,
                               TCPWM_DIVIDER_COUNTER_NUM,
                               TCPWM_DIVIDER_COUNTER_VALUE
                              );
    /*启用分频器*/
    Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)QAB_TCPWMx_CLOCK_num), (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_COUNTER_NUM);

    /* 先关闭 再初始化，防止初始化出现莫名其妙的问题 */
    Cy_Tcpwm_QuadDec_DeInit(QAB_TCPWMx_GRPx_CNTx); // 对应TCPWM0_GRP0_CNT6
    /* 配置正交解码器 */
    {
        /*
        X1模式，分辨率较低，对信号质量要求较低 直接读取值
        X2模式，分辨率较高，对信号质量要求中等 返回值是2倍   val>>1
        X4模式，分辨率最高，对信号质量要求稍高 返回值是4倍   val>>2
        */
        enc_quad_cfg.encoding_mode    = CY_TCPWM_QUADDEC_X4;        /* 分辨率模式   */
        enc_quad_cfg.range_mode       = CY_TCPWM_QUADDEC_RANGE_0;   /* 范围模式0    */
        enc_quad_cfg.interruptSources = CY_TCPWM_INT_NONE;          /* 无中断       */
        enc_quad_cfg.indexInputMode   = CY_TCPWM_INPUT_RISING_EDGE; /* 索引输入模式 */
        enc_quad_cfg.indexInput       = CY_TCPWM_INPUT0;            /* 索引输入选择 */
        enc_quad_cfg.stopInputMode    = CY_TCPWM_INPUT_LEVEL;       /* 停止输入模式 */
        enc_quad_cfg.stopInput        = CY_TCPWM_INPUT0;            /* 停止输入选择 */
        enc_quad_cfg.phiAInput        = CY_TCPWM_INPUT_TRIG0;       /* A相输入选择  */
        enc_quad_cfg.phiBInput        = CY_TCPWM_INPUT_TRIG1;       /* B相输入选择  */
    }
    // 将配置初始化应用到QAB_TCPWMx_GRPx_CNTx
    Cy_Tcpwm_QuadDec_Init(QAB_TCPWMx_GRPx_CNTx, &enc_quad_cfg);
    Cy_Tcpwm_QuadDec_Enable(QAB_TCPWMx_GRPx_CNTx);
    Cy_Tcpwm_TriggerReloadOrIndex(QAB_TCPWMx_GRPx_CNTx);
}




/*************************************************************************
*  函数名称：int32_t Read_Encoder_SDZ(GPIO_TCP_t pinA, GPIO_Name_t dir)
*  功能说明：编码器读取
*  参数说明：pinA：编码器A相脉冲引脚
             dir：编码器B相方向引脚
*  函数返回：编码器读数（带符号）
*  修改时间：2023年11月23日
*  备    注：
*************************************************************************/
int32_t Read_Encoder_SDZ(GPIO_TCP_t pinA, GPIO_Name_t dir)
{
  int32_t g_CntValResult;

  /*获取PWM分组*/
  uint8_t group = (uint8_t)TCP_GetGroup(pinA);
  /*获取PWM通道*/
  uint16_t chl = TCP_GetChl(pinA);

  volatile stc_TCPWM_GRP_CNT_t* TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[group].CNT[chl]);

  g_CntValResult = Cy_Tcpwm_Counter_GetCounter(TCPWMx_GRPx_CNTx_PWM);
  Cy_Tcpwm_Counter_SetCounter(TCPWMx_GRPx_CNTx_PWM, 0);
  if(LQ_Pin_Read_In(dir) == 0)
  {
    g_CntValResult = -g_CntValResult;
  }
  return g_CntValResult;
}


/*************************************************************************
*  函数名称：Read_Encoder_QAB
*  功能说明：读取正交编码器计数值
*  参数说明：pinA：编码器A相引脚枚举
*  函数返回：编码器读数（带符号）
*  修改时间：2026年4月7日
*  备    注：X4模式下返回值需要右移2位
*************************************************************************/
int32_t Read_Encoder_QAB(GPIO_TCP_t pinA)
{
    int32_t enc_ret = 0;
    uint8_t groupA = (uint8_t)TCP_GetGroup(pinA);         /*获取TCPWM分组*/
    uint16_t chlA = TCP_GetChl(pinA); /*获取TCPWM通道 通道对应后需的计数器 */

    /* 获取TCPWM对应时钟通道 */
    volatile stc_TCPWM_GRP_CNT_t* QAB_TCPWMx_GRPx_CNTx = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[groupA].CNT[chlA]);

    enc_ret = (int32_t)(32768-Cy_Tcpwm_QuadDec_GetCounter(QAB_TCPWMx_GRPx_CNTx));
    Cy_Tcpwm_QuadDec_SetCounter(QAB_TCPWMx_GRPx_CNTx, 32768);   // 读取后清零
    return enc_ret>>2;
}






/*************************************************************************
*  函数名称：Test_Dir_Encoder
*  功能说明：方向编码器测试程序
*  参数说明：无
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：测试4路方向编码器，显示编码器值到LCD
*************************************************************************/
void Test_Dir_Encoder(void)
{
    int32_t enc1, enc2, enc3, enc4;
    char txt[64];
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
    GPIO_LED_Init();
    LCD_Init(Screen_Dir0);
    LCD_CLS(u16BLACK);
    LQ_Debug_Printf("\nEncoder TEST\n");

    LQ_Dir_Encoder_Init(P02_1_TCP_6, P02_2);
    LQ_Dir_Encoder_Init(P05_0_TCP_9, P05_1);
    LQ_Dir_Encoder_Init(P02_4_TCP_3, P02_3);
    LQ_Dir_Encoder_Init(P05_2_TCP_11,P05_3);

    LCD_ShowStr_24(0, 0, "LQ Encoder Test", u16WHITE, u16BLACK);

    while (1)
    {
        enc1 = Read_Encoder_SDZ(P02_1_TCP_6, P02_2);   // 周期性读取，读取后清0
        enc2 = Read_Encoder_SDZ(P05_0_TCP_9, P05_1);
        enc3 = Read_Encoder_SDZ(P02_4_TCP_3, P02_3);
        enc4 = Read_Encoder_SDZ(P05_2_TCP_11,P05_3);

        LQ_Debug_Printf("E1:%05d E2:%05d,E3:%05d E4:%05d\n", enc1, enc2, enc3, enc4);

        sprintf(txt, "E1:%05d ", enc1);
        LCD_ShowStr_24(0, 2, txt, u16RED, u16BLACK);  // 重点是这里，用的是24点阵字体
        sprintf(txt, "E2:%05d ", enc2);
        LCD_ShowStr_24(0, 3, txt, u16RED, u16BLACK);
        sprintf(txt, "E3:%05d ", enc3);
        LCD_ShowStr_24(0, 4, txt, u16RED, u16BLACK);
        sprintf(txt, "E4:%05d ", enc4);
        LCD_ShowStr_24(0, 5, txt, u16RED, u16BLACK);

        LED_Ctrl(LEDR, RVS);
        delay_ms(100);
    }
}


/*************************************************************************
*  函数名称：Test_AB_encoder
*  功能说明：正交编码器测试程序
*  参数说明：无
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：测试4路正交编码器，显示编码器值到LCD
*************************************************************************/
void Test_AB_encoder(void)
{

    int16_t enc_ab1, enc_ab2, enc_ab3, enc_ab4;
    char txt[64];

    GPIO_LED_Init();          /* 初始化LED */    
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);    /* 初始化UART用于调试输出 */
    LCD_Init(Screen_Dir0);    /* 初始化LCD */
    LCD_CLS(u16BLACK);

    LQ_Qab_Encoder_Init(P02_1_TCP_6, P02_2_TCP_6_N);    /* 初始化正交编码器0 */
    LQ_Qab_Encoder_Init(P05_0_TCP_9, P05_1_TCP_9_N);    /* 初始化正交编码器1 */
    LQ_Qab_Encoder_Init(P02_3_TCP_4, P02_4_TCP_4_N);    /* 初始化正交编码器2 */
    LQ_Qab_Encoder_Init(P05_2_TCP_11,P05_3_TCP_11_N);   /* 初始化正交编码器3 */

    LCD_ShowStr_24(1, 0, "ENC_QuadDec Test", u16WHITE, u16BLACK);
    
    LQ_Debug_Printf("AB Encoder Test \r\n");


    while (1)
    {

        enc_ab1 = Read_Encoder_QAB(P02_1_TCP_6);        /* 读取编码器值 */
        enc_ab2 = Read_Encoder_QAB(P05_0_TCP_9);        /* 读取编码器值 */
        enc_ab3 = -Read_Encoder_QAB(P02_3_TCP_4);       /* 读取编码器值,板子上引脚顺序不一致 */
        enc_ab4 = Read_Encoder_QAB(P05_2_TCP_11);       /* 读取编码器值 */

        LQ_Debug_Printf("E1:%05d E2:%05d,E3:%05d E4:%05d\n", enc_ab1, enc_ab2, enc_ab3, enc_ab4);

        sprintf(txt, "Enc1: %05d ", enc_ab1);
        LCD_ShowStr_24(0, 2, txt, u16RED, u16BLACK);
        sprintf(txt, "Enc2: %05d ", enc_ab2); 
        LCD_ShowStr_24(0, 3, txt, u16RED, u16BLACK);
        sprintf(txt, "Enc3: %05d ", enc_ab3);
        LCD_ShowStr_24(0, 4, txt, u16RED, u16BLACK);
        sprintf(txt, "Enc4: %05d ", enc_ab4);
        LCD_ShowStr_24(0, 5, txt, u16RED, u16BLACK);
        LED_Ctrl(LED2, RVS);
        delay_ms(100);        /* 延时 */
    }
}

