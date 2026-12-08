/**
* @file    foc_motor_motion.c
* @brief   运动控制器 - 计算目标角度并通过CAN FD下发到各FOC节点
┌─────────────────────────────────────────────────────────────┐
│                   模式A: 原地弹跳                           │
│                                                             │
│   高度                                                      │
│    ↑                                                        │
│  H │          ╱╲  Phase3:腾空                               │
│  i │        ╱  ╲                                            │
│  g │      ╱    ╲ Phase4:落地                                │
│  h │    ╱      ╲                                            │
│  t │  ╱        ╲→ 回到 STAND (中间位)                       │
│    │●                                                       │
│    └──┬────┬────┬────┬────┬────→ 时间                       │
│     蓄力  起跳  腾空  落地  站立                            │
│                                                             │
├─────────────────────────────────────────────────────────────┤
│                    模式B: 跳上台阶                          │
│                                                             │
│   高度                                                      │
│    ↑                                                        │
│  T │                    ╱╲  Phase3:高腾空                   │
│  o │                  ╱  ╲                                  │
│  p │                ╱    ╲ Phase4:落台阶                    │
│    │              ╱      ╲→ 保持 HIGH (最高位)              │
│  S │            ╱                                           │
│  t │    ╱╲   ╱                                              │
│  a │  ╱  ╲ ╱                                                │
│  n │●                                                       │
│  d └─┴───┴───┴────┴────┴────┴────→ 时间                     │
│    蓄力  起跳  高腾空  落台阶  保持                         │
└─────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────┐
│                    控制器 (CM4)                             │
│  ┌─────────────────────────────────────────────────────┐    │
│  │ Motion_Stand() / Motion_Bounce() / ...              │    │
│  │     ↓ 计算各关节目标角度                            │    │
│  │ g_node1_tx.motor[i].angle = target_angle            │    │
│  │     ↓                                               │    │
│  │ CANFD1_Tx4JointMotor() → CAN1 发送                  │    │
│  └─────────────────────────────────────────────────────┘    │
│                          │                                  │
│                   ┌──────┴──────┐                           │
│                   │  CAN FD Bus │                           │
│                   └──────┬──────┘                           │
│             ┌───────┬───────┬───────┐                       │
│             ▼       ▼       ▼       ▼                       │
│      ┌────────┐┌────────┐┌────────┐┌────────┐               │
│      │ FOC #1 ││ FOC #2 ││ FOC #3 ││ FOC #4 │  (4个关节)    │
│      │ 左前   ││ 左后   ││ 右前   ││ 右后   │               │
│      │ 0x51   ││ 0x52   ││ 0x53   ││ 0x54   │               │
│      └────────┘└────────┘└────────┘└────────┘               │
└─────────────────────────────────────────────────────────────┘
 * 
 *   ┌────────────────────────────────────────────────────┐
 *   │  ID    │ 名称  │ 方向 │ 0rad含义 │ 最高位值        │
 *   ├────────┼───────┼──────┼──────────┼─────────────────┤
 *   │ 0x51   │ 左前  │ 正向 │ 最低位   │ +14 (最高)      │
 *   │ 0x52   │ 左后  │ 反向 │ 最低位   │ -14 (最高)      │
 *   │ 0x53   │ 右前  │ 反向 │ 最低位   │ -14 (最高)      │
 *   │ 0x54   │ 右后  │ 正向 │ 最低位   │ +14 (最高)      │
 *   └────────────────────────────────────────────────────┘
 */

#include "include.h"

/* ======================== 内部状态 ======================== */

/** 每个电机的当前目标位置 (rad), 初始=0(最低位) */
static float s_current_pos[4] = {0.0f, 0.0f, 0.0f, 0.0f};

/** 心跳计数器 */
static uint16_t s_heartbeat = 0;

/* ======================== 限位表 ======================== */
 
typedef struct {
    float min_val;
    float max_val;
} Limit_t;

static const Limit_t s_limits[4] = {
    {ANGLE_MIN_LF, ANGLE_MAX_LF},   /* LF: 0 ~ +14 */
    {ANGLE_MIN_LB, ANGLE_MAX_LB},   /* LB: -14 ~ 0 */
    {ANGLE_MIN_RF, ANGLE_MAX_RF},   /* RF: -14 ~ 0 */
    {ANGLE_MIN_RB, ANGLE_MAX_RB},   /* RB: 0 ~ +14 */
};

