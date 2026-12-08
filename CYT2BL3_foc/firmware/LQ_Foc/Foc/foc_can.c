/*
*******************************************************************************
* @file       foc_can.c
* @brief      FOC 电机控制器 - CAN FD 通信驱动
* @author     chiusir@vip.163.com
* @copyright  版权所有 (C) 2025-2026 北京龙邱科技有限公司
* @website    http://www.lqist.cn
* @taobao     http://longqiu.taobao.com
*
* @description 龙邱科技 CYT2BL3转髋FOC
*
* 开发环境配置:
*   - 使用环境 : IAR Systems 9.40.1
*   - 目标芯片 : CYT2BL3
*   - 外部晶振 : 16.000MHz
*   - 系统PLL  : 160MHz 
*
* @version 5.0 (简化测试版) - 使用统一CAN驱动
* @date    2026.05.21
*******************************************************************************
*/

/*============================================================================
【重要说明：】调试必须用学生电源，或者有过流保护的电源，以防参数不佳烧坏电机或者驱动板；
后期可以通过占空比限幅进行输出控制（位于foc_pwm_adc.h中，limitduty默认是0.8<80%>）；
或者限制电流大小，实现精确控制。
============================================================================*/
/*============================================================================
# 北京龙邱智能科技有限公司——转髋内部测试工程说明
本工程基于 **T2G_Sample_Driver_Library_8.5.0** 基础库文件开发，
完成转髋机构相关驱动与控制功能实现，硬件及功能配置如下：
驱动板型号：LQ-CYT2FOC-V3/V6
## 一、主控单片机
- 型号：CYT2BL3
- 时钟：16MHz 无源晶振
- cm0主频：160MHz;
- cm4主频：160MHz
- 外设总线时钟：80MHz

## 二、电机参数
- 结构：12槽14极
- 极对数：P=7
- 减速比：i=1:7

## 三、PWM 配置
- 模式：中心对齐
- 频率：20kHz
- 引脚分配：           驱动板：
- A相：P14.0 / P14.1-->A：蓝色线
- B相：P18.4 / P18.5-->B：黑色线
- C相：P18.6 / P18.7-->C：红色线
- 控制方式：上下桥独立驱动，带死区保护

## 四、电流采样
- 采样相：U相-P6.5、W相-P6.6
- 采样电阻：5mΩ(V3版默认1毫欧，改为5毫欧)
- 运放：INA240A1 20倍放大
- 采样引脚：P6.6、P6.6
- 重构方式：单电阻重构 V 相电流

## 五、母线电压检测
- 采样引脚：P7.2
- 分压比例：11倍
- ADC 配置：参考电压3.3V，12位采样

## 六、编码器
- 型号：双 AS5047P
- 分辨率：14位角度
- 通信接口：
- 电机端：SPI（P13.0~P13.3）(CYT2BL3背面U9)
- 输出轴：SPI（P6.0~P6.3）(背面U10)   V6单板编码

## 七、通信接口
- 通信方式：CANFD
- 端口：CANFD0-- 8.0 / 8.1 （主控）
- 端口：CANFD1--0.2 /0.3（备用/不用）
- 仲裁段：500KHz
- 数据段：2或者5MHz

## 八、调试串口 使用SCB5         
- 引脚：P7.0、P7.1             
- 波特率：默认 460800 波特率太低，可能有噪声

## 九、按键        
- 引脚：K1--P0.0             
- 引脚：K2--P0.0             

## 十、LED
- 引脚：LED1--P18.1
- 引脚：LED2--P18.3
============================================================================
【按键操作方法:】
K1:正向加速/反向减速，位置加半圈--或者反转
K2:正向减速/反向加速，位置减半圈--或者反转
K1+K2:速度--位置模式切换
============================================================================*/

#include "allheader.h"
#include "foc_can.h"

/*============================================================================
* 全局变量
*============================================================================*/
motor2_ctrl_t g_node0_tx;
motor4_ctrl_t g_node0_rx;
motor_single_ctrl_t g_node0_rx_prt;
motor_single_status_t g_node0_tx_status;
motor4_ctrl_t g_node1_tx;
motor4_ctrl_t g_node1_rx;

static uint16_t g_heartbeat = 0;
uint32_t s_last_cmd_tick = 0;
static uint32_t g_tx_last_tick = 0;
static uint8_t g_can_online = 0;
static uint8_t s_can_busoff_flag = 0;
static uint32_t s_can_busoff_tick = 0;
static uint32_t s_can_recovery_count = 0;
static uint32_t s_can_recovery_interval = 1000;


