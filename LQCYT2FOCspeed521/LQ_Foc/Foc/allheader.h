
/**
 *****************************************************************************
 * @file    allheader.h
 * @brief   FOC板 所有头文件包含
 * @version 3.0
 * @date    2026.05.15
 *****************************************************************************
 * 
 * 包含顺序很重要! 依赖关系:
 * can_protocol.h -> foc_run_mode_e枚举, 电机ID宏
 * foc_control.h -> 依赖foc_run_mode_e
 * foc_can.h -> 依赖电机ID
 * 
 *****************************************************************************
 */

#ifndef _allheaders_H
#define _allheaders_H


#define LQ_CYT2FOC_V3 


//硬件配置
#if defined(LQ_CYT2FOC_V3)
  #define KEY1_PORT           GPIO_PRT0
  #define KEY1_PIN            0
  #define KEY1_PIN_MUX        P0_0_GPIO
  #define KEY2_PORT           GPIO_PRT0
  #define KEY2_PIN            1
  #define KEY2_PIN_MUX        P0_1_GPIO
  #define UART_TYPE           SCB5
  #define UART_RX_PORT        GPIO_PRT7
  #define UART_RX_PIN         0
  #define UART_RX_PIN_MUX     P7_0_SCB5_UART_RX
  #define UART_TX_PORT        GPIO_PRT7
  #define UART_TX_PIN         1
  #define UART_TX_PIN_MUX     P7_1_SCB5_UART_TX
  #define UART_PCLK           PCLK_SCB5_CLOCK
  #define UART_IRQN           scb_5_interrupt_IRQn
#else
  #define KEY1_PORT           GPIO_PRT21
  #define KEY1_PIN            0
  #define KEY1_PIN_MUX        P21_0_GPIO
  #define KEY2_PORT           GPIO_PRT5
  #define KEY2_PIN            1
  #define KEY2_PIN_MUX        P5_1_GPIO
  #define UART_TYPE           SCB0
  #define UART_RX_PORT        GPIO_PRT0
  #define UART_RX_PIN         0
  #define UART_RX_PIN_MUX     P0_0_SCB0_UART_RX
  #define UART_TX_PORT        GPIO_PRT0
  #define UART_TX_PIN         1
  #define UART_TX_PIN_MUX     P0_1_SCB0_UART_TX
  #define UART_PCLK           PCLK_SCB0_CLOCK
  #define UART_IRQN           scb_0_interrupt_IRQn
#endif

//标准库
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#include <ctype.h>

//芯片驱动
#include "cy_device_headers.h"
#include "cyt2bl8cae.h"
#include "cy_systick.h"
#include "cy_project.h"
#include "cy_syslib.h"
#include "cy_syspm.h"
#include "cy_gpio.h" 
#include "cy_flash.h"
#include "cy_mw_flash.h"
#include "cyip_gpio_v2.h"

//LQ驱动库
#include "lq_led_key.h"
#include "lq_as5047p.h"
#include "lq_timer.h"
#include "lq_uart.h"
#include "lq_adc.h"
#include "lq_can.h"
#include "sys_tick.h"

//FOC
#include "foc_transform.h"
#include "foc_mit_math.h"
#include "foc_control.h"
#include "foc_pwm_adc.h"
#include "foc_homing.h"
#include "foc_can.h"
#include "foc_uart_control.h"
#include "foc_calib_flash.h"

#endif /* _allheaders_H */
