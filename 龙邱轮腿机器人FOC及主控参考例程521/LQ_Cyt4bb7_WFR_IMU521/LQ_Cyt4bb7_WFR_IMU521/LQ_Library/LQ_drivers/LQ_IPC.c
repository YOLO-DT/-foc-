/*******************************************************************************
 * @file                LQ_IPC.c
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

#include "LQ_IPC.h"
#include "include.h"

/*定义接收结构体，在不同回调函数中调用*/
#pragma location=".global_ram_data"
ipc_data m0_ipc_data;               // 传输数据结构体，可跳转到LQ_IPC.h中修改数据内容和添加数据量
#pragma location=".global_ram_data"
static ipc_data ipc_date_m0m70;     // 只接收使用
#pragma location=".global_ram_data"
static ipc_data ipc_date_m71m70;    // tset 函数中填充具体数据

bool M0_released;  // 传输完成标志位（自定义的）
bool M71_released; // 传输完成标志位

/*
M0的回调函数 当另一个端点释放与该端点对应的句柄时调用
（例如：M0->M70，当M70退出接收回调函数时，M0会执行这个回调函数）
*/
void M0_Callback(void)
{
    /* 通知核心已经得到了数据。*/
    /* 为下一次传输更新发送数据。 */
    M0_released = true;
}

/*************************************************************************
*  函数名称：void Test_IPC_M0(void)
*  功能说明：测试多核通信，将M0核的数据发送至M70核
*  参数说明：无
*  函数返回：无
*  修改时间：2023年12月5日
*  备    注：
*       此函数为发送数据，需要在M70核开始接收数据的测试函数，屏幕显示程序在M70核中
  当发送完成后LED0（核心板绿灯）会翻转，当M70接收到数据后会判断奇偶，
  偶数LED1（蓝灯）亮起，奇数熄灭。
*************************************************************************/
void Test_IPC_M0_M70(void)
{   
    // cy_stc_ipc_pipe_config_t pipe_cfg; // IPC配置 结构体
    cy_en_ipc_pipe_status_t status;          // 传输状态

    /* IPC配置 结构体 */
    cy_stc_ipc_pipe_config_t m0_ipc_cfg=
    {
        .epIndexForThisCpu = IPC_PIPE_M0,
        .epConfigData = CY_IPC_PIPE_ENDPOINTS_DEFAULT_CONFIG,
    };

    GPIO_LED_Init();
    /* 初始化核间通信 PIPE */
    Cy_IPC_Pipe_Init(&m0_ipc_cfg);

    /* 初始化时已经将处理程序注册到系统中断结构中，因此只需启用初始化IPIE的相应IRQ通道即可。*/
    NVIC_ClearPendingIRQ(m0_ipc_cfg.epConfigData[IPC_PIPE_M0].ipcCpuIntIdx);
    NVIC_EnableIRQ(m0_ipc_cfg.epConfigData[IPC_PIPE_M0].ipcCpuIntIdx);

    /* 设置要发送的初始数据 */
    {
        m0_ipc_data.ipc_id = IPC_PIPE_ID_M0;  // 数据来源标识，接收方可以根据这个ID判断数据来源
        m0_ipc_data.Data1 = 0x02u;            // 其他数据内容可以自行定义，此处仅为示例
    }
    
    while (1)
    {

        /* 发送数据 */
        M0_released = false;
        /* 实参：要发送数据的管道ID（接收方的），要发送的数据结构体指针，数据发送完成后的回调函数指针，可 NULL */
        status = Cy_IPC_Pipe_SendMessage(IPC_PIPE_M7_0, &m0_ipc_data, M0_Callback);

        /* 如果数据成功进入管道 */
        if (status == CY_IPC_PIPE_SUCCESS)
        {
            while (!M0_released)
            {
                /* 等到另一个核心接收到数据 ，自定义传输完成标志位，干等？？？*/
            }
            /* 修改要发送的数据内容 */
            m0_ipc_data.Data1 = (m0_ipc_data.Data1 + 1) % 6;
            delay_ms(500);
        }
        LED_Ctrl(LED0, RVS);
    }
}

