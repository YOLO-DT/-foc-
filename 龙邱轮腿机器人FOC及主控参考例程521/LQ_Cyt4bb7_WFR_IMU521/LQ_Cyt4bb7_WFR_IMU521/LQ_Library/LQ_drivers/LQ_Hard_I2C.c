/*******************************************************************************
 * @file                LQ_Hard_I2C.c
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
#include "LQ_Hard_I2C.h"

cy_stc_scb_i2c_context_t Scb_I2C_Context[11];  // i2c上下文

/*************************************************************************
*  函数名称：LQ_I2C_Init_Config
*  功能说明：硬件I2C初始化配置函数
*  参数说明：SDA_Pin：I2C数据线引脚
*            SCL_Pin：I2C时钟线引脚
*            baudrate：I2C波特率(100000或400000)
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：配置SCB外设为I2C主模式
*************************************************************************/
void LQ_I2C_Init_Config(I2C_SDA_Pin SDA_Pin, I2C_SCL_Pin SCL_Pin, uint32_t baudrate)
{
    cy_stc_gpio_pin_config_t i2c_gpio_pin_cfg = {0ul};
    cy_stc_scb_i2c_config_t  i2c_cfg = {0ul};
    // cy_stc_sysint_irq_t      i2c_irq_cfg;

    /* 过采样因子，I2C内部时钟频率 = baudrate * oversample */
    const uint32_t oversample = 8u;

#ifdef CY_INITIAL_TARGET_PERI_FREQ
    const uint64_t periFreq = (uint64_t)CY_INITIAL_TARGET_PERI_FREQ;
#else
    const uint64_t periFreq = 80000000ul;
#endif

    uint32_t i2c_chl  = (uint32_t)I2C_GetSCB(SDA_Pin);
    volatile stc_SCB_t *i2c_scb_type = SCB_x[i2c_chl];

    /* SCB通道检查 - 防止重复初始化 */
    if(i2c_scb_type->unCTRL.stcField.u1ENABLED)
    {
       if (i2c_chl == Debug_Printf)  return;
       LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);
       LQ_Debug_Printf("\r\n!!! SCB %d has been used !!!\r\n", i2c_chl);
       return;
    }

    /* 获取GPIO端口以及引脚 */
    uint8_t sda_port  = (uint8_t)I2C_GetPort(SDA_Pin);
    uint8_t sda_pin   = (uint8_t)I2C_GetPin(SDA_Pin);
    uint8_t scl_port  = (uint8_t)I2C_GetPort(SCL_Pin);
    uint8_t scl_pin   = (uint8_t)I2C_GetPin(SCL_Pin);
    uint8_t i2c_hsiom = (uint8_t)I2C_GetHsiom(SDA_Pin);

    uint16_t i2c_pclk = (uint16_t)PCLK_SCB0_CLOCK + (uint16_t)i2c_chl;

    /* 计算分频器值：目标频率 = baudrate * oversample */
    uint64_t targetFreq = (uint64_t)baudrate * oversample;
    uint64_t div_fp5 = ((uint64_t)periFreq << 5ull) / targetFreq;

    // uint16_t i2c_irqn = (i2c_chl == 0) ? (uint16_t)scb_0_interrupt_IRQn : (uint16_t)(scb_1_interrupt_IRQn + i2c_chl - 1);

    /* 使能HFCLK2 */
    Cy_SysClk_HfClkEnable(CY_SYSCLK_HFCLK_2);

    /* I2C SCB时钟配置 */
    Cy_SysClk_PeriphAssignDivider((en_clk_dst_t)i2c_pclk, SCB_DIVIDER_TYPE, SCBx_Clk[i2c_chl]);
    /* 参考例程：整数部分需要减1 */
    Cy_SysClk_PeriphSetFracDivider(
        Cy_SysClk_GetClockGroup((en_clk_dst_t)i2c_pclk),
        SCB_DIVIDER_TYPE, SCBx_Clk[i2c_chl],
        (((div_fp5 >> 5u) & 0x00000FFFul) - 1ul),  /* 整数部分减1 */
        (div_fp5 & 0x0000001Ful)                   /* 小数部分    */
    );
    Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)i2c_pclk), SCB_DIVIDER_TYPE, SCBx_Clk[i2c_chl]);

    /* I2C GPIO初始化 - 开漏输出 */
    i2c_gpio_pin_cfg.driveMode = CY_GPIO_DM_OD_DRIVESLOW;
    i2c_gpio_pin_cfg.hsiom = (en_hsiom_sel_t)i2c_hsiom;
    Cy_GPIO_Pin_Init((&GPIO->PRT[sda_port]), sda_pin, &i2c_gpio_pin_cfg);
    Cy_GPIO_Pin_Init((&GPIO->PRT[scl_port]), scl_pin, &i2c_gpio_pin_cfg);

    /* I2C SCB初始化配置 */
    {
       i2c_cfg.i2cMode             = CY_SCB_I2C_MASTER;
       i2c_cfg.useRxFifo           = true;
       i2c_cfg.useTxFifo           = true;
       i2c_cfg.acceptAddrInFifo    = false;
       i2c_cfg.ackGeneralAddr      = false;
       i2c_cfg.enableWakeFromSleep = false;
    }
    Cy_SCB_I2C_DeInit(i2c_scb_type);
    Cy_SCB_I2C_Init(i2c_scb_type, &i2c_cfg, &Scb_I2C_Context[i2c_chl]);
    /* 设置数据率：实际波特率和内部时钟频率 */
    Cy_SCB_I2C_SetDataRate(i2c_scb_type, baudrate, (uint32_t)targetFreq);
    Cy_SCB_I2C_RegisterEventCallback(i2c_scb_type, NULL, &Scb_I2C_Context[i2c_chl]);
    Cy_SCB_I2C_Enable(i2c_scb_type);

    // /* 中断配置 */
    // static void (* const isrFunc_i2c[])(void) = {
    //     I2C0_IntrISR, I2C1_IntrISR, I2C2_IntrISR, I2C3_IntrISR,
    //     I2C4_IntrISR, I2C5_IntrISR, I2C6_IntrISR, I2C7_IntrISR,
    //     I2C8_IntrISR, I2C9_IntrISR, I2C10_IntrISR
    // };

    // {
    //    i2c_irq_cfg.sysIntSrc = (cy_en_intr_t)i2c_irqn;
    //    i2c_irq_cfg.intIdx = CPUIntIdx3_IRQn;
    //    i2c_irq_cfg.isEnabled = true;
    // }
    // Cy_SysInt_InitIRQ(&i2c_irq_cfg);
    // Cy_SysInt_SetSystemIrqVector(i2c_irq_cfg.sysIntSrc, isrFunc_i2c[i2c_chl]);  //设置中断向量
    // NVIC_SetPriority(i2c_irq_cfg.intIdx, 3ul);
    // NVIC_EnableIRQ(i2c_irq_cfg.intIdx);
}

