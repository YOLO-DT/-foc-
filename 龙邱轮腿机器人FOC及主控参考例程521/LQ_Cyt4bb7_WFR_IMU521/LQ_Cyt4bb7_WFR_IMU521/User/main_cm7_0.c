/**
*******************************************************************************
* @file    main_cm7_0.c
* @brief   Wheel-Leg Robot Main Program - CM7 Core 0
* @brief   Functions: System Init + 2ms Timer ISR + Balance Ctrl + Motion Ctrl + Cmd Parser
* @author  LQ Robotics chiusir
* @version 4.1
* @date    2026.04.24
* @IDE     IAR9.40.1
*******************************************************************************
*                     Software Arch (CM4/CM7)                                  *
*                                                                             *
*  ┌────────────────────────────────┐    ┌────────────────────────────────┐  *
*  │           IMU Sensor           │    │        Remote Control         │  *
*  │          pitch/roll            │    │         W/Q/J/U/D..           │  *
*  └────────────────────────────────┘    └────────────────────────────────┘  *
*                 │                                         │                 *
*                 │                                         │                 *
*  ┌────────────────────────────────┐    ┌────────────────────────────────┐  *
*  │          Balance_              │    │            Motion_            │  *
*  │        Controller              │    │           Update()            │  *
*  │         (500Hz)                │    │            (100Hz)            │  *
*  └────────────────────────────────┘    └────────────────────────────────┘  *
*                 │                                         │                 *
*                 │                                        │                  *
*  ┌────────────────────────────────┐    ┌────────────────────────────────┐  *
*  │ g_balance_                     │    │ g_node1_tx                    │  *
*  │ output                         │    │ (4 Joint Motors)              │  *
*  │ (Left/Right Speed)             │    │                               │  *
*  └────────────────────────────────┘    └────────────────────────────────┘  *
*                 │                                         │                 *
*                 │                                         │                 *
*  ┌────────────────────────────────┐    ┌────────────────────────────────┐  *
*  │   CAN FD 0                     │    │  CAN FD 1                     │  *
*  │ Walking Motors 2               │    │ Joint Motors 4                │  *
*  │ 0x55, 0x56                     │    │ 0x51~0x54                     │  *
*  └────────────────────────────────┘    └────────────────────────────────┘  *
******************************************************************************/

// Include header files, constants, structures
#include "include.h"

// Board Mode: 0=Balance Control Mode, 1=Key Control Mode
#define THIS_BOARD_KEY_MODE  0

extern int16_t s_turn_speed;        // Turn speed (steps)
extern float   g_pitch_offset;      // Pitch offset (0 at balance, reference for walking)

/*============================================================================
* Command buffer for serial port
* Used for parsing host commands (in balance mode)
*============================================================================*/
#define CMD_BUFFER_SIZE    32
static volatile uint8_t cmd_ready = 0;
static volatile char cmd_buffer[CMD_BUFFER_SIZE];
static volatile uint8_t cmd_index = 0;
static uint8_t g_system_initialized = 0;  // System initialized flag

static void Task_Status(void);
static void Task_LED(void);
void UART_Command_Init(void);
void key_ctrl(void);

void Scb7_UART_Event(uint32_t events, uint8_t channel);//Serial Port
extern void sbus_uart_rxcallback(uint32_t events, uint8_t channel);
// Pose counter
uint8_t posecnt = 0;


/* ======================== Balance Mode ======================== */
#if( THIS_BOARD_KEY_MODE == 0)

