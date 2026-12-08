/*******************************************************************************
 * @file                LQ_IPC.h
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

#ifndef _LQ_IPC_H_
#define _LQ_IPC_H_

#include "stdint.h"
#include "ipc/cy_ipc_pipe.h"
#include "cachel1_armv7.h"

// IPC核间通信管道枚举，用于标识数据源
typedef enum
{
    IPC_PIPE_M0    =  0,
    IPC_PIPE_M7_0  =  1,
    IPC_PIPE_M7_1  =  2,
    IPC_PIPE_MAX
}ipc_pipe_t;


// IPC核间通信管道内通信ID枚举
typedef enum
{
    IPC_PIPE_ID_M0   = (0x00u),
    IPC_PIPE_ID_M7_0 = (0x01u),
    IPC_PIPE_ID_M7_1 = (0x02u),
    IPC_PIPE_ID_MAX
}ipc_pipe_id_t;

/**
 * 方式一：
 * 定义一个结构体，结构体的第一元素一定是信道ID，用于标识数据来源
 * 其他数据量可以自行添加，例如按照外设模块添加等，此处仅为简单示例，数据结构体示例需要以全局变量方式存在
 **/
//typedef struct
//{
//    uint32_t ipc_id;
//    uint32_t Data1;
//    uint32_t Data2;
//    // uint8_t  Data3[8];
//
//    /*......用户可以继续添加数据.... */
//} ipc_data_t;

/**
 *  方式二：
 *  告诉编译器，这个结构体要放在 .global_ram_data 段 8K公共空间专用IPC通信
 *  这种方式可以不用管 高速缓存是否关闭，直接利用安全公共数据地址空间交换数据
 *  #pragma location=".global_ram_data"  // 定义变量前添加
 *  ipc_data user_ipcdata;               // user_ipcdata变量的数将被放在指定地址段中
 **/
typedef struct
{
   uint32_t ipc_id;
   uint32_t Data1;
   uint32_t Data2;
/*......用户可以继续添加数据.... */
}ipc_data;



void Test_IPC_M0_M70(void);    /* 测试M0与M7_0的IPC核间通信   */
void Test_IPC_M70(void);       /* 测试M7_0与M7_1的IPC核间通信 */
void Test_IPC_M71(void);       /* 测试多核通信，将M71核的数据发送至M70核   */


#endif