/*************************************************************************
*  函数名称：LQ_I2C_MasterWrite
*  功能说明：I2C主设备写数据
*  参数说明：i2c_x：外设端口号
*            slaveAddr：从设备地址(7位)
*            buf：发送数据缓冲区
*            len：数据长度
*  函数返回：CY_SCB_I2C_SUCCESS成功，其他失败
*  修改时间：2026年04月11日
*  备    注：阻塞式写入，等待传输完成
*************************************************************************/
cy_en_scb_i2c_status_t LQ_I2C_MasterWrite(i2c_t i2c_x, uint8_t slaveAddr, uint8_t *buf, uint32_t len)
{
    cy_stc_scb_i2c_master_xfer_config_t xfer_config =
    {
        .slaveAddress = slaveAddr,
        .buffer       = buf,
        .bufferSize   = len,
        .xferPending  = false
    };

    return Cy_SCB_I2C_MasterWrite(SCB_x[i2c_x], &xfer_config, &Scb_I2C_Context[i2c_x]);
}

/*************************************************************************
*  函数名称：LQ_I2C_MasterRead
*  功能说明：I2C主设备读数据
*  参数说明：i2c_x：外设端口号
*            slaveAddr：从设备地址(7位)
*            buf：接收数据缓冲区
*            len：数据长度
*  函数返回：CY_SCB_I2C_SUCCESS成功，其他失败
*  修改时间：2026年04月11日
*  备    注：阻塞式读取，等待传输完成
*************************************************************************/
cy_en_scb_i2c_status_t LQ_I2C_MasterRead(i2c_t i2c_x, uint8_t slaveAddr, uint8_t *buf, uint32_t len)
{
    cy_stc_scb_i2c_master_xfer_config_t xfer_config =
    {
        .slaveAddress = slaveAddr,
        .buffer       = buf,
        .bufferSize   = len,
        .xferPending  = false
    };

    return Cy_SCB_I2C_MasterRead(SCB_x[i2c_x], &xfer_config, &Scb_I2C_Context[i2c_x]);
}