/**
* @brief Main function - Wheel-Leg Robot Balance Controller
* 
* Execution Flow:
*   1. Hardware/Peripheral Init (UART/CAN/IMU/LED/Buzzer/GPIO)
*   2. Mechanical Pose Init (Squat + Wait for stability)
*   3. IMU Gyro Zero Bias Calibration (Must be done before timer!)
*   4. Enable 500Hz Timer ISR (Balance control starts working)
*   5. Wait for IMU stability and set balance offset
*   6. Enter BALANCE state, balance controller starts
*   7. Main Loop: UART Command / LED / Status / Low Voltage
*/
int main(void)
{
  
  /* Main Loop Variables */
  uint32_t loop_cnt = 0;              /* Loop counter (for task scheduling) */
  uint32_t t_uart = 0, t_led = 0, t_status = 0;  /* Last execution time */
  uint16_t adc22 = 0;                /* ADC value (Battery Voltage, CH22=P07_6) */
  char txt[32];
  
  /* ===================== System Clock Init ===================== */
  
  /* Clock Config: Max CPU clock frequency
  * CYT4BB7 default 250MHz, no overclocking */
  SystemInit();
  Cy_Cpu_CorePeriDividerSet(0);      /* Peripheral clock max */
  Cy_Cpu_CoreSlowClkDividerSet(0);   /* Slow clock max */
    
  LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 230400ul, Scb7_UART_Event);

  /* Print welcome message */
  lq_printf("\n ========================================");
  lq_printf("\n  Wheel-Leg Robot Controller");
  lq_printf("\n  CoreClock: %lu MHz", SystemCoreClock / 1000000);
  lq_printf("\n ========================================");
  
  /* ===================== Peripheral Init ===================== */
  
  GPIO_KEY_Init();                  /* GPIO Key Init (for debug) */
  GPIO_LED_Init();                  /* LED Init (status indicator) */
  Buzzer_Init();                    /* Buzzer Init */  
  UART_Command_Init();              /* UART Command Parser Init */
  
  /* CAN FD 0 Init (Walking Motor Channel) */
  LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, CANFD_BAUD_2M, CAN_MODE_FD);
  LQ_CAN_Register_RxCallback(CAN0_CH0, CANFD0_RxMsgCallback);
  /* CAN FD 1 Init (Joint Motor Channel) */  
  LQ_CAN_Init(CAN1_TX1_P12_4, CAN1_RX1_P12_5, CANFD_BAUD_2M, CAN_MODE_FD);
  LQ_CAN_Register_RxCallback(CAN1_CH1, CANFD1_RxMsgCallback);  
  IMU_Init();                       /* IMU Sensor Init (SPI Interface) */  
  //Test_IMU();
  Balance_Controller_Init();        /* Balance Controller Init (PID defaults) */
  Motion_Init();                    /* Motion Controller Init (4 DOF Joints) */
  Buzzer_ON;                        /* Buzzer ON: indicate initializing */
  /* ===================== Mechanical Pose & Gyro Calibration ===================== */
  /* Note: Must complete before timer starts! SPI bus occupied during calibration */
  
  delay_ms(200);                    /* Wait for IMU power stable (ICM42688 needs ~100ms) */
  
  /* Move all joints to squat initial position
  * Purpose: Ensure robot in stable position
  *          Provide static reference for Gyro calibration */
  Motion_Squat();
  lq_printf("\n [INIT] Pose: SQUAT");
  
  delay_ms(300);                    /* Wait for mechanical stop completely */
  
  /* Gyro Zero Bias Calibration (Important!)
  * Theory: Gyro should read 0 when stationary, but has bias
  *         Sample 200 raw values, average to get bias
  *         Subtract bias from each reading automatically
  * 
  * Why do this here?
  *   - 500Hz timer not running yet, no SPI access in Timer_Handler
  *   - Robot is stationary on ground, no rotation
  *   - Calibration results stored in s_imu_gyro_bias_x/y/z
  * 
  * Output: [CAL] BIAS x=+18 y=-11 z=-5 (raw LSB) */
  IMU_Calibrate_ZeroBias();  

  /* ===================== Enable Real-Time Timer ISR ===================== */
  
  /* Enable 500Hz Timer (Period=2ms)
  * Output: P06_5 (TCPWM Channel 2)
  * ISR Handler: Timer_Handler()
  *   Tasks: Read IMU / Balance Control / CAN Speed Command / Safety Check / LED */  
  LQ_Init_Timer(P06_5_TCP_2, 2000, CY_TCPWM_PRESCALER_DIVBY_1);
  Timer_Start(Timer32_CH0);
  __enable_irq();
  
  Cy_SCB_UART_Receive(SCB_x[UART7], &g_uart_buf[UART7][0], UART_RX_BUF_SIZE, &uartx_context[UART7]);
  
  g_system_initialized = 1;  // System initialized, start accepting commands
  
  /* Wait for IMU data stable
  * Timer ISR now reading IMU every 2ms
  * Wait 100ms (~50 samples) for IMU stable, then read offset */
  delay_ms(100);
  
  /* Set Balance Offset
  * Read current pitch angle as "vertical balance" reference
  * Control theta = pitch - g_pitch_offset
  * 
  * Requirement: Robot should be vertical now
  *              If tilted, offset will compensate */
  target_angle.pitch = 0;           // Target angle = 0 (face forward)
  g_pitch_offset = g_angles.pitch;  // Use current angle as balance reference
  
  /* Print offset for verification */
  lq_printf("\n [OFFSET] pitch=%.2f offset=%.2f", g_angles.pitch, g_pitch_offset);
  
  /* Set to STANDBY state, output=0 */
  Balance_Set_State(ROBOT_STANDBY);
  
  LED_Ctrl(LEDG, ON);              /* Green LED ON: "Ready, waiting" */
  Buzzer_OFF;                       /* Buzzer OFF: initialization complete */
  
  delay_ms(200);                    /* Wait before balance */
  
  /* Enter Balance Mode!
  * From now on, balance controller in Timer_Handler works
  * Robot will actively balance itself */
  Balance_Set_State(ROBOT_BALANCE);
  
  LED_Ctrl(LEDG, OFF);             /* Green LED OFF: "Entered balance mode" */
  
  /* ADC Init: Battery Voltage Monitoring
  * Channel: ADC0_CH22 = P07_6 (voltage divider connected)
  * Formula: adc22 * 22 / 25 = Voltage mV */
  LQ_ADC_Init(ADC0_CH22_P07_6);
  
  /* ===================== Main System Loop (Low Priority) ===================== */
  /*
  * Main Loop Tasks (lower priority than timer ISR):
  * 
  *   [UART Command]  - Parse host commands (LQR K1/K2)
  *   [LED Status]    - RGB LED indicates current mode
  *   [Status Print]  - Periodic Pitch/Speed/Controller info
  *   [Low Voltage]   - Buzzer when voltage <11V
  *   [Safety Flags]  - Angle limit / E-stop flag display
  * 
  * Note: High priority tasks run in Timer_Handler ISR
  *       Main loop only handles low speed UI and debugging
  */
  //Motion_Stand();
  cmd_buffer[0]='Y';
  Motion_Stand();
  delay_ms(1000);
  
  while (1)
  {
    loop_cnt++;                     /* Loop counter (for task scheduling) */
    
    /* Task 1: UART Command Processing
    * Check if new command received, parse and execute
    * Ex: O/o adjust K1, P/p adjust K2 */
    if ((loop_cnt - t_uart) >= TASK_UART_PERIOD)
    {
      t_uart = loop_cnt;
      UART_Command_Process();
    }
    
    /* Task 2: LED Status Update
    * Update LED color/blink based on robot state(standby/balance/walking) */
    if ((loop_cnt - t_led) >= TASK_LED_PERIOD)
    {
      t_led = loop_cnt;
      LED_Ctrl(LEDG, RVS);
      /* Check CAN BusOff (checked in main loop, not ISR) */
      CAN_BusOff_Check();

    }
    
    /* Task 3: Status Print + Safety Check */
    if ((loop_cnt - t_status) >= TASK_STATUS_PERIOD)
    { 
      t_status = loop_cnt;
      
      /* Print detailed status information:
      * Pitch | Roll | State | Controller | LQR gains | Battery */
      Task_Status();         
      
      /* Read battery voltage */
      adc22 = Read_ADC(ADC0_CH22_P07_6);
      
      /* Low voltage warning: Buzzer when voltage <11V */
      if (adc22 * 22 / 25 < 1100)
        Buzzer_ON;
      else
        Buzzer_OFF;
      
      /* Safety Flags & Display (print once, then clear) */
      if (s_warn_flag)
      {
        s_warn_flag = 0;
        lq_printf("\n [WARN] Angle out");   /* Angle exceeds safe range */
      }
      if (s_estop_flag)
      {
        s_estop_flag = 0;
        lq_printf("\n [DANGER] ESTOP!");    /* Emergency stop */
      }
    }
    
    delay_ms(1);                   /* 1ms delay, reduce CPU load */
  }
}

