/*******************************************************************************
 * @file                LQ_motor.c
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
 * @update              2026年3月24日
 *******************************************************************************/

#include "include.h"
#include "LQ_motor.h"

/*************************************************************************
 *  函数名称：void LQ_motor_init(void)
 *  功能说明：初始化单路驱动引脚
 *  参数说明：无
 *  函数返回：无
 *  修改时间：2023年11月23日
 *  备    注：
 *************************************************************************/
void LQ_motor_init(uint16_t freq_Hz)
{
#if defined(USE_MT7971_7843_SW2)
  {    
    LQ_PWM_Init(P19_0_TCP_M3, freq_Hz);
    LQ_PWM_Init(P19_1_TCP_26, freq_Hz);
    LQ_PWM_Init(P19_2_TCP_27, freq_Hz);
    LQ_PWM_Init(P19_3_TCP_28, freq_Hz);
  }
#elif defined(USE_DRV8701_SW2)
  { 
    LQ_PWM_Init(P19_0_TCP_M3, freq_Hz);          // PWM1
    LQ_PWM_Init(P19_2_TCP_27, freq_Hz);          // PWM2
    LQ_GPIO_Init_Config(P19_1, GPIO_OUT_STRONG); // DIR1
    LQ_GPIO_Init_Config(P19_3, GPIO_OUT_STRONG); // DIR2
  }
#elif defined(USE_DRV8701_SW3)
  {
    LQ_PWM_Init(P19_2_TCP_27, freq_Hz);          // PWM1
    LQ_PWM_Init(P20_0_TCP_30, freq_Hz);          // PWM2
    LQ_PWM_Init(P20_2_TCP_48, freq_Hz);          // PWM3
    LQ_GPIO_Init_Config(P19_3, GPIO_OUT_STRONG); // DIR1
    LQ_GPIO_Init_Config(P20_1, GPIO_OUT_STRONG); // DIR2
    LQ_GPIO_Init_Config(P20_3, GPIO_OUT_STRONG); // DIR3
  }
#elif defined(USE_DRV8701_SW4)
  {
    LQ_PWM_Init(P19_0_TCP_M3, freq_Hz);          // PWM1
    LQ_PWM_Init(P19_2_TCP_27, freq_Hz);          // PWM2
    LQ_PWM_Init(P20_0_TCP_30, freq_Hz);          // PWM3
    LQ_PWM_Init(P20_2_TCP_48, freq_Hz);          // PWM4
    LQ_GPIO_Init_Config(P19_1, GPIO_OUT_STRONG); // DIR1
    LQ_GPIO_Init_Config(P19_3, GPIO_OUT_STRONG); // DIR2
    LQ_GPIO_Init_Config(P20_1, GPIO_OUT_STRONG); // DIR3
    LQ_GPIO_Init_Config(P20_3, GPIO_OUT_STRONG); // DIR4
  }
#endif 
}


/*************************************************************************
 *  函数名称：void MotorCtrl (int16_t motor1,int16_t motor2)
 *  功能说明：控制电机转速（单路双路），若单路参考此修改
 *  参数说明：   @param    motor   ： 电机1占空比
 *  函数返回：无
 *  修改时间：2025年2月21日
 *  备    注：驱动2个电机
 *************************************************************************/

void MotorCtrl_SW2(int16_t motor1, int16_t motor2)
{
#if defined(USE_MT7971_7843_SW2)
  if (motor1 > 0)
  {
    LQ_Set_Pwm(P19_0_TCP_M3, motor1);
    LQ_Set_Pwm(P19_1_TCP_26, 0);
  }
  else
  {
    LQ_Set_Pwm(P19_0_TCP_M3, 0);  
    LQ_Set_Pwm(P19_1_TCP_26, -motor1);
  }
  if (motor2 > 0)
  {
    LQ_Set_Pwm(P19_2_TCP_27, motor2);
    LQ_Set_Pwm(P19_3_TCP_28, 0);
  }
  else
  {
    LQ_Set_Pwm(P19_2_TCP_27, 0);
    LQ_Set_Pwm(P19_3_TCP_28, -motor2);
  }
#elif defined(USE_DRV8701_SW2)

#ifdef BOARD_MINI_MBV2
  if (motor1 > 0)  {
    LQ_Set_Pwm(P19_2_TCP_27, motor1);
    LQ_Pin_Write(P19_3, 0);
  }
  else  {
    LQ_Set_Pwm(P19_2_TCP_27, -motor1);
    LQ_Pin_Write(P19_3, 1);
  }

  if (motor2 > 0)  {
    LQ_Set_Pwm(P20_0_TCP_30, motor2);
    LQ_Pin_Write(P20_1, 0);
  }
  else  {
    LQ_Set_Pwm(P20_0_TCP_30, -motor2);
    LQ_Pin_Write(P20_1, 1);
  }
#else
    if (motor1 > 0)
  {
    LQ_Set_Pwm(P19_0_TCP_M3, motor1);
    LQ_Pin_Write(P19_1, 0);
  }
  else
  {
    LQ_Set_Pwm(P19_0_TCP_M3, -motor1);
    LQ_Pin_Write(P19_1, 1);
  }
  if (motor2 > 0)
  {
    LQ_Set_Pwm(P19_2_TCP_27, motor2);
    LQ_Pin_Write(P19_3, 0);
  }
  else
  {
    LQ_Set_Pwm(P19_2_TCP_27, -motor2);
    LQ_Pin_Write(P19_3, 1);
  }
#endif  // board_type
#endif  // motor_type
}

