/**
* @file    LQ_balance.c
* @brief   ���������ƽ������� v2.0 �� ˫������(�Ƕ�PD+�ٶ�PI)
* @note    �⻷: �Ƕ���� �� Ŀ��RPM (PD)
*          �ڻ�: Ŀ��RPM vs ʵ��RPM �� ������ (PI)
*          ��FOC����ʱ�Զ�����Ϊ��������
* @author  �������� chiusir
* @version 4.1
* @date    2026.04.24
* @IDE     IAR9.40.1
*/

#include "include.h"


int16_t raw_gy=0.0f;
/* ======================== �ڲ�״̬�������� ======================== */
// ������У׼ƫ����
float g_pitch_offset = 0.0f;

// �����ǵ�ͨ�˲�ֵ
float s_pitch_filt = 0.0f;
/* �˶�����ָ�� */
int16_t s_turn_speed    = 0;       // ת���ٶ�: ��=��, ��=��, 0=��ת
int16_t s_forward_speed = 0;       // ǰ���ٶ�: ��=ǰ, ��=��, 0=����


/* ˫�����ƣ�FOC������ػ������ */
static float  s_foc_rpm_L     = 0.0f;     // ����ʵ��ת��(RPM)
static float  s_foc_rpm_R     = 0.0f;     // ����ʵ��ת��(RPM)
static uint8_t s_foc_fb_valid = 0;        // FOC������Ч��־(1=��Ч)
static uint32_t s_foc_last_tick = 0;      // ���һ�ν���FOC����ʱ���


/* ״̬�����ͼ�ʱ */
static uint32_t s_status_req_tick = 0;

/* ======================== ��ȫ��־λ (��ѭ��ʹ��) ======================== */
volatile uint8_t s_warn_flag  = 0;   // �����־(��б����)
volatile uint8_t s_estop_flag = 0;   // ��ͣ��־(�㵹����)

/* ======================== ȫ���ⲿ���� ======================== */
uint8_t watchdog_tripped = 0;                     // ���Ź�������־
uint8_t volatile s_foc_fb_speed_valid = 0;                 // FOC�ٶȷ�����Ч��־
volatile uint32_t g_system_tick_ms = 0;           // ϵͳ����ʱ��
robot_state_t     g_robot_state = ROBOT_STANDBY;  // �����˵�ǰ״̬
Euler_angles_t    g_angles = {0};                 // ������ŷ����
balance_output_t  g_balance_output = {0};         // ƽ����������
Euler_angles_t target_angle = {0};                // Ŀ����̬��
volatile uint16_t s_can_timeout_cnt;              // CAN��ʱ����
uint8_t s_first_run = 1;

float  s_dbg_pitch;                                        // ���ԣ�������
float  s_dbg_gyro;                                         // ���ԣ����ٶ�
volatile uint8_t s_dbg_flag;                            // ���Դ�ӡ��־
static uint32_t s_joint_tx_tick = 0;   // �ؽڵ�����ͽ���
volatile uint8_t g_motion_cmd = 0;  // ���������־��0=�ޣ�'T'=Highest, 'Q'=Squat, 'Y'=Stand, 'J'=Jump

