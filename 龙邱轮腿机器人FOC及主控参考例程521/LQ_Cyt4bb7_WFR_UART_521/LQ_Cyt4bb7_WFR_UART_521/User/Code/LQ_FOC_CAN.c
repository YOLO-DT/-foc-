/*******************************************************************************
* \file lq_canfd_no_filter.c
* \brief CANFD Motor Control - No ID Filter (Receive All Frames)
*        CANFD电机控制程序 - 关闭ID过滤（接收所有帧）
*
* @author  龙邱智能 chiusir
* @version 4.1
* @date    2026.04.24
* @IDE     IAR9.40.1
*
* =============================================================================
* 功能概述
* =============================================================================
* 本文件实现双路CANFD控制器(CAN0/CAN1)的完整驱动，包括：
*
*   CAN0 (主控板 ? FOC驱动板):
*     - TX: 发送电机速度/位置/模式指令给FOC驱动板
*     - RX: 接收FOC驱动板返回的状态(速度/电流/故障码)
*     - 用途: 控制左右两个行进轮电机 (ID: 0x55左 / 0x56右)
*
*   CAN1 (主控板 ? 关节FOC板 或 调试回环):
*     - TX: 发送关节电机位置指令
*     - RX: 接收关节状态回复
*     - 用途: 控制4个关节电机 (调试用)
*
* =============================================================================
* 通信协议概要
* =============================================================================
*   帧方向    | CAN ID          | 数据内容              | 频率
*   ----------|-----------------|----------------------|--------
*   主控→FOC  | 0x21 (MASTER)   | 电机指令(id/mode/speed) | 500Hz
*   FOC→主控  | 0x22 (MST_STATUS)| 状态回复(speed/iq/fault) | 按需
*   主控→FOC  | 0x20 (STATUS)   | 状态请求(空数据域)      | 100Hz
*
* =============================================================================
* 安全机制
* =============================================================================
*   1. CAN通信超时检测:
*      - Timer_Handler每500Hz递增 s_can_timeout_cnt
*      - 收到有效0x22帧时清零该计数器
*      - 连续25次(50ms)未收到 → 强制输出=0, 切换STANDBY状态
*
*   2. 限流发送:
*      - 所有发送函数通过 TxLimited() 做时间间隔检查
*      - 防止CAN总线被高频发送占满导致阻塞
*
*   3. 紧急停机:
*      - CANFD_Stop_All_Motors() 不限流, 立即发送STOP指令
*******************************************************************************/

#include "include.h"

/*============================================================================
* 全局变量定义
*============================================================================*/

motor6_status_t   g_motor4_status;       
motor_runtime_t   g_motor_runtime[MOTOR_MAX];   // 运行时参数
motor6_ctrl_t     g_node0_tx;                   // CAN0发送缓存
motor6_ctrl_t     g_node0_rx;                   // CAN0接收缓存
motor6_ctrl_t     g_node1_tx;                    // CAN1发送缓存
motor6_ctrl_t     g_node1_rx;                    // CAN1接收缓存
motor_single_ctrl_t g_node0_rx_prt;             // CAN0解析后单电机控制
motor_single_status_t g_node0_lm_status;
motor_single_status_t g_node0_rm_status;
motor_single_status_t g_node1_lf_status;
motor_single_status_t g_node1_lb_status;
motor_single_status_t g_node1_rf_status;
motor_single_status_t g_node1_rb_status;
motor_single_status_t g_node1_tx_status; 
motor_single_status_t g_node1_tx_status; 
motor_single_status_t g_node0_rx_status; 
motor_single_status_t g_node1_rx_status; 
joint_health_t g_joint_health[JOINT_MOTOR_COUNT];
uint32_t s_last_cmd_tick = 0;      /* 最后收到控制指令的时间 */
/*============================================================================
* 静态变量定义
*============================================================================*/
static uint32_t s_canfd0_last_tick = 0;    // CAN0上次发送时刻(ms), 用于限流判断
static uint32_t s_canfd1_last_tick = 0;    // CAN1上次发送时刻(ms), 用于限流判断

