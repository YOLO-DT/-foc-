/*******************************************************************************
 * @file                LQ_CCD.c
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

#define CCD_AO_INIT()           LQ_ADC_Init(ADC0_CH5_P06_5)
#define CCD_AO_GET(value)       value=Read_ADC(ADC0_CH5_P06_5);
#define CCD_CLK_INIT()          LQ_GPIO_Init_Config(P17_1, GPIO_OUT_STRONG);
#define CCD_SI_INIT()           LQ_GPIO_Init_Config(P17_2, GPIO_OUT_STRONG);

#define CCD_CLK_H()             LQ_Pin_Write(P17_1,1)
#define CCD_CLK_L()             LQ_Pin_Write(P17_1,0)

#define CCD_SI_H()              LQ_Pin_Write(P17_2,1)
#define CCD_SI_L()              LQ_Pin_Write(P17_2,0)

#define CCD_DELAY(us)           Cy_SysTick_DelayInUs(us*10)

void ccd_init()
{
  CCD_AO_INIT();
  CCD_CLK_INIT();
  CCD_SI_INIT();
  return;
}

void ccd_collect(uint16_t *p)
{
    unsigned char i;
    unsigned int  temp = 0;

    CCD_SI_H();              //SI  = 1
    CCD_DELAY(1);
    CCD_CLK_H();             // CLK = 1
    CCD_DELAY(1);
    CCD_SI_L();              // SI  = 0
    CCD_DELAY(1);

    for(i=0; i<128; i++)
    {
        CCD_DELAY(1);
        CCD_CLK_H();         // CLK = 1
        CCD_DELAY(1);
        CCD_AO_GET(temp);
        *p++ = temp;
        CCD_CLK_L();        // CLK = 0
    }

    CCD_DELAY(1);
    CCD_CLK_H();            // CLK = 1
    CCD_DELAY(1);
    CCD_CLK_L();            // CLK = 0
  return;
}
void test_ccd()
{
    TFTSPI_Init(1);        //LCD初始化  0:横屏  1：竖屏，2，3
    TFTSPI_CLS(u16BLUE);   //蓝色屏幕
    uint16_t ccd_buf[128];      //存储128位ccd图像
    ccd_init();
    char txt[32];
    for(;;)
    {
      ccd_collect(ccd_buf);
      for(int i=0;i<128;i++)
      {
          if(ccd_buf[i]>2000)
          {
            TFTSPI_Draw_Dot(i,8,u16WHITE);
          }else{
            TFTSPI_Draw_Dot(i,8,u16BLACK);
          }
      }                            //ccd扫描

      sprintf(txt,"ccd_buf[64] %04d",ccd_buf[64]);      //显示图像中间像素值
      TFTSPI_P8X16Str(0,1,txt,u16WHITE,u16BLACK);

    }

}
