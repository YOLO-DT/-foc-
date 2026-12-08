/*******************************************************************************
 * @file                LQ_CAN.h
 * @brief               本文件是LQ_CYT4BB7_Library 软件开源库文件的一部分
 * @copyright           版权所有 (C) 2025-2026 北京龙邱科技有限公司
 * @website             http://www.lqist.cn
 * @taobao              http://longqiu.taobao.com
 *
 * @description         龙邱科技 CYT4BB7核心板 CAN/CANFD驱动库声明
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
 * @author              chiusir
 * @email               chiusir@163.com
 * @version             V2.0.0
 * @update              2026年5月1日
 *******************************************************************************/

#ifndef __LQ_CAN_H__
#define __LQ_CAN_H__
#include "Config.h"

/**
 *   CANFD GPIO 复用 HSIOM = 21
 *   CANFD0: 4个通道 (CH0-CH3)
 *   CANFD1: 4个通道 (CH0-CH3)
 **/

/* CAN 通道引脚提取宏 */
#define Get_CAN_Port(pin)      (((pin) >> 12) & 0x0F)   // 获取CANFD控制器号(0/1)
#define Get_CAN_Chl(pin)       (((pin) >> 8) & 0x0F)    // 获取通道号(0-3)
#define Get_CAN_GPIO_Port(pin) (((pin) >> 4) & 0x0F)    // 获取端口
#define Get_CAN_GPIO_Pin(pin)  ((pin) & 0x0F)           // 获取引脚号

/** TX引脚枚举, TXn/RXn中的n表示通道号, CYT4BB7两组CAN共8个可用通道 **/
typedef enum {
    // CAN0
    CAN0_TX0_P02_0 = 0x0020,
    CAN0_TX0_P08_0 = 0x0080,   //  (备选)
    CAN0_TX1_P00_2 = 0x0102,
    CAN0_TX2_P06_2 = 0x0262,
    CAN0_TX2_P12_0 = 0x02C0,   //  (备选)
    CAN0_TX3_P03_0 = 0x0330,
    // CAN1
    CAN1_TX0_P14_0 = 0x10E0,
    CAN1_TX0_P23_0 = 0x1070,   //  (备选)
    CAN1_TX1_P12_4 = 0x11C4,
    CAN1_TX1_P17_0 = 0x1110,   //  (备选)
    CAN1_TX1_P21_5 = 0x1155,   //  (备选)
    CAN1_TX2_P18_6 = 0x1286,
    CAN1_TX2_P20_3 = 0x1243,   //  (备选)
    CAN1_TX3_P15_0 = 0x13F0,
    CAN1_TX3_P19_0 = 0x1330,   //  (备选)
} can_tx_ch_t;

/** RX引脚枚举 **/
typedef enum {
    // CAN0
    CAN0_RX0_P02_1 = 0x0021,
    CAN0_RX0_P08_1 = 0x0081,   // (备选)
    CAN0_RX1_P00_3 = 0x0103,
    CAN0_RX2_P06_3 = 0x0263,
    CAN0_RX2_P12_1 = 0x02C1,   // (备选)
    CAN0_RX3_P03_1 = 0x0331,
    // CAN1
    CAN1_RX0_P14_1 = 0x10E1,
    CAN1_RX0_P23_1 = 0x1071,   // (备选)
    CAN1_RX1_P12_5 = 0x11C5,
    CAN1_RX1_P17_1 = 0x1111,   // (备选)
    CAN1_RX1_P22_1 = 0x1161,   // (备选)
    CAN1_RX2_P18_7 = 0x1287,
    CAN1_RX3_P15_1 = 0x13F1,
    CAN1_RX3_P19_1 = 0x1331,   // (备选)
} can_rx_ch_t;

/**  波特率枚举 (80MHz时钟, 自动选择最佳tq配置) **/
typedef enum {
    // 经典CAN标称波特率
    CAN_BAUD_100K = 100,    // 100kbps (8tq, p=99)
    CAN_BAUD_125K = 125,    // 125kbps (8tq, p=79)
    CAN_BAUD_250K = 250,    // 250kbps (8tq, p=39)
    CAN_BAUD_500K = 500,    // 500kbps (8tq, p=19) [推荐默认]
    CAN_BAUD_1M   = 1000,   // 1Mbps   (8tq, p=9)

    // CAN FD快速数据波特率 (仅用于FD模式fast_baud参数,推荐1M/2Mbps，4/5M目前板子压力测试稳定性不佳)
    CANFD_BAUD_1M = 1000,   // 1Mbps  (8tq, p=9)
    CANFD_BAUD_2M = 2000,   // 2Mbps  (8tq, p=4)
    CANFD_BAUD_4M = 4000,   // 4Mbps  (10tq,p=2), 采样80%
    CANFD_BAUD_5M = 5000,   // 5Mbps  (8tq, p=1)
} can_baud_t;

