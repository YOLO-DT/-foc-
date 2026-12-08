/*******************************************************************************
 * @file                main_cm0plus.c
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
 * @author               chiusir
 * @email               chiusir@163.com
 * @version              V2.0.0
 * @update              2026年3月24日
 *******************************************************************************/

#include "include.h"


int main(void)
{
   Sys_core_init();   /* 系统核心初始化，时钟配置 */

   LQ_Debug_Printf("\n Long Qiu cyt4bb7 init OK ");
   delay_ms(5);
/**==========================================================================================================
    注意SPI/UART/I2C任一独占SCB总线，eg:SPI2@SCB2被使用，则UART2/I2C2将不能再使用!!!

    以下为模块测试函数，每一个Test_xx中都含有死循环，可用来测试学习板，需要测试哪个模块就将相应Test_xx取消注释即可。
    神眼摄像头测试例程请前往M7_1核（main_cm7_1.c）,调用摄像头测试例程时请关闭以上所有带屏幕显示的例程，以免显示冲突。
    测试M0核例程时请关闭M7_1核摄像头测试例程。
   ==========================================================================================================
**/

//    Test_LED();               //PASS, 测试核心板LED，注意，可能其他核中有LED闪灯程序造成不同步闪烁
//    Test_UART_Callback();     //PASS, 测试串口简单收发，演示串口通信接受回调使用方法
//    Test_Bluetooth();         //PASS, 测试蓝牙uart接口，蓝牙接口与下载器接口处的串口用的是同一个 串口号:UART7 RX:P23.0 TX:P23.1
//    Test_GPIO_KEY();          //PASS, 测试母板按键，按键按下LED等亮起，注意其他核中可能调用LED灯。
//    Test_GPIO_ExINT();        //PASS, 测试母板上干簧管接口外部中断触发，触发后核心板上LED0（绿灯）翻转
//    Test_buzzer();            //PASS, 测试母板上蜂鸣器，采用宏定义形式，引脚P03.0
//    Test_ADC();               //PASS, 测试母板ADC功能，MINI母板没有ADC接口
//    Test_LQ_timer();          //PASS, 测试定时器中断，新增32位us级高级定时器支持1us到71分钟定时器中断
//    Test_IPSLCD();            //PASS, 测试IPS屏幕，LQ_IPSLCD.h 宏定义切换屏幕尺寸
//    Test_motor();             //PASS, 测试母板电机接口，单路驱动8701 7971通过宏定义切换。
//    Test_servo();             //PASS, 测试舵机，PWM频率在程序中进行修改,MINI母板上无刷1、无刷2接口也可以驱动舵机
//    Test_BLmotor();           //PASS, 测试PWM输出，100Hz 脉宽1-2ms控制无刷电调，按键进行加减速
//    Test_Dir_Encoder();       //PASS, 测试母板编码器，屏幕显示，串口输出到上位机
//    Test_AB_encoder();        //PASS, 测试AB相正交编码器读取,屏幕显示，串口输出到上位机
//    Test_SPI_Gyro();          //PASS, 测试加速度陀螺仪，头文件选择软件或硬件SPI,在屏幕上显示数据，自动识别20689、20602、42605、42688陀螺仪；
//    Test_EEPROM();            //PASS, 测试EEPROM读写功能，存放数据掉电不丢失。
//    Test_IPC_M0_M70();        //PASS, 测试不同核之间的数据交换，此历程可以将M0中的数据传输到M7_0中，需要同时开启M7_0中的此函数，可以在LCD屏幕上显示传输的数据
//    Test_BD1202();            //PASS, 测  试北斗1202模块UART接收数据，特别注意LQBD1202_V5引脚供电与与CYT4B_MBV3母板不对应！！！LQBD1202_V3版对应
//    Test_sbus();              //PASS, 测试SBUS信号UART8串口中断接收，数据解析调试串口打印，注意若使用遥控器，可能休要修改通道对应不同遥控器的实体键名对应关系
//    Test_TFT18();             //PASS, 测试TFT1.8屏幕，宏定义切换 软硬/硬件SPI，注意：屏幕初始化，当前母板使用软件SPI
//    Test_OLED();              //PASS, 测试母板OLED0.96寸屏幕，暂时采用软件SPI通信。通过宏定义修改引脚
//    Test_CAN();               //PASS, 测试普通CAN通信，CAN回调函数回发接收到的数据，可借助LQ-USB转CAN模块在上位机收发数据测试
//    Test_CANFD();             //PASS, 测试CANFD,ISO标准格式通信，回调函数回发接收到的数据，可借助USB-CANFD模块在上位机收发数据测试
    GPIO_LED_Init();
    while(true)
    {
        delay_ms(100);
        //LED_Ctrl(LEDB, RVS);
    }

}
