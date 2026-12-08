/*
********************************************************************************************************************
 * foc_calib_flash.h - FOC校准数据统一存储接口
 *
 * 功能说明:
 *   - 主用 Work Flash 存储校准数据
 *   - EEPROM (M24C08) 作为备用存储
 *   - 自动降级：Work Flash 失败时自动使用 EEPROM
 *   - 读取时优先 Work Flash，无效时尝试 EEPROM
 *
 * 存储策略:
 *   写入: Work Flash → (失败) → EEPROM
 *   读取: Work Flash → (无效) → EEPROM
 *******************************************************************************************************************
*/

#ifndef _FOC_CALIB_STORAGE_H_
#define _FOC_CALIB_STORAGE_H_

#include <stdint.h>

//============================================================================
// 状态码定义
//============================================================================
#define STORAGE_OK              0   // 操作成功
#define STORAGE_ERR_INIT        1   // 未初始化
#define STORAGE_ERR_FLASH       2   // Work Flash 失败
#define STORAGE_ERR_EEPROM      3   // EEPROM 失败
#define STORAGE_ERR_BOTH        4   // Work Flash 和 EEPROM 都失败
#define STORAGE_ERR_INVALID     5   // 数据无效

#define TEST_STORAGE_OK         0
#define TEST_STORAGE_WRITE_ERR  1
#define TEST_STORAGE_READ_ERR   2
#define TEST_STORAGE_VERIFY_ERR 3

// 兼容旧版 foc_calib_flash.h 的宏定义
#define FOC_CALIB_OK            STORAGE_OK
#define FOC_CALIB_ERR           STORAGE_ERR_BOTH
#define TEST_FLASH_OK           TEST_STORAGE_OK
#define TEST_FLASH_WRITE_ERR    TEST_STORAGE_WRITE_ERR
#define TEST_FLASH_READ_ERR     TEST_STORAGE_READ_ERR
#define TEST_FLASH_VERIFY_ERR   TEST_STORAGE_VERIFY_ERR



//============================================================================
// 数据结构 (与 foc_calib_flash.h 兼容)
//============================================================================
typedef struct
{
    uint32_t magic;                // 魔数 0x4F434143 ("FOCA")
    uint32_t version;              // 版本号 0x0001
    float el_angle_offset;         // 电角度偏移
    float adc_offset[2];           // ADC通道偏置
    uint32_t calibration_time;     // 校准时间戳
    uint32_t calibration_count;    // 校准次数
    uint8_t flags;                 // 标志位(bit0=1有效)
    uint8_t reserved[3];
} foc_calib_data_t;

// motor_position_data_t 已在 foc_control.h 中定义
// typedef struct { float motor_angle; float cum_angle; } motor_position_data_t;

//============================================================================
// 全局变量
//============================================================================
extern foc_calib_data_t calib_data;

//============================================================================
// API 函数声明
//============================================================================

/* 初始化存储系统 (Work Flash + EEPROM) */
void foc_storage_init(void);

/* 初始化 Flash (简化版) */
void foc_calib_init(void);

/* 保存校准数据 (Work Flash 优先，失败自动降级到 EEPROM) */
uint8_t foc_calib_save(const foc_calib_data_t *data);

/* 读取校准数据 (优先 Work Flash，无效时尝试 EEPROM) */
uint8_t foc_calib_load(foc_calib_data_t *data);

/* 擦除校准数据 (Work Flash + EEPROM) */
void foc_calib_erase(void);

/* 保存电机位置 (Work Flash 优先) */
uint8_t motor_position_save(motor_position_data_t* data);

/* 读取电机位置 (优先 Work Flash) */
uint8_t motor_position_load(motor_position_data_t* data);

/* 存储系统测试 */
uint8_t foc_calib_flash_test(void);

/* 获取上次存储使用的介质 (0=WorkFlash, 1=EEPROM, 0xFF=失败) */
uint8_t foc_storage_get_last_medium(void);
void dump_all_cm0_config(void);



#endif /* _FOC_CALIB_STORAGE_H_ */