/* ======================== ��ʱ���жϷ����� (500Hz) ======================== */
void LQ_Timer_Handler(void)
{
    Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP0_CNT2);
    g_system_tick_ms += 2;
    uint32_t now = g_system_tick_ms;
    static uint8_t s_fallen_count = 0;

    /* 1. ��ȡ������IMU���� */
    IMU_Read_Calculation();

    /* 2. 100Hz���ڷ��͵��״̬����ָ�� */
    if (now - s_status_req_tick >= STATUS_REQUEST_INTERVAL_MS)
    {
        s_status_req_tick = now;
        uint32_t dummy = 0;
        CANFD0_TxMsg(CAN_ID_MOTOR_STATUS, &dummy, 0);
    }

    /* 3. CANͨ�ų�ʱ��� �� ֻ��ǽ���������ɱ���! */
    s_can_timeout_cnt++;
    uint8_t can_degraded = 0;
    if (s_can_timeout_cnt > CAN_TIMEOUT_MAX)
    {
        can_degraded = 1;
    }

    /* 3.1 横向倾斜补偿 (20Hz) */
    static uint32_t roll_comp_tick = 0;
    if (now - roll_comp_tick >= 50) {
        roll_comp_tick = now;
        if (g_robot_state == ROBOT_BALANCE) {
            Motion_Roll_Compensation(g_angles.roll, 3.0f);
        }
    }

    /* �� 3.5 �ؽڵ������������� �� ��ִ�ж���֮ǰ���! �� */
    static uint8_t s_joint_fault_count = 0;
    if (!Joint_Motors_AllHealthy())
    {
        s_joint_fault_count++;
        if (s_joint_fault_count >= 25)  // ����50ms�쳣
        {
            g_motion_cmd = 0;  // ȡ����ִ�еĹؽ�����
        }
    }
    else
    {
        s_joint_fault_count = 0;
    }

    /* �� 3.8 ���ж��������а�ȫִ�йؽ����� �� */
    if (g_motion_cmd && Joint_Motors_AllHealthy())
    {
        switch (g_motion_cmd)
        {
            case 'T': Motion_Highest(); break;
            case 'Q': Motion_Lowest();  break;
            case 'Y': Motion_Stand();   break;
            default: break;
        }
        g_motion_cmd = 0;
    }

    /* ===== 4. 状态机处理 ===== */
    switch (g_robot_state) {
        case ROBOT_BALANCE:
            /* 平衡控制 */
            Balance_Controller_Update();
            break;
            
        case ROBOT_STANDBY:
        case ROBOT_STAND:
        case ROBOT_SQUAT: 
        default:
            g_balance_output.left_walk_speed = 0;
            g_balance_output.right_walk_speed = 0;
            break;
            
        case ROBOT_ESTOP:
            g_balance_output.left_walk_speed = 0;
            g_balance_output.right_walk_speed = 0;
            CANFD_Stop_All_Motors();
            break;
    }

    /* �� 5. CAN����ʱ���޷�����ȫ��Χ��������ƽ����� �� */
    if (can_degraded && g_robot_state == ROBOT_BALANCE)
    {
        int16_t safe_limit = 15;
        if (g_balance_output.left_walk_speed > safe_limit)
            g_balance_output.left_walk_speed = safe_limit;
        else if (g_balance_output.left_walk_speed < -safe_limit)
            g_balance_output.left_walk_speed = -safe_limit;
        if (g_balance_output.right_walk_speed > safe_limit)
            g_balance_output.right_walk_speed = safe_limit;
        else if (g_balance_output.right_walk_speed < -safe_limit)
            g_balance_output.right_walk_speed = -safe_limit;
    }

    /* �� 6. �ǶȰ�ȫ���� �� ˥������ֹͣ! �� */
    float abs_pitch = fabsf(g_angles.pitch);
    float abs_roll  = fabsf(g_angles.roll);
    float max_angle = (abs_pitch > abs_roll) ? abs_pitch : abs_roll;

    if (max_angle < ANGLE_SAFE_MAX)
    {
        s_fallen_count = 0;
        /* 安全角度内才发送电机指令 */
        CANFD0_Tx2WalkMotor();
    }
    else
    {
        s_fallen_count++;

        const float decay_min = 0.15f;
        float decay = 1.0f - (max_angle - ANGLE_DANGER_MAX) / (90.0f - ANGLE_DANGER_MAX);
        if (decay < decay_min) decay = decay_min;

        g_balance_output.left_walk_speed  = (int16_t)(g_balance_output.left_walk_speed * decay);
        g_balance_output.right_walk_speed = (int16_t)(g_balance_output.right_walk_speed * decay);

        if (max_angle >= 60.0f)
        {
            s_estop_flag = 1;
            CANFD_Stop_All_Motors();
            g_robot_state = ROBOT_ESTOP;
            lq_printf("\n[SAFETY] ESTOP!");
        }
    } 

    /* 7. LED״ָ̬ʾ */
    static uint8_t cnt = 0;
    if (++cnt >= 20) { cnt = 0; LED_Ctrl(LEDB, RVS); }
}