/** 工作模式枚举 **/
typedef enum {
    CAN_MODE_CLASSIC = 0,   // 经典CAN模式 (最大8字节数据)
    CAN_MODE_FD      = 1,   // CAN FD模式 (最大64字节数据, BRS使能)
} can_mode_t;

/** CANFD 通道枚举 **/
typedef enum {
    CAN0_CH0 = 0,
    CAN0_CH1,
    CAN0_CH2,
    CAN0_CH3,
    CAN1_CH0,
    CAN1_CH1,
    CAN1_CH2,
    CAN1_CH3,
} can_ch_t;

/** 通道转换宏 **/
#define CAN_CH_PORT(ch)    ((ch) >> 2)    // 获取控制器号: 0=CANFD0, 1=CANFD1
#define CAN_CH_NUM(ch)     ((ch) & 0x03)  // 获取通道号: 0-3

/** 接收回调函数类型 (len为实际数据字节数, 非DLC编码) **/
typedef void (*can_rx_callback_t)(uint32_t id, uint8_t len, uint8_t *data, bool isExt);
/**
 * @brief 引脚配置结构体
 *
 * 将GPIO端口+引脚号+配置打包, 方便循环初始化
 */
typedef struct
{
  volatile stc_GPIO_PRT_t* portReg;  // GPIO端口寄存器指针 (如GPIO_PRT8)
  uint8_t pinNum;                    // 引脚编号 (0~15)
  cy_stc_gpio_pin_config_t cfg;      // PDL库引脚配置结构体
} stc_pin_config;
/*============================================================================
 * 函数声明
 *============================================================================*/

/****************************************************************************
 * @brief  CAN/CANFD初始化
 * @param  tx_pin    TX引脚枚举
 * @param  rx_pin    RX引脚枚举
 * @param  baud      波特率 (CAN_BAUD_100K ~ CANFD_BAUD_5M)
 * @param  mode      工作模式 (CAN_MODE_CLASSIC / CAN_MODE_FD)
 * @return CAN通道枚举 (CAN0_CH0 - CAN1_CH3)
 * @note   初始化后需调用 LQ_CAN_Register_RxCallback 注册接收回调
 ****************************************************************************/
can_ch_t LQ_CAN_Init(can_tx_ch_t tx_pin, can_rx_ch_t rx_pin, can_baud_t baud, can_mode_t mode);
can_ch_t LQ_CAN1_Init(can_baud_t baud, can_mode_t mode);
/****************************************************************************
 * @brief  注册接收回调函数
 * @param  ch       CAN通道 (CAN0_CH0 - CAN1_CH3)
 * @param  callback 回调函数指针, 传NULL则取消回调
 ****************************************************************************/
void LQ_CAN_Register_RxCallback(can_ch_t ch, can_rx_callback_t callback);

/****************************************************************************
 * @brief  CAN发送数据帧
 * @param  ch    CAN通道 (CAN0_CH0 - CAN1_CH3)
 * @param  id    帧ID (标准帧11位 / 扩展帧29位)
 * @param  len   数据字节数 (经典CAN: 0-8, CAN FD: 0-64, 自动转换为DLC编码)
 * @param  data  数据缓冲区指针
 * @param  isExt 是否扩展帧 (false=标准帧, true=扩展帧)
 * @note   自动根据初始化时的模式选择经典CAN或CAN FD格式
 ****************************************************************************/
void LQ_CAN_Send(can_ch_t ch, uint32_t id, uint8_t len, uint8_t *data, bool isExt);
void LQ_FOC_CAN_Send(can_ch_t ch, uint32_t id, uint8_t len, uint8_t *data, bool isExt);
/****************************************************************************
 * @brief  动态设置CAN波特率
 * @param  ch        CAN通道 (CAN0_CH0 - CAN1_CH3)
 * @param  baud      标称波特率
 * @param  fast_baud 快速数据波特率 (仅FD模式有效, 经典CAN传0)
 * @note   需在CAN初始化后调用
 ****************************************************************************/
void LQ_CAN_SetBaud(can_ch_t ch, can_baud_t baud, can_baud_t fast_baud);


#endif /* __LQ_CAN_H__ */
