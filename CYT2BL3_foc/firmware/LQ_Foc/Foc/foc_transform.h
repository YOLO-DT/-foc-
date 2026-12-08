/*
******************************************************************************
* @file    foc_transform.h
* @brief   FOC 坐标变换与数学函数头文件
* @version 3.3
* @date    2026.03.25
* @IDE     IAR9.40.1
* @author  北京龙邱智能科技有限公司 chiusir
* @note    本文件包含 FOC 控制相关数学变换
* @note    包含正弦表 + 坐标变换 + 电流PID等
* @note    支持速度/位置/转矩/校准等模式
* @note    Clarke / Park 变换
* @note    三角函数查表
* @note    SVPWM 生成
* @note    电流幅值计算等
* @note    用于机器人关节电机FOC控制
******************************************************************************
*/

#ifndef _foc_transform_H_  // 防止头文件重复包含
#define _foc_transform_H_

/* ==================== 公共头文件 ==================== */
#include "allheader.h"
#include "foc_homing.h"

// 全局变量 - 当前控制模式：速度/位置/转矩等
extern uint8_t control_mode;
// 全局变量 - 目标位置给定
extern float target_position; 


/* ============================ 正弦表相关宏定义 ============================ */
/**
 * @brief 正弦表初始化，用于快速三角函数计算
 * @note  7200点对应0~360度，0.05度分辨率，查表精度高
 * @note  3600点对应0~360度，0.1度分辨率，占用内存 3600 * 4字节 = 14400字节，约14KB
 */
#ifndef FOC_SIN_TABLE_SIZE
#define FOC_SIN_TABLE_SIZE  5400U
#endif

#ifndef PI
#define PI (3.1415926f)
#endif

#ifndef PI2
#define PI2 (6.2831853f)
#endif

#ifndef PI1_2
#define PI1_2 (1.5707963f)
#endif

#ifndef PI1_3
#define PI1_3 (1.0471976f)
#endif

#ifndef PI1_4
#define PI1_4 (0.7853982f)
#endif

#ifndef PI1_6
#define PI1_6 (0.5235988f)
#endif

#ifndef PI2_3
#define PI2_3 (2.0943952f)
#endif

#ifndef PI3_2
#define PI3_2 (4.1887903f)
#endif

#ifndef SQRT2
#define SQRT2 (1.4142136f)
#endif

#ifndef SQRT3
#define SQRT3 (1.7320508f)
#endif

#ifndef SQRT3_2
#define SQRT3_2 (0.8660254f)
#endif


/* ============================ 函数声明 ============================ */
void as5047p_update(float *raw_angle, float *cum_angle);
void foc_clear_fault(void);
void init_sin_table(void);
float get_table_sin(float angle);
float get_table_cos(float angle);
void current_amplitude_calc(void);
void svpwm_calc(void);
void park_transform(void);
void clarke_transform(void);
void el_angle_conversion(void);



/*============================================================================*/
/*                              转矩控制函数                                  */
/*============================================================================*/
void torque_loop(void);              // 转矩环控制函数
void foc_set_target_torque(float torque);  // 设置目标转矩
void foc_set_torque_constant(float kt);   // 设置转矩常数

#endif /* _foc_transform_H_ */  // 头文件结束 _FOC_CONTROL_H_