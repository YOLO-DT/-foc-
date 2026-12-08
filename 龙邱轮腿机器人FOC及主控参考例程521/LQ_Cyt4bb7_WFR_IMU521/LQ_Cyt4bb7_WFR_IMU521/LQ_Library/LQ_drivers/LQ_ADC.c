/*******************************************************************************
 * @file                LQ_ADC.c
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
#include "Config.h"

/*************************************************************************
*  函数名称：void LQ_Init_ADC(GPIO_ADC_t adc_pin)
*  功能说明：ADC初始化
*  参数说明：adc_pin：ADC引脚
*  函数返回：无
*  修改时间：2023年11月23日
*  备    注：
*************************************************************************/
void LQ_ADC_Init(GPIO_ADC_t adc_pin)
{
  cy_stc_gpio_pin_config_t adc_gpio_pin_cfg ={0ul};
  cy_stc_adc_config_t adc_config = {0ul};
  cy_stc_adc_channel_config_t adc_channel_cfg = {false};

  /* 获取ADC组和引脚 */
  uint8_t port, pin_num, group, chl;
  port    = ADC_GetModule(adc_pin);
  pin_num = ADC_GetIndex(adc_pin);
  group   = ADC_GetGroup(adc_pin);
  chl     = ADC_GetChl(adc_pin);

#ifdef CY_INITIAL_TARGET_PERI_FREQ
    const uint32_t periFreq = (uint64_t)CY_INITIAL_TARGET_PERI_FREQ;
#else
    const uint32_t periFreq = 80000000ul;
#endif

  /* ADC clock divider setting */
  uint16_t ADC_PCLK = (uint16_t)PCLK_PASS0_CLOCK_SAR0+group;
  uint32_t divNum = DIV_ROUND_UP(periFreq, ADC_OPERATION_FREQUENCY_MAX_IN_HZ);
  uint32_t actualAdcOperationFreq = periFreq / divNum;
  uint32_t samplingCycle = (uint32_t)DIV_ROUND_UP((ANALOG_IN_SAMPLING_TIME_MIN_IN_NS * (uint64_t)actualAdcOperationFreq), 1000000000ull);

  Cy_SysClk_HfClkEnable(CY_SYSCLK_HFCLK_2); //CLK_HF2 enable 用于TCPWM/SCB/CANFD/ADC
  /* ADC 外设时钟配置 */
  Cy_SysClk_PeriphAssignDivider((en_clk_dst_t)ADC_PCLK, ADC_DIVIDER_TYPE, ADC_CLKDIV_NUM);
  Cy_SysClk_PeriphSetDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)ADC_PCLK), ADC_DIVIDER_TYPE, ADC_CLKDIV_NUM, (divNum - 1ul));
  Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)ADC_PCLK), ADC_DIVIDER_TYPE, ADC_CLKDIV_NUM);

/* ADC GPIO配置初始化 */
  adc_gpio_pin_cfg.driveMode = CY_GPIO_DM_ANALOG;
  adc_gpio_pin_cfg.hsiom     = (en_hsiom_sel_t)0;
  Cy_GPIO_Pin_Init((&GPIO->PRT[port]), pin_num, &adc_gpio_pin_cfg);

  /* ADC结构体初始化配置 */
  {
    adc_config.msbStretchMode      = CY_ADC_MSB_STRETCH_MODE_1CYCLE;
    adc_config.sarMuxEnable        = true;
    adc_config.adcEnable           = true;
    adc_config.sarIpEnable         = true;
  }
   /* ADC通道模式 结构体初始化配置 */
  {
      adc_channel_cfg.triggerSelection          = CY_ADC_TRIGGER_OFF;
      adc_channel_cfg.preenptionType            = CY_ADC_PREEMPTION_FINISH_RESUME;
      adc_channel_cfg.isGroupEnd                = true;
      adc_channel_cfg.doneLevel                 = CY_ADC_DONE_LEVEL_PULSE;
      adc_channel_cfg.pinAddress                = (cy_en_adc_pin_address_t)chl;
      adc_channel_cfg.portAddress               = (cy_en_adc_port_address_t)group;
      adc_channel_cfg.extMuxEnable              = true;
      adc_channel_cfg.preconditionMode          = CY_ADC_PRECONDITION_MODE_OFF;
      adc_channel_cfg.overlapDiagMode           = CY_ADC_OVERLAP_DIAG_MODE_OFF;
      adc_channel_cfg.sampleTime                = samplingCycle;
      adc_channel_cfg.calibrationValueSelect    = CY_ADC_CALIBRATION_VALUE_REGULAR;
      adc_channel_cfg.postProcessingMode        = CY_ADC_POST_PROCESSING_MODE_NONE;
      adc_channel_cfg.resultAlignment           = CY_ADC_RESULT_ALIGNMENT_RIGHT;
      adc_channel_cfg.signExtention             = CY_ADC_SIGN_EXTENTION_UNSIGNED;
      adc_channel_cfg.rangeDetectionMode        = CY_ADC_RANGE_DETECTION_MODE_INSIDE_RANGE;
      adc_channel_cfg.rangeDetectionLoThreshold = 0x0000u;
      adc_channel_cfg.rangeDetectionHiThreshold = 0x0FFFu;
      adc_channel_cfg.mask.grpDone              = true;
  }

  Cy_Adc_Init(((volatile stc_PASS_SAR_t*) &PASS0->SAR[group]), &adc_config);
  Cy_Adc_Channel_Init(((volatile stc_PASS_SAR_CH_t*) &PASS0->SAR[group].CH[chl]), &adc_channel_cfg);

  /* Enable ADC ch. */
  Cy_Adc_Channel_Enable(((volatile stc_PASS_SAR_CH_t*) &PASS0->SAR[group].CH[chl]));
  /* Issue SW trigger */
  Cy_Adc_Channel_SoftwareTrigger(((volatile stc_PASS_SAR_CH_t*) &PASS0->SAR[group].CH[chl]));

}