#if defined(USE_DRV8701_SW3)

void MotorCtrl_SW3(int16_t motor1,int16_t motor2,int16_t motor3)
{
  if (motor1 > 0)  {
    LQ_Set_Pwm(P19_2_TCP_27, motor1);
    LQ_Pin_Write(P19_3, 0);
  }
  else  {
    LQ_Set_Pwm(P19_2_TCP_27, -motor1);
    LQ_Pin_Write(P19_3, 1);
  }
  
  if (motor2 > 0)  {
    LQ_Set_Pwm(P20_0_TCP_30, motor2);
    LQ_Pin_Write(P20_1, 0);
  }
  else  {
    LQ_Set_Pwm(P20_0_TCP_30, -motor2);
    LQ_Pin_Write(P20_1, 1);
  }

  if (motor3 > 0)  {
    LQ_Set_Pwm(P20_2_TCP_48, motor3);
    LQ_Pin_Write(P20_3, 0);
  }
  else  {
    LQ_Set_Pwm(P20_2_TCP_48, -motor3);
    LQ_Pin_Write(P20_3, 1);
  }
}
#endif

#if defined(USE_DRV8701_SW4)
void MotorCtrl_SW4(int16_t motor1,int16_t motor2,int16_t motor3,int16_t motor4)
{
  if (motor1 > 0)  {
    LQ_Set_Pwm(P19_0_TCP_M3, motor1);
    LQ_Pin_Write(P19_1, 0);
  }
  else  {
    LQ_Set_Pwm(P19_0_TCP_M3, -motor1);
    LQ_Pin_Write(P19_1, 1);
  }
  
  if (motor2 > 0)  {
    LQ_Set_Pwm(P19_2_TCP_27, motor2);
    LQ_Pin_Write(P19_3, 0);
  }
  else  {
    LQ_Set_Pwm(P19_2_TCP_27, -motor2);
    LQ_Pin_Write(P19_3, 1);
  }

  if (motor3 > 0)  {
    LQ_Set_Pwm(P20_0_TCP_30, motor3);
    LQ_Pin_Write(P20_1, 0);
  }
  else  {
    LQ_Set_Pwm(P20_0_TCP_30, -motor3);
    LQ_Pin_Write(P20_1, 1);
  }
  
  if (motor4 > 0)  {
    LQ_Set_Pwm(P20_2_TCP_48, motor4);
    LQ_Pin_Write(P20_3, 0);
  }
  else  {
    LQ_Set_Pwm(P20_2_TCP_48, -motor4);
    LQ_Pin_Write(P20_3, 1);
  }
}
#endif

/*************************************************************************
 *  函数名称：LQ_Servo_init(uint16_t freq_Hz)
 *  功能说明：初始化舵机引脚
 *  参数说明：freq_Hz PWM频率
 *  函数返回：无
 *  修改时间：2023年11月23日
 *  备    注：
 *************************************************************************/
void LQ_Servo_init(uint16_t freq_Hz)
{
  LQ_PWM_Init(P10_0_TCP_28, freq_Hz); //  S2  PWMN
  LQ_PWM_Init(P10_1_TCP_29, freq_Hz); //  S1  PWMP
}

/*************************************************************************
 *  函数名称：void LQ_Blmotor_init(uint16_t freq_Hz)
 *  功能说明：初始化无刷电机引脚pwm
 *  参数说明：freq_Hz PWM频率
 *  函数返回：无
 *  修改时间：2023年11月23日
 *  备    注：
 *************************************************************************/
void LQ_Blmotor_init(uint16_t freq_Hz)
{
 #ifdef BOARD_MINI_MBV2
  LQ_PWM_Init(P10_3_TCP_31, freq_Hz); // MINI板BLS2
  LQ_PWM_Init(P10_4_TCP_32, freq_Hz); // MINI板BLS1
#else
  LQ_PWM_Init(P13_0_TCP_M8, freq_Hz); // BLS 1
  LQ_PWM_Init(P12_3_TCP_39, freq_Hz); // BLS 2
#endif
}