/* Key control mode (not used) */
#else

int main(void)
{
  uint16_t m_led_cnt = 0;
  
  SystemInit();             
  Cy_Cpu_CorePeriDividerSet(0);       
  Cy_Cpu_CoreSlowClkDividerSet(0);    
  
  LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 230400ul, Scb7_UART_Event);
  lq_printf("\n Core M7-0 Clock: %lu MHz ", SystemCoreClock/1000000);
  
  GPIO_KEY_Init();
  GPIO_LED_Init();
  
  __enable_irq();
  
  lq_printf("\n ========================================");
  lq_printf("\n Wheel-Leg Robot Balance Control");
  lq_printf("\n ========================================");
  
  /* CAN FD 0 Init (Walking Motor Channel) */
  LQ_CAN_Init(CAN0_TX0_P08_0, CAN0_RX0_P08_1, CANFD_BAUD_2M, CAN_MODE_FD);
  LQ_CAN_Register_RxCallback(CAN0_CH0, CANFD0_RxMsgCallback);
  /* CAN FD 1 Init (Joint Motor Channel) */  
  LQ_CAN_Init(CAN1_TX1_P12_4, CAN1_RX1_P12_5, CANFD_BAUD_2M, CAN_MODE_FD);
  LQ_CAN_Register_RxCallback(CAN1_CH1, CANFD1_RxMsgCallback); 
  
  while (1) {    
    key_ctrl();
    delay_ms(25); 
    key_ctrl();   
    delay_ms(25);
    
    if (++m_led_cnt >= 20) { 
      m_led_cnt = 0; 
      LED_Ctrl(LEDG,RVS);
      print_status();
    }    
  }
}  