//static uint16_t               resultBuff[16];
//static cy_stc_adc_ch_status_t statusBuff[16];
//static uint8_t                resultIdx;
//
//void AdcIntHandler(void)
//{
//  //有点离谱，总不能在中断中传入引脚吧？
//    uint8_t group   = ADC_GetGroup(adc_pin);
//    uint8_t chl     = ADC_GetChl(adc_pin);
//    cy_stc_adc_interrupt_source_t intrSource = { false };
//
//    /* Get interrupt source */
//    Cy_Adc_Channel_GetInterruptMaskedStatus(&(PASS0_SAR0+group)->CH[chl], &intrSource);
//
//    if(intrSource.grpDone)
//    {
//        /* Get the result(s) */
//        Cy_Adc_Channel_GetResult(&(PASS0_SAR0+group)->CH[chl], &resultBuff[resultIdx], &statusBuff[resultIdx]);
//
//        /* Display ADC result */
//        printf("\rADC result = %04d          ", resultBuff[resultIdx]);
//
//        /* Increment result idx */
//        resultIdx = (resultIdx + 1) % (sizeof(resultBuff) / sizeof(resultBuff[0]));
//
//        /* Clear interrupt source */
//        Cy_Adc_Channel_ClearInterruptStatus(&(PASS0_SAR0+group)->CH[chl], &intrSource);
//
//        /* Trigger next conversion */
//        Cy_Adc_Channel_SoftwareTrigger(&(PASS0_SAR0+group)->CH[chl]);
//    }
//    else
//    {
//        // Unexpected interrupt
//        CY_ASSERT(false);
//    }
//}
//
//void LQ_ADC_Init_IRQ(GPIO_ADC_t adc_pin)
//{
//   cy_stc_sysint_irq_t adc_irq_cfg;
//
//  /* 获取ADC组和引脚 */
//  uint8_t chl   = ADC_GetChl(adc_pin);
//   /* Register ADC interrupt handler and enable interrupt */
//   {
//       adc_irq_cfg.sysIntSrc  = (cy_en_intr_t)((uint32_t)pass_0_interrupts_sar_0_IRQn + chl),
//       adc_irq_cfg.intIdx     = CPUIntIdx3_IRQn;
//       adc_irq_cfg.isEnabled  = true;
//   }
//   Cy_SysInt_InitIRQ(&adc_irq_cfg);
//   Cy_SysInt_SetSystemIrqVector(adc_irq_cfg.sysIntSrc, AdcIntHandler);   // 注册中断回调函数
//   NVIC_SetPriority(adc_irq_cfg.intIdx, 0ul);   // 中断优先级
//   NVIC_EnableIRQ(adc_irq_cfg.intIdx);
//
//}

/*************************************************************************
*  函数名称：uint16_t Read_ADC(GPIO_ADC_t adc_pin)
*  功能说明：ADC读取
*  参数说明：adc_pin：ADC引脚
*  函数返回：ADC读取值
*  修改时间：2023年11月23日
*  备    注：
*************************************************************************/
uint16_t Read_ADC(GPIO_ADC_t adc_pin)
{
  uint8_t group, chl;
  uint16_t value1;
  cy_stc_adc_ch_status_t status;

  group = ADC_GetGroup(adc_pin);
  chl = ADC_GetChl(adc_pin);

  /* Get the result(s) */
  Cy_Adc_Channel_GetResult(((volatile stc_PASS_SAR_CH_t*) &PASS0->SAR[group].CH[chl]), &value1, &status);

  /* Trigger next conversion */
  Cy_Adc_Channel_SoftwareTrigger(((volatile stc_PASS_SAR_CH_t*) &PASS0->SAR[group].CH[chl]));

  return value1;

}