/*============================================================================
* 旧接口兼容函数
*============================================================================*/
void CANFD0_RxMsgCallback(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt)
{
  
  //Cy_GPIO_Inv(LED2_PORT, LED2_PIN);  /* 收到CAN帧, LED闪烁 */
  
  if (dlc == 0) return;
  
  /* 解析主控下发的控制帧（位置/模式专用帧） */
  if (id == CAN_ID_MOTOR_MASTER)
  {
    foc.control.manual_control = 0;
    s_last_cmd_tick = g_system_tick_1ms;
    uint8_t copy_len = (dlc > sizeof(motor4_ctrl_t)) ? sizeof(motor4_ctrl_t) : dlc;
    memcpy(&g_node0_rx, data, copy_len);
    for (uint8_t i = 0; i < 4; i++)
    {
      if (g_node0_rx.motor[i].id == THIS_MOTOR_ID)
      {
        g_node0_rx_prt.id    = (uint8_t)THIS_MOTOR_ID;
        g_node0_rx_prt.mode  = g_node0_rx.motor[i].mode;
        g_node0_rx_prt.angle = g_node0_rx.motor[i].angle ;
        g_node0_rx_prt.speed = g_node0_rx.motor[i].speed;
        g_node0_rx_prt.heartbeat = g_node0_rx.motor[i].heartbeat;
        // 根据模式处理位置/速度给定指令
        switch (g_node0_rx.motor[i].mode)
        {
        case FOC_MODE_SPEED_MODE:    
          foc.control.run_mode = FOC_MODE_SPEED_MODE;
          foc_set_target_speed((float)g_node0_rx.motor[i].speed);
          break;
        case FOC_MODE_STOP:
          foc.control.run_mode = FOC_MODE_STOP;
          foc.control.target_speed = 0.0f;
          foc.angle.ramped_target_speed = 0.0f;
          foc.pid_pos.integral = 0.0f;
          foc.pid_speed.integral = 0.0f;
          break;          
        case FOC_MODE_CALIBRATION:
          foc.angle.cum_angle = 0;
          foc.angle.raw_angle = 0;
          break;
          
        default:

          break;
        }
        break;
      }
    }
  }
}

void CANFD1_RxMsgCallback(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt)
{
    (void)id; (void)dlc; (void)data; (void)isExt;
}


/*============================================================================
* 公共函数
*============================================================================*/
void FOC_CAN_Init(void)
{
    g_can_online = 0;
    s_can_busoff_flag = 0;
    s_can_recovery_count = 0;
    s_can_recovery_interval = 1000;
    s_last_cmd_tick = g_system_tick_1ms;
    
    LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, CANFD_BAUD_2M, CAN_MODE_FD);
    LQ_CAN_Register_RxCallback(CAN0_CH0, CANFD0_RxMsgCallback);
    
    LQ_CAN_Init(CAN1_TX1_P12_4, CAN1_RX1_P12_5, CANFD_BAUD_2M, CAN_MODE_FD);
    LQ_CAN_Register_RxCallback(CAN1_CH1, CANFD1_RxMsgCallback);
    
    Cy_SysTick_DelayInUs(100000);
    
    if (CY_CANFD0_TYPE->M_TTCAN.unPSR.stcField.u1BO == 0 && 
        CY_CANFD0_TYPE->M_TTCAN.unPSR.stcField.u1EW == 0 &&
        CY_CANFD0_TYPE->M_TTCAN.unPSR.stcField.u1EP == 0)
    {
        g_can_online = 1;
        lq_printf("\n [CAN0] Ready");
    }
}

uint8_t FOC_CAN_IsReady(void)
{
    if (s_can_busoff_flag != 0) return 0;
    if (CY_CANFD0_TYPE->M_TTCAN.unPSR.stcField.u1BO != 0) return 0;
    if ((g_system_tick_1ms - s_last_cmd_tick) > CAN_WATCHDOG_TIMEOUT_MS) return 0;
    return 1;
}

void foc_can_parse_ctrl_frame(const uint8_t* data, uint8_t len)
{
    if (len < 5) return;
    
    uint8_t motor_id = data[0];
    if (motor_id != THIS_MOTOR_ID) return;
    
    uint8_t mode = data[1];
    int16_t speed = (int16_t)(data[2] | (data[3] << 8));
    
    switch (mode)
    {
        case FOC_MODE_STOP:
            foc.control.run_mode = FOC_MODE_STOP;
            foc.control.target_speed = 0.0f;
            break;
        case FOC_MODE_POSITION_MODE:
            foc.control.run_mode = FOC_MODE_POSITION_MODE;
            break;
        case FOC_MODE_SPEED_MODE:
            foc.control.run_mode = FOC_MODE_SPEED_MODE;
            foc_set_target_speed((float)speed);
            break;
        case FOC_MODE_CALIBRATION:
            foc.control.run_mode = FOC_MODE_CALIBRATION;
            break;
        default:
            break;
    }
}

