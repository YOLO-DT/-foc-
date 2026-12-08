/*******************************************************************************
 * @file                LQ_Telecontrol.c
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
#include <stdio.h>
#include <string.h>
#include <stdint.h>

RemoteData_t lora_data;  // 实例LOAR遥控器数据结构体
static char loar_buf[128];       // 遥控器数据接收缓存

void Telecontrol_update(void)
{
    static char *start;
    static char numbers[9][10];
    static uint8_t count = 0;

    if((start =strstr((const char *)loar_buf,"A6A8K:"))!= NULL)
    {
         start +=6;
         while (count < 9)
         {
             if (*start == '-' || (*start >= '0' && *start <= '9'))
             {
                 int i = 0;
                 while ((*start >= '0' && *start <= '9') || *start == '-')
                 {
                     numbers[count][i++] = *start++;
                 }
                 numbers[count][i] = '\0';
                 count++;
             }
             else
             {
                 start++;
             }
         }
         lora_data.K   = (uint8_t)atoi(numbers[0]);
         lora_data.A   = (uint8_t)atoi(numbers[1]);
         lora_data.B   = (uint8_t)atoi(numbers[2]);
         lora_data.C   = (uint8_t)atoi(numbers[3]);
         lora_data.D   = (uint8_t)atoi(numbers[4]);
         lora_data.L   = (int16_t)atoi(numbers[5]);
         lora_data.L_U = (int16_t)atoi(numbers[6]);
         lora_data.R   = (int16_t)atoi(numbers[7]);
         lora_data.R_U = (int16_t)atoi(numbers[8]);
         LED_Ctrl(LEDG, RVS);
//         LQ_Debug_Printf("K%d,A%d,B%d,C%d,D%d,L%d,R%d\r\n",lora_data.K,\
//          lora_data.A,lora_data.B,lora_data.C,lora_data.D,lora_data.L,lora_data.R);
    }
    else
    {
        LQ_Debug_Printf("Frame header not found！\n");
    }
}


/**************************************************************
 * void Telecontrol_UartRxcallback(uint32_t events, uint8_t channel)
 * 帧头：A6A8,帧尾：B9C9
 *************************************************************/
static char Rx_buf;   // 接收缓存器
static uint8_t Rnum;  // 接收计数器
void Telecontrol_UartRxcallback(uint32_t events, uint8_t channel)
{
   if(events == CY_SCB_UART_RECEIVE_DONE_EVENT) // 判断中断事件类型
   {
        /* 开启下一次接收，将按照1字节收到后中断 用户代码 UART_RX_BUF_SIZE = 1 */
        Cy_SCB_UART_Receive(SCB_x[channel], &g_uart_buf[channel][0], 1, &uartx_context[channel]);
        Rx_buf = g_uart_buf[channel][0]; 
        if(Rnum ==0 && Rx_buf == 'A')
        {
            loar_buf[Rnum] = Rx_buf;
            Rnum++;
        }
        else if(Rnum == 1 && Rx_buf == '6')
        {
            loar_buf[Rnum] = Rx_buf;
            Rnum++;
        }
        else if(Rnum == 2 && Rx_buf == 'A')
        {
            loar_buf[Rnum] = Rx_buf;
            Rnum++;
        }
        else if(Rnum == 3 && Rx_buf == '8')
        {
            loar_buf[Rnum] = Rx_buf;
            Rnum++;
        }
         else if(Rnum > 3 && loar_buf[0] == 'A' && loar_buf[1] == '6' && loar_buf[2] == 'A' && loar_buf[3] == '8' && Rnum < 80)
        {
            loar_buf[Rnum] = Rx_buf;
            Rnum++;
            if(loar_buf[Rnum -1] == '9' && loar_buf[Rnum-2] == 'C' && loar_buf[Rnum-3] == '9' && loar_buf[Rnum-4] == 'B')
            {              
                Rnum = 0;
                lora_data.Rec_OK = true;
//                LED_Ctrl(LEDG, RVS);
            }
        }
        else    //不满足，舍弃一帧数据
        {
            Rnum = 0;
        }
    }
}



void  Test_Telecontrol(void)
{
    char txt[64];

    GPIO_LED_Init();
    // LCD初始化
    LCD_Init(Screen_Dir0);
    delay_ms(20);
    LCD_CLS(u16BLACK);
    
    // 注意使用UART7时，先后初始化问题，以免后初始化覆盖先初始化，尤其在用到回调函数时！！！
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200, NULL);
    // 注册中断回调函数
    LQ_UART_Register_Callback(UART7, Telecontrol_UartRxcallback);
    
    // 接收时尽量避免发送或禁止发送，以免中断接收被干扰，接收异常
    delay_ms(20);         //延时等待
    
    while(1)
    {
        if(lora_data.Rec_OK == true)   // 接收完成
        {
            lora_data.Rec_OK = false;
            Telecontrol_update();   // 开始解析
        }
        sprintf(txt, "K:%1d", lora_data.K);
        LCD_ShowStr_16(1, 1, txt, u16RED, u16BLUE);

        sprintf(txt, "L:%4d R:%4d", lora_data.L_U,lora_data.R_U);
        LCD_ShowStr_16(1, 3, txt, u16RED, u16BLUE);
        sprintf(txt, "L:%4d R:%4d", lora_data.L,lora_data.R);
        LCD_ShowStr_16(1, 5, txt, u16RED, u16BLUE);

        sprintf(txt, "A:%1d B:%1d C:%1d D:%1d", lora_data.A,lora_data.B,lora_data.C,lora_data.D);
        LCD_ShowStr_16(1, 7, txt, u16RED, u16BLUE);

//        LQ_Debug_Printf("K%d,A%d,B%d,C%d,D%d,L%d,R%d\r\n",lora_data.K,\
//          lora_data.A,lora_data.B,lora_data.C,lora_data.D,lora_data.L,lora_data.R);

        LED_Ctrl(LEDB, RVS); // 四个LED同时闪烁
        delay_ms(100);        // 延时
    }
}