/* ======================== 内部工具 ======================== */

/**
 * @brief 浮点限幅
 */
static float Clamp(float val, float min_v, float max_v)
{
    if (val > max_v) return max_v;
    if (val < min_v) return min_v;
    return val;
}

/**
 * @brief 配置单个电机 (含心跳, 角度×100)
 */
static void ConfigMotor(uint8_t idx, uint8_t id, float angle_rad, int16_t speed)
{
    if (idx >= 4) return;
    
    g_node1_tx.motor[idx].id        = id;
    g_node1_tx.motor[idx].mode      = FOC_MODE_POSITION_MODE;
    g_node1_tx.motor[idx].speed     = speed;
    g_node1_tx.motor[idx].angle     = angle_rad;
    g_node1_tx.motor[idx].heartbeat = ++s_heartbeat;
    
    /* 同步更新内部位置记录 */
    s_current_pos[idx] = angle_rad;
}

/**
 * @brief 配置4电机 + 发送
 */
static void SetAndSend(float lf, float lb, float rf, float rb, int16_t speed)
{
    ConfigMotor(IDX_LF, LEFT_FRONT_MOTOR_ID,  lf, speed);
    ConfigMotor(IDX_LB, LEFT_BACK_MOTOR_ID,   lb, speed);
    ConfigMotor(IDX_RF, RIGHT_FRONT_MOTOR_ID, rf, speed);
    ConfigMotor(IDX_RB, RIGHT_BACK_MOTOR_ID,  rb, speed);
    CANFD1_Tx4Motor();
}

/**
 * @brief 填充心跳 (用于EStop等非ConfigMotor路径)
 */
static void Heartbeat_Fill(void)
{
    uint16_t hb = ++s_heartbeat;
    for (uint8_t i = 0; i < 4; i++)
        g_node1_tx.motor[i].heartbeat = hb;
}


/* ======================== 公共接口 ======================== */

void Motion_Init(void)
{
    /* 重置所有电机位置到最低位 */
    for (uint8_t i = 0; i < 4; i++)
        s_current_pos[i] = 0.0f;
    s_heartbeat = 0;
    lq_printf("\n [MOTION] Init OK");
}

void Motion_Set4Joints(float lf, float lb, float rf, float rb, int16_t speed)
{
    SetAndSend(lf, lb, rf, rb, speed);
}

void Motion_StepJoint(uint8_t idx, float delta_rad)
{
    if (idx >= 4) return;
    
    /* ★ 在当前位置基础上计算新目标 ★ */
    float new_pos = s_current_pos[idx] + delta_rad;
    
    /* ★ 自动限位 ★ */
    new_pos = Clamp(new_pos, s_limits[idx].min_val, s_limits[idx].max_val);
    
    uint8_t ids[] = {LEFT_FRONT_MOTOR_ID, LEFT_BACK_MOTOR_ID,
                     RIGHT_FRONT_MOTOR_ID, RIGHT_BACK_MOTOR_ID};
    ConfigMotor(idx, ids[idx], new_pos, DEFAULT_SPEED);
    CANFD1_Tx4Motor();
}

void Motion_SendNow(void)
{
    Heartbeat_Fill();
    CANFD1_Tx4Motor();
}

void Motion_EStop(void)
{
    for (uint8_t i = 0; i < 4; i++)
        g_node1_tx.motor[i].speed = 0;
    Heartbeat_Fill();
    CANFD1_Tx4Motor();
    //lq_printf("\n [MOTION] -> ESTOP");
}



/* ========== 预设姿态 ========== */

void Motion_Highest(void)
{
    SetAndSend(+14.0f, -14.0f, -14.0f, +14.0f, DEFAULT_SPEED);
    lq_printf("\n [MOTION] -> HIGHEST (+14/-14)");
}

void Motion_Lowest(void)
{
    SetAndSend(0, 0, 0, 0, DEFAULT_SPEED);
    lq_printf("\n [MOTION] -> LOWEST (0)");
}

void Motion_Stand(void)
{
    SetAndSend(+2.0f, -2.0f, -2.0f, +2.0f, 20);
    lq_printf("\n [MOTION] -> STAND (+7/-7)");
}
 
void Motion_Squat(void) { Motion_Lowest(); }

