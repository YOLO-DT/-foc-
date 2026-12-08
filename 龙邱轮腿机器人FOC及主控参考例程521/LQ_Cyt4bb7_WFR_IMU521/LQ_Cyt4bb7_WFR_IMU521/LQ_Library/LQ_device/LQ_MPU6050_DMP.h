/*******************************************************************************
 * @file                LQ_MPU6050_DMP.h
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

//#ifndef _LQ_MPU6050_DMP_
//#define _LQ_MPU6050_DMP_
//
//extern short   gyro[3], accel[3], sensors;
//extern float   Pitch, Roll;
//
//unsigned short inv_row_2_scale(const signed char *row);
//
//int LQ_DMP_Init(void);
//int LQ_DMP_Read(void);
//void Test_LQDMP(void);
//
//extern int LQ_I2C_Write(unsigned char addr, unsigned char reg, unsigned int len, unsigned char *dat);
//extern int LQ_I2C_Read(unsigned char addr, unsigned char reg, unsigned int len, unsigned char *buf);
////extern void delayms(u16 nms);
////extern void delayus(u16 nus);
//
//// 初始化使用
//int mpu_set_gyro_fsr(unsigned short fsr);
//int mpu_set_accel_fsr(unsigned char fsr);
//int mpu_set_lpf(unsigned short lpf);
//int mpu_set_sample_rate(unsigned short rate);
//int dmp_set_orientation(unsigned short orient);
//int mpu_write_mem(unsigned short mem_addr, unsigned short length, unsigned char *lqda);
//int mpu_read_mem(unsigned short mem_addr, unsigned short length, unsigned char *lqda);
//int mpu_reset_fifo_in_dmp_enable_feature(void);
//int mpu_reset_fifo_in_mpu_set_dmp_state(void);
//
//// 读值使用
//int dmp_read_fifo(short *gyro, short *accel, long *quat, short *sensors, unsigned char *more);
//
//#endif