/*************************************************************************
 *  函数名称：Servo_Ctrl(GPIO_TCP_t PWM_Pin, uint16_t duty)
 *  功能说明：舵机转角函数
 *  参数说明：GPIO_TCP_t PWM_Pin，PWM引脚
 *           uint16_t duty，占空比
 *  函数返回：无
 *  修改时间：2023年11月23日
 *  备    注：驱动舵机,左右限幅值根据实际安装调整头文件宏定义
 *************************************************************************/
void Servo_Ctrl(GPIO_TCP_t PWM_Pin, uint16_t duty)
{
//  duty = limit_int16(duty, Servo_duty_Min, Servo_duty_Max);  // 双边限幅，保证舵机控制 0.5-2.5ms范围内
  if (duty >= Servo_duty_Max)                  //限制幅值,防止大脚过大的情况
      duty = Servo_duty_Max;
  else if (duty <= Servo_duty_Min)            //限制幅值
      duty = Servo_duty_Min;

  LQ_Set_Pwm(PWM_Pin, duty);
}

/*************************************************************************
 *  函数名称：void Blmotor_Ctrl(GPIO_TCP_t PWM_Pin, uint16_t duty)
 *  功能说明：舵机转角函数
 *  参数说明：short duty，占空比
 *  函数返回：无
 *  修改时间：2023年11月23日
 *  备    注：
 *************************************************************************/
void Blmotor_Ctrl(GPIO_TCP_t PWM_Pin, uint16_t duty)
{
  // duty = limit_int16(duty, Bl_Min_duty, Bl_Max_duty);  // 双边限幅
  if (duty >= Bl_Max_duty)                 // 限制幅值
      duty = Bl_Max_duty;
  else if (duty <= Bl_Min_duty)            // 限制幅值
      duty = Bl_Min_duty;

  LQ_Set_Pwm(PWM_Pin, duty);
}



/*************************************************************************
 *  函数名称：void Test_motor(void )
 *  功能说明：测试电机接口PWM 控制电机转速,默认3路电机，其他多路电机请参考此函数修改
 *  参数说明：无
 *  函数返回：无
 *  修改时间：2023年11月28日
 *  备    注：驱动电机
    连接好驱动板与母板，将母板电源接到驱动板电源输入处，
    先不要接电机
    连接好后打开母板电源，用万用表测量驱动板的输出端，测量其电压大小
  确定最大值：
    按下母板上的按键观察电压变化情况，确定输出电压达到电机的最大输入值，
此时记录下屏幕中的duty数值，然后修改宏定义MAX_DUTY的值为此值，编译后重新下载
 *************************************************************************/
void Test_motor(void)
{
  int16_t duty = 50;
  char txt[32];

  GPIO_LED_Init();
  GPIO_KEY_Init();
  LCD_Init(Screen_Dir0); // LCD初始化,0竖屏
  LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200, NULL);
  /** 弱磁电机使用8701推荐12.5到15KHz，强磁电机推荐15KHz以上，具体根据电机型号和实际测试 **/
  LQ_motor_init(15000);  // 初始化电机 ，PWM@15.0KHz
  LCD_CLS(u16BLACK); // 清屏 黑色背景
  LCD_ShowStr_24(0, 0, "LQ Motor Test ", u16WHITE, u16BLACK);
  while (1)
  {

    if (KEY_Read(KEY0) == 0) 
    {
      delay_ms(30);
      if (KEY_Read(KEY0) == 0)
      {
        if (duty < Motor_MAX_DUTY)
          duty += 100;
      }
    }
    if (KEY_Read(KEY1) == 0)
    {
      delay_ms(30);
      if (KEY_Read(KEY1) == 0)
      {
        duty = 100;
      }
    }
    if (KEY_Read(KEY2) == 0)
    {
      delay_ms(30);
      if (KEY_Read(KEY2) == 0)
      {
        if (duty > -Motor_MAX_DUTY)
          duty -= 100;
      }
    }

    MotorCtrl_SW3(duty, duty, duty);
    LQ_Debug_Printf("duty:%5d\n", duty);
    sprintf(txt, "duty:%06d ", duty);
    LCD_ShowStr_24(0, 2, txt, u16RED, u16LIGHTBLUE);
    
    LED_Ctrl(LED0, RVS);
    delay_ms(100);

  }
}


