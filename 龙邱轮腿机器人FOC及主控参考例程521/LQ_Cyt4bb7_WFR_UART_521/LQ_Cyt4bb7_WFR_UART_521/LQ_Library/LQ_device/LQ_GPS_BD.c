/*******************************************************************************
 * @file                LQ_GPS_BD.c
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
#include "LQ_GPS_BD.h"

_SaveData Save_Data;  // 示例化GPS数据结构体
char gps_uart_buf[128];


/*************************************************************************
*  函数名称：void parseGpsBuffer(void)
*  功能说明：北斗1202数据解析
*  参数说明：无
*  函数返回：无
*  修改时间：2023年11月22日
*  备    注：将串口收到的数据分门别类的保存到结构体中
*  接收数据为：$GNRMC,130416.000,A,2236.91843,N,11359.19128,E,0.001,306.28,090720,,,A*4F
*************************************************************************/
void parseGpsBuffer(void)
{
  char *subString;
  char *subStringNext;
  char i = 0;
  if (Save_Data.isGetData)      //如果字符串不为空
  {
    for (i = 0 ; i <= 6 ; i++)  //循环7次
    {
      if (i == 0)
      {
        if ((subString = strchr(Save_Data.GPS_Buffer, ',')) == NULL)  //没有检测到逗号
          while(1);             //解析错误
      }
      else  //检测到逗号，返回逗号的位置
      {
        subString++;    //位置加1（定位到逗号的后一位）
        if ((subStringNext = strchr(subString, ',')) != NULL)//定位下一个逗号的位置
        {
          char usefullBuffer[2];
          switch(i)
          {
          case 1:memcpy(Save_Data.UTCTime, subString, subStringNext - subString);       //两个逗号之间为 时间信息 并转换成北京时间
          Save_Data.UTCTime[1] = Save_Data.UTCTime[1]+ 8;
          if(Save_Data.UTCTime[1] > '9')
          {
            Save_Data.UTCTime[0]++;
            if(Save_Data.UTCTime[0] == '3')
              Save_Data.UTCTime[0] = '0';
            Save_Data.UTCTime[1] = (Save_Data.UTCTime[1] % '9') + '0'-1;
          }
          break;//结束switch
          case 2:memcpy(usefullBuffer,            subString, subStringNext - subString);break; //数据是否有效标志
          case 3:memcpy(Save_Data.latitude,       subString, subStringNext - subString);break;	//获取纬度信息
          case 4:memcpy(Save_Data.N_S,            subString, subStringNext - subString);break;	//获取N/S
          case 5:memcpy(Save_Data.longitude,      subString, subStringNext - subString);break;	//获取经度信息
          case 6:memcpy(Save_Data.E_W,            subString, subStringNext - subString);break;	//获取E/W
          default:break;
          }
          subString = subStringNext;    //下一个逗号位置给第一个指针，
          Save_Data.isParseData = true; //手动给真值，（数据是否解析完成）
          //          if(usefullBuffer[0] == 'A')
          //            Save_Data.isUsefull = true;
          //          else if(usefullBuffer[0] == 'V')
          //            Save_Data.isUsefull = false;
        }
        else
        {
          while(1){LQ_Debug_Printf("error\n");delay_ms(100);};	//解析错误
        }
      }
    }
  }
}

