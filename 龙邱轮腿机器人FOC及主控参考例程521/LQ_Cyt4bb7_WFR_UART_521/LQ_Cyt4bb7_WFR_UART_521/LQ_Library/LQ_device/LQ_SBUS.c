/*******************************************************************************
 * @file                LQ_SBUS.c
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
#include "LQ_SBUS.h"
#include "LQ_IPSLCD.h"

uint8_t sbus_Rx_fini_flag;            // 接收使能控制标志位
uint8_t sbus_buf[sbus_buf_len];       // SBUS 数据25字节


/*以下注释可能不准确，原因是通道位置可以用遥控器进行设置，不同设置对应的不一样*/
// 数据类型   自定义通道对应键值名称  初始值
uint16_t R_H = 0; // 右手左右
uint16_t R_V = 0; // 右手上下
uint16_t L_V = 0; // 左手上下
uint16_t L_H = 0; // 左手左右
uint16_t SWA = 0; // A开关
uint16_t SWB = 0; // B开关
uint16_t SWC = 0; // C开关
uint16_t SWD = 0; // D开关
uint16_t SWE = 0; // E开关
uint16_t VRF = 0; // F开关
uint16_t VRG = 0; // G开关
uint16_t SWH = 0; // H开关

uint16_t VrA = 0;    // 左旋钮
uint16_t VrB = 0;    // 右旋钮
uint16_t VrC = 0;    // 左旋钮-后
uint16_t VrD = 0;    // 右旋钮-后
uint16_t CH_Flg = 0; // 信号中断标志位

//uint16_t sbus_chl_data[18];

/*************************************************************************
 *  函数名称：void update_sbus(void)
 *  功能说明：遥控器解析函数
 *  参数说明：无
 *  函数返回：无
 *  修改时间：2023年11月23日
 *  备    注：十通道解析，不同遥控器可能数据组成不同，需要根据遥控器接收机的手册进行修改
 *************************************************************************/
void update_sbus()
{
  /*10 通道解析 对应关系根据不同品牌遥控器通道 数据可能键值名称有所不同但通道值一致，若有不同需要自己校对修改*/
  //    sbus_chl_data[0]= sbus_buf[0];                                                       //帧头 15=0x0F           100%               140%
  R_H = (sbus_buf[2] & 0X07) << 8 | sbus_buf[1] >> 0;                     // 右手水平左中右       0314-1005-1694； 0039-1005-1981
  R_V = (sbus_buf[3] & 0X3F) << 5 | sbus_buf[2] >> 3;                     // 右手上下上中下       0306-0994-1693； 0008-0975-1949
  L_V = (sbus_buf[5] & 0X01) << 10 | sbus_buf[4] << 2 | sbus_buf[3] >> 6; // 左手上下上中下       0306-0999-1693；
  L_H = (sbus_buf[6] & 0X0F) << 7 | sbus_buf[5] >> 1;                     // 左手水平左中右       0306-1002-1690；
  SWC = (sbus_buf[7] & 0X7F) << 4 | sbus_buf[6] >> 4;                     // SWC左旋钮顺时针左右  0074-1925；      0000-2000
  VrA = (sbus_buf[9] & 0X03) << 9 | sbus_buf[8] << 1 | sbus_buf[7] >> 7;  // SWD右旋钮顺时针左右  0074-1925；      0000-2000
  SWH = (sbus_buf[10] & 0X1F) << 5 | sbus_buf[9] >> 2;                    // C键上中下            0042-0488-0965； 0000-0488-1008
  VrB =  sbus_buf[11] << 3 | sbus_buf[10] >> 5;                           // D键上下              0074-1925；      0000-2000
  SWB = (sbus_buf[13] & 0X07) << 8 | sbus_buf[12] >> 0;                   // SWA左拉杆顺时针左右  0074-1925；      0000-2000
  SWA = (sbus_buf[14] & 0X3F) << 5 | sbus_buf[13] >> 3;                   // SWB左拉杆顺时针左右  0085-1931；      0000-2000
  //  memset(sbus_buf,0,sbus_buf_len);  // 解析完清空缓存区，防止上一帧遗留数据干扰
}

/*************************************************************************
 *  函数名称：sbus_uart_rxcallback(uint32_t events, uint8_t channel)
 *  功能说明：SUBS信号数据 串口中断接收回调函数
 *  参数说明：events：中断类型，channel：UARTx中断通道
 *  函数返回：无
 *  修改时间：2026年04月10日
 *  备    注：SBUS数据帧读取，帧头：0x0F,帧尾：0x00 每帧数据25字节
 *************************************************************************/

