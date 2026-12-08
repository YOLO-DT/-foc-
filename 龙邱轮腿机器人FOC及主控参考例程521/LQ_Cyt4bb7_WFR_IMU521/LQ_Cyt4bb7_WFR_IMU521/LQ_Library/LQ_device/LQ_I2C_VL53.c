/*******************************************************************************
 * @file                LQ_I2C_VL53.c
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
 * @update              2026年5月02日
 *******************************************************************************/

#include "include.h"
#include <stdint.h>
#include <stdio.h>

#if (0 == VL53_HARD_I2C)
  Soft_I2C_cfg_t   vl53_i2c_cfg;       // 实例 I2C
#endif


/*************************************************************************
 * @brief   VL53 写 n 个字节到16位寄存器地址.
 * @param   reg ：16位寄存器地址.
 * @param   val ：写入数据缓冲区.
 * @param   len ：写入长度.
 * @return  0成功，1失败.
 *************************************************************************/
uint8_t vl53_write_n_byte(uint16_t reg, uint8_t *val, uint8_t len)
{
#if (1 == VL53_HARD_I2C)
    return (LQ_I2C_Write_NByte16(VL53_I2Cx, VL53ADDR, reg, val, len) != CY_SCB_I2C_SUCCESS) ? 1 : 0;
#else
    soft_i2c_write_n_byte(&vl53_i2c_cfg, reg, val, len);
    return 0;
#endif
}

/*************************************************************************
 * @brief   VL53 从16位寄存器地址读 n 个字节.
 * @param   reg ：16位寄存器地址.
 * @param   val ：存放数据缓冲区.
 * @param   len ：读取长度.
 * @return  0成功，1失败.
 *************************************************************************/
uint8_t vl53_read_n_byte(uint16_t reg, uint8_t *val, uint8_t len)
{
#if (1 == VL53_HARD_I2C)
    return (LQ_I2C_Read_NByte16(VL53_I2Cx, VL53ADDR, reg, val, len) != CY_SCB_I2C_SUCCESS) ? 1 : 0;
#else
    soft_i2c_read_n_byte(&vl53_i2c_cfg, reg, val, len);
    return 0;
#endif
}

/*************************************************************************
 * @brief   VL53 写 1 个字节到16位寄存器地址.
 * @param   reg ：16位寄存器地址.
 * @param   val ：写入的数据.
 * @return  0成功，1失败.
 *************************************************************************/
uint8_t vl53_write_byte(uint16_t reg, uint8_t val)
{
    return vl53_write_n_byte(reg, &val, 1);
}

/*************************************************************************
 * @brief   VL53 从16位寄存器地址读 1 个字节.
 * @param   reg ：16位寄存器地址.
 * @return  读取到的数据.
 *************************************************************************/
uint8_t vl53_read_byte(uint16_t reg)
{
    uint8_t val = 0;
    vl53_read_n_byte(reg, &val, 1);
    return val;
}

/*************************************************************************
 * @brief   VL53 初始化.
 * @return  0成功，1失败（设备未响应或ID不匹配）.
 * @note    初始化I2C并验证设备ID，设置连续测量模式.
 *************************************************************************/
uint8_t vl53_init(void)
{
    uint8_t model_id;

#if (1 == VL53_HARD_I2C)
    LQ_I2C_Init_Config(vl53_I2C_SDA, vl53_I2C_SCL, 100000ul);              // 初始化 硬件I2C
#else
    vl53_i2c_cfg.scl = vl53_I2C_SCL;
    vl53_i2c_cfg.sda = vl53_I2C_SDA;
    vl53_i2c_cfg.addr = VL53ADDR;
    soft_i2c_init(vl53_i2c_cfg);       // 初始化 软件I2C
#endif

    delay_ms(10);

    /* 读取设备型号ID验证VL53L0X是否在线 */
    model_id = vl53_read_byte(VL53L0X_REG_IDENTIFICATION_MODEL_ID);
    if(model_id != VL53L0X_MODEL_ID_EXPECTED)
    {
        return 1;  // 设备不存在或ID不匹配
    }

    /* 设置连续测量模式 */
    if(vl53_write_byte(VL53L0X_REG_SYSRANGE_START, VL53L0X_SYSRANGE_MODE_CONTINUOUS) != 0)
    {
        return 1;  // 写入失败
    }

    return 0;
}

/*************************************************************************
 * @brief   读取 VL53 测量距离值.
 * @return  测量到的距离值(mm)，0xFFFF表示读取失败.
 *************************************************************************/
uint16_t vl53_read_distance(void)
{
    uint8_t dis_buf[2] = {0};
    if(vl53_read_n_byte(VL53L0X_REG_RESULT_DIST, dis_buf, 2) != 0)
    {
        return 0xFFFF;  // 读取失败
    }
    return (uint16_t)((dis_buf[0] << 8) | dis_buf[1]);
}


/********************************************************************************
 * @brief   VL53 测试函数.
 *          初始化完成后, 屏幕显示 VL53 距离测量值.
 * @note    VL53 使用的 I2C 引脚, P12_2 为 SCL, P12_1 为 SDA
 ********************************************************************************/
void Test_vl53_l0x(void)
{
    char txt[32];
    LCD_Init(Screen_Dir0); // LCD初始化  0,1:横屏  2,3：竖屏
    LCD_CLS(u16BLACK);      // 清屏
    delay_ms(100);

    if(vl53_init() != 0)
    {
        LCD_ShowStr_24(1, 1, "VL53 Not Found!", u16RED, u16LIGHTBLUE);
        return;
    }

    LCD_ShowStr_24(1, 1, "VL53 Test", u16RED, u16LIGHTBLUE);

    while (1)
    {
        uint16_t dist = vl53_read_distance();
        if(dist == 0xFFFF)
        {
            sprintf(txt, "Distance: ERROR ");
        }
        else
        {
            sprintf(txt, "Distance:%06u mm", dist);
        }
        LCD_ShowStr_24(1, 3, txt, u16BLACK, u16WHITE);
        delay_ms(50);
    }
}