/*************************************************************************
*  函数名称：void Get_InitData(int* Lon_Z, int* Lon_X, int* Lat_Z, int* Lat_X);
*  功能说明：获取经纬度原始值
*  参数说明：Lon_Z（经度整数），Lon_X（经度小数），Lat_Z（纬度整数）,Lat_X（纬度小数）
*  函数返回：无
*  修改时间：2023年11月22日
*  备    注：将结构体中的字符串转换成数据，有两种方式，#if 1：以小数点为分界。#if 0：自己手动调节
*************************************************************************/
char Get_InitData(int* Lon_Z, int* Lon_X, int* Lat_Z, int* Lat_X)
{
#if 1
  //判断纬度值中是否有‘.'有:说明有数据 例如：3946.99715  变化范围在后六位中变化，最后一位不稳定可舍去。取值为3946和99715
  if((strstr(Save_Data.latitude, ".")) != NULL)
  {
    sscanf(Save_Data.latitude, "%d.%d",&(* Lat_Z), &(* Lat_X));
  }
  else
    return 0;
  //经度原理同上 例如：11628.32198  取值为11628 和 32198
  if((strstr(Save_Data.longitude, ".")) != NULL)
  {
    sscanf(Save_Data.longitude, "%d.%d",&(* Lon_Z), &(* Lon_X));
  }
  else
    return 0;
  return 1;
#else
  unsigned num=0;
  //判断纬度值中是否有‘.'有:说明有数据 例如：3946.99715  变化范围在后六位中变化，最后一位不稳定可舍去。
  if((strstr(Save_Data.latitude, ".")) != NULL)
  {
    *Lat_Z = (Save_Data.latitude[0] - '0')*100 + (Save_Data.latitude[1] - '0')*10 + (Save_Data.latitude[2] - '0');
    num    = (Save_Data.latitude[3] - '0')*100000 + (Save_Data.latitude[5] - '0')*10000 + (Save_Data.latitude[6] - '0')*1000 + \
             (Save_Data.latitude[7] - '0')*100 + (Save_Data.latitude[8] - '0')*10 + (Save_Data.latitude[9] - '0');
    *Lat_X = num;       //取值为394 和 699715
  }
  else
    return 0;
  //经度原理同上 例如：11628.32198
  if((strstr(Save_Data.longitude, ".")) != NULL)
  {
    *Lon_Z = (Save_Data.longitude[0] - '0')*1000 + (Save_Data.longitude[1] - '0')*100 + \
             (Save_Data.longitude[2] - '0')*10 + (Save_Data.longitude[3] - '0');
    num    = (Save_Data.longitude[4] - '0')*100000 + (Save_Data.longitude[6] - '0')*10000 + (Save_Data.longitude[7] - '0')*1000 + \
             (Save_Data.longitude[8] - '0')*100 + (Save_Data.longitude[9] - '0')*10 + (Save_Data.longitude[10] - '0');
    *Lon_X = num;       //取值为1162 和 832198
  }
  else
    return 0;
  return 1;
#endif
}





/*************************************************************************
*  函数名称：void BD1202_RX_Callback(uint32_t events, uint8_t channel);
*  功能说明：北斗1202 UART0接收回调函数
*  参数说明：无
*  函数返回：无
*  修改时间：2023年11月22日
*  备    注：SCB0（串口0, RX：P00.0 TX：P00.1）
*************************************************************************/

static char buf_1202;   //北斗接收缓存
static uint8_t Rx_num;
void BD1202_UART0_RX_Callback(uint32_t events, uint8_t channel)
{
   if(events == CY_SCB_UART_RECEIVE_DONE_EVENT)      /* 接收完成    中断标志  */
   {    // 开启下一次1字节接收 UART_RX_BUF_SIZE =1
      Cy_SCB_UART_Receive(SCB_x[UART0], &g_uart_buf[channel][0], UART_RX_BUF_SIZE, &uartx_context[channel]);
      buf_1202 = g_uart_buf[channel][0];
      if(buf_1202 == '\n'||buf_1202 == '\r')  //一帧数据接收完成，将缓存区数据拷贝到目标数组
      {
          sprintf((char*)Save_Data.GPS_Buffer,"%s", ((const char*)gps_uart_buf));
          Save_Data.isGetData=1;  // 接收完成标志位
      	  Rx_num = 0;             // 清0接收计数器
          LED_Ctrl(LEDB,RVS);
      }
      else
      {
      	  gps_uart_buf[Rx_num++] = buf_1202;   //一个一个存到目标数组中
      }
   }
}