/* ========== 单腿步进 ========== */

/*
 * Up=往高位(正方向电机+, 负方向电机-)
 * Down=往低位(0)
 *
 * LF(正向): 0→+14,  Up=+, Down=-
 * LB(反向): 0→-14,  Up=-, Down=+
 * RF(反向): 0→-14,  Up=-, Down=+
 * RB(正向): 0→+14,  Up=+, Down=-
 */

void Motion_LeftFrontUp(void)   
{ 
    Motion_StepJoint(IDX_LF, +STEP_DELTA_RAD); 
    lq_printf(" [LF UP %.1f/%.1f]", s_current_pos[IDX_LF], ANGLE_MAX_LF); 
}

void Motion_LeftFrontDown(void) 
{ 
    Motion_StepJoint(IDX_LF, -STEP_DELTA_RAD); 
    lq_printf(" [LF DN %.1f/%.1f]", s_current_pos[IDX_LF], ANGLE_MIN_LF); 
}

void Motion_LeftBackUp(void)    
{ 
    Motion_StepJoint(IDX_LB, -STEP_DELTA_RAD); 
    lq_printf(" [LB UP %.1f/%.1f]", s_current_pos[IDX_LB], ANGLE_MIN_LB); 
}

void Motion_LeftBackDown(void)  
{ 
    Motion_StepJoint(IDX_LB, +STEP_DELTA_RAD); 
    lq_printf(" [LB DN %.1f/%.1f]", s_current_pos[IDX_LB], ANGLE_MAX_LB); 
}

void Motion_RightFrontUp(void)  
{ 
    Motion_StepJoint(IDX_RF, -STEP_DELTA_RAD); 
    lq_printf(" [RF UP %.1f/%.1f]", s_current_pos[IDX_RF], ANGLE_MIN_RF); 
}

void Motion_RightFrontDown(void)
{ 
    Motion_StepJoint(IDX_RF, +STEP_DELTA_RAD); 
    lq_printf(" [RF DN %.1f/%.1f]", s_current_pos[IDX_RF], ANGLE_MAX_RF); 
}

void Motion_RightBackUp(void)   
{ 
    Motion_StepJoint(IDX_RB, +STEP_DELTA_RAD); 
    lq_printf(" [RB UP %.1f/%.1f]", s_current_pos[IDX_RB], ANGLE_MAX_RB); 
}

void Motion_RightBackDown(void) 
{ 
    Motion_StepJoint(IDX_RB, -STEP_DELTA_RAD); 
    lq_printf(" [RB DN %.1f/%.1f]", s_current_pos[IDX_RB], ANGLE_MIN_RB); 
}

/* ========== 全部步进 ========== */

void Motion_AllStepUp(void)
{
    uint8_t need_init = 0;
    for (uint8_t i = 0; i < 4; i++) {
        float abs_pos = fabsf(s_current_pos[i]);
        if (abs_pos < 1.0f) {
            need_init = 1;
            break;
        }
    }
    
    if (need_init) {
        SetAndSend(+2.0f, -2.0f, -2.0f, +2.0f, 20);
        lq_printf(" [ALL INIT -> STAND]");
        return;
    }
    
    uint8_t ids[] = {LEFT_FRONT_MOTOR_ID, LEFT_BACK_MOTOR_ID,
                     RIGHT_FRONT_MOTOR_ID, RIGHT_BACK_MOTOR_ID};
    
    for (uint8_t i = 0; i < 4; i++) {
        float delta = (i == IDX_LF || i == IDX_RB) ? +STEP_DELTA_RAD : -STEP_DELTA_RAD;
        float new_pos = s_current_pos[i] + delta;
        new_pos = Clamp(new_pos, s_limits[i].min_val, s_limits[i].max_val);
        
        g_node1_tx.motor[i].id        = ids[i];
        g_node1_tx.motor[i].mode      = FOC_MODE_POSITION_MODE;
        g_node1_tx.motor[i].speed     = DEFAULT_SPEED;
        g_node1_tx.motor[i].angle     = new_pos;
        g_node1_tx.motor[i].heartbeat = ++s_heartbeat;
        s_current_pos[i] = new_pos;
    }
    
    CANFD1_Tx4Motor();
    lq_printf(" [ALL UP]");
}