void LQ_Timer_Handler2(void)
{
  Cy_Tcpwm_Counter_ClearTC_Intr(TCPWM0_GRP0_CNT2);
  g_system_tick_ms += 2;
  uint32_t now = g_system_tick_ms;
  
  /* 1. IMU���� */
  IMU_Read_Calculation();
  
  /* 2. ״̬���� */
  static uint32_t s_status_req_tick = 0;
  if (now - s_status_req_tick >= 10) {  /* 100Hz */
    s_status_req_tick = now;
    uint32_t dummy = 0;
    CANFD0_TxMsg(CAN_ID_MOTOR_STATUS, &dummy, 0);
  }
  
  /* 3. CAN��ʱ��� */
  static uint32_t s_can_timeout_cnt = 0;
  s_can_timeout_cnt++;
  if (s_can_timeout_cnt > CAN_TIMEOUT_MAX) {
    g_balance_output.left_walk_speed = 0;
    g_balance_output.right_walk_speed = 0;
    /* ���л�״̬��ֻ����� */
  }
  
  /* �� 4. ����״ִ̬�в�ͬ���� �� */
  switch (g_robot_state) {
  case ROBOT_BALANCE:
    /* ƽ����� */    
    //Balance_LQR_Update();    
    //Balance_ADRC_Update();    
    //Balance_Controller_Update();
    
    break;
    
  case ROBOT_STANDBY:
  case ROBOT_STAND:
  case ROBOT_SQUAT: 
  default:
    g_balance_output.left_walk_speed = 0;
    g_balance_output.right_walk_speed = 0;
    break;
    
  case ROBOT_ESTOP:
    g_balance_output.left_walk_speed = 0;
    g_balance_output.right_walk_speed = 0;
    CANFD_Stop_All_Motors();
    break;
  }
  
  /* 5. ��ȫ���� */
  float abs_pitch = fabsf(g_angles.pitch);
  float abs_roll = fabsf(g_angles.roll);
  float max_angle = (abs_pitch > abs_roll) ? abs_pitch : abs_roll;
  static uint8_t s_fallen_count = 0;
  
  if (max_angle < ANGLE_SAFE_MAX) {
    s_fallen_count = 0;
    CANFD0_Tx2WalkMotor();
  } else if (max_angle < ANGLE_DANGER_MAX) {
    s_fallen_count++;
    //CANFD_Stop_All_Motors();
  } else {
    /* ����ˤ�� �� ��ͣ */
    CANFD_Stop_All_Motors();
    g_robot_state = ROBOT_ESTOP;
    lq_printf("\n[SAFETY] ESTOP!");
  }
  
  /* 6. LEDָʾ */
  static uint8_t cnt = 0;
  if (++cnt >= 20) {
    cnt = 0;
    LED_Ctrl(LEDB, RVS);
  }
}

/* ======================== ����ʱ�ɵ�PID���� (����ʵʱ����) ======================== */
#define ANGLE_KP_DEFAULT           18.5f     // �⻷���� 
#define ANGLE_KI_DEFAULT           0.0f     // �⻷���� (��������)0.25f
#define ANGLE_KD_DEFAULT           1.2f     // �ڻ����� (ԭ1.2�����, ��������!)

