/*
******************************************************************************
* @file    foc_transform.h
* @brief   FOC 坐标变换与核心算法实现文件
* @version 3.3
* @date    2026.03.25
* @IDE     IAR9.40.1
* @author  北京龙邱智能科技有限公司 chiusir
* @note    本文件实现 FOC 核心算法：
* @note    适配新结构体 + 增强锁定 + 位置环PID结构体
* @note    支持位置/速度/停止/校准模式，优化超低速锁定
* @note    Clarke / Park 坐标变换
* @note    电流环 PID 控制
* @note    SVPWM 空间矢量调制
* @note    正弦余弦查表加速计算
* @note    适用场景：机械臂关节电机、伺服电机、无刷直流电机的FOC闭环控制
******************************************************************************
*/

#ifndef _foc_transform_H_  // 防止头文件重复包含
#define _foc_transform_H_

/* ==================== 依赖头文件 ==================== */
#include "allheader.h"
#include "foc_homing.h"

// 外部变量声明 - 控制模式（速度/位置/停止）
extern uint8_t control_mode;
// 外部变量声明 - 目标位置（弧度）
extern float target_position; 


/* ============================ 宏定义（可选，如需对外暴露） ============================ */
/**
 * @brief 正弦查表大小（对外暴露，便于上层代码适配）
 * @note  7200个点对应0~360°，0.05°分辨率，理论上精度提升一倍，实际上意义不是很明显
 * @note  3600个点对应0~360°，0.1°分辨率，内存占用：3600 * 4字节 = 14400字节（约14KB）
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
/*                              扭矩模式函数声明（新增）                         */
/*============================================================================*/
void torque_loop(void);              // 扭矩环控制函数
void foc_set_target_torque(float torque);  // 设置目标扭矩
void foc_set_torque_constant(float kt);   // 设置扭矩常数

#endif /* _foc_transform_H_ */  // 修正原拼写错误 _FOC_CONTROL_H_