#endif

/*============================================================================
* UART7 ISR Handler
* Function: Receive serial data, assemble command buffer
*============================================================================*/
void Scb7_UART_Event(uint32_t events, uint8_t channel)
{  
  if(events==CY_SCB_UART_RECEIVE_DONE_EVENT)
  {    
    Cy_SCB_UART_Receive(SCB_x[UART7], &g_uart_buf[channel][0], UART_RX_BUF_SIZE, &uartx_context[channel]);
    uint8_t data = g_uart_buf[channel][0];
    
    if (data == '\n' || data == '\r') {
      if (cmd_index > 0) {
        cmd_buffer[cmd_index] = '\0';
        cmd_ready = 1;
        cmd_index = 0;
      }
    } else {
      if (cmd_index < CMD_BUFFER_SIZE - 1) {
        cmd_buffer[cmd_index++] = data;
        cmd_buffer[cmd_index] = '\0';
        cmd_ready = 1;
      }
    }  
    LED_Ctrl(LEDR,RVS);   
  }
} 

/*============================================================================
* Command Parser Init
*============================================================================*/
void UART_Command_Init(void)
{
  cmd_ready = 0;
  cmd_index = 0;
  // Clear command buffer
  memset((char *)cmd_buffer, 0, CMD_BUFFER_SIZE);
}