/*============================================================================
* CAN接收回调函数
*============================================================================*/

/**
 * @brief CAN0接收回调函数 (FOC→主控)
 *
 * 触发时机: CAN0接收到任意一帧数据时, 由中断服务程序调用
 * 职责:
 *   1. 过滤无效帧(DLC=0)
 *   2. 识别0x22状态回复帧
 *   3. 清零CAN通信超时计数器 (★ 安全机制 ★)
 *   4. 按电机ID分离左右轮状态
 *   5. 通知平衡控制器更新反馈速度
 *
 * @param bRxFifoMsg:       是否来自FIFO接收
 * @param u8MsgBufOrRxFifoNum: 接收缓冲区编号
 * @param pstcCanFDmsg:     接收到的CAN消息指针
 */
void CANFD0_RxMsgCallback(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt)
{
  /* DLC=0表示空帧, 直接丢弃 */
  if (dlc == 0) return;

  /*
   * ── 处理 0x22 状态回复帧 (FOC→主控) ──
   *
   * 此帧由FOC驱动板主动回复, 包含:
   *   - motor id: 电机编号(0x55左轮 / 0x56右轮)
   *   - speed:    实际转速(RPM)
   *   - iq:       Iq电流(A)
   *   - fault:    故障码
   */
  if (id == CAN_ID_MOTOR_MST_STATUS)
  {
    /*
     * ★ CAN通信超时计数清零 ★
     * 每收到一次有效的0x22帧就清零,
     * 表示FOC在线且通信正常。
     * 对应Timer_Handler中的超时检测逻辑:
     *   s_can_timeout_cnt++;
     *   if (cnt > CAN_TIMEOUT_MAX) → 停机
     */
    s_can_timeout_cnt = 0;

    /* 标记FOC反馈速度有效 */
    s_foc_fb_speed_valid = 1;

    /* 将接收数据拷贝到通用状态缓存 */
    memcpy(&g_node0_rx_status, data, sizeof(motor_single_status_t));

    /* 按电机ID分流到对应的左右轮状态变量 */
    if (g_node0_rx_status.id == LEFT_WALK_MOTOR)         // 0x55 左行进轮
    {
      memcpy(&g_node0_lm_status, &g_node0_rx_status,
             sizeof(motor_single_status_t));

      /* 通知平衡控制器: 左轮速度已更新 */
      Balance_Update_FOC_Feedback(LEFT_WALK_MOTOR,
                                  g_node0_lm_status.speed);
    }
    else if (g_node0_rx_status.id == RIGHT_WALK_MOTOR)   // 0x56 右行进轮
    {
      memcpy(&g_node0_rm_status, &g_node0_rx_status,
             sizeof(motor_single_status_t));

      /* 通知平衡控制器: 右轮速度已更新 */
      Balance_Update_FOC_Feedback(RIGHT_WALK_MOTOR,
                                  g_node0_rm_status.speed);
    }
    /*
     * 注意: 如果有更多电机, 在这里继续 else if 分支即可。
     * 当前双轮平衡机器人只有左右两个行进轮。
     */
  }
}

/**
 * @brief CAN1接收回调函数 (模拟FOC测试用)
 *
 * 用途: 开发调试阶段, 模拟FOC驱动板的回复行为。
 *       当收到主控发出的0x20状态请求帧时, 自动构造一个假的状态回复。
 *
 * 生产环境可删除或替换为真实的关节FOC板通信逻辑。
 */