void Motion_AllStepDown(void)
{
    uint8_t need_init = 0;
    for (uint8_t i = 0; i < 4; i++) {
        float abs_pos = fabsf(s_current_pos[i]);
        if (abs_pos > 13.5f) {
            need_init = 1;
            break;
        }
    }
    
    if (need_init) {
        SetAndSend(+2.0f, -2.0f, -2.0f, +2.0f, 20);
        lq_printf(" [ALL INIT -> STAND]");
        return;
    }
    
    uint8_t ids[] = {LEFT_FRONT_MOTOR_ID, LEFT_BACK_MOTOR_ID,
                     RIGHT_FRONT_MOTOR_ID, RIGHT_BACK_MOTOR_ID};
    
    for (uint8_t i = 0; i < 4; i++) {
        float delta = (i == IDX_LF || i == IDX_RB) ? -STEP_DELTA_RAD : +STEP_DELTA_RAD;
        float new_pos = s_current_pos[i] + delta;
        new_pos = Clamp(new_pos, s_limits[i].min_val, s_limits[i].max_val);
        
        g_node1_tx.motor[i].id        = ids[i];
        g_node1_tx.motor[i].mode      = FOC_MODE_POSITION_MODE;
        g_node1_tx.motor[i].speed     = DEFAULT_SPEED;
        g_node1_tx.motor[i].angle     = new_pos;
        g_node1_tx.motor[i].heartbeat = ++s_heartbeat;
        s_current_pos[i] = new_pos;
    }
    
    CANFD1_Tx4Motor();
    lq_printf(" [ALL DN]");
}

/* ======================== 横向倾斜补偿 ======================== */

/**
 * @brief 横向倾斜补偿（单边补偿）
 * @param roll_deg: Roll角度（度），正值向左倾斜，负值向右倾斜
 * @param max_compensation: 最大补偿角度
 * 
 * 补偿策略（单边补偿）：
 * - Roll > 0 (向左倾斜): 左边腿伸长，右边腿不动
 * - Roll < 0 (向右倾斜): 右边腿伸长，左边腿不动
 * - Roll 在死区内: 腿收回到站立状态(4rad)
 */