/*************************************************************************
*  函数名称：LQ_I2C_WriteByte
*  功能说明：I2C写单字节到指定寄存器
*  参数说明：i2c_x：外设端口号
*            slaveAddr：从设备地址(7位)
*            reg：寄存器地址
*            data：要写入的数据
*  函数返回：CY_SCB_I2C_SUCCESS成功，其他失败
*  修改时间：2026年04月11日
*  备    注：使用低级API实现
*************************************************************************/
cy_en_scb_i2c_status_t LQ_I2C_WriteByte(i2c_t i2c_x, uint8_t slaveAddr, uint8_t reg, uint8_t data)
{
    cy_en_scb_i2c_status_t status;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    /* 等待TX FIFO为空 */
    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    /* 发送START和地址 */
    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], slaveAddr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 写入寄存器地址 */
    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], reg, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 写入数据 */
    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], data, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 发送STOP */
    return Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context);
}

/*************************************************************************
*  函数名称：LQ_I2C_WriteBytes
*  功能说明：I2C写N字节到指定寄存器
*  参数说明：i2c_x：外设端口号
*            slaveAddr：从设备地址(7位)
*            reg：寄存器地址
*            buf：要写入的数据缓冲区
*            len：要写入的数据长度
*  函数返回：CY_SCB_I2C_SUCCESS成功，其他失败
*  修改时间：2026年04月12日
*  备    注：使用低级API实现
*************************************************************************/
cy_en_scb_i2c_status_t LQ_I2C_Write_NByte(i2c_t i2c_x, uint8_t slaveAddr, uint8_t reg, uint8_t *buf, uint32_t len)
{
    cy_en_scb_i2c_status_t status;
    uint32_t i;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    /* 等待TX FIFO为空 */
    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    /* 发送START和地址 */
    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], slaveAddr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 写入寄存器地址 */
    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], reg, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 写入数据 */
    for (i = 0; i < len; i++)
    {
        status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], buf[i], i2c_timeout, context);
        if(status != CY_SCB_I2C_SUCCESS) return status;
    }

    /* 发送STOP */
    return Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context);
}

/*************************************************************************
*  函数名称：LQ_I2C_ReadByte
*  功能说明：I2C从指定寄存器读单字节
*  参数说明：i2c_x：外设端口号
*            slaveAddr：从设备地址(7位)
*            reg：寄存器地址
*  函数返回：读取到的数据
*  修改时间：2026年04月11日
*  备    注：使用低级API实现
*************************************************************************/
uint8_t LQ_I2C_ReadByte(i2c_t i2c_x, uint8_t slaveAddr, uint8_t reg)
{
    cy_en_scb_i2c_status_t status;
    uint8_t data = 0;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    /* 等待TX FIFO为空 */
    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    /* 发送START和地址(写模式)，写入寄存器地址 */
    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], slaveAddr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], reg, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    /* 等待RX FIFO为空 */
    while(Cy_SCB_GetNumInRxFifo(SCB_x[i2c_x]) != 0ul);

    /* 发送RESTART和地址(读模式) */
    status = Cy_SCB_I2C_MasterSendReStart(SCB_x[i2c_x], slaveAddr, CY_SCB_I2C_READ_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    /* 读取数据并发送NACK */
    Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_NAK, &data, i2c_timeout, context);

    /* 发送STOP */
    Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context);

    return data;
}

