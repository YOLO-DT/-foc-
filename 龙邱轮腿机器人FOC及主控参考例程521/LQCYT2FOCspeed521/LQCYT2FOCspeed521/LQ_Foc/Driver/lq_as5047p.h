#ifndef _AS5047P_H_
#define _AS5047P_H_

#include "allheader.h"
/* ============================ 基础时钟参数配置 ============================ */
/**
 * @brief 外设时钟源频率（Hz）
 * @note  CYT2BL3外设时钟默认80MHz
 */
#define SOURCE_CLOCK_FRQ               80000000ul

/**
 * @brief 内核时钟频率（Hz）
 * @note  CYT2BL3内核时钟最高支持160MHz
 */
#define CORE_CLOCK_FRQ                160000000ul

/**
 * @brief SPI通讯波特率（Hz）
 * @note  FOC驱动板与主控SPI通讯速率，8MHz
 */
#define SCB_SPI_BAUDRATE               8000000ul

/**
 * @brief SPI过采样倍数
 * @note  16倍过采样，用于提高SPI通讯稳定性
 */
#define SCB_SPI_OVERSAMPLING           40ul

/**
 * @brief SPI核心时钟频率（Hz）
 * @note  计算公式：波特率 * 过采样倍数 = 10MHz * 16 = 160MHz
 */
#define SCB_SPI_CLOCK_FREQ             (SCB_SPI_BAUDRATE * SCB_SPI_OVERSAMPLING)

/**
 * @brief 分频器默认编号
 * @note  时钟分频器默认选择1号通道
 */
#define DIVIDER_NO_1                   (1u)
   
void AS5047P_SCB3_Init(void);
void AS5047P_SCB4_Init(void);
uint16_t as5047p_scb3_read_data(uint16_t addr);
uint16_t as5047p_scb4_read_data(uint16_t addr);
void SetPeripheFracDiv24_5(uint64_t targetFreq, uint64_t sourceFreq, uint8_t divNum);
float get_output_shaft_angle(void);

#endif