/*************************************************************************
 *  函数名称：void Test_servo(void )
 *  功能说明：测试舵机接口PWM 控制舵机角度
 *  参数说明：无
 *  函数返回：无
 *  修改时间：2024年11月28日
 *  备    注：
    测试舵机前需要将舵机接口的中间引脚电压调至5-6V，通过母版上开关附近的蓝色
  电位器调整该电压。
  输入舵机的PWM频率一般为50Hz，当占空比、频率、电压不合适时舵机会出现无力状态，
  因为舵机都有固定的限制角度，所以我们尽可能的将舵机处于中间位置时安装到车上，
  步骤如下：
    1、将下面程序中的“if (duty > Servo_Left_Max)”以及“if(duty1 > Servo_Right_Min)”
       注释掉，将“ServoCtrl（）”函数中的限制幅值语句注释掉。
    2、将母板上舵机接口的电压调整到5V，调整初始化频率为50或100Hz
    3、烧录程序，将舵机插入舵机接口。按按键调整舵机PWM占空比，从0开始到3000之间
       如果舵机一直无反应，则修改初始化的频率后再次测试。
    4、记录舵机的极限值，例如：最小值为200，最大值为500。则舵机的中值为350，左右极限为±150
    5、修改宏定义“Servo_Center_Mid”的值为350。修改“Servo_Delta”的值为150。
    6、重新打开步骤1中注释的语句，编译后进行烧录。
 *************************************************************************/
void Test_servo(void)
{
  int16_t duty1 = Servo_Center_Mid;
  char txt[32];

  GPIO_LED_Init();
  GPIO_KEY_Init();
  LCD_Init(Screen_Dir0); // LCD初始化
  delay_ms(10);
  LCD_CLS(u16BLACK);
  LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
  LQ_Servo_init(Servco_freq_Hz);  // 初始化舵机接口，PWM@300Hz
  LCD_ShowStr_24(0, 0, "LQ Servo Test ", u16WHITE, u16BLACK);
  
  while (1)
  {
    if (KEY_Read(KEY0) == 0)
    {
      delay_ms(30);
      if (KEY_Read(KEY0) == 0)
      {
        duty1 += 50;
      }
    }
    if (KEY_Read(KEY1) == 0)
    {
      delay_ms(30);
      if (KEY_Read(KEY1) == 0)
      {
        duty1 = Servo_Center_Mid;
      }
    }
    if (KEY_Read(KEY2) == 0)
    {
      delay_ms(30);
      if (KEY_Read(KEY2) == 0)
      {
        duty1 -= 50;
      }
    }
// 限制幅值,防止打角过大的情况Servo_Left_Max和Servo_Right_Min，的值自己根据实际情况修改宏定义
//  if (duty1 >= Servo_Left_Max)                  
//      duty1 = Servo_Left_Max;
//  else if (duty1 <= Servo_Right_Min)            //限制幅值
//      duty1 = Servo_Right_Min;
    
    Servo_Ctrl(P10_0_TCP_28, duty1);
    Servo_Ctrl(P10_1_TCP_29, duty1);
    LQ_Debug_Printf("duty:%05d \n", duty1);

    sprintf(txt, "duty:%05d ", duty1);
    LCD_ShowStr_24(0, 2, txt, u16RED, u16LIGHTBLUE);
    LED_Ctrl(LED0, RVS);
    delay_ms(100);
  }
}


void Test_BLmotor(void)
{
  char txt[32];
  int16_t duty = Bl_Min_duty-50;
  
  GPIO_LED_Init();
  GPIO_KEY_Init();  
  LCD_Init(Screen_Dir0); // LCD初始化
  LCD_CLS(u16BLACK);
  
  LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
  LQ_Blmotor_init(BL_freq_Hz);

  LQ_Debug_Printf("LQ BLmotor Test \n\r");
  LCD_ShowStr_24(0, 0, "Test LQ BLmotor", u16WHITE, u16BLACK);

  while (1)
  {
    if (KEY_Read(KEY0) == 0)
    {
      delay_ms(30);
      if (KEY_Read(KEY0) == 0)
      {
        duty += 50;
      }
    }
    if (KEY_Read(KEY1) == 0)
    {
      delay_ms(30);
      if (KEY_Read(KEY1) == 0)
      {
        duty = Bl_Min_duty-50;
      }
    }
    if (KEY_Read(KEY2) == 0)
    {
      delay_ms(30);
      if (KEY_Read(KEY2) == 0)
      {
        duty -= 50;
      }
    }
    
    LQ_Debug_Printf("duty:%d \n", duty);
    snprintf(txt,sizeof(txt), "duty:%05d ", duty); 
    LCD_ShowStr_24(0, 2, txt, u16RED, u16LIGHTBLUE);
    LED_Ctrl(LED0, RVS);
#ifdef BOARD_MINI_MBV2
    Blmotor_Ctrl(P10_3_TCP_31, duty1); // MINI板BLS2
    Blmotor_Ctrl(P10_4_TCP_32, duty1); // MINI板BLS1
#else
    Blmotor_Ctrl(P13_0_TCP_M8, duty);    // BLS 1
    Blmotor_Ctrl(P12_3_TCP_39, duty);    // BLS 2
#endif 
    delay_ms(100);
  }
}