/*************************************************************************
*  函数名称：LQ_I2C_ReadBytes
*  功能说明：I2C从指定寄存器读N字节
*  参数说明：i2c_x：外设端口号
*            slaveAddr：从设备地址(7位)
*            reg：寄存器地址
*            buf：接收数据缓冲区
*            len：要读取的数据长度
*  函数返回：CY_SCB_I2C_SUCCESS成功，其他失败
*  修改时间：2026年04月12日
*  备    注：使用低级API实现，读取多个字节时除最后一个外都发送ACK
*************************************************************************/
cy_en_scb_i2c_status_t LQ_I2C_Read_NByte(i2c_t i2c_x, uint8_t slaveAddr, uint8_t reg, uint8_t *buf, uint32_t len)
{
    cy_en_scb_i2c_status_t status;
    uint32_t i;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    /* 等待TX FIFO为空 */
    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    /* 发送START和地址(写模式)，写入寄存器地址 */
    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], slaveAddr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], reg, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 等待RX FIFO为空 */
    while(Cy_SCB_GetNumInRxFifo(SCB_x[i2c_x]) != 0ul);

    /* 发送RESTART和地址(读模式) */
    status = Cy_SCB_I2C_MasterSendReStart(SCB_x[i2c_x], slaveAddr, CY_SCB_I2C_READ_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 读取数据 */
    for (i = 0; i < len; i++)
    {
        if (i < len - 1)
        {
            /* 除最后一个字节外，发送ACK */
            status = Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_ACK, &buf[i], i2c_timeout, context);
        }
        else
        {
            /* 最后一个字节发送NACK */
            status = Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_NAK, &buf[i], i2c_timeout, context);
        }
        if(status != CY_SCB_I2C_SUCCESS) return status;
    }
    /* 发送STOP */
    return Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context);
}


/*************************************************************************
*  函数名称：LQ_I2C_WriteReg8
*  功能说明：I2C写8位寄存器（8位寄存器地址 + 8位数据）
*  参数说明：i2c_x：外设端口号
*            addr：从设备地址(7位)
*            reg：寄存器地址(8位)
*            data：要写入的数据(8位)
*  函数返回：0成功，1失败
*  修改时间：2026年04月11日
*  备    注：时序：START + 设备地址(W) + reg + data + STOP
*************************************************************************/
uint8_t LQ_I2C_WriteReg8(i2c_t i2c_x, uint8_t addr, uint8_t reg, uint8_t data)
{
    cy_en_scb_i2c_status_t status;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], addr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], reg, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], data, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context); return 1; }

    status = Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context);
    return (status != CY_SCB_I2C_SUCCESS) ? 1 : 0;
}

/*************************************************************************
*  函数名称：LQ_I2C_ReadReg8
*  功能说明：I2C读8位寄存器（8位寄存器地址，返回8位数据）
*  参数说明：i2c_x：外设端口号
*            addr：从设备地址(7位)
*            reg：寄存器地址(8位)
*  函数返回：读取到的8位数据
*  修改时间：2026年04月11日
*  备    注：时序：START + 设备地址(W) + reg + RESTART + 设备地址(R) + data + STOP
*************************************************************************/
uint8_t LQ_I2C_ReadReg8(i2c_t i2c_x, uint8_t addr, uint8_t reg)
{
    cy_en_scb_i2c_status_t status;
    uint8_t data = 0;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], addr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], reg, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    while(Cy_SCB_GetNumInRxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendReStart(SCB_x[i2c_x], addr, CY_SCB_I2C_READ_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }
    Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_NAK, &data, i2c_timeout, context);
    Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context);

    return data;
}