uint8_t FOC_CAN_TxStatus(void)
{
    uint32_t now = g_system_tick_1ms;
    
    if ((now - g_tx_last_tick) < CAN_STATUS_INTERVAL_MS) return 0;
    g_tx_last_tick = now;
    
    g_node0_tx_status.id = THIS_MOTOR_ID;                       // Motor ID
    g_node0_tx_status.mode = foc.control.run_mode;              // 运行模式
    g_node0_tx_status.speed = (int16_t)(foc.angle.mech_speed);  // 机械速度
    g_node0_tx_status.angle = foc.angle.mech_angle;             // 机械角度
    g_node0_tx_status.iq = foc.current.iq;                      // Q轴电流
    g_node0_tx_status.id_current = foc.current.id;              // D轴电流
    g_node0_tx_status.fault = (uint8_t)foc.control.fault_code;  // 故障代码
    g_node0_tx_status.heartbeat = g_heartbeat++;                // 心跳信号
    
    LQ_CAN_Send(CAN0_CH0, CAN_ID_MOTOR_MST_STATUS, sizeof(motor_single_status_t), (uint8_t*)&g_node0_tx_status, false);
    
    return 1;
}

bool FOC_CAN_CheckWatchdog(void)
{
    uint32_t now = g_system_tick_1ms;
    
    if (g_can_online && (now - s_last_cmd_tick) > CAN_WATCHDOG_TIMEOUT_MS)
    {
        foc.control.run_mode = FOC_MODE_STOP;
        foc.control.target_speed = 0.0f;
        g_can_online = 0;
        return true;
    }
    
    return false;
}

void FOC_CAN_BusOff_Check(void)
{
    uint32_t now = g_system_tick_1ms;
    
    if (CY_CANFD0_TYPE->M_TTCAN.unPSR.stcField.u1BO == 0)
    {
        if (s_can_busoff_flag != 0)
        {
            //lq_printf("\n [CAN0] Recovered after %d attempts", s_can_recovery_count);
            s_can_busoff_flag = 0;
            s_can_recovery_count = 0;
            s_can_recovery_interval = 1000;
        }
        return;
    }
    
    if (s_can_busoff_flag == 0)
    {
        s_can_busoff_flag = 1;
        s_can_busoff_tick = now;
        s_can_recovery_count = 0;
        s_can_recovery_interval = 1000;
        //lq_printf("\n [CAN0] Bus Off!");
        return;
    }
    
    if ((now - s_can_busoff_tick) < s_can_recovery_interval) return;
    s_can_busoff_tick = now;
    
    s_can_recovery_count++;
    
    if (s_can_recovery_count > 10)
    {
        if ((s_can_recovery_count % 10) == 0)
        {
            //lq_printf("\n [CAN0] Bus Off Persistent! (%d attempts)", s_can_recovery_count);
        }
        foc.control.run_mode = FOC_MODE_STOP;
        foc.control.target_speed = 0.0f;
        return;
    }
    
    //lq_printf("\n [CAN0] Recovery attempt %d...", s_can_recovery_count);
    
    CY_CANFD0_TYPE->M_TTCAN.unCCCR.stcField.u1INIT = 1;
    while(CY_CANFD0_TYPE->M_TTCAN.unCCCR.stcField.u1INIT != 1);
    CY_CANFD0_TYPE->M_TTCAN.unCCCR.stcField.u1CCE = 1;
    CY_CANFD0_TYPE->M_TTCAN.unCCCR.stcField.u1INIT = 0;
    while(CY_CANFD0_TYPE->M_TTCAN.unCCCR.stcField.u1INIT != 0);
    
    Cy_SysTick_DelayInUs(50000);
    
    LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, CANFD_BAUD_2M, CAN_MODE_FD);
    LQ_CAN_Register_RxCallback(CAN0_CH0, CANFD0_RxMsgCallback);
    
    s_last_cmd_tick = now;
    
    //lq_printf("OK");
    
    s_can_recovery_interval = s_can_recovery_interval * 2;
    if (s_can_recovery_interval > 30000)
    {
        s_can_recovery_interval = 30000;
    }
}

