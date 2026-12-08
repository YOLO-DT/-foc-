/*******************************************************************************
 * @file                LQ_wls_config.c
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

#include "LQ_wls_config.h"
#include "include.h"


// /********************************************************************************
//  * @brief   发送单条 AT 指令.
//  * @param   temp_buf : 缓存数组.
//  * @param   cmd      : AT 指令.
//  * @param   param    : 参数.
//  * @return  none.
//  * @date    2026-03-15
//  ********************************************************************************/
// void send_single_at_cmd(char *temp_buf, const char *cmd, const char *param)
// {
//     memset(temp_buf, 0, WLS_BUF_LEN);     // 清空缓存数组
//     sprintf(temp_buf, cmd, param);        // 拼接AT指令
//     UART_PutStr(WLS_UART_PORT, temp_buf); // 发送AT指令
//     delay_ms(300);                        // 延时
// }


// void lq_WLS_config(void)
// {
//     char temp[WLS_BUF_LEN];
//     /* 用户需实现 start*/

//     LQ_UART_Init_Config(WLS_UART_RX_PIN, WLS_UART_TX_PIN, WLS_UART_BAUD,NULL); //  WiFi UART 初始化
//     delay_ms(100);
//     LQ_GPIO_Init_Config(WLS_WIFI_IO1, GPIO_OUT_STRONG);  // 推挽增强输出模式初始化 WIFI IO1 引脚
//     LQ_Pin_Write(WLS_WIFI_IO1,0);                        // 拉低 IO1 引脚, 进入配置模式
//     /* 用户需实现 end*/

//     delay_ms(500);
//     // 发送 AT 指令
//     send_single_at_cmd(temp, "AT+REV_MODE=%s\r\n",          WLS_REV_MODE);          // 设置 回传模式
//     send_single_at_cmd(temp, "AT+SEND_MODE=%s\r\n",         WLS_SEND_MODE);         // 设置 发送模式
//     send_single_at_cmd(temp, "AT+WIFI_SSID=%s\r\n",         WLS_WIFI_SSID);         // 设置 WIFI 名称
//     send_single_at_cmd(temp, "AT+WIFI_PASSWORD=%s\r\n",     WLS_WIFI_PASSWORD);     // 设置 WIFI 密码
//     send_single_at_cmd(temp, "AT+WIFI_TRAN_MODE=%s\r\n",    WLS_WIFI_TRAN_MODE);    // 设置 WIFI 传输模式
//     send_single_at_cmd(temp, "AT+UDP_IP=%s\r\n",            WLS_UDP_IP);            // 设置 UDP IP
//     send_single_at_cmd(temp, "AT+UDP_PORT=%s\r\n",          WLS_UDP_PORT);          // 设置 UDP 端口号
//     send_single_at_cmd(temp, "AT+UDP_MY_PORT=%s\r\n",       WLS_UDP_MY_PORT);       // 设置 UDP 本地端口
//     send_single_at_cmd(temp, "AT+BLUETOOTH_NAME=%s\r\n",    WLS_BT_NAME);           // 设置 蓝牙名称
//     send_single_at_cmd(temp, "AT+UART_BAUD=%s\r\n",         WLS_UART_BAUDRATE);     // 设置 UART 波特率

//     /* 一般用不上以下三个配置*/
//     // send_single_at_cmd(temp, "AT+CLIENT_IP=%s\r\n", WLS_CLIENT_IP);
//     // send_single_at_cmd(temp, "AT+CLIENT_PORT=%s\r\n", WLS_CLIENT_PORT);
//     // send_single_at_cmd(temp, "AT+SERVER_PORT=%s\r\n", WLS_SERVER_PORT);

//     // 拉高 IO1 引脚, 退出配置模式
//      LQ_Pin_Write(WLS_WIFI_IO1, 1);
// }

/********************************************************************************
 * @brief   图传模块 AT 指令配置.
 * @param   none.
 * @return  none.
 * @date    2026-01-15
 * 简洁高效版配置函数 - 表驱动方式
 *******************************************************************************/

/* AT指令配置表 */
static const struct {
    const char *cmd;
    const char *param;
} wls_at_table[] = {
    {"AT+REV_MODE=%s\r\n",        WLS_REV_MODE},
    {"AT+SEND_MODE=%s\r\n",       WLS_SEND_MODE},
    {"AT+WIFI_SSID=%s\r\n",       WLS_WIFI_SSID},
    {"AT+WIFI_PASSWORD=%s\r\n",   WLS_WIFI_PASSWORD},
    {"AT+WIFI_TRAN_MODE=%s\r\n",  WLS_WIFI_TRAN_MODE},
    {"AT+UDP_IP=%s\r\n",          WLS_UDP_IP},
    {"AT+UDP_PORT=%s\r\n",        WLS_UDP_PORT},
    {"AT+UDP_MY_PORT=%s\r\n",     WLS_UDP_MY_PORT},
    {"AT+BLUETOOTH_NAME=%s\r\n",  WLS_BT_NAME},
    {"AT+UART_BAUD=%s\r\n",       WLS_UART_BAUDRATE},
};

/*************************************************************************
*  函数名称：LQ_WLS_Config
*  功能说明：图传模块AT指令配置（简洁高效版）
*  参数说明：无
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：使用表驱动方式，减少代码重复，便于维护扩展
*************************************************************************/
void LQ_WLS_Config(void)
{
    char temp[WLS_BUF_LEN];

    /* 初始化UART和GPIO */
    LQ_UART_Init_Config(WLS_UART_RX_PIN, WLS_UART_TX_PIN, WLS_UART_BAUD, NULL);
    LQ_GPIO_Init_Config(WLS_WIFI_IO1, GPIO_OUT_STRONG);
    LQ_Pin_Write(WLS_WIFI_IO1, 0);  /* 进入配置模式 */
    delay_ms(500);

    /* 循环发送AT指令 */
    for (uint8_t i = 0; i < sizeof(wls_at_table) / sizeof(wls_at_table[0]); i++)
    {
        sprintf(temp, wls_at_table[i].cmd, wls_at_table[i].param);
        UARTx_PutStr(WLS_UART_PORT, temp);
        delay_ms(100);
    }

    LQ_Pin_Write(WLS_WIFI_IO1, 1);  /* 退出配置模式 */
}