/*************************************************************************
*  函数名称：LQ_I2C_WriteReg16
*  功能说明：I2C写16位寄存器（8位寄存器地址 + 16位数据）
*  参数说明：i2c_x：外设端口号
*            addr：从设备地址(7位)
*            reg：寄存器地址(8位)
*            data：要写入的数据(16位)
*  函数返回：0成功，1失败
*  修改时间：2026年04月11日
*  备    注：时序：START + 设备地址(W) + reg + data_H + data_L + STOP
*            大端模式：先发送高8位，再发送低8位
*************************************************************************/
uint8_t LQ_I2C_WriteReg16(i2c_t i2c_x, uint8_t addr, uint8_t reg, uint16_t data)
{
    cy_en_scb_i2c_status_t status;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], addr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], reg, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(data >> 8), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(data & 0xFF), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context); return 1; }

    status = Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context);
    return (status != CY_SCB_I2C_SUCCESS) ? 1 : 0;
}

/*************************************************************************
*  函数名称：LQ_I2C_ReadReg16
*  功能说明：I2C读16位寄存器（8位寄存器地址，返回16位数据）
*  参数说明：i2c_x：外设端口号
*            addr：从设备地址(7位)
*            reg：寄存器地址(8位)
*  函数返回：读取到的16位数据
*  修改时间：2026年04月11日
*  备    注：时序：START + 设备地址(W) + reg + RESTART + 设备地址(R) + data_H + data_L + STOP
*            大端模式：先接收高8位，再接收低8位
*************************************************************************/
uint16_t LQ_I2C_ReadReg16(i2c_t i2c_x, uint8_t addr, uint8_t reg)
{
    cy_en_scb_i2c_status_t status;
    uint8_t dataH = 0, dataL = 0;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], addr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], reg, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    while(Cy_SCB_GetNumInRxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendReStart(SCB_x[i2c_x], addr, CY_SCB_I2C_READ_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    /* 读取高8位，发送ACK */
    Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_ACK, &dataH, i2c_timeout, context);
    /* 读取低8位，发送NACK */
    Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_NAK, &dataL, i2c_timeout, context);

    Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context);

    return ((uint16_t)dataH << 8) | dataL;
}

/*************************************************************************
*  函数名称：LQ_I2C_WriteReg816
*  功能说明：I2C写8位数据到16位寄存器地址（16位寄存器地址 + 8位数据）
*  参数说明：i2c_x：外设端口号
*            addr：从设备地址(7位)
*            reg：寄存器地址(16位)
*            data：要写入的数据(8位)
*  函数返回：0成功，1失败
*  修改时间：2026年04月11日
*  备    注：时序：START + 设备地址(W) + reg_H + reg_L + data + STOP
*************************************************************************/
uint8_t LQ_I2C_WriteReg816(i2c_t i2c_x, uint8_t addr, uint16_t reg, uint8_t data)
{
    cy_en_scb_i2c_status_t status;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], addr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg >> 8), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg & 0xFF), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], data, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context); return 1; }

    status = Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context);
    return (status != CY_SCB_I2C_SUCCESS) ? 1 : 0;
}

/*************************************************************************
*  函数名称：LQ_I2C_ReadReg816
*  功能说明：I2C从16位寄存器地址读取8位数据
*  参数说明：i2c_x：外设端口号
*            addr：从设备地址(7位)
*            reg：寄存器地址(16位)
*  函数返回：读取到的8位数据
*  修改时间：2026年04月11日
*  备    注：时序：START + 设备地址(W) + reg_H + reg_L + RESTART + 设备地址(R) + data + STOP
*************************************************************************/
uint8_t LQ_I2C_ReadReg816(i2c_t i2c_x, uint8_t addr, uint16_t reg)
{
    cy_en_scb_i2c_status_t status;
    uint8_t data = 0;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], addr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg >> 8), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg & 0xFF), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    while(Cy_SCB_GetNumInRxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendReStart(SCB_x[i2c_x], addr, CY_SCB_I2C_READ_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }
    Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_NAK, &data, i2c_timeout, context);
    Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context);

    return data;
}