void CANFD1_RxMsgCallback(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt)
{
    if (dlc == 0) return;

    if (id == CAN_ID_MOTOR_MST_STATUS)
    {
        memcpy(&g_node1_rx_status, data, sizeof(motor_single_status_t));

        uint8_t idx = 0xFF;

        if (g_node1_rx_status.id == LEFT_FRONT_MOTOR)
        {
            idx = 0;
            memcpy(&g_node1_lf_status, &g_node1_rx_status, sizeof(motor_single_status_t));
        }
        else if (g_node1_rx_status.id == LEFT_BACK_MOTOR)
        {
            idx = 1;
            memcpy(&g_node1_lb_status, &g_node1_rx_status, sizeof(motor_single_status_t));
        }
        else if (g_node1_rx_status.id == RIGHT_FRONT_MOTOR)
        {
            idx = 2;
            memcpy(&g_node1_rf_status, &g_node1_rx_status, sizeof(motor_single_status_t));
        }
        else if (g_node1_rx_status.id == RIGHT_BACK_MOTOR)
        {
            idx = 3;
            memcpy(&g_node1_rb_status, &g_node1_rx_status, sizeof(motor_single_status_t));
        }

        if (idx < JOINT_MOTOR_COUNT)
        {
            g_joint_health[idx].last_tick = g_system_tick_ms;
            g_joint_health[idx].online    = 1;
            g_joint_health[idx].fault     = g_node1_rx_status.fault;
        }
    }
}


/*============================================================================
* DLC转换工具函数
*============================================================================*/

/**
 * @brief 字节数 → DLC(Data Length Code)转换
 *
 * CAN FD的DLC编码不是简单的线性映射, 需要查表:
 *   字节数  0~8  → DLC = 字节数本身
 *   字节数 9~12 → DLC = 9
 *   字节数13~16→ DLC = 10
 *   ...以此类推, 最大64字节对应DLC=15
 *
 * @param len: 实际数据字节数 (0~64)
 * @return: CAN DLC编码值 (0~15)
 */
__inline static uint8_t ByteLen_To_DLC(uint8_t len)
{
  if (len <= 8)   return len;
  if (len <= 12)  return 9;
  if (len <= 16)  return 10;
  if (len <= 20)  return 11;
  if (len <= 24)  return 12;
  if (len <= 32)  return 13;
  if (len <= 48)  return 14;
  return 15;  // 49~64字节
}

/*============================================================================
* 底层发送函数 (直接操作硬件, 无限流)
*============================================================================*/

/**
 * @brief CAN0底层发送 - 直接写入TX缓冲区
 *
 * 这是所有CAN0发送操作的最终执行者。
 * 上层函数(限流发送、电机控制等)最终都会调用到这里。
 *
 * @param id:  CAN标准帧ID (如 0x21)
 * @param dat: 数据指针 (uint32_t数组, 小端序)
 * @param len: 有效数据字节数 (非DLC值, 内部会自动转换)
 */
void CANFD0_TxMsg(uint32_t id, uint32_t dat[], uint8_t len)
{
  cy_stc_canfd_msg_t stcMsg;  // 栈上构建消息结构体
  uint8_t i, n;

  memset(&stcMsg, 0, sizeof(cy_stc_canfd_msg_t));

  /* 基本帧头配置 */
  stcMsg.canFDFormat             = true;               // CAN FD格式
  stcMsg.idConfig.extended       = false;              // 标准帧 (11位ID)
  stcMsg.idConfig.identifier     = id;                 // CAN ID
  stcMsg.dataConfig.dataLengthCode = ByteLen_To_DLC(len); // 字节数→DLC

  /* 数据拷贝: 字节数→uint32_t字数 (向上取整) */
  n = (len + 3) >> 2;           // 等价于 ceil(len/4)
  if (n > 16) n = 16;           // 最大16个uint32_t = 64字节
  for (i = 0; i < n; i++)
    stcMsg.dataConfig.data[i] = dat[i];

  /* 写入TX Buffer 0 并触发发送 */
  Cy_CANFD_UpdateAndTransmitMsgBuffer(CY_CANFD0_0_TYPE, 0, &stcMsg);
}

/**
 * @brief CAN1底层发送 - 与CAN0对称
 */
void CANFD1_TxMsg(uint32_t id, uint32_t dat[], uint8_t len)
{
  cy_stc_canfd_msg_t stcMsg;
  uint8_t i, n;

  memset(&stcMsg, 0, sizeof(cy_stc_canfd_msg_t));

  stcMsg.canFDFormat             = true;
  stcMsg.idConfig.extended       = false;
  stcMsg.idConfig.identifier     = id;
  stcMsg.dataConfig.dataLengthCode = ByteLen_To_DLC(len);

  n = (len + 3) >> 2;
  if (n > 16) n = 16;
  for (i = 0; i < n; i++)
    stcMsg.dataConfig.data[i] = dat[i];

  Cy_CANFD_UpdateAndTransmitMsgBuffer(CY_CANFD1_1_TYPE, 0, &stcMsg);
}

