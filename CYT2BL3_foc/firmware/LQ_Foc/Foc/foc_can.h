/**
 *****************************************************************************
 * @file    foc_can.h
 * @brief   FOC CAN 驱动头文件
 * 
 * 采纳的优化建议:
 * 1. BusOff 自动恢复: 检测 BOFF 位后跳过，100ms冷却后重新初始化
 * 2. CAN 配置优化: SJW=3 使控制器对时序偏差更宽容
 *****************************************************************************
 */

#ifndef __FOC_CAN_H__
#define __FOC_CAN_H__

#include "allheader.h"


/*============================================================================
* 电机ID定义
*============================================================================*/
#define THIS_MOTOR_ID              RIGHT_WALK_MOTOR

//下面是行进平衡电机：
#define LEFT_WALK_MOTOR            0x55u //左行进电机，速度模式
#define RIGHT_WALK_MOTOR           0x56u //右行进电机，速度模式



//节点ID，机器狗的关节控制，本工程不可用
#define LEFT_FRONT_MOTOR           0x51u //左前电机，位置模式，正向转动，转动范围（0-->14）
#define LEFT_BACK_MOTOR            0x52u //左后电机，位置模式，反向转动，转动范围（0-->-14）
#define RIGHT_FRONT_MOTOR          0x53u //右前电机，位置模式，反向转动，转动范围（0-->-14）
#define RIGHT_BACK_MOTOR           0x54u //右后电机，位置模式，正向转动，转动范围（0-->14）

//主控板节点
#define CONTROL_BOARD              0x88u

/*============================================================================
* CAN ID定义
*============================================================================*/
#define CAN_ID_MOTOR_MASTER         0x20u
#define CAN_ID_MOTOR_STATUS         0x21u
#define CAN_ID_MOTOR_MST_STATUS     0x22u
#define CAN_ID_MOTOR_SET_INITIAL_POSE  0x25u

/*============================================================================
* 控制模式枚举
*============================================================================*/
typedef enum {
    FOC_MODE_STOP = 0,                  // 停止模式
    FOC_MODE_POSITION_MODE = 1,         // 位置模式
    FOC_MODE_SPEED_MODE = 2,            // 速度模式
    FOC_MODE_CALIBRATION = 3,           // 校准模式
    FOC_MOTOR_MODE_HOMING = 4,          // 回零模式
    FOC_MODE_MIT_MODE = 5,              // MIT模式
    FOC_MODE_TORQUE_MODE = 6,           // 转矩模式
    FOC_MODE_VMC_MODE = 7,              // VMC模式
    FOC_MODE_MAX                        // 最大模式
} foc_run_mode_e;

/*============================================================================
* 时间参数
*============================================================================*/
#define CAN_CTRL_INTERVAL_MS    10
#define CAN_STATUS_INTERVAL_MS  20
#define CAN_WATCHDOG_TIMEOUT_MS 100

/*============================================================================
* 数据结构
*============================================================================*/
typedef struct {
    uint8_t   id;
    uint8_t   mode;
    int16_t   speed;
    float     angle;
    uint16_t  heartbeat;
} motor_single_ctrl_t;

typedef struct {
    motor_single_ctrl_t motor[4];
} motor4_ctrl_t;

typedef struct {
    motor_single_ctrl_t motor[2];
} motor2_ctrl_t;

typedef struct {
    uint8_t   id;
    uint8_t   mode;
    int16_t   speed;
    float     angle;
    float     iq;
    float     id_current;
    uint8_t   fault;
    uint8_t   reserve;
    uint16_t  heartbeat;
} motor_single_status_t;

/*============================================================================
* 外部变量声明 (在foc_can.c中定义)
*============================================================================*/
extern uint32_t s_last_cmd_tick;
extern motor2_ctrl_t g_node0_tx;
extern motor4_ctrl_t g_node0_rx;
extern motor_single_ctrl_t g_node0_rx_prt;
extern motor_single_status_t g_node0_tx_status;
extern motor4_ctrl_t g_node1_tx;
extern motor4_ctrl_t g_node1_rx;

/*============================================================================
* 函数接口
*============================================================================*/
void CAN_SendFrame(uint8_t can_id, uint32_t id, const void* data, uint8_t len);
void CAN_RegisterRxCallback(uint8_t can_id, void (*callback)(uint32_t, uint8_t, uint8_t*, bool));
uint8_t CAN_SendFrameLimited(uint8_t can_id, uint32_t id, const void* data, uint8_t len, uint16_t interval);
uint32_t CAN_GetLastRxTick(uint8_t can_id);
bool CAN_IsWatchdogTimeout(uint8_t can_id, uint32_t timeout);

/* 旧接口兼容 */
void CANFD0_RxMsgCallback(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt);
void CANFD1_RxMsgCallback(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt);

/**
 * @brief CAN 初始化 - FOC侧
 */
void FOC_CAN_Init(void);

/**
 * @brief 解析控制帧
 */
void foc_can_parse_ctrl_frame(const uint8_t* data, uint8_t len);

/**
 * @brief 发送状态帧
 * @return 1=已发送, 0=未到发送周期
 */
uint8_t FOC_CAN_TxStatus(void);

/**
 * @brief 检查看门狗
 * @return true=超时
 */
bool FOC_CAN_CheckWatchdog(void);

/**
 * @brief BusOff 自动恢复检查 (采纳优化建议)
 * 
 * 关键优化:
 * 1. SJW=3 使控制器对时序偏差更宽容
 * 2. 100ms 冷却延迟后重新初始化
 * 3. 完整的恢复流程: DeInit -> Init -> SetISOFormat
 */
void FOC_CAN_BusOff_Check(void);

/**
 * @brief 获取CAN在线状态
 */
uint8_t FOC_CAN_IsOnline(void);

/**
 * @brief 获取心跳计数
 */
uint16_t FOC_CAN_GetHeartbeat(void);

/**
 * @brief 检查CAN是否就绪（用于带载启动前检测）
 * @return 1=就绪, 0=未就绪
 */
uint8_t FOC_CAN_IsReady(void);


/*============================================================================
 * 测试函数
 *============================================================================*/

/** @brief 经典CAN收发测试 (500kbps, 接收回发) */
void Test_CAN(void);

/** @brief CANFD收发测试 (标称500kbps/数据2Mbps, 接收回发) */
void Test_CANFD(void);

/** @brief CAN波特率动态切换测试 (250K/500K/1M轮换) */
void Test_CAN_Baud(void);

#endif /* __FOC_CAN_H__ */