float    g_angle_kp           = ANGLE_KP_DEFAULT;           // �ǶȻ�����ϵ��
float    g_angle_ki           = ANGLE_KI_DEFAULT; 
float    g_angle_kd           = ANGLE_KD_DEFAULT;           // �ǶȻ�΢��ϵ��
void Balance_Controller_Update(void)
{
    float pitch = g_angles.pitch - g_pitch_offset;
    float gyro_raw = (float)IMU_data.gyroy;
    float gyro_deg = gyro_raw * GYRO_SCALE;

    /* �Ƕ����˲���������Ӧ�ٶ� */
    static float pitch_filt = 0.0f;
    pitch_filt = pitch * 0.70f + pitch_filt * 0.30f;

    float angle_err = target_angle.pitch - pitch_filt;

    /* �⻷ PI */
    static float angle_integral = 0.0f;
    angle_integral += angle_err;
    angle_integral *= 0.995f;
    if (angle_integral >  50.0f) angle_integral =  50.0f;
    if (angle_integral < -50.0f) angle_integral = -50.0f;

    float omega_ref = g_angle_kp * angle_err
                    + g_angle_ki * angle_integral;

    /* �ڻ���D ����ԭʼ���ٶȣ����ӳٿ����� */
    float omega_err = omega_ref - gyro_deg;
    float output = g_angle_kd * omega_err;

    /* ���ͻ�����ƣ��ſ��� */
    static float output_last = 0.0f;
    if (fabsf(output - output_last) > 15.0f)
    {
        output = output_last + (output > output_last ? 20.0f : -20.0f);
    }
    output_last = output;

    /* �ֶ��޷� */
    float output_limit = (fabsf(g_pitch_offset) < 0.1f) ? 35.0f 
                                                    : (float)WHEEL_SPEED_MAX;
    if (output >  output_limit) output =  output_limit;
    if (output < -output_limit) output = -output_limit;

    /* Ħ�������� */
    if (output > 0.0f && output < 2.0f)  output =  2.0f;
    if (output < 0.0f && output > -2.0f) output = -2.0f;

    /* ������� */
    int16_t balance_out = (int16_t)output;
    int16_t left_final  = -balance_out - s_turn_speed;
    int16_t right_final = +balance_out + s_turn_speed;

    left_final  = LIMIT(left_final,  -WHEEL_SPEED_MAX, WHEEL_SPEED_MAX);
    right_final = LIMIT(right_final, -WHEEL_SPEED_MAX, WHEEL_SPEED_MAX);

    g_balance_output.left_walk_speed  = left_final;
    g_balance_output.right_walk_speed = right_final;
}

/* ======================== FOC�������ݴ����ӿ� ======================== */
/**
* @brief  ����FOC���ת�ٷ�����CAN���ջص����ã�
* @param  motor_id: ���ID(��/��)
* @param  actual_rpm: ���ʵ��ת��
* @retval ��
*/
void Balance_Update_FOC_Feedback(uint8_t motor_id, int16_t actual_rpm)
{
  float filtered_rpm;
  // ������������2RPM����Ϊ��ֹ���˳�����
  if ((float)actual_rpm > -2.0f && (float)actual_rpm < 2.0f)
  {
    filtered_rpm = 0.0f;
  }
  else
  {
    filtered_rpm = (float)actual_rpm;
  }
  
  // ���ݵ��ID��ֵת��
  if (motor_id == LEFT_WALK_MOTOR)
  {
    s_foc_rpm_L = filtered_rpm;
  }
  else if (motor_id == RIGHT_WALK_MOTOR)
  {
    s_foc_rpm_R = filtered_rpm;
  }
  
  // ���·�����Ч��־��ʱ���
  s_foc_fb_valid = 1;
  s_foc_fb_speed_valid = 1;
  s_foc_last_tick = g_system_tick_ms;
}

/**
* @brief  ���FOC�������ݣ�ͨ�ŶϿ�ʱ���ã�
* @param  ��
* @retval ��
*/
void Balance_Clear_FOC_Feedback(void)
{
  s_foc_rpm_L     = 0.0f;
  s_foc_rpm_R     = 0.0f;
  s_foc_fb_valid  = 0;
  s_foc_fb_speed_valid = 0;
}

