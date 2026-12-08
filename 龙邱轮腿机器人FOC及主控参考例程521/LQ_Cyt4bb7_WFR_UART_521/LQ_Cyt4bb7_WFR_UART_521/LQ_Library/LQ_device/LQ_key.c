/*******************************************************************************
 * @file                LQ_key.c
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
*  函数名称：void GPIO_KEY_Init(void)
*  功能说明：按键初始化
*  参数说明：无
*  函数返回：无
*  修改时间：2024年11月22日
*  备    注：
*************************************************************************/
void GPIO_KEY_Init(void)
{
  // 引脚初始化
  LQ_GPIO_Init_Config(KEY0p, GPIO_IN_HIGHZ);
  LQ_GPIO_Init_Config(KEY1p, GPIO_IN_HIGHZ);
  LQ_GPIO_Init_Config(KEY2p, GPIO_IN_HIGHZ);
  LQ_GPIO_Init_Config(KEY3p, GPIO_IN_HIGHZ);
  LQ_GPIO_Init_Config(DSW0p, GPIO_IN_HIGHZ);
  LQ_GPIO_Init_Config(DSW1p, GPIO_IN_HIGHZ);
}

/*************************************************************************
*  函数名称：unsigned char KEY_Read(KEYn_e KEYno)
*  功能说明：读取按键状态
*  参数说明：KEYn_e KEYno:按键编号
*  函数返回：按键状态，0/1
*  修改时间：2024年11月22日
*  备    注：
*************************************************************************/
unsigned char KEY_Read(KEYn_e KEYno)
{
    switch(KEYno)
    {
      case KEY0:  return LQ_Pin_Read_In(KEY0p); break;//按键0
      case KEY1:  return LQ_Pin_Read_In(KEY1p); break;//按键1
      case KEY2:  return LQ_Pin_Read_In(KEY2p); break;//按键2
      case KEY3:  return LQ_Pin_Read_In(KEY3p); break;//按键3
      case DSW0:  return LQ_Pin_Read_In(DSW0p); break;//拨码开关0
      case DSW1:  return LQ_Pin_Read_In(DSW1p); break;//拨码开关1
      default:    return 0XFF;                  break;
    }
}


/*************************************************************************
*  函数名称：unsigned char KEY_Read_All(void)
*  功能说明：读取全部按键
*  参数说明：无
*  函数返回：全部按键状态
*  修改时间：2024年11月22日
*  备    注：读取全部按键状态，方便集中使用
*************************************************************************/
unsigned char KEY_Read_All(void)
{
   unsigned char tm=0;

   tm = (LQ_Pin_Read_In(KEY0p)|(LQ_Pin_Read_In(KEY1p)<<1)|(LQ_Pin_Read_In(KEY2p)<<2));
   if(tm==0x07)
	{
	   return 0;
	}

   return  (~tm)&0X07;
}

/*************************************************************************
*  函数名称：void Test_GPIO_KEY(void)
*  功能说明：按键测试
*  参数说明：无
*  函数返回：无
*  修改时间：2024年11月22日
*  备    注：
*************************************************************************/
void Test_GPIO_KEY(void)
 {
  unsigned char k=0xFF;
  GPIO_LED_Init();
  GPIO_KEY_Init();
  while(1)
  {
    k= KEY_Read(KEY0)& KEY_Read(KEY1)& KEY_Read(KEY2)& KEY_Read(KEY3);

    if(k==0) LED_Ctrl(LEDALL, ON); //按键0/1/2按下，LED灯亮
    else     LED_Ctrl(LEDALL, OFF);//按键0/1/2松开，LED灯灭

    delay_ms(100);                //延时
  }
 }



//外部中断测试
void Test_ExTI_Callback(uint32_t pinMask)
{
  if (pinMask & (1<<5))  // P21端口，判断是否是5号引脚触发
  {
    /* pin0触发 */
     LED_Ctrl(LEDG,RVS);
  }
}



/*************************************************************************
*  函数名称：void Test_reed(void)
*  功能说明：外部中断测试
*  参数说明：无
*  函数返回：无
*  修改时间：2024年11月22日
*  备    注：
*************************************************************************/
void Test_GPIO_ExINT(void)
{
//  LQ_GPIO_Exit_InitConfig(REEDp, LQ_GPIO_INTR_FALLING);
  LQ_GPIO_Exit_Init(P21_5, LQ_GPIO_INTR_FALLING, Test_ExTI_Callback, 3);  // P21端口5引脚外部中断初始化，下降沿触发

  GPIO_LED_Init();
  while(1)
  {
    delay_ms(100);
  }
}