/****************************M7_0*****************************************************************************************/
/****************************M7_0*****************************************************************************************/
/****************************M7_0*****************************************************************************************/

/* M71的回调，当另一个端点释放与该端点对应的句柄时调用 */
void M71_Callback(void)
{
    /* 通知核心已经得到了数据。*/
    /* 为下一次传输更新发送数据。 */
    M71_released = true;
}
/* 当M0发送数据到M70时调用此回调函数，当有新数据来时触发 */
void PIPE_RxM0_Callback(uint32_t *msgPtr)
{
    ipc_data *data = (ipc_data *)msgPtr;
    ipc_date_m0m70.Data1 = data->Data1;
}
/* 当M71发送数据到M70时调用此回调函数 */
void PIPE_RxM71_Callback(uint32_t *msgPtr)
{
    /* New data comes */
    ipc_data *data = (ipc_data *)msgPtr;
    ipc_date_m71m70.Data1 = data->Data1;
}
/*************************************************************************
*  函数名称：void Test_IPC_M70(void)
*  功能说明：测试多核通信，接收M0或M71的数据或同时接收两个核的数据
*  参数说明：无
*  函数返回：无
*  修改时间：2023年12月5日
*  备    注：
*       此函数为接收数据，需要在M0核 或 M71核 或 同时 开启相应测试函数，屏幕显示程序在M70核中
  当发送完成后LED（M0核为绿灯，M71核为红灯）会翻转，当M70接收到M0的数据后会判断奇偶，
  偶数LED1（蓝灯）亮起，奇数熄灭。
*************************************************************************/
void Test_IPC_M70(void)
{
    char txt[32];

    /** 若已使用#pragma location=".global_ram_data"则可无需关心一下两个设置 **/
//    SCB_DisableICache(); // 禁用并使缓存指令失效,防止随机分配RAM地址读取错误数据
//    SCB_DisableDCache(); // 禁用、清理并使缓存数据无效，确保读到最新实际数据

    cy_stc_ipc_pipe_config_t m70_pip_cfg =
        {
            .epIndexForThisCpu = IPC_PIPE_M7_0,
            .epConfigData = CY_IPC_PIPE_ENDPOINTS_DEFAULT_CONFIG,
        };

    LCD_Init(Screen_Dir0); // LCD初始化  0,1：竖屏 2,3:横屏
    LCD_CLS(u16BLACK);
    LCD_Show_Logo(0, 0);
    delay_ms(20); // 延时等待
    /* 初始化 PIPE */
    Cy_IPC_Pipe_Init(&m70_pip_cfg);

    /* 注册接收数据回调 * 实参：回调函数名,要接收数据的管道ID(发送方的) */
    Cy_IPC_Pipe_RegisterCallback(PIPE_RxM0_Callback, IPC_PIPE_ID_M0);
    /* 注册接收数据回调 实参：回调函数名,要接收数据的管道ID(发送方的)   */
    Cy_IPC_Pipe_RegisterCallback(PIPE_RxM71_Callback, IPC_PIPE_ID_M7_1);

    /* 初始化时已经将处理程序注册到系统中断结构中，因此只需启用初始化IPIE的相应IRQ通道即可。*/
    NVIC_ClearPendingIRQ(m70_pip_cfg.epConfigData[IPC_PIPE_M7_0].ipcCpuIntIdx);
    NVIC_EnableIRQ(m70_pip_cfg.epConfigData[IPC_PIPE_M7_0].ipcCpuIntIdx);

    while (1)
    {
        /*判断接收来自M0核的数据的奇偶性*/
        if (ipc_date_m0m70.Data1 % 2 == 0)
        {
            sprintf(txt, "M0_M70 :%03d LED1:ON ", ipc_date_m0m70.Data1); // 将变量填充到字符串的对应位置，并将字符串存放到txt[]中
            LED_Ctrl(LED1, ON);
        }
        else
        {
            // 将变量填充到字符串的对应位置，并将字符串存放到txt[]中
            sprintf(txt, "M0_M70 :%03d LED1:OFF", ipc_date_m0m70.Data1);
            LED_Ctrl(LED1, OFF);
        }
        LCD_ShowStr_24(0, 4, txt, u16RED, u16LIGHTBLUE); // 将txt中 内容显示出来
        //    sprintf(txt, "M71_M70:%03d ", pipeData_M71_M70.Data1);      //将变量填充到字符串的对应位置，并将字符串存放到txt[]中
        //    LCD_ShowStr_24(0, 7, txt, u16RED, u16BLUE);                //将txt中 内容显示出来
    }
}