/**
* @brief UART Command Processing Function
*
* Call timing: Main loop at TASK_UART_MS frequency
* Function: Parse command characters and execute corresponding actions
*
* Command List:
*   [Control Params] Z/z Kp  X/x Kd  I/i Ki  N Switch PID/LQR  B Print gains
*   [Balance] A Balance   L Left turn   R Right turn   S Standby
*   [Joint Pose] W Stand   Q Squat   T Highest
*   [Single Joint]   1~8 Individual joint micro-adjustment
*   [All Joints] U All up  D All down
*   [Action]     J Jump    K Calibration
*   [System]     E E-stop  P Status  H Help
*/
/* ======================== UART Command Processing ======================== */
void UART_Command_Process(void)
{
  if (!g_system_initialized) return;  // 初始化未完成，不处理命令
  if (!cmd_ready) return;
  cmd_ready = 0;
  
  char cmd = cmd_buffer[0];
  
  switch (cmd) {
    /* ============================================================
    * �� ƽ�����ģʽ�л� ��
    * ============================================================ */
  case 'A':   /* ����ƽ��ģʽ */
    g_robot_state = ROBOT_BALANCE;
    lq_printf("\n[MODE] BALANCE ");
    break;
    
  case 'S':   /* ���� */
    g_robot_state = ROBOT_STANDBY;
    g_balance_output.left_walk_speed = 0;
    g_balance_output.right_walk_speed = 0;
    lq_printf("\n[MODE] STANDBY");
    break;
    
  case 'E':   /* ��ͣ */
    g_robot_state = ROBOT_ESTOP;
    g_balance_output.left_walk_speed = 0;
    g_balance_output.right_walk_speed = 0;
    CANFD_Stop_All_Motors();
    lq_printf("\n[MODE] ESTOP!");
    break;
    /* ============================================================
    * �� ǰ�����˿��� ��
    * ============================================================ */
  case 'F':   /* ǰ��: Ŀ���ǰ��+1.5�� */
    g_pitch_offset += 0.1f;
    if (g_pitch_offset > 16.0f) g_pitch_offset = 16.0f;
    lq_printf("\n[MOVE] FWD offset=%.1f", (double)g_pitch_offset);
    break;
    
  case 'G':   /* ����: Ŀ��Ǻ���-1.5�� */
    g_pitch_offset -= 0.1f;
    if (g_pitch_offset < -16.0f) g_pitch_offset = -16.0f;
    lq_printf("\n[MOVE] BWD offset=%.1f", (double)g_pitch_offset);
    break;
    
  case 'H':   /* ͣ��: ����ƫ�� */
    g_pitch_offset = 0.0f;
    lq_printf("\n[MOVE] STOP offset=0");
    break;
    /* ============================================================
    * �� PID �������� ��
    * ============================================================ */
  case 'Z': g_angle_kp += 0.1f; lq_printf("\n[PID] Kp=%.2f", g_angle_kp); break;
  case 'z': g_angle_kp -= 0.1f; lq_printf("\n[PID] Kp=%.2f", g_angle_kp); break;
  case 'X': g_angle_kd += 0.01f; lq_printf("\n[PID] Kd=%.3f", g_angle_kd); break;
  case 'x': g_angle_kd -= 0.01f; lq_printf("\n[PID] Kd=%.3f", g_angle_kd); break;
  case 'I': g_angle_ki += 0.01f; lq_printf("\n[PID] Ki=%.3f", g_angle_ki); break;
  case 'i': g_angle_ki -= 0.01f; lq_printf("\n[PID] Ki=%.3f", g_angle_ki); break;
  
  /* ============================================================
  * �� ��̬���� ��
  * ============================================================ */
  case 'Q':   /* �¶� */
    g_robot_state = ROBOT_SQUAT;
    Motion_Lowest();
    lq_printf("\n[JOINT] SQUAT");
    break;
    
  case 'Y':   /* �����̬ */
    g_robot_state = ROBOT_STAND;
    Motion_Stand();
    lq_printf("\n[JOINT] STAND");
    break;

  case 'T':   /* �����̬ */
    g_robot_state = ROBOT_HIGHEST;
    Motion_Highest();
    lq_printf("\n[JOINT] HIGHEST");
    break;
    
    /* ============================================================
    * 全 局关节调 整 
    * ============================================================ */
  case 'U':   /* ȫ������ */
    Motion_AllStepUp();
    break;
  case 'D':   /* ȫ������ */
    Motion_AllStepDown();
    break;
    
    /* ============================================================
    * �� ���ؽڵ��� ��
    * ============================================================ */
  case '1': Motion_LeftFrontUp(); break;
  case '2': Motion_LeftBackUp(); break;
  case '3': Motion_RightFrontUp(); break;
  case '4': Motion_RightBackUp(); break;
  case '5': Motion_LeftFrontDown(); break;
  case '6': Motion_LeftBackDown(); break;
  case '7': Motion_RightFrontDown(); break;
  case '8': Motion_RightBackDown(); break;  
    
  case 'h':   /* ���� */
    lq_printf("\n ====== Help ======");
    lq_printf("\n[Balance] A=balance S=standby E=estop");   
    lq_printf("\n[PID] Z/z=Kp X/x=Kd I/i=Ki");   
    lq_printf("\n[Joint] Q=squat T=highest");
    lq_printf("\n[Action] J=jump");
    lq_printf("\n[Adjust] 1-4=up 5-8=down U=up D=down");
    lq_printf("\n[System] R=status V=params ;=reset H=help");
    break;
    
  default:
    lq_printf("\n Unknown: '%c' (H for help)", cmd);
    break;
  }
}