/*============================================================================
* 限流发送层 (唯一的时间检查入口)
*============================================================================*/

/**
 * @brief CAN0限流发送
 *
 * 解决问题: 如果调用方以极高频率(比如每个中断都)调用发送,
 *           CAN总线会被占满, 导致其他帧发不出去或硬件溢出。
 *
 * 实现方式: 记录上次发送时间, 如果距离上次发送不足intervalMs则跳过。
 *
 * @param id:         CAN ID
 * @param dat:        数据指针
 * @param len:        字节数
 * @param intervalMs: 最小发送间隔(ms). 0=不限流(立即发送)
 * @return: 1=已发送, 0=被限流跳过
 */
uint8_t CANFD0_TxLimited(uint32_t id, uint32_t* dat, uint8_t len, uint32_t intervalMs)
{
  /* 限流检查: 非零间隔才检查 */
  if (intervalMs > 0)
  {
    uint32_t now = g_system_tick_ms;
    if (now - s_canfd0_last_tick < intervalMs)
      return 0;  // 间隔不够, 跳过本次发送
    s_canfd0_last_tick = now;  // 更新时间戳
  }

  /* 间隔满足(或不限流) → 调用底层发送 */
  CANFD0_TxMsg(id, dat, len);
  return 1;  // 已发送
}

/** @brief CAN1限流发送 (与CAN0对称) */
uint8_t CANFD1_TxLimited(uint32_t id, uint32_t* dat, uint8_t len, uint32_t intervalMs)
{
  if (intervalMs > 0)
  {
    uint32_t now = g_system_tick_ms;
    if (now - s_canfd1_last_tick < intervalMs)
      return 0;
    s_canfd1_last_tick = now;
  }

  CANFD1_TxMsg(id, dat, len);
  return 1;
}

/*============================================================================
* 状态上报函数 (FOC→主控方向, 当前为空壳)
*============================================================================*/

/**
 * @brief CAN0状态上报 (当前未实现具体发送逻辑)
 *
 * 设计用途: 当本板作为FOC驱动板时, 向主控报告电机状态。
 * 当前项目此板为主控板, 所以这个函数暂时为空。
 *
 * @param id:    电机ID
 * @param mode:  运行模式
 * @param speed: 实际转速
 * @param pos:   实际位置
 * @param iq:    Iq电流
 * @param fault: 故障码
 */
void CANFD0_ReportStatus(uint8_t id, uint8_t mode, int16_t speed,
                          int16_t pos, int8_t iq, uint8_t fault)
{
  static uint16_t heartbeat = 0;
  heartbeat++;  // 心跳计数(暂未使用)
}

/** @brief CAN1状态上报 (同上, 空壳) */
void CANFD1_ReportStatus(uint8_t id, uint8_t mode, int16_t speed,
                          int16_t pos, int8_t iq, uint8_t fault)
{
  static uint16_t heartbeat = 0;
  heartbeat++;
}

/*============================================================================
* 电机控制发送封装
*============================================================================*/

/**
 * @brief CAN0发送电机控制指令 (带限流)
 *
 * 将 g_node0_tx 缓冲区的数据通过CAN0发出。
 * 所有上层调用都应通过此函数, 以保证限流机制生效。
 *
 * @param len:        要发送的数据字节数 (通常为sizeof(motorN_ctrl_t))
 * @param intervalMs: 限流间隔(ms), 0=不限流
 */
void CANFD0_TxMotorCtrl(uint8_t len, uint32_t intervalMs)
{
  CANFD0_TxLimited(CAN_ID_MOTOR_MASTER,
                   (uint32_t*)&g_node0_tx, len, intervalMs);
}