/****************************M7_1*****************************************************************************************/
/****************************M7_1*****************************************************************************************/
/****************************M7_1*****************************************************************************************/


/*************************************************************************
*  函数名称：void Test_IPC_M71(void)
*  功能说明：测试多核通信，将M71核的数据发送至M70核
*  参数说明：无
*  函数返回：无
*  修改时间：2023年12月5日
*  备    注：
*       此函数为发送数据，需要在M70核开始接收数据的测试函数，屏幕显示程序在M70核中
 当发送完成后LED2（核心板红灯）会翻转，当M70接收到数据后会显示在TFT1.8屏幕中
*************************************************************************/
/**
 * @brief 测试M7-1核与M7-0核之间的IPC通信
 * 该函数通过PIPE实现两个核心之间的数据通信，包括初始化、数据发送和状态检测
 */
void Test_IPC_M71(void)
{
  /** 若已使用#pragma location=".global_ram_data"则可无需关心一下两个设置 **/
    SCB_DisableICache();    /* 禁用指令缓存和数据缓存 */
    SCB_DisableDCache();

    // 发送状态变量声明
    cy_en_ipc_pipe_status_t status;

    /*IPC配置*/
    cy_stc_ipc_pipe_config_t m71_pip_cfg =
        {
            .epIndexForThisCpu = IPC_PIPE_M7_1,  
            .epConfigData = CY_IPC_PIPE_ENDPOINTS_DEFAULT_CONFIG,
        };

    /* 初始化 PIPE */
    Cy_IPC_Pipe_Init(&m71_pip_cfg);


  /* 初始化时已经将处理程序注册到系统中断结构中，因此只需启用初始化IPIE的相应IRQ通道即可。*/
    NVIC_ClearPendingIRQ(m71_pip_cfg.epConfigData[IPC_PIPE_M7_1].ipcCpuIntIdx);
    NVIC_EnableIRQ(m71_pip_cfg.epConfigData[IPC_PIPE_M7_1].ipcCpuIntIdx);


    /* 定义用于M71发送数据内容 */
    {
        ipc_date_m71m70.ipc_id = IPC_PIPE_ID_M7_1;  // 数据来源标识，接收方可以根据这个ID判断数据来源
        ipc_date_m71m70.Data1 = 0x09u;              // 其他数据内容可以自行定义，此处仅为示例
    }

    while (1)
    {
        /* 发送数据 */
        M71_released = false;
        /* 实参：要发送数据的管道ID（接收方的），要发送的数据结构体指针，数据发送完成后的回调函数指针，可 NULL */
        status = Cy_IPC_Pipe_SendMessage(IPC_PIPE_M7_0, &ipc_date_m71m70, M71_Callback);

        /* 判断数据是否发送成功 */
        if (status == CY_IPC_PIPE_SUCCESS)
        {
            while (!M71_released)
            {
                /* 等待接收成功标志位 */
            }
            /* 更新发送数据 */
            ipc_date_m71m70.Data1 = (ipc_date_m71m70.Data1 + 1) % 12;
        }
        delay_ms(200);
        LED_Ctrl(LED2, RVS);
    }
}