static uint8_t Snum=0,tsun = 0;
static char Rx_buf;
void sbus_uart_rxcallback(uint32_t events, uint8_t channel)
{
   if(events == CY_SCB_UART_RECEIVE_DONE_EVENT) // 判断中断事件类型
   {
        /* 开启下一次接收，将按照1字节收到后中断 用户代码 UART_RX_BUF_SIZE = 1 */
        Cy_SCB_UART_Receive(SCB_x[channel], &g_uart_buf[channel][0], 1, &uartx_context[channel]);
        Rx_buf = g_uart_buf[channel][0];
        memset(&g_uart_buf[channel][0],0,1);  // 清空缓存区
        if(sbus_Rx_fini_flag == 1)         // 是否开启接收 标志位，由外部应用控制
        {
          if (Snum == 0 && Rx_buf == 0x0F) //帧头
          {
            sbus_buf[Snum] = Rx_buf;
            Snum++;
//            LED_Ctrl(LEDG, RVS);          // LED闪烁 指示程序运行状态
          }
          else if(Snum != 0)
          {
//            LED_Ctrl(LEDG, RVS);          // LED闪烁 指示程序运行状态
            sbus_buf[Snum] = Rx_buf;
            Snum++;
            if (Snum > 24)                //接收数据超过24，表示一帧接收完成
            {
              sbus_Rx_fini_flag = 0;      //接收完一帧 后停止接收，等待外部应用解析或开启下一次接收
              if (sbus_buf[0] == 0x0F && sbus_buf[24] == 0x00 && Snum == 25)    //接受完一帧数据
              {
                  update_sbus();          //数据解析函数
                  memset(sbus_buf,0,sbus_buf_len);
              }
              Snum = 0;                   //清0计数器
            }
          }
       }
   }
}


/*************************************************************************
*  函数名称：void Test_sbus(void)
*  功能说明：遥控器测试函数
*  参数说明：无
*  函数返回：无
*  修改时间：2023年11月23日
*  备    注：CYT4母版上自带 SBUS-UART-TTL，
             通信方式采用SBUS（波特率100000）接收机为蓝灯模式。
*************************************************************************/
void Test_sbus(void)
{
  char txt[32];

  GPIO_LED_Init();
  LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
  LCD_Init(Screen_Dir0); // LCD初始化  0,1：竖屏 2,3:横屏
  LCD_CLS(u16BLACK);

  //  SBUS串口初始化100000bps,同时注册中断接收回调函数
  LQ_UART_Init_Config(UART8_RX_P12_0, UART8_TX_P12_1, 100000ul, sbus_uart_rxcallback);
  LCD_ShowStr_24(1, 0, "LQ SBUS Test ", u16RED, u16BLACK);

  LQ_Debug_Printf("sbus init ok\r\n");

  while (1)
  {
    // uart7 debug串口打印数据信息
//    LQ_Debug_Printf("RH:%04d LV:%04d RV:%04d LH:%04d VA:%04d VB:%04d SC:%04d SD:%04d SA:%04d SB:%04d\n"\
//           ,R_H,L_V,R_V,L_H,SWH,VRF,SWC,SWD,SWA,SWB);
    sbus_Rx_fini_flag = 1;     // 开始接收下一帧数据

    sprintf(txt, "D1:%04d D2:%04d", R_H, R_V);
    LCD_ShowStr_24(0, 2, txt, u16RED, u16BLACK);
    sprintf(txt, "D3:%04d D4:%04d", L_V, L_H);
    LCD_ShowStr_24(0, 3, txt, u16RED, u16BLACK);
    sprintf(txt, "D5:%04d D6:%04d", SWC, VrA);
    LCD_ShowStr_24(0, 4, txt, u16RED, u16BLACK);
    sprintf(txt, "D7:%04d D8:%04d", VrB, SWA);
    LCD_ShowStr_24(0, 5, txt, u16RED, u16BLACK);
    sprintf(txt, "D9:%04d 10:%04d", SWB, SWH);
    LCD_ShowStr_24(0, 6, txt, u16RED, u16BLACK);
    
    delay_ms(100);
    LED_Ctrl(LEDG,RVS);
  }
}
