/*******************************************************************************
 * @file                LQ_IPSLCD.h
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

#ifndef __LQ_IPSLCD_H__
#define __LQ_IPSLCD_H__

#include "Config.h"
#include <stdio.h>
#include "stdint.h"
#include "LQ_GPIO.h"
#include "LQ_Hard_SPI.h"

/*******************接口定义******************************/

#define IPS_LCD_HARDSPI      (1)     //使用硬件SPI则将其置1  软件SPI置0 (推荐硬件SPI)
extern uint16_t LCD_W, LCD_H;        // LCD宽度和高度，初始化设置屏幕类型时被更改

typedef enum
{
    Screen_Dir0 = 0, // 竖屏，排针在屏幕的上侧
    Screen_Dir1 = 1, // 竖屏，排针在屏幕的下侧
    Screen_Dir2 = 2, // 横屏，排针在屏幕的右侧
    Screen_Dir3 = 3, // 横屏，排针在屏幕的左侧
}show_dir_t;

// 龙邱IPS 模块  SPI管脚定义
#define IPS_CS                  (P07_3)     //IPS CS管脚
#define IPS_DC                  (P07_7)     //IPS DC 管脚
#define IPS_RST                 (P07_5)     //IPS RST管脚
#if (1 == IPS_LCD_HARDSPI)     /** 硬件SPI选择 **/
#define IPS_SPIx                (SPI5)
#define IPS_SPI_MODE            (SPI_MODE_0     )
#define IPS_SPI_SCLK            (SPI5_CLK_P07_2 )
#define IPS_SPI_MISO            (SPI5_MISO_P07_0)
#define IPS_SPI_MOSI            (SPI5_MOSI_P07_1)
#define IPS_SPI_CS              (SPI5_SEL0_P07_3)   // 若硬件CS 无法使用，随便选一个对应组的空未使用引脚
#elif (0 == IPS_LCD_HARDSPI)   /** 使用软件SPI  **/
#define IPS_DI                  (P07_1)     //IPS DI管脚
#define IPS_CK                  (P07_2)     //IPS CK管脚
// 软件SPI管脚操作宏定义
#define IPS_DI_H                LQ_Pin_Write(IPS_DI, 1)
#define IPS_DI_L                LQ_Pin_Write(IPS_DI, 0)
#define IPS_CK_H                LQ_Pin_Write(IPS_CK, 1)
#define IPS_CK_L                LQ_Pin_Write(IPS_CK, 0)
#define IPS_CS_H                LQ_Pin_Write(IPS_CS, 1)
#define IPS_CS_L                LQ_Pin_Write(IPS_CS, 0)
#endif  // IPS_LCD_HARDSPI
// 硬件SPI管脚定义，使用SCB5，P07.2~P07.5
#define IPS_DC_H                LQ_Pin_Write(IPS_DC, 1)
#define IPS_DC_L                LQ_Pin_Write(IPS_DC, 0)
#define IPS_RST_H               LQ_Pin_Write(IPS_RST,1)
#define IPS_RST_L 	            LQ_Pin_Write(IPS_RST,0)
#define IPS_CS_H                LQ_Pin_Write(IPS_CS, 1)
#define IPS_CS_L                LQ_Pin_Write(IPS_CS, 0)

#if (defined(IPS114) || defined(IPS130) || defined(IPS154) || defined(IPS200) )
//画笔颜色
#define u16WHITE                   0xFFFF
#define u16BLACK                   0x0000
#define u16BLUE                    0x001F
#define u16BRED                    0XF81F
#define u16GRED                    0XFFE0
#define u16GBLUE                   0X07FF
#define u16RED                     0xF800 //红色
#define u16MAGENTA                 0xF81F
#define u16GREEN                   0x07E0
#define u16CYAN                    0x7FFF
#define u16YELLOW                  0xFFE0
#define u16BROWN                   0XBC40 // 棕色
#define u16BRRED                   0XFC07 // 棕红色
#define u16GRAY                    0X8430 // 灰色
#define u16DARKBLUE                0X01CF // 深蓝色
#define u16LIGHTBLUE               0X7D7C // 浅蓝色
#define u16GRAYBLUE                0X5458 // 灰蓝色
#define u16LIGHTGREEN              0X841F // 浅绿色
#define u16LGRAY                   0XC618 // 浅灰色(PANNEL),窗体背景色
#define u16LGRAYBLUE               0XA651 // 浅灰蓝色(中间层颜色)
#define u16LBBLUE                  0X2B12 // 浅棕蓝色(选择条目的反色)
#endif // IPS114||IPS130||IPS154||IPS200

/*写入命令*/
void LCD_Write_Cmd(unsigned char cmd);
/*写入8位数据*/
void LCD_Write_Byte(unsigned char dat);
/*写入16位数据*/
void LCD_Write_Word(unsigned int dat);
/*设置起始和结束地址*/
void LCD_Address_Set(unsigned int x1,unsigned int y1,unsigned int x2,unsigned int y2);
/* 设置屏幕宽高 */
void set_LCD_WH(show_dir_t dir);
/*LQ IPS 1.14寸屏幕初始化*/
void LCD_Init(show_dir_t dir);
/*在指定位置画线*/
void LCD_DrawPoint(unsigned int x,unsigned int y,unsigned int color);
/*指定位置填充指定颜色*/
void LCD_Fill(unsigned int xsta,unsigned int ysta,unsigned int xend,unsigned int yend,unsigned int color);
/*清屏*/
void LCD_CLS(unsigned int color);
/*画线*/
void LCD_Draw_Line(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color_dat);
/*画矩形框*/
void LCD_Draw_Rectangle(unsigned char xs,unsigned char ys,unsigned char xe,unsigned char ye,unsigned short color_dat);
/*画圆*/
void LCD_Draw_Circle(unsigned char x,unsigned char y,unsigned char r,unsigned short color_dat);
/*显示图片*/
void LCD_ShowPicture(unsigned int x, unsigned int y, unsigned int length, unsigned int width,const unsigned char pic[]);

/*显示单个字符*/
void LCD_ShowChar(unsigned int x,unsigned int y,unsigned char num,unsigned int fc,unsigned int bc,unsigned char sizey,unsigned char mode);
/*显示字符串*/
void LCD_ShowString(unsigned int x,unsigned int y,char *p,unsigned int fc,unsigned int bc,unsigned char sizey,unsigned char mode);
/*显示12*6大小的字符串*/
void LCD_ShowStr_12(unsigned int x,unsigned int y, char *p,unsigned int fc,unsigned int bc);
/*显示16*8大小的字符串*/
void LCD_ShowStr_16(unsigned int x,unsigned int y, char *p,unsigned int fc,unsigned int bc);
/*显示24*12大小的字符串*/
void LCD_ShowStr_24(unsigned int x,unsigned int y, char *p,unsigned int fc,unsigned int bc);
/*显示32*16大小的字符串*/
void LCD_ShowStr_32(unsigned int x,unsigned int y, char *p,unsigned int fc,unsigned int bc);
/*显示汉字*/
void LCD_ShowChinese(unsigned int x,unsigned int y,char *s,unsigned int fc,unsigned int bc,unsigned char sizey);

/*显示龙邱logo*/
void LCD_Show_Logo(unsigned char xs,unsigned char ys);

void LCDSPI_Road( unsigned char wide_start, unsigned char high_start,unsigned char high, unsigned char wide, unsigned char *Pixle);
void LCDSPI_BinRoad( unsigned char wide_start, unsigned char high_start,unsigned char high, unsigned char wide, unsigned char *Pixle);

void Test_IPSLCD(void);


#endif /*LQ_IPS_LCD.h*/