/** @brief CAN1发送电机控制指令 (带限流) */
void CANFD1_Tx4MotorCtrl(uint32_t intervalMs)
{
  //CANFD1_TxLimited(CAN_ID_MOTOR_MASTER, (uint32_t*)&g_node1_tx, sizeof(motor4_ctrl_t), intervalMs);
  LQ_FOC_CAN_Send(CAN1_CH1, CAN_ID_MOTOR_MASTER, sizeof(motor4_ctrl_t), (uint8_t*)&g_node1_tx, false);
}

/* ========== 旧接口兼容层 ========== */

/** @brief CAN0发送2电机指令 (非阻塞=带限流) */
void CANFD0_Tx2MotorNB(void)   { CANFD0_TxMotorCtrl(sizeof(motor2_ctrl_t), CANFD0_MIN_INTERVAL_MS); }

/** @brief CAN0发送2电机指令 (立即发送=不限流) */
void CANFD0_Tx2Motor(void)     { CANFD0_TxMotorCtrl(sizeof(motor2_ctrl_t), 0); }

/** @brief CAN0发送8电机指令 (立即发送) */
void CANFD0_Tx8Motor(void)     { CANFD0_TxMotorCtrl(sizeof(motor6_ctrl_t), 0); }

/** @brief CAN1发送4关节指令 (非阻塞=带限流) */
void CANFD1_Tx4MotorNB(void)   { CANFD1_Tx4MotorCtrl(CANFD1_MIN_INTERVAL_MS); }

/** @brief CAN1发送4关节指令 (立即发送) */
void CANFD1_Tx4Motor(void)     { CANFD1_Tx4MotorCtrl(0); }

/** @brief CAN0通用发送 (带限流) */
void CANFD0_TxMsgNB(uint32_t id, uint32_t* dat, uint8_t len)
{
  CANFD0_TxLimited(id, dat, len, CANFD0_MIN_INTERVAL_MS);
}

/** @brief CAN1通用发送 (带限流) */
void CANFD1_TxMsgNB(uint32_t id, uint32_t* dat, uint8_t len)
{
  CANFD1_TxLimited(id, dat, len, CANFD1_MIN_INTERVAL_MS);
}

/*============================================================================
* 应用层: 行进/关节电机控制
*============================================================================*/

/**
 * @brief 发送左右行进轮速度指令 (★ 平衡控制的核心发送函数 ★)
 *
 * 调用频率: 500Hz (由Timer_Handler调用)
 * 发送内容:
 *   - 左轮 (#0x55): 速度 = g_balance_output.left_walk_speed
 *   - 右轮 (#0x56): 速度 = g_balance_output.right_walk_speed
 *   - 模式: FOC_MODE_SPEED_MODE (速度模式)
 *
 * 数据流向:
 *   Balance_Controller_Update() → g_balance_output → 此函数 → CAN总线 → FOC板
 *
 * 限流策略: 使用 CANFD0_MIN_INTERVAL_MS (通常=2ms, 即最高500Hz)
 */
void CANFD0_Tx2WalkMotor(void)
{
  static uint16_t heartbeat = 0;
  heartbeat++;

  /* 组装左轮指令 */
  g_node0_tx.motor[0].id         = LEFT_WALK_MOTOR;                  // 0x55
  g_node0_tx.motor[0].mode       = FOC_MODE_SPEED_MODE;             // 速度模式
  g_node0_tx.motor[0].speed      = g_balance_output.left_walk_speed; // ★ 来自平衡算法
  g_node0_tx.motor[0].angle      = 0;                               // 速度模式下角度无意义
  g_node0_tx.motor[0].heartbeat  = heartbeat;                       // 心跳(FOC侧可检测主控存活)

  /* 组装右轮指令 */
  g_node0_tx.motor[1].id         = RIGHT_WALK_MOTOR;                 // 0x56
  g_node0_tx.motor[1].mode       = FOC_MODE_SPEED_MODE;
  g_node0_tx.motor[1].speed      = g_balance_output.right_walk_speed; // ★ 来自平衡算法
  g_node0_tx.motor[1].angle      = 0;
  g_node0_tx.motor[1].heartbeat  = heartbeat;

  /* 发送 (带500Hz限流) */
  CANFD0_TxMotorCtrl(sizeof(motor2_ctrl_t), CANFD0_MIN_INTERVAL_MS);
}