uint8_t FOC_CAN_IsOnline(void)
{
    return g_can_online;
}

uint16_t FOC_CAN_GetHeartbeat(void)
{
    return g_heartbeat;
}

/*============================================================================
* 统一CAN接口实现
*============================================================================*/
void CAN_SendFrame(uint8_t can_id, uint32_t id, const void* data, uint8_t len)
{
    if (can_id == 0) LQ_CAN_Send(CAN0_CH0, id, len, (uint8_t*)data, false);
    else LQ_CAN_Send(CAN1_CH1, id, len, (uint8_t*)data, false);
}

void CAN_RegisterRxCallback(uint8_t can_id, void (*callback)(uint32_t, uint8_t, uint8_t*, bool))
{
    if (can_id == 0) LQ_CAN_Register_RxCallback(CAN0_CH0, (can_rx_callback_t)callback);
    else LQ_CAN_Register_RxCallback(CAN1_CH1, (can_rx_callback_t)callback);
}

uint8_t CAN_SendFrameLimited(uint8_t can_id, uint32_t id, const void* data, uint8_t len, uint16_t interval)
{
    static uint32_t last_tick[2] = {0, 0};
    uint32_t now = g_system_tick_1ms;
    
    if ((now - last_tick[can_id]) < interval) return 0;
    
    last_tick[can_id] = now;
    CAN_SendFrame(can_id, id, data, len);
    
    return 1;
}

uint32_t CAN_GetLastRxTick(uint8_t can_id)
{
    (void)can_id;
    return s_last_cmd_tick;
}

bool CAN_IsWatchdogTimeout(uint8_t can_id, uint32_t timeout)
{
    (void)can_id;
    uint32_t now = g_system_tick_1ms;
    return (g_can_online && (now - s_last_cmd_tick) > timeout);
}




/*============================================================================
 * CAN测试功能
 *============================================================================*/

static void CAN_Callback_Example(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt)
{
    lq_printf("\nRX ID=%X DLC=%d:", id, dlc);
    for (int i = 0; i < dlc; i++) lq_printf(" %02X", data[i]);
}

static void CANFD_Callback_Example(uint32_t id, uint8_t dlc, uint8_t *data, bool isExt)
{
    lq_printf("\nRX ID=%X DLC=%d:", id, dlc);
    for (int i = 0; i < dlc; i++) lq_printf(" %02X", data[i]);
}

/*************************************************************************
 * 函数名称：Test_CAN
 * 功能说明：经典CAN收发测试 (500kbps, 接收回发)
 *************************************************************************/
void Test_CAN(void)
{
    uint8_t tx_data[8] = {0xAA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xBB};    

    LQ_CAN_Init(CAN1_TX1_P12_4, CAN1_RX1_P12_5, CAN_BAUD_500K,  CAN_MODE_CLASSIC);
    LQ_CAN_Register_RxCallback(CAN1_CH1, CAN_Callback_Example);
    lq_printf("\nCAN Test - 500kbps Classic");

    while (1)
    {
        LQ_CAN_Send(CAN1_CH1, 0x0B, 8, tx_data, false);
        Cy_GPIO_Inv(LED1_PORT, LED1_PIN);   
        delayms(500);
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

    LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, CANFD_BAUD_2M, CAN_MODE_FD);
    LQ_CAN_Register_RxCallback(CAN0_CH0, CANFD_Callback_Example);
    lq_printf("\nCANFD Test");

    while (1)
    {
        LQ_CAN_Send(CAN0_CH0, 0xA, 64, tx_data, false);

        Cy_GPIO_Inv(LED1_PORT, LED1_PIN);   
        delayms(500);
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
 

    LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, baud_list[0], CAN_MODE_CLASSIC);
    LQ_CAN_Register_RxCallback(CAN0_CH0, CAN_Callback_Example);
    lq_printf("\nCAN Baud Switch Test");

    while (1)
    {
        for(uint8_t i = 0; i < 8; i++) tx_data[i] = cnt + i;
        LQ_CAN_Send(CAN0_CH0, 0x123, 8, tx_data, false);
        lq_printf("\nTX: ID=0x123 cnt=%d baud=%dkbps", cnt, baud_list[baud_idx]);

        cnt++;

        if(cnt % 10 == 0)
        {
            baud_idx = (baud_idx + 1) % 3;
            LQ_CAN_SetBaud(CAN0_CH0, baud_list[baud_idx], (can_baud_t)0);
        }

        Cy_GPIO_Inv(LED1_PORT, LED1_PIN);   
        delayms(500);
    }
}