void Motion_Roll_Compensation(float roll_deg, float max_comp)
{
    #define ROLL_DEADBAND      0.5f     /* 死区（减小提高灵敏度）*/
    #define MAX_COMP_ANGLE     8.3f     /* 最大补偿角度（从2.0到9.3，约三分之二高度）*/
    #define COMP_KP            0.7f     /* 比例系数（增大提高响应）*/
    #define STAND_ANGLE        2.0f     /* 半蹲状态角度 */
    #define FILTER_ALPHA       0.7f     /* 低通滤波系数（提高2倍）*/
    #define MAX_DELTA_ANGLE    5.0f     /* 每次最大变化量（提高2倍）*/
    
    static float s_lf_target = STAND_ANGLE;
    static float s_lb_target = -STAND_ANGLE;
    static float s_rf_target = -STAND_ANGLE;
    static float s_rb_target = STAND_ANGLE;
    
    static float s_lf_smooth = STAND_ANGLE;
    static float s_lb_smooth = -STAND_ANGLE;
    static float s_rf_smooth = -STAND_ANGLE;
    static float s_rb_smooth = STAND_ANGLE;
    
    float abs_roll = fabsf(roll_deg);
    
    float safe_min = 0.0f;
    float safe_max = 14.0f;
    
    if (abs_roll < ROLL_DEADBAND) {
        s_lf_target = STAND_ANGLE;
        s_lb_target = -STAND_ANGLE;
        s_rf_target = -STAND_ANGLE;
        s_rb_target = STAND_ANGLE;
    } else {
        float comp = abs_roll * COMP_KP;
        comp = Clamp(comp, 0, MAX_COMP_ANGLE);
        
        if (roll_deg > 0) {
            s_lf_target = Clamp(STAND_ANGLE + comp, safe_min, safe_max);
            s_lb_target = Clamp(-STAND_ANGLE - comp, -safe_max, -safe_min);
            s_rf_target = -STAND_ANGLE;
            s_rb_target = STAND_ANGLE;
        } else {
            s_rf_target = Clamp(-STAND_ANGLE - comp, -safe_max, -safe_min);
            s_rb_target = Clamp(STAND_ANGLE + comp, safe_min, safe_max);
            s_lf_target = STAND_ANGLE;
            s_lb_target = -STAND_ANGLE;
        }
    }
    
    /* 一阶低通滤波 */
    s_lf_smooth = s_lf_smooth * (1 - FILTER_ALPHA) + s_lf_target * FILTER_ALPHA;
    s_lb_smooth = s_lb_smooth * (1 - FILTER_ALPHA) + s_lb_target * FILTER_ALPHA;
    s_rf_smooth = s_rf_smooth * (1 - FILTER_ALPHA) + s_rf_target * FILTER_ALPHA;
    s_rb_smooth = s_rb_smooth * (1 - FILTER_ALPHA) + s_rb_target * FILTER_ALPHA;
    
    /* 速度限制：每次变化不超过MAX_DELTA_ANGLE */
    float lf_delta = s_lf_smooth - s_current_pos[IDX_LF];
    float lb_delta = s_lb_smooth - s_current_pos[IDX_LB];
    float rf_delta = s_rf_smooth - s_current_pos[IDX_RF];
    float rb_delta = s_rb_smooth - s_current_pos[IDX_RB];
    
    lf_delta = Clamp(lf_delta, -MAX_DELTA_ANGLE, MAX_DELTA_ANGLE);
    lb_delta = Clamp(lb_delta, -MAX_DELTA_ANGLE, MAX_DELTA_ANGLE);
    rf_delta = Clamp(rf_delta, -MAX_DELTA_ANGLE, MAX_DELTA_ANGLE);
    rb_delta = Clamp(rb_delta, -MAX_DELTA_ANGLE, MAX_DELTA_ANGLE);
    
    float lf = s_current_pos[IDX_LF] + lf_delta;
    float lb = s_current_pos[IDX_LB] + lb_delta;
    float rf = s_current_pos[IDX_RF] + rf_delta;
    float rb = s_current_pos[IDX_RB] + rb_delta;
    
    /* 最终限位 */
    lf = Clamp(lf, safe_min, safe_max);
    lb = Clamp(lb, -safe_max, -safe_min);
    rf = Clamp(rf, -safe_max, -safe_min);
    rb = Clamp(rb, safe_min, safe_max);
    
    SetAndSend(lf, lb, rf, rb, 10);  /* 使用较低速度，使电机转动更平滑 */
    
    #undef ROLL_DEADBAND
    #undef MAX_COMP_ANGLE
    #undef COMP_KP
    #undef STAND_ANGLE
    #undef FILTER_ALPHA
    #undef MAX_DELTA_ANGLE
}

/* ======================== 弹跳 (快速版) ======================== */

extern void delay_ms(uint16_t ms);

void Motion_Bounce_Spot(void)
{
    lq_printf("\n [BOUNCE] SPOT -> ");    
    Motion_Lowest();  
    delay_ms(500);   // 蓄力: 
    SetAndSend(+14.0f, -14.0f, -14.0f, +14.0f, 500);
    delay_ms(800);   // 爆发:    
    SetAndSend(+3.5f, -3.5f, -3.5f, +3.5f, 500);//收腿，保留触地的弹性空间
    delay_ms(200);   //滞空     
    lq_printf(" [-> LAND DONE]");
}

void Motion_Bounce_StepUp(void)
{
    lq_printf("\n [BOUNCE] STEP-UP -> ");    
    Motion_Lowest(); //下蹲蓄力
    delay_ms(500);   //待最低点稳定
    SetAndSend(+14.0f, -14.0f, -14.0f, +14.0f, 500);//高速弹跳
    delay_ms(800);   //弹跳中 
    SetAndSend(0, 0, 0, 0, 300);//快速收腿
    delay_ms(300);    
    SetAndSend(+1.0f, -1.0f, -1.0f, +1.0f, 500); //稍微收腿，保留触碰台阶的弹性空间
    delay_ms(200);
    lq_printf(" [-> LAND(HIGH) DONE]");
}



/* ======================== 弹跳 (空函数，后续自行实现) ======================== */

void Motion_Bounce_Start(void) {}
void Motion_Bounce_Stop(void) {}
uint8_t Motion_Bounce_IsActive(void) { return 0; }
void Motion_Bounce_InPlace(void) {}
void Motion_Bounce_Stair(void) {}
void Motion_Bounce_Update(void) {}