/*************************************************************************
*  函数名称：LQ_I2C_WriteReg16_16
*  功能说明：I2C写16位数据到16位寄存器地址
*  参数说明：i2c_x：外设端口号
*            addr：从设备地址(7位)
*            reg：寄存器地址(16位)
*            data：要写入的数据(16位)
*  函数返回：0成功，1失败
*  修改时间：2026年04月11日
*  备    注：时序：START + 设备地址(W) + reg_H + reg_L + data_H + data_L + STOP
*************************************************************************/
uint8_t LQ_I2C_WriteReg16_16(i2c_t i2c_x, uint8_t addr, uint16_t reg, uint16_t data)
{
    cy_en_scb_i2c_status_t status;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], addr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg >> 8), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg & 0xFF), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(data >> 8), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return 1;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(data & 0xFF), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context); return 1; }

    status = Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context);
    return (status != CY_SCB_I2C_SUCCESS) ? 1 : 0;
}

/*************************************************************************
*  函数名称：LQ_I2C_ReadReg16_16
*  功能说明：I2C从16位寄存器地址读取16位数据
*  参数说明：i2c_x：外设端口号
*            addr：从设备地址(7位)
*            reg：寄存器地址(16位)
*  函数返回：读取到的16位数据
*  修改时间：2026年04月11日
*  备    注：时序：START + 设备地址(W) + reg_H + reg_L + RESTART + 设备地址(R) + data_H + data_L + STOP
*************************************************************************/
uint16_t LQ_I2C_ReadReg16_16(i2c_t i2c_x, uint8_t addr, uint16_t reg)
{
    cy_en_scb_i2c_status_t status;
    uint8_t dataH = 0, dataL = 0;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], addr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg >> 8), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg & 0xFF), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }

    while(Cy_SCB_GetNumInRxFifo(SCB_x[i2c_x]) != 0ul);

    status = Cy_SCB_I2C_MasterSendReStart(SCB_x[i2c_x], addr, CY_SCB_I2C_READ_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) { Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context); return 0; }
    Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_ACK, &dataH, i2c_timeout, context);
    Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_NAK, &dataL, i2c_timeout, context);
    Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context);

    return ((uint16_t)dataH << 8) | dataL;
}

/*************************************************************************
*  函数名称：LQ_I2C_Write_NByte16
*  功能说明：I2C写N字节到16位寄存器地址
*  参数说明：i2c_x：外设端口号
*            slaveAddr：从设备地址(7位)
*            reg：寄存器地址(16位)
*            buf：要写入的数据缓冲区
*            len：要写入的数据长度
*  函数返回：CY_SCB_I2C_SUCCESS成功，其他失败
*  修改时间：2026年05月02日
*  备    注：时序：START + 设备地址(W) + reg_H + reg_L + data0 + ... + STOP
*            适用于VL53L0X等使用16位寄存器地址的设备
*************************************************************************/
cy_en_scb_i2c_status_t LQ_I2C_Write_NByte16(i2c_t i2c_x, uint8_t slaveAddr, uint16_t reg, uint8_t *buf, uint32_t len)
{
    cy_en_scb_i2c_status_t status;
    uint32_t i;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    /* 等待TX FIFO为空 */
    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    /* 发送START和地址 */
    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], slaveAddr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 写入16位寄存器地址 */
    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg >> 8), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg & 0xFF), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 写入数据 */
    for (i = 0; i < len; i++)
    {
        status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], buf[i], i2c_timeout, context);
        if(status != CY_SCB_I2C_SUCCESS) return status;
    }

    /* 发送STOP */
    return Cy_SCB_I2C_MasterSendWriteStop(SCB_x[i2c_x], i2c_timeout, context);
}