/**
* @brief  CANͨ�ſ��Ź����
* @param  now: ��ǰϵͳʱ��(ms)
* @retval ��
* @note   500msδ�յ�FOC���� �� �ж�ͨ�Ŷ�ʧ
*/
void Balance_Check_CAN_Watchdog(uint32_t now)
{
  if (s_foc_fb_valid)
  {
    // ��ʱ�жϣ�500ms�޷���
    if (now - s_foc_last_tick > 500)
    {
      Balance_Clear_FOC_Feedback();
    }
    else
    {
      watchdog_tripped = 0;
    }
  }
}
/**
* @brief ƽ���������ʼ��
*
* ��Ĭ�Ϻ����PID����������ʱ����,
* �Ա�֧������ʱͨ������ָ�̬������
*/
void Balance_Controller_Init(void)
{
  // �⻷PI����
  g_angle_kp = ANGLE_KP_DEFAULT;       // 1.2
  g_angle_ki = ANGLE_KI_DEFAULT;       // 0.03 (����!)
  g_angle_kd = ANGLE_KD_DEFAULT;       // 1.2
  
  // Ŀ��Ƕ� (ƽ���, �����궨�������)
  target_angle.pitch  = 0.0f;
  target_angle.roll   = 0.0f;
  target_angle.yaw    = 0.0f;
  
  // ��λƫ�� (����ʱ�ɰ����궨)
  g_pitch_offset = 0.0f;
  
  // ���Ա�־
  s_dbg_flag  = 0;
  s_dbg_pitch = 0.0f;
  s_dbg_gyro  = 0.0f;
  
  lq_printf(" [BALANCE] Init: Kp=%.2f Ki=%.3f Kd=%.2f",
            g_angle_kp, g_angle_ki, g_angle_kd);
}
/**
* @brief ������״̬�л�
*
* ״̬˵��:
*   STANDBY  - ����: ���ֹͣ, �ȴ�ָ��
*   BALANCE  - ƽ��: ˫��PI+P����������
*   SQUAT    - �¶�: �����¶���̬
*   STAND    - վ��: ����վ����̬
*   JUMP     - ��Ծ: ���⶯����
*
* @param state: Ŀ��״̬
*/
void Balance_Set_State(robot_state_t state)
{
  if (g_robot_state == state) return;
  
  robot_state_t prev_state = g_robot_state;
  g_robot_state = state;
  
  switch (state)
  {
  case ROBOT_BALANCE:
    target_angle.pitch = 0.0f;
    target_angle.roll  = 0.0f;
    target_angle.yaw   = g_angles.yaw;
    lq_printf("\n [STATE] %s -> BALANCE", RobotState(prev_state));
    break;
    
  case ROBOT_STANDBY:
    target_angle.pitch = g_pitch_offset;
    target_angle.roll  = 0.0f;
    target_angle.yaw   = g_angles.yaw;
    s_turn_speed     = 0;     // ���ת��
    s_forward_speed  = 0;     // ���ǰ��
    lq_printf("\n [STATE] %s -> STANDBY", RobotState(prev_state));
    break;
    
  case ROBOT_SQUAT:
    Motion_Squat();
    target_angle.pitch = g_pitch_offset;
    target_angle.roll  = 0.0f;
    target_angle.yaw   = g_angles.yaw;
    lq_printf("\n [STATE] %s -> SQUAT", RobotState(prev_state));
    break;
    
  case ROBOT_STAND:
    target_angle.pitch = g_pitch_offset;
    target_angle.roll  = 0.0f;
    target_angle.yaw   = g_angles.yaw;
    lq_printf("\n [STATE] %s -> STAND", RobotState(prev_state));
    break;
    
  default:
    lq_printf("\n [STATE] UNKNOWN(%d)", (int)state);
    break;
  }
}