/**
* @brief ����ɨ�躯�����ο�key_scan�ع����߼�������
* ���ܣ�
* 1. ˫��ͬʱ���£��л��ٶ�/λ��ģʽ�������������
* 2. ����K1���ٶ�/λ������
* 3. ����K2���ٶ�/λ�ü���
*/
void key_ctrl(void)
{     
  uint8_t key1_pressed=0;
  
  //������������ɿ�����һ��
  key1_pressed=KEY_Read_All();
  if(key1_pressed!=0)
  {
    //while(key1_pressed==KEY_Read_All());  
    
    if(++posecnt == 1 )//�¶�λ��
    {        
      // ===================== �¶�λ�� ===================== 
      for (uint8_t i = 0; i < 4; i++) 
      {
        g_node1_tx.motor[i].id = LEFT_FRONT_MOTOR + i;
        g_node1_tx.motor[i].mode = FOC_MODE_POSITION_MODE;
        
        /* float���� �� int16_t����100���־��ȣ� */
        g_node1_tx.motor[i].angle = 0;          
        g_node1_tx.motor[i].speed = 120;
      }
      
      CANFD1_Tx4Motor();
      
      /* ==================== ���2���н����ָ�� ==================== */    
      // 1. ���н���� 0x55���ٶ�ģʽ
      g_node0_tx.motor[0].id     = LEFT_WALK_MOTOR;
      g_node0_tx.motor[0].mode   = FOC_MODE_SPEED_MODE;
      g_node0_tx.motor[0].speed  = 100;
      g_node0_tx.motor[0].angle  = 0;  // �ٶ�ģʽ��λ��Ϊ0
      g_node0_tx.motor[0].heartbeat = 0;
      
      // 2. ���н���� 0x56���ٶ�ģʽ
      g_node0_tx.motor[1].id     = RIGHT_WALK_MOTOR;
      g_node0_tx.motor[1].mode   = FOC_MODE_SPEED_MODE;
      g_node0_tx.motor[1].speed  = -100;
      g_node0_tx.motor[1].angle  = 0;
      g_node0_tx.motor[1].heartbeat = 0;
      
      /* ͨ�� CAN0 ����һ֡�н��������ָ�� (2 �� 8 = 16�ֽ�) */
      CANFD0_Tx2Motor();
      lq_printf("\n Node 0 issues a command: joint motor=  �¶�λ�� positions");       
    }      
    else if(posecnt == 2 )//���λ��
    {        
      //��ǰ����м�λ��
      g_node1_tx.motor[0].id    = LEFT_FRONT_MOTOR;
      g_node1_tx.motor[0].mode  = FOC_MODE_POSITION_MODE;
      g_node1_tx.motor[0].speed = 200;// rad/s
      g_node1_tx.motor[0].angle = 14*100;//LEFT_FRONT_POSE_UPPER;//7����100��
      
      //������м�λ��
      g_node1_tx.motor[1].id    = LEFT_BACK_MOTOR;
      g_node1_tx.motor[1].mode  = FOC_MODE_POSITION_MODE;
      g_node1_tx.motor[1].speed = 200;// rad/s
      g_node1_tx.motor[1].angle = -14*100;//LEFT_BACK_POSE_UPPER;
      
      //��ǰ�н����
      g_node1_tx.motor[2].id    = RIGHT_FRONT_MOTOR;
      g_node1_tx.motor[2].mode  = FOC_MODE_POSITION_MODE;
      g_node1_tx.motor[2].speed = 200;// rad/s
      g_node1_tx.motor[2].angle = -14*100;      
      
      //�Һ����м�λ��
      g_node1_tx.motor[3].id    = RIGHT_BACK_MOTOR;
      g_node1_tx.motor[3].mode  = FOC_MODE_POSITION_MODE;
      g_node1_tx.motor[3].speed = 200;
      g_node1_tx.motor[3].angle = 14*100;
      CANFD1_Tx4Motor();
      
      // 1. ���н���� 0x55���ٶ�ģʽ
      g_node0_tx.motor[0].id     = LEFT_WALK_MOTOR;
      g_node0_tx.motor[0].mode   = FOC_MODE_SPEED_MODE;
      g_node0_tx.motor[0].speed  = 20;
      g_node0_tx.motor[0].angle  = 0;  // �ٶ�ģʽ��λ��Ϊ0
      g_node0_tx.motor[0].heartbeat = 0;
      
      // 2. ���н���� 0x56���ٶ�ģʽ
      g_node0_tx.motor[1].id     = RIGHT_WALK_MOTOR;
      g_node0_tx.motor[1].mode   = FOC_MODE_SPEED_MODE;
      g_node0_tx.motor[1].speed  = -20;
      g_node0_tx.motor[1].angle  = 0;
      g_node0_tx.motor[1].heartbeat = 0;     
      CANFD0_Tx2Motor();
      lq_printf("\n Node 0 issues a command: joint motor= վ�� positions");
    }  
    else if(posecnt == 3 )//�м�λ��
    {
      posecnt = 0; 
      //��ǰ����м�λ��
      g_node1_tx.motor[0].id    = LEFT_FRONT_MOTOR;
      g_node1_tx.motor[0].mode  = FOC_MODE_POSITION_MODE;
      g_node1_tx.motor[0].speed = 80;// rad/s
      g_node1_tx.motor[0].angle = 7*100;//LEFT_FRONT_POSE_UPPER;//7
      
      //������м�λ��
      g_node1_tx.motor[1].id    = LEFT_BACK_MOTOR;
      g_node1_tx.motor[1].mode  = FOC_MODE_POSITION_MODE;
      g_node1_tx.motor[1].speed = 80;// rad/s
      g_node1_tx.motor[1].angle = -7*100;//LEFT_BACK_POSE_UPPER;
      
      //��ǰ�н����
      g_node1_tx.motor[2].id    = RIGHT_FRONT_MOTOR;
      g_node1_tx.motor[2].mode  = FOC_MODE_POSITION_MODE;
      g_node1_tx.motor[2].speed = 80;// rad/s
      g_node1_tx.motor[2].angle = -7*100;      
      
      //�Һ����м�λ��
      g_node1_tx.motor[3].id    = RIGHT_BACK_MOTOR;
      g_node1_tx.motor[3].mode  = FOC_MODE_POSITION_MODE;
      g_node1_tx.motor[3].speed = 80;
      g_node1_tx.motor[3].angle = 7*100;
      CANFD1_Tx4Motor();
      
      // 1. ���н���� 0x55���ٶ�ģʽ
      g_node0_tx.motor[0].id     = LEFT_WALK_MOTOR;
      g_node0_tx.motor[0].mode   = FOC_MODE_SPEED_MODE;
      g_node0_tx.motor[0].speed  = -20;
      g_node0_tx.motor[0].angle  = 0;  
      g_node0_tx.motor[0].heartbeat = 0;
      
      // 2. ���н���� 0x56���ٶ�ģʽ
      g_node0_tx.motor[1].id     = RIGHT_WALK_MOTOR;
      g_node0_tx.motor[1].mode   = FOC_MODE_SPEED_MODE;
      g_node0_tx.motor[1].speed  = 20;
      g_node0_tx.motor[1].angle  = 0;
      g_node0_tx.motor[1].heartbeat = 0;     
      CANFD0_Tx2Motor();
      lq_printf("\n Node 0 issues a command: joint motor=  �м� positions");
    }
    // ��ӡ
    for (uint8_t i = 0; i < 4; i++)
    {      
      // ����ģʽ��ӡ��Ӧ�������ٶ�=2 ȡspeed��λ��=1 ȡangle��      
      if(g_node1_tx.motor[i].mode == FOC_MODE_SPEED_MODE) 
      {        
        lq_printf("\n [TX]Target_ID=0x%02X; Control_Mode:SPEED_MODE; speed= %d;  ", 
                  g_node1_tx.motor[i].id, g_node1_tx.motor[i].speed);
        
      } 
      else if(g_node1_tx.motor[i].mode == FOC_MODE_POSITION_MODE) 
      {        
        lq_printf("\n [TX]Target_ID=0x%02X; Control_Mode:POSITION_MODE; angle=%d; speed= %d;  ", 
                  g_node1_tx.motor[i].id, g_node1_tx.motor[i].angle,g_node1_tx.motor[i].speed);
      }    
    }
    for (uint8_t i = 0; i < 2; i++)
    {      
      // ����ģʽ��ӡ��Ӧ�������ٶ�=2 ȡspeed��λ��=1 ȡangle��      
      if(g_node0_tx.motor[i].mode == FOC_MODE_SPEED_MODE) 
      {        
        lq_printf("\n [TX]Target_ID=0x%02X; Control_Mode:SPEED_MODE; speed= %d;  ", 
                  g_node0_tx.motor[i].id, g_node0_tx.motor[i].speed);
        
      } 
      else if(g_node0_tx.motor[i].mode == FOC_MODE_POSITION_MODE) 
      {        
        lq_printf("\n [TX]Target_ID=0x%02X; Control_Mode:POSITION_MODE; angle=%d; speed= %d;  ", 
                  g_node0_tx.motor[i].id, g_node0_tx.motor[i].angle,g_node0_tx.motor[i].speed);
      }    
    }
    
    lq_printf("\n\n\n");
  }
} 



