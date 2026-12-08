/*******************************************************************************
 * @file                LQ_LED.c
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
/*************************************************************************
*  函数名称：void LED_Init(void)
*  功能说明：GPIO初始化函数 LED灯所用P05.4 P08.3 P19.4初始化
*  参数说明：无
*  函数返回：无
*  修改时间：2023年11月22日
*  备  注：
*************************************************************************/
void GPIO_LED_Init(void)
{
  // 初始化,输入口，高电平
  LQ_GPIO_Init_Config(LED0p, GPIO_OUT_STRONG);
  LQ_GPIO_Init_Config(LED1p, GPIO_OUT_STRONG);
  LQ_GPIO_Init_Config(LED2p, GPIO_OUT_STRONG);
  LED_Ctrl(LEDALL, OFF);
}

/*************************************************************************
*  函数名称：void LED_Ctrl(LEDn_e LEDno, LEDs_e sta)
*  功能说明：LED控制
*  参数说明：LEDn_e LEDno编号,LEDs_e sta状态亮/灭/翻转
*  函数返回：按键状态，0/1
*  修改时间：2023年11月22日
*  备    注：
*************************************************************************/
void LED_Ctrl(LEDn_e LEDno, LEDs_e sta)
{
  switch(LEDno)
  {
    case LEDG:
      if(sta==ON)       LQ_Pin_Write(LED0p,0);
      else if(sta==OFF) LQ_Pin_Write(LED0p,1);
      else if(sta==RVS) LQ_Pin_Inv(LED0p);
      break;

    case LEDB:
      if(sta==ON)       LQ_Pin_Write(LED1p,0);
      else if(sta==OFF) LQ_Pin_Write(LED1p,1);
      else if(sta==RVS) LQ_Pin_Inv(LED1p);
      break;

    case LEDR:
      if(sta==ON)       LQ_Pin_Write(LED2p,0);
      else if(sta==OFF) LQ_Pin_Write(LED2p,1);
      else if(sta==RVS) LQ_Pin_Inv(LED2p);
      break;

    case LEDALL:
      if(sta==ON)
      {
        LQ_Pin_Write(LED0p,0);
        LQ_Pin_Write(LED1p,0);
        LQ_Pin_Write(LED2p,0);
      }
      else if(sta==OFF)
      {
        LQ_Pin_Write(LED0p,1);
        LQ_Pin_Write(LED1p,1);
        LQ_Pin_Write(LED2p,1);
      }
      else if(sta==RVS)
      {
        LQ_Pin_Inv(LED0p);
        LQ_Pin_Inv(LED1p);
        LQ_Pin_Inv(LED2p);
      }
      break;
    default:
      break;
  }
}
/*************************************************************************
*  函数名称：void Test_GPIO_LED(void)
*  功能说明：测试核心板LED程序
*  参数说明：无
*  函数返回：无
*  修改时间：2023年11月22日
*  备    注：核心板上的LED灯闪烁--3个LED同时闪烁
*************************************************************************/
void Test_LED(void)
 {
  GPIO_LED_Init();
  while(1)
  {
    LED_Ctrl(LEDALL,RVS);        //3个LED同时闪烁
    delay_ms(100);               //延时等待100ms
  }
 }

/*************************************************************************
*  函数名称：void Test_buzzer(void)
*  功能说明：测试程序
*  参数说明：无
*  函数返回：无
*  修改时间：2023年11月22日
*  备    注：核心板上的LED灯闪烁--3个LED同时闪烁
*************************************************************************/
void Test_buzzer(void)
{
  Buzzer_Init();
  while(1)
  {
    Buzzer_OFF;
    delay_ms(500);       //0.5s
    Buzzer_ON;
    delay_ms(500);
  }
}





