/**
 * @brief 发送4个关节电机位置指令 (100Hz)
 *
 * 用途: 控制腿部关节电机 (如果有腿的话)。
 *       当前双轮平衡机器人可能未使用, 保留供扩展。
 *
 * 调用频率: 100Hz (比行进轮低, 因为关节响应不需要那么快)
 */
void CANFD1_Tx4JointMotor(void)
{
  static uint16_t heartbeat = 0;
  heartbeat++;
  uint8_t i;

  for (i = 0; i < 4; i++)
  {
    g_node1_tx.motor[i].id        = LEFT_FRONT_MOTOR + i;
    g_node1_tx.motor[i].mode      = FOC_MODE_POSITION_MODE;  // 位置模式
    g_node1_tx.motor[i].angle     = (int16_t)(g_balance_output.joint_position[i]);
    g_node1_tx.motor[i].speed     = g_balance_output.joint_speed;
    g_node1_tx.motor[i].heartbeat = heartbeat;
  }

  CANFD1_Tx4MotorCtrl(CANFD1_MIN_INTERVAL_MS);  // 100Hz限流
}

/*============================================================================
* 紧急停止 (安全相关, 不限流!)
*============================================================================*/

/**
 * @brief 紧急停止所有电机
 *
 * 特点:
 *   - ★ 不限流 ★ (interval=0), 立即发送, 不等待任何时间间隔
 *   - 同时停止行进电机和关节电机
 *   - 发送STOP模式指令, 让FOC板立即切断PWM输出
 *
 * 调用场景:
 *   - 角度超限 (倾倒检测)
 *   - CAN通信超时
 *   - 用户按键急停
 *   - 任何需要立即停机的安全事件
 *
 * 注意: 注释掉的CAN1部分是关节电机停机代码,
 *       当前项目如果没用关节电机可以保持注释状态。
 */
void CANFD_Stop_All_Motors(void)
{
  uint8_t i;

  /* 停止行进电机 (CAN0) - 立即发送! */
  for (i = 0; i < 2; i++)
  {
    g_node0_tx.motor[i].id    = (i == 0) ? LEFT_WALK_MOTOR : RIGHT_WALK_MOTOR;
    g_node0_tx.motor[i].mode  = FOC_MODE_STOP;   // ★ STOP模式 ★
    g_node0_tx.motor[i].angle = 0;
    g_node0_tx.motor[i].speed = 0;
  }
  CANFD0_TxMotorCtrl(sizeof(motor2_ctrl_t), 0);  // interval=0, 立即发出!
}



/*============================================================================
* CAN Bus Off 恢复相关
*============================================================================*/
static uint8_t s_can_busoff_flag = 0;     // Bus Off标志
static uint32_t s_can_busoff_tick = 0;   // Bus Off发生时间

/*============================================================================
* CAN Bus Off 检测与恢复
*============================================================================*/

