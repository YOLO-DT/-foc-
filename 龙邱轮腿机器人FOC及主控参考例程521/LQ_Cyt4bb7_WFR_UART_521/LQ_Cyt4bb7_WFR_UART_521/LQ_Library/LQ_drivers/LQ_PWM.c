/*******************************************************************************
 * @file                LQ_PWM.c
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
#include "LQ_PWM.h"

/*************************************************************************
*  函数名称：uint16_t LQ_PWM_Init(GPIO_TCP_t pin, uint32_t fre)
*  功能说明：初始化PWM
*  参数说明：pin：PWM引脚
             fre：成功 PWM频率最大duty，失败：返回0，说明所选通道已被占用
*  函数返回：返回最大PWM占空比
*  修改时间：2026年03月20日
*  备    注：
*************************************************************************/
uint16_t LQ_PWM_Init(GPIO_TCP_t pin, uint32_t fre)
{
  cy_stc_gpio_pin_config_t   pwm_gpio_pin_cfg = {false};
  cy_stc_tcpwm_pwm_config_t pwm_tcpwm_grp_cfg = {false};

  uint32_t fen, cpl, per;
  uint16_t port    = (uint16_t)TCP_GetModule(pin); /* 获取GPIO端口号 */
  uint32_t pin_num = (uint32_t)TCP_GetIndex(pin);  /* 获取GPIO引脚 */
  uint8_t  group   = (uint8_t)TCP_GetGroup(pin);   /* 获取PWM分组 */
  uint16_t chl     = TCP_GetChl(pin);              /* 获取PWM通道 */
  uint8_t  N       = TCP_GetN(pin);                /* 互补通道  */
    /*获取PWM时钟 与分组和通道有关*/
  volatile stc_TCPWM_GRP_CNT_t *TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t *)&TCPWM0->GRP[group].CNT[chl]);

    /* Clock Configuration for TCPWMs */
  if(TCPWMx_GRPx_CNTx_PWM->unCTRL.stcField.u1ENABLED) // 检查当前通道是否已被占用
  {
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
    LQ_Debug_Printf(" TCPWM0_GRP[%d]_CNT[%d]Has been used !!! \r\n --> LQ_TMER.h-->GPIO_TCP_t [P%d_%d]\r\n",group,chl,port,pin_num);
    return 0;  // 通道已启用，说明有重复使用，返回错误
  }
  uint32_t PCLK_TCPWM_Num;

#ifdef CY_INITIAL_TARGET_PERI_FREQ   /** 如果存在 PERI外围时钟 **/
    const uint32_t PWM_CLOCK_FRQ = CY_INITIAL_TARGET_PERI_FREQ; //PERI_FREQ基本外设都是这个PERI_FREQ = 80000000ull 80Mz
#else
    const uint32_t PWM_CLOCK_FRQ = 80000000ul;
