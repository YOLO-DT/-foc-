/*******************************************************************************
 * @file                LQ_GPS_BD.h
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

#ifndef __LQ_GPS_BD_H
#define __LQ_GPS_BD_H

typedef struct SaveData
{
  char GPS_Buffer[128]; //完整数据
  char isGetData;		//是否获取到GPS数据
  char isParseData;	    //是否解析完成
  char UTCTime[11];		//UTC时间
  char latitude[11];	//纬度
  char N_S[2];		    //N/S
  char longitude[12];	//经度
  char E_W[2];		    //E/W
  char isUsefull;		//定位信息是否有效
} _SaveData;

typedef struct UseData  //实际的差值
{
  int lat_err;          //纬度差
  int lon_err;          //经度差
  int lat_centre;       //弧形赛道中心点纬度
  int lon_centre;       //弧形赛道中心点经度
  float radius;         //圆弧的半径
  float distan_next;    //与下一个目标点的距离
  float distan_centre;  //与圆心的距离
  float lat_cent_err;   //与中心的纬度差
  float lon_cent_err;   //与中心的经度差
  float lat_next_err;   //下一个点的纬度差
  float lon_next_err;   //下一个点的经度差

} _UseData;


extern char gps_uart_buf[128];

extern _SaveData Save_Data;

void parseGpsBuffer(void);

void Test_BD1202(void);
char Get_InitData(int* Lon_Z, int* Lon_X, int* Lat_Z, int* Lat_X);

#endif