/**
* @brief 检查CAN状态并处理Bus Off
* @note  需要在main循环中定期调用
*/
void CAN_BusOff_Check(void)
{
  uint32_t now = g_system_tick_ms;
  
  // 检查CAN0状态
  // 通过读取CCCR寄存器的BOFF位或PSR的BO位
  if (s_can_busoff_flag == 0)
  {
    // 检测Bus Off状态
    // CYT2系列通过寄存器检查：
    // CANFD->PSR.BO 或 CC_CR.BOFF
    if (CY_CANFD0_0_TYPE->M_TTCAN.unPSR.stcField.u1BO)
    {
      s_can_busoff_flag = 1;
      s_can_busoff_tick = now;
      lq_printf("\n [CAN0] Bus Off detected!");
    }
  }
  
  // 如果处于Bus Off状态，等待后恢复
  if (s_can_busoff_flag == 1)
  {
    // 等待约132位时间（约2.6ms @ 500Kbps），但我们等待更长时间确保稳定
    if (now - s_can_busoff_tick > 100)  // 100ms后尝试恢复
    {
      lq_printf("\n [CAN0] Attempting recovery...");
      
      // 1. 进入初始化模式
      CY_CANFD0_0_TYPE->M_TTCAN.unCCCR.stcField.u1INIT = 1;
      while(CY_CANFD0_0_TYPE->M_TTCAN.unCCCR.stcField.u1INIT != 1);
      
      // 2. 清除CCE以允许配置
      CY_CANFD0_0_TYPE->M_TTCAN.unCCCR.stcField.u1CCE = 1;
      
      // 3. 等待Bus Off恢复（需要检测132个连续隐性位）
      CY_CANFD0_0_TYPE->M_TTCAN.unCCCR.stcField.u1INIT = 0;
      while(CY_CANFD0_0_TYPE->M_TTCAN.unCCCR.stcField.u1INIT != 0);
      
      // 4. 短暂延迟后重新初始化
      Cy_SysTick_DelayInUs(50000);  // 50ms
      
      // 5. 重新初始化CAN
      //CANFD0_Init();
      LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, CANFD_BAUD_2M, CAN_MODE_FD);
      LQ_CAN_Register_RxCallback(CAN0_CH0, CANFD0_RxMsgCallback);
      
      // 6. 重置看门狗时间戳
      s_last_cmd_tick = now;
      
      s_can_busoff_flag = 2;
      s_can_busoff_tick = now;
      
      lq_printf("\n [CAN0] Recovery complete!");
    }
  }
  
  // 恢复后观察一段时间
  if (s_can_busoff_flag == 2)
  {
    // 检查是否再次Bus Off
    if (CY_CANFD0_0_TYPE->M_TTCAN.unPSR.stcField.u1BO)
    {
      s_can_busoff_flag = 1;
      s_can_busoff_tick = now;
      lq_printf("\n [CAN0] Bus Off again!");
    }
    
    // 稳定1秒后清除状态
    if (now - s_can_busoff_tick > 1000)
    {
      s_can_busoff_flag = 0;
    }
  }
}

/**
* @brief 强制重启CAN0
* @note  用于外部调用强制恢复
*/
void CAN0_Force_Restart(void)
{
  uint32_t now = g_system_tick_ms;
  
  lq_printf("\n [CAN0] Force restart...");
  
  // 重新初始化
  CANFD0_Init();
  
  // 重置看门狗
  s_last_cmd_tick = now;
  s_can_busoff_flag = 0;
  
  lq_printf("\n [CAN0] Force restart done!");
}

/**
* @brief 获取CAN0 Bus Off状态
* @return 0-正常, 1-Bus Off中, 2-恢复观察中
*/
uint8_t CAN0_GetBusOffStatus(void)
{
  return s_can_busoff_flag;
}

/**
 * @brief 检查4个关节电机是否全部健康
 *
 * 健康条件:
 *   1. 在线: 最近 JOINT_HEARTBEAT_TIMEOUT_MS 内收到过状态帧
 *   2. 无故障: fault == 0
 *
 * @return 1=全部健康, 0=至少一个异常
 */
uint8_t Joint_Motors_AllHealthy(void)
{
    uint32_t now = g_system_tick_ms;

    for (uint8_t i = 0; i < JOINT_MOTOR_COUNT; i++)
    {
        /* 条件1: 通信超时检测 */
        if ((now - g_joint_health[i].last_tick) > JOINT_HEARTBEAT_TIMEOUT_MS)
        {
            g_joint_health[i].online = 0;  // 标记离线
            return 0;
        }

        /* 条件2: 故障码检测 */
        if (g_joint_health[i].fault != 0)
        {
            return 0;
        }
    }

    return 1;  // 全部正常
}

/**
 * @brief 获取异常电机信息(调试用)
 */
uint8_t Joint_Motors_GetFault(uint8_t *fault_id_buf, uint8_t buf_size)
{
    uint8_t count = 0;
    uint32_t now = g_system_tick_ms;

    for (uint8_t i = 0; i < JOINT_MOTOR_COUNT && count < buf_size; i++)
    {
        uint8_t has_fault = 0;

        if ((now - g_joint_health[i].last_tick) > JOINT_HEARTBEAT_TIMEOUT_MS)
            has_fault = 1;

        if (g_joint_health[i].fault != 0)
            has_fault = 1;

        if (has_fault)
        {
            fault_id_buf[count++] = g_joint_health[i].status.id;
        }
    }

    return count;
}