/*************************************************************************
*  函数名称：uint16_t get_ADC_average_value(GPIO_ADC_t adc_pin, uint8_t times)
*  功能说明：ADC读取
*  参数说明：adc_pin：ADC引脚 times：读取次数
*  函数返回：ADC读取值
*  修改时间：2026年3月23日
*  备    注：
*************************************************************************/
uint16_t get_ADC_average_value(GPIO_ADC_t adc_pin, uint8_t times)
{
  uint8_t group, chl;
  uint16_t value;
  uint32_t result = 1;
  cy_stc_adc_ch_status_t status;

  group = ADC_GetGroup(adc_pin);
  chl = ADC_GetChl(adc_pin);

  for(uint8_t i = 0; i <= times; i++)
  {
      /* Get the result(s) */
      Cy_Adc_Channel_GetResult(((volatile stc_PASS_SAR_CH_t*) &PASS0->SAR[group].CH[chl]), &value, &status);
      Cy_Adc_Channel_SoftwareTrigger(((volatile stc_PASS_SAR_CH_t*) &PASS0->SAR[group].CH[chl]));
      result += value;
  }
  return (uint16_t)(result / times);
}

/*************************************************************************
*  函数名称：void Test_ADC(void)
*  功能说明：ADC测试函数
*  参数说明：无
*  函数返回：无
*  修改时间：2023年11月23日
*  备    注：测试母板ADC接口
*************************************************************************/
void Test_ADC(void)
{
  char txt[32];

  uint16_t ADC62, ADC63, ADC64, ADC65, ADC66, ADC67;

  GPIO_LED_Init();
  LCD_Init(Screen_Dir0); // LCD初始化  0,1：竖屏 2,3:横屏 
  LCD_CLS(u16BLACK);
  LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200, NULL);

  LQ_ADC_Init(ADC0_CH2_P06_2);
  LQ_ADC_Init(ADC0_CH3_P06_3);
  LQ_ADC_Init(ADC0_CH4_P06_4);
  LQ_ADC_Init(ADC0_CH5_P06_5);
  LQ_ADC_Init(ADC0_CH6_P06_6);
  LQ_ADC_Init(ADC0_CH7_P06_7);
  LCD_ShowStr_24(0, 0, "Test ADC Read ", u16WHITE, u16BLACK);
  LQ_Debug_Printf(" LQ ADC TEST.. \n\r");
  
  while(1)
  {
    ADC62 = Read_ADC(ADC0_CH2_P06_2);
    ADC63 = Read_ADC(ADC0_CH3_P06_3);
    ADC64 = Read_ADC(ADC0_CH4_P06_4);
    ADC65 = Read_ADC(ADC0_CH5_P06_5);
    ADC66 = Read_ADC(ADC0_CH6_P06_6);
    ADC67 = Read_ADC(ADC0_CH7_P06_7);
//    
    snprintf(txt,sizeof(txt), "P06_2:%04d", ADC62);  // 将变量填充到字符串的对应位置，并将字符串存放到txt[]中
    LCD_ShowStr_24(0, 1, txt, u16RED, u16BLACK);     // 显示24*12字符串
    snprintf(txt,sizeof(txt), "P06_3:%04d", ADC63);
    LCD_ShowStr_24(0, 2, txt, u16RED, u16BLACK);    
    snprintf(txt,sizeof(txt), "P06_4:%04d", ADC64);
    LCD_ShowStr_24(0, 3, txt, u16RED, u16BLACK);    
    snprintf(txt,sizeof(txt), "P06_5:%04d", ADC65);
    LCD_ShowStr_24(0, 4, txt, u16RED, u16BLACK);    
    snprintf(txt,sizeof(txt), "P06_6:%04d", ADC66);
    LCD_ShowStr_24(0, 5, txt, u16RED, u16BLACK);    
    snprintf(txt,sizeof(txt), "P06_7:%04d", ADC67);
    LCD_ShowStr_24(0, 6, txt, u16RED, u16BLACK);      
//    LQ_Debug_Printf("ADC1 62:%04d  63:%04d \n",ADC62, ADC63);
//    LQ_Debug_Printf("ADC2 64:%04d  65:%04d \n",ADC64, ADC65);
//    LQ_Debug_Printf("ADC3 66:%04d  67:%04d \n",ADC66, ADC67);

    LED_Ctrl(LED0, RVS);
    delay_ms(100);
  }
}