#endif
  fen = PWM_CLOCK_FRQ / fre;
  cpl = fen / PWM_MAX_DUTY;    // 目标period≥10000

  if (group == 0)       {    PCLK_TCPWM_Num = PCLK_TCPWM0_CLOCKS0 + chl;    }
  else if (group == 1)  {    PCLK_TCPWM_Num = PCLK_TCPWM0_CLOCKS256 + chl;  }
  else if (group == 2)  {    PCLK_TCPWM_Num = PCLK_TCPWM0_CLOCKS512 + chl;  }

  Cy_SysClk_HfClkEnable(CY_SYSCLK_HFCLK_2); // 开启时钟 CLK_HF2   都使用的PERI 80MHz


  Cy_SysClk_PeriphAssignDivider((en_clk_dst_t)PCLK_TCPWM_Num, (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_PWM_NUM);
  /*PWM 分频设置 使用80MHz时钟（分频器值=0）以获得更好的分辨率 */
  Cy_SysClk_PeriphSetDivider(
                              Cy_SysClk_GetClockGroup((en_clk_dst_t)PCLK_TCPWM_Num),
                              (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE,
                               TCPWM_DIVIDER_PWM_NUM,
                               TCPWM_DIVIDER_PWM_VALUE
                              );

  /*启用分频器*/
  Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)PCLK_TCPWM_Num), (cy_en_divider_types_t)TCPWM_DIVIDER_TYPE, TCPWM_DIVIDER_PWM_NUM);

  /* pwm_gpio 配置结构体 */
  pwm_gpio_pin_cfg.outVal = 0x01u;                // 引脚输出状态
  pwm_gpio_pin_cfg.driveMode = CY_GPIO_DM_STRONG; // 驱动模式
  if (N == 1){                                    // 高速IO矩阵
            pwm_gpio_pin_cfg.hsiom = (en_hsiom_sel_t)9; }  // 互补通道
  else{     pwm_gpio_pin_cfg.hsiom = (en_hsiom_sel_t)8; }  // 主通道
  Cy_GPIO_Pin_Init((&GPIO->PRT[port]), pin_num, &pwm_gpio_pin_cfg);

    /* pwm 配置结构体 ,仅配置需要设置的，其他默认 0*/
   {
       pwm_tcpwm_grp_cfg.pwmMode           = CY_TCPWM_PWM_MODE_PWM;
       pwm_tcpwm_grp_cfg.cc0MatchMode      = CY_TCPWM_PWM_TR_CTRL2_CLEAR;
       pwm_tcpwm_grp_cfg.overflowMode      = CY_TCPWM_PWM_TR_CTRL2_SET;
       pwm_tcpwm_grp_cfg.underflowMode     = CY_TCPWM_PWM_TR_CTRL2_NO_CHANGE;
       pwm_tcpwm_grp_cfg.cc1MatchMode      = CY_TCPWM_PWM_TR_CTRL2_NO_CHANGE;
       pwm_tcpwm_grp_cfg.runMode           = CY_TCPWM_PWM_CONTINUOUS;
       pwm_tcpwm_grp_cfg.interruptSources  = CY_TCPWM_INT_NONE;
       pwm_tcpwm_grp_cfg.killMode          = CY_TCPWM_PWM_STOP_ON_KILL;
       pwm_tcpwm_grp_cfg.switchInputMode   = CY_TCPWM_INPUT_LEVEL;
       pwm_tcpwm_grp_cfg.reloadInputMode   = CY_TCPWM_INPUT_LEVEL;
       pwm_tcpwm_grp_cfg.startInputMode    = CY_TCPWM_INPUT_LEVEL;
       pwm_tcpwm_grp_cfg.kill0InputMode    = CY_TCPWM_INPUT_LEVEL;
       pwm_tcpwm_grp_cfg.kill1InputMode    = CY_TCPWM_INPUT_LEVEL;
       pwm_tcpwm_grp_cfg.countInputMode    = CY_TCPWM_INPUT_LEVEL;
       pwm_tcpwm_grp_cfg.countInput        = 1ul;
   }

  if (cpl < 1)  {
    pwm_tcpwm_grp_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_1;
    per = PWM_CLOCK_FRQ / 1 / fre;
    pwm_tcpwm_grp_cfg.period = per - 1;
    pwm_tcpwm_grp_cfg.compare0 = per / 2;
  }
  else if (cpl < 2)  {
    pwm_tcpwm_grp_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_2;
    per = PWM_CLOCK_FRQ / 2 / fre;
    pwm_tcpwm_grp_cfg.period = per - 1;
    pwm_tcpwm_grp_cfg.compare0 = per / 2;
  }
  else if (cpl < 4)  {
    pwm_tcpwm_grp_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_4;
    per = PWM_CLOCK_FRQ / 4 / fre;
    pwm_tcpwm_grp_cfg.period = per - 1;
    pwm_tcpwm_grp_cfg.compare0 = per / 2;
  }
  else if (cpl < 8)  {
    pwm_tcpwm_grp_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_8;
    per = PWM_CLOCK_FRQ / 8 / fre;
    pwm_tcpwm_grp_cfg.period = per - 1;
    pwm_tcpwm_grp_cfg.compare0 = per / 2;
  }
  else if (cpl < 16)  {
    pwm_tcpwm_grp_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_16;
    per = PWM_CLOCK_FRQ / 16 / fre;
    pwm_tcpwm_grp_cfg.period = per - 1;
    pwm_tcpwm_grp_cfg.compare0 = per / 2;
  }
  else if (cpl < 32)  {
    pwm_tcpwm_grp_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_32;
    per = PWM_CLOCK_FRQ / 32 / fre;
    pwm_tcpwm_grp_cfg.period = per - 1;
    pwm_tcpwm_grp_cfg.compare0 = per / 2;
  }
  else if (cpl < 64)  {
    pwm_tcpwm_grp_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_64;
    per = PWM_CLOCK_FRQ / 64 / fre;
    pwm_tcpwm_grp_cfg.period = per - 1;
    pwm_tcpwm_grp_cfg.compare0 = per / 2;
  }
  else if (cpl < 128)  {
    pwm_tcpwm_grp_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_128;
    per = PWM_CLOCK_FRQ / 128 / fre;
    pwm_tcpwm_grp_cfg.period = per - 1;
    pwm_tcpwm_grp_cfg.compare0 = per / 2;
  }
  else // 大于128分频的，即fre<=62.5Hz的  也按照128分？eg50Hz最大占空比12500?
  {
    pwm_tcpwm_grp_cfg.clockPrescaler = CY_TCPWM_PRESCALER_DIVBY_128;
    per = PWM_CLOCK_FRQ / 128 / fre;
    pwm_tcpwm_grp_cfg.period = per - 1;
    pwm_tcpwm_grp_cfg.compare0 = per / 2;
  }

  /* Initialize TCPWM0_GRPx_CNTx_PWM_PR as PWM Mode & Enable */
  Cy_Tcpwm_Pwm_Init(TCPWMx_GRPx_CNTx_PWM, &pwm_tcpwm_grp_cfg);
  Cy_Tcpwm_Pwm_Enable(TCPWMx_GRPx_CNTx_PWM);
  Cy_Tcpwm_TriggerStart(TCPWMx_GRPx_CNTx_PWM);
  Cy_Tcpwm_Pwm_SetCompare0(TCPWMx_GRPx_CNTx_PWM,0);
  return PWM_MAX_DUTY; // 返回最大占空比值，实际在设置占空比时生效，范围0~PWM_MAX_DUTY
}


/*************************************************************************
*  函数名称：LQ_Set_Pwm
*  功能说明：设置PWM占空比
*  参数说明：pin：PWM引脚枚举
*           duty：占空比（范围：0-10000，对应0%-100%）
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：占空比自动映射到实际周期值
*************************************************************************/
void LQ_Set_Pwm(GPIO_TCP_t pin, uint32_t duty)
{
   // 限制范围？
  if (duty > 10000)  duty = 10000;

  uint8_t group = (uint8_t)TCP_GetGroup(pin);
  uint16_t chl = TCP_GetChl(pin);
  volatile stc_TCPWM_GRP_CNT_t *TCPWMx = &TCPWM0->GRP[group].CNT[chl];

   // 从硬件读取period
  uint32_t period = TCPWMx->unPERIOD.stcField.u32PERIOD + 1;
   //PWM_MAX_DUTY=10000 直接除精度100% 但多消耗cpu资源约10个周期
  uint32_t actual_duty = (uint32_t)((uint64_t)duty * period / PWM_MAX_DUTY);
  Cy_Tcpwm_Pwm_SetCompare0(TCPWMx, actual_duty);
}