/*============================================================================
 * CAN测试功能
 *============================================================================*/

static void CAN_Callback_Example(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt)
{
    LQ_Debug_Printf("\n RX ID=%X DLC=%d:", id, dlc);
    for (int i = 0; i < dlc; i++) LQ_Debug_Printf(" %02X", data[i]);
}

static void CANFD_Callback_Example(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt)
{
    LQ_Debug_Printf("\n RX ID=%X DLC=%d:", id, dlc);
    for (int i = 0; i < dlc; i++) LQ_Debug_Printf(" %02X", data[i]);
}


/*************************************************************************
 * 函数名称：Test_CAN
 * 功能说明：经典CAN收发测试 (500kbps, 接收回发)
 *************************************************************************/
void Test_CAN(void)
{
    uint8_t tx_data[8] = {0xAA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xBB};

    GPIO_LED_Init();

    LQ_CAN_Init(CAN1_TX1_P12_4, CAN1_RX1_P12_5, CAN_BAUD_500K,  CAN_MODE_CLASSIC);
    LQ_CAN_Register_RxCallback(CAN1_CH1, CAN_Callback_Example);
    LQ_Debug_Printf("\n CAN Test - 500kbps Classic");

    while (1)
    {
        LQ_CAN_Send(CAN1_CH1, 0x0B, 8, tx_data, false);
        LED_Ctrl(LED1, RVS);
        delay_ms(500);
    }
}

/*************************************************************************
 * 函数名称：Test_CANFD
 * 功能说明：CANFD收发测试 (标称500kbps, 数据2Mbps, 接收回发)
 *************************************************************************/
void Test_CANFD(void)
{
    uint8_t tx_data[64] = {0};
    tx_data[0]  = 0xAA;
    tx_data[63] = 0x55;
    for(int i = 1; i < 63; i++)
        tx_data[i] = i;

    GPIO_LED_Init();

    LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, CANFD_BAUD_2M, CAN_MODE_FD);
    LQ_CAN_Register_RxCallback(CAN0_CH0, CANFD_Callback_Example);
    LQ_Debug_Printf("\n CANFD Test");

    while (1)
    {
        LQ_CAN_Send(CAN0_CH0, 0xA, 64, tx_data, false);

        LED_Ctrl(LEDG, RVS);
        delay_ms(500);
    }
}

/*************************************************************************
 * 函数名称：Test_CAN_Baud
 * 功能说明：CAN波特率动态切换测试 (250K/500K/1M轮换)
 *************************************************************************/
void Test_CAN_Baud(void)
{
    uint8_t cnt = 0;
    uint8_t baud_idx = 0;
    uint8_t tx_data[8] = {0};

    can_baud_t baud_list[] = {CAN_BAUD_250K, CAN_BAUD_500K, CAN_BAUD_1M};

    GPIO_LED_Init();

    LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, baud_list[0], CAN_MODE_CLASSIC);
    LQ_CAN_Register_RxCallback(CAN0_CH0, CAN_Callback_Example);
    LQ_Debug_Printf("\n CAN Baud Switch Test");

    while (1)
    {
        for(uint8_t i = 0; i < 8; i++) tx_data[i] = cnt + i;
        LQ_CAN_Send(CAN0_CH0, 0x123, 8, tx_data, false);
        LQ_Debug_Printf("\n TX: ID=0x123 cnt=%d baud=%dkbps", cnt, baud_list[baud_idx]);

        cnt++;

        if(cnt % 10 == 0)
        {
            baud_idx = (baud_idx + 1) % 3;
            LQ_CAN_SetBaud(CAN0_CH0, baud_list[baud_idx], (can_baud_t)0);
        }

        LED_Ctrl(LED1, RVS);
        delay_ms(500);
    }
}