static void Task_Status(void)
{
  lq_printf("\n\n\n ========== Control Board Status ==========");   
  
  lq_printf("\n [gyroy=%d | Pitch=%.1f Offset=%+.2f | Roll=%.1f | state=%d ",
            IMU_data.gyroy,
            g_angles.pitch, 
            g_pitch_offset,              // �� ֱ���ñ���
            g_angles.roll, 
            g_robot_state);  
  
  lq_printf("\n [TX]=%+4d / %+4d | Joint:%.2f  %.2f  %.2f  %.2f]",
            g_balance_output.left_walk_speed,
            g_balance_output.right_walk_speed,
            g_node1_tx.motor[0].angle,
            g_node1_tx.motor[1].angle,
            g_node1_tx.motor[2].angle, 
            g_node1_tx.motor[3].angle); 
  
  lq_printf("\n [TX]Target_ID=0x%02X; Mode:SPEED; speed= %d; heartbeat= %d ", 
            g_node0_tx.motor[0].id, g_node0_tx.motor[0].speed,g_node0_tx.motor[0].heartbeat);
  lq_printf("\n [TX]Target_ID=0x%02X; Mode:SPEED; speed= %d; heartbeat= %d ", 
            g_node0_tx.motor[1].id, g_node0_tx.motor[1].speed,g_node0_tx.motor[1].heartbeat);
  lq_printf("\n [RX status] speed= %d | %d; hbeat= %d | %d ",
            g_node0_lm_status.speed,g_node0_rm_status.speed,
            g_node0_lm_status.heartbeat,g_node0_rm_status.heartbeat);   
  lq_printf("\n [RX status] Joint:%+.2f %d | %+.2f %d | %+.2f %d | %+.2f %d | ",
            g_node1_lf_status.angle,g_node1_lf_status.heartbeat,g_node1_lb_status.angle,g_node1_lb_status.heartbeat,
            g_node1_rf_status.angle,g_node1_rf_status.heartbeat,g_node1_rb_status.angle,g_node1_rb_status.heartbeat);
  lq_printf("\n [TUNE] Kp=%.2f Ki=%.3f Kd=%.2f", g_angle_kp, g_angle_ki, g_angle_kd);
    
  lq_printf("\n [DBG] P=%.1f G=%.1f Vbat=%.1fV",s_dbg_pitch, s_dbg_gyro,
            Read_ADC(ADC0_CH22_P07_6)*0.0088);
  
}

//