/*************************************************************************
*  函数名称：LQ_I2C_Read_NByte16
*  功能说明：I2C从16位寄存器地址读N字节
*  参数说明：i2c_x：外设端口号
*            slaveAddr：从设备地址(7位)
*            reg：寄存器地址(16位)
*            buf：接收数据缓冲区
*            len：要读取的数据长度
*  函数返回：CY_SCB_I2C_SUCCESS成功，其他失败
*  修改时间：2026年05月02日
*  备    注：时序：START + 设备地址(W) + reg_H + reg_L + RESTART + 设备地址(R) + data + STOP
*            适用于VL53L0X等使用16位寄存器地址的设备
*************************************************************************/
cy_en_scb_i2c_status_t LQ_I2C_Read_NByte16(i2c_t i2c_x, uint8_t slaveAddr, uint16_t reg, uint8_t *buf, uint32_t len)
{
    cy_en_scb_i2c_status_t status;
    uint32_t i;
    cy_stc_scb_i2c_context_t *context = &Scb_I2C_Context[i2c_x];

    /* 等待TX FIFO为空 */
    while(Cy_SCB_GetNumInTxFifo(SCB_x[i2c_x]) != 0ul);

    /* 发送START和地址(写模式)，写入16位寄存器地址 */
    status = Cy_SCB_I2C_MasterSendStart(SCB_x[i2c_x], slaveAddr, CY_SCB_I2C_WRITE_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg >> 8), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    status = Cy_SCB_I2C_MasterWriteByte(SCB_x[i2c_x], (uint8_t)(reg & 0xFF), i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 等待RX FIFO为空 */
    while(Cy_SCB_GetNumInRxFifo(SCB_x[i2c_x]) != 0ul);

    /* 发送RESTART和地址(读模式) */
    status = Cy_SCB_I2C_MasterSendReStart(SCB_x[i2c_x], slaveAddr, CY_SCB_I2C_READ_XFER, i2c_timeout, context);
    if(status != CY_SCB_I2C_SUCCESS) return status;

    /* 读取数据 */
    for (i = 0; i < len; i++)
    {
        if (i < len - 1)
        {
            status = Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_ACK, &buf[i], i2c_timeout, context);
        }
        else
        {
            status = Cy_SCB_I2C_MasterReadByte(SCB_x[i2c_x], CY_SCB_I2C_NAK, &buf[i], i2c_timeout, context);
        }
        if(status != CY_SCB_I2C_SUCCESS) return status;
    }

    /* 发送STOP */
    return Cy_SCB_I2C_MasterSendReadStop(SCB_x[i2c_x], i2c_timeout, context);
}

/*************************************************************************
*  函数名称：Test_I2C
*  功能说明：I2C测试函数
*  参数说明：无
*  函数返回：无
*  修改时间：2026年04月11日
*  备    注：扫描I2C总线上的设备
*************************************************************************/
void Test_I2C(void)
{
    uint8_t addr;
    cy_en_scb_i2c_status_t status;
    cy_stc_scb_i2c_context_t *context;

    /* 初始化I2C (I2C5, 100kHz) */
    LQ_I2C_Init_Config(I2C5_SDA_P04_1, I2C5_SCL_P04_2, 100000ul);

    /* 初始化调试串口 */
    LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul, NULL);

    LQ_Debug_Printf("\r\n=== I2C Bus Scan ===\r\n");

    context = &Scb_I2C_Context[5];  /* I2C5 */

    /* i2c扫描地址 0x00 - 0x7F */
    for(addr = 0; addr < 128; addr++)
    {
        /* 等待TX FIFO为空 */
        while(Cy_SCB_GetNumInTxFifo(SCB_x[I2C5]) != 0ul);

        /* 尝试发送START */
        status = Cy_SCB_I2C_MasterSendStart(SCB_x[I2C5], addr, CY_SCB_I2C_WRITE_XFER, 1000ul, context);

        if(status == CY_SCB_I2C_SUCCESS)
        {
            /* 发送STOP */
            Cy_SCB_I2C_MasterSendWriteStop(SCB_x[I2C5], 1000ul, context);
            LQ_Debug_Printf("I2C device found at address: 0x%02X\r\n", addr);
        }

        /* 等待总线释放 */
        delay_ms(100);
    }

    LQ_Debug_Printf("=== Scan Complete ===\r\n");
}




