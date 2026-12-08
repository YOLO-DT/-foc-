/*******************************************************************************
 * @file                LQ_counter.c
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
*  函数名称：void LQ_Counter_Init(GPIO_TCP_t Cnt_Pin)
*  功能说明：外部输入计数器初始化
*  参数说明：Cnt_Pin：计数器引脚
*  函数返回：无
*  修改时间：2023年11月23日
*  备    注：
*************************************************************************/
void LQ_Counter_Init(GPIO_TCP_t Cnt_Pin)
{
  cy_stc_gpio_pin_config_t     tcpwm_trigpio_cfg ={0};
  cy_stc_tcpwm_counter_config_t  tcpwm_counter_cfg;

  uint16_t port = (uint16_t)TCP_GetModule(Cnt_Pin);    /*获取GPIO端口*/
  uint32_t pin_num = (uint32_t)TCP_GetIndex(Cnt_Pin);  /*获取GPIO引脚*/
  uint8_t group = (uint8_t)TCP_GetGroup(Cnt_Pin);      /*获取PWM分组 */
  uint16_t chl = TCP_GetChl(Cnt_Pin);                  /*获取PWM通道 */
  uint8_t cnt_N = TCP_GetN(Cnt_Pin);                   /*互补输出    */

  volatile stc_TCPWM_GRP_CNT_t* TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[group].CNT[chl]);

  if(TCPWMx_GRPx_CNTx_PWM->unCTRL.stcField.u1ENABLED) // 检查当前通道是否已被占用
  {
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
    LQ_Debug_Printf(" TCPWM0_GRP[%d]_CNT[%d]Has been used !!! \r\n --> LQ_TMER.h-->GPIO_TCP_t [P%d_%d]\r\n",group,chl,port,pin_num);
    return;  // 通道已启用，说明有重复使用，返回错误
  }
  /*获取PWM时钟 与分组和通道有关*/
  uint32_t PCLK_TCPWM_Num;
  if (group == 0)     {  PCLK_TCPWM_Num = PCLK_TCPWM0_CLOCKS0 + chl;}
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
  if(cnt_N == 1)  {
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
*  函数名称：uint32_t get_counter_value(GPIO_TCP_t Cnt_Pin)
*  功能说明：计数器累计值
*  参数说明：Cnt_Pin：外部输入脉冲引脚
*  函数返回：外部输入计数值
*  修改时间：2023年11月23日
*  备    注：注意，这里没有清零计数器，所以每次读取的值都是累加的
*           建议放置在定时器中定时读取并清零计数器，以获取每个时间段内的增量计数值。
*************************************************************************/
uint32_t get_counter_value(GPIO_TCP_t Cnt_Pin)
{
  uint32_t g_CntValResult;

  /*获取PWM分组*/
  uint8_t group = (uint8_t)TCP_GetGroup(Cnt_Pin);
  /*获取PWM通道*/
  uint16_t chl = TCP_GetChl(Cnt_Pin);

  volatile stc_TCPWM_GRP_CNT_t* TCPWMx_GRPx_CNTx_PWM = ((volatile stc_TCPWM_GRP_CNT_t*) &TCPWM0->GRP[group].CNT[chl]);

  g_CntValResult = Cy_Tcpwm_Counter_GetCounter(TCPWMx_GRPx_CNTx_PWM);
  Cy_Tcpwm_Counter_SetCounter(TCPWMx_GRPx_CNTx_PWM, 0);  // 读数后清零
  return g_CntValResult;
}

