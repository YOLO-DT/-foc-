/*******************************************************************************
 * @file                LQ_OLED096.h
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


#ifndef _LQOLED_H
#define _LQOLED_H

#include <stdint.h>


void OLED_Init(void);			//OLED初始化
void OLED_Fill(void);			//OLED全亮
void OLED_CLS(void);      //OLED清屏
void OLED_PutPixel(unsigned char x,unsigned char y);      //画一个点
void OLED_ClrDot(unsigned char x,unsigned char y);        //清除8个点
void OLED_Rectangle(unsigned char x1,unsigned char y1,unsigned char x2,unsigned char y2,unsigned char gif);//画矩形
void OLED_P6x8Str(unsigned char x,unsigned char y, char ch[]);                                             //写入一组标准ASCII字符串
void OLED_P8x16Str(unsigned char x,unsigned char y, char ch[]);                                            //写入一组标准ASCII字符串
void OLED_P14x16Str(unsigned char x,unsigned char y,unsigned char ch[]);                                   //输出汉字字符串
void OLED_Show_BMP(unsigned char x0,unsigned char y0,unsigned char wide,unsigned char high,const unsigned char * bmp);//显示BMP图片 最大 128×64
void OLED_Show_LQLogo(void);                                   //显示龙邱图片128×64
void OLED_Show_Frame80(void);                                  //画边线 OV7725显示图像时 可以用这个画边线
void OLED_Show_Frame94(void);                                  //画边线 MT9V034显示图像时 可以用这个画边线
void OLED_Road(unsigned short high, unsigned short wide, unsigned char *Pixle);//OLED 二值化图像显示
void OLED_WrCmd(unsigned char cmd);                 //OLED命令
void OLED_Set_Pos(unsigned char x, unsigned char y);//OLED设置点
void Test_OLED(void);                               //OLED 测试函数

#endif