/*************************************************************************
*  函数名称：void BD1202_test(void);
*  功能说明：北斗1202测试函数
*  参数说明：无
*  函数返回：无
*  修改时间：2026年04月15日
*  备    注：UART0（RX：P00.0 TX：P00.1）
*            特别注意，若使用LQ_BD1202_V5,GDN与vcc引脚是反的！！！
*            LQ_BD1202_V3是对应的，接线是务必注意线序，然后再上电测！！！
*************************************************************************/
void Test_BD1202(void)
{
  char txt[128];
//  int Lon_IZ=0, Lon_IX=0, Lat_IZ=0, Lat_IX=0;
  double Lon=0.0, Lat=0.0, tim=0.0;

  GPIO_LED_Init();            // LED初始化  
  LCD_Init(Screen_Dir0);      //LCD初始化  0:横屏  1：竖屏
  LCD_CLS(u16BLACK);
  // 串口初始化为 同时注册接收回调函数，用于GPS信号接收存储
  LQ_UART_Init_Config(UART0_RX_P00_0,UART0_TX_P00_1, 115200ul, BD1202_UART0_RX_Callback);

  LCD_ShowStr_24(0,0,"LQ BD_1202 Test",u16WHITE,u16BLACK);// 字符串显示

  while(1)
  {
#if 1
      /*解析方法1：简单粗暴 （获取到的数据直接就是double型数据，数据需要除以100）*/
      if (Save_Data.isGetData)      //如果字符串不为空
      {
          sscanf(Save_Data.GPS_Buffer, "$BDRMC,%lf,A,%lf,N,%lf,E,", &tim, &Lat, &Lon);  // 北斗格式的数据用这个接收
//          sscanf(Save_Data.GPS_Buffer, "$GNRMC,%lf,A,%lf,N,%lf,E,", &tim, &Lat, &Lon);
          sprintf(txt, "Parsing BeiDou");
          LQ_Debug_Printf("Data->%s ;\n",Save_Data.GPS_Buffer);
          LCD_ShowStr_24(1,1,txt,u16RED,u16BLACK);// 字符串显示
          Save_Data.isGetData=0;
      }
      sprintf(txt, "Type:double");
      LCD_ShowStr_24(1,3,txt,u16RED,u16BLACK); // 时间
      sprintf(txt, "T:%f",tim);
      LCD_ShowStr_24(1,4,txt,u16RED,u16BLACK); // 时间
      sprintf(txt, "N:%f",Lat/100);               // 转化成数据
      LCD_ShowStr_24(1,5,txt,u16RED,u16BLACK);
      sprintf(txt, "E:%f",Lon/100);               // 数据
      LCD_ShowStr_24(1,6,txt,u16RED,u16BLACK);

      LED_Ctrl(LEDG,RVS);                         // LED翻转闪烁
      delay_ms(100);
#else

    /*解析方法2：比较通用*/
    parseGpsBuffer();

    sprintf(txt, "T:%s",Save_Data.UTCTime);             //时间
    LCD_ShowStr_24(0,2,txt, u16RED,u16BLACK);
    sprintf(txt, "N:%s",Save_Data.latitude);            // 纬度原始值
    LCD_ShowStr_24(0,3,txt, u16RED,u16BLACK);
    sprintf(txt, "E:%s",Save_Data.longitude);           // 经度原始值
    LCD_ShowStr_24(0,4,txt, u16RED,u16BLACK);
    printf("N:%s\nE:%s\n",Save_Data.latitude, Save_Data.longitude);


    if(Get_InitData(&Lon_IZ, &Lon_IX, &Lat_IZ, &Lat_IX) == 0) //获取原始经纬度值
    {
      Lon_IZ=0;Lon_IX=0;Lat_IZ=0;Lat_IX=0;
    }
    sprintf(txt, "N:%d.%d",Lat_IZ, Lat_IX);             // 转化成数据
    LCD_ShowStr_24(0,6,txt, u16RED,u16BLACK);
    sprintf(txt, "E:%d.%d",Lon_IZ, Lon_IX);             // 数据
    LCD_ShowStr_24(0,7,txt, u16RED,u16BLACK);
    LED_Ctrl(LEDG,RVS);// LED翻转闪烁
    delay_ms(100);
#endif
  }
}