/**
* @brief ״̬ö��ת�ַ���
*/
const char* RobotState(robot_state_t state)
{
  switch (state)
  {
  case ROBOT_STANDBY: return "STANDBY";
  case ROBOT_BALANCE: return "BALANCE";
  case ROBOT_SQUAT:   return "SQUAT";
  case ROBOT_STAND:   return "STAND";
  default:            return "???";
  }
}

/**
* @brief  ���û�����Ŀ����̬��
* @param  pitch: Ŀ�긩����
* @param  roll: Ŀ������
* @param  yaw: Ŀ��ƫ����
* @retval ��
*/
void Balance_Set_Target(float pitch, float roll, float yaw)
{
  target_angle.pitch = pitch;
  target_angle.roll  = roll;
  target_angle.yaw   = yaw;
}

/* ======================== �������Զ�У׼ ======================== */
/**
* @brief  �Զ�У׼��������λ
* @param  ��
* @retval ��
*/
void Balance_Calibrate_Pitch(void)
{
#define CALIB_N  50      // ��������
#define CALIB_DT 10      // �������(ms)
  
  float sum = 0.0f;
  uint16_t n = 0;
  
  lq_printf("\n [CAL] Calibrating... keep still!");
  // ��������50��
  for (uint16_t i = 0; i < CALIB_N; i++)
  {
    delay_ms(CALIB_DT);
    float p = g_angles.pitch;
    // ��Ч�Ƕȷ�Χ�ڲż���ƽ��
    if (fabsf(p) < 45.0f)
    {
      sum += p;
      n++;
    }
    // ���ȴ�ӡ
    if ((i % 10) == 0) lq_printf(".");
  }
  
  // ��Ч�������㹻 �� У׼�ɹ�
  if (n > CALIB_N / 2)
  {
    g_pitch_offset = sum / (float)n;
    lq_printf("\n [CAL] OK offset=%.2f (N=%d)", g_pitch_offset, n);
  }
  else
  {
    // ������Ч �� У׼ʧ��
    g_pitch_offset = 0.0f;
    lq_printf("\n [CAL] FAIL");
  }
  
  // У׼��Ŀ��Ƕȹ���
  target_angle.pitch = 0.0f;
  
#undef CALIB_N
#undef CALIB_DT
}

/**
* @brief  ��ȡ������У׼ƫ��ֵ
* @param  ��
* @retval ƫ��ֵ
*/
float Balance_Get_Pitch_Offset(void)
{
  return g_pitch_offset;
}


/* ======================== ϵͳ״̬��ӡ ======================== */
/**
* @brief  ��ӡ�����˵�ǰ״̬��Ϣ
* @param  ��
* @retval ��
*/
void print_status(void)
{
  const char* ss[] = {"SBY","BAL","STN","SQT","JMP","TL","TR","EST"};
  uint8_t si = (g_robot_state <= 7) ? g_robot_state : 0;
  
  lq_printf("\n========== Status ==========");
  lq_printf("\n State=%d(%s) Pitch=%.2f Roll=%.2f",
            g_robot_state, ss[si], g_angles.pitch, g_angles.roll);
  lq_printf("\n Target=%.2f Offset=%.2f", target_angle.pitch, g_pitch_offset);
  lq_printf("\n Balance: L=%05d R=%05d Out=%.0f",
            g_balance_output.left_walk_speed,
            g_balance_output.right_walk_speed,
            g_balance_output.balance_output);
  
  // ��ӡFOC����״̬
  if (s_foc_fb_valid)
  {
    lq_printf("\n FOC: rpmL=%.0f rpmR=%.0f [DUAL]",s_foc_rpm_L, s_foc_rpm_R);
  }
  else
  {
    lq_printf("\n FOC: --no-feedback-- [SINGLE]");
  }
  
  lq_printf("\n Filt=%.2f Err=%.2f",s_pitch_filt, target_angle.pitch - s_pitch_filt);
  lq_printf("\n==============================");
}
