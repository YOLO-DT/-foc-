/*******************************************************************************
 * @file                LQ_Hard_SPI.c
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

#include "Config.h"
#include "include.h"
#include "LQ_Hard_SPI.h"

/*************************************************************************
*  函数名称：LQ_SPI_InitConfig
*  功能说明：硬件SPI初始化配置函数
*  参数说明：CLK：SPI时钟引脚
*            MISO：SPI主机输入从机输出引脚
*            MOSI：SPI主机输出从机输入引脚
*            SEL：SPI片选引脚
*            mode：SPI模式（SPI_MODE_0/1/2/3）
*            BAUDRATE：SPI波特率
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：配置SCB外设为SPI主模式，支持4种SPI时序模式
*************************************************************************/
void LQ_SPI_InitConfig(gpio_spi_clk_t CLK, gpio_spi_miso_t MISO, gpio_spi_mosi_t MOSI, gpio_spi_sel_t SEL, spi_mode_t spi_mode, uint32_t spi_rate)
{
    cy_stc_gpio_pin_config_t spi_gpio_pin_cfg = {0};  // GPIO配置结构体
    cy_stc_scb_spi_config_t  scb_spi_cfg ;            // SPI配置结构体

#ifdef CY_INITIAL_TARGET_PERI_FREQ
    const uint32_t SOURCE_CLOCK_FRQ = CY_INITIAL_TARGET_PERI_FREQ; //PERI_FREQ基本外设都是这个PERI_FREQ = 80000000ull 80Mz
#else
    const uint32_t SOURCE_CLOCK_FRQ = 80000000ul;
#endif

    uint8_t spi_chl      = (uint8_t)SPI_GetChl(CLK);
    /* SCB通道检查 - 防止重复初始化,除了debug uart */
    if(SCB_x[spi_chl]!=SCB7 && SCB_x[spi_chl]->unCTRL.stcField.u1ENABLED)
    {
       LQ_UART_Init_Config(UART7_RX_P23_0, UART7_TX_P23_1, 115200ul,NULL);
       /* 打印错误信息 */
       LQ_Debug_Printf("\r\n!!! SCB % d has been used, please do not repeat the initialization !!!\r\n", spi_chl);
       LQ_Debug_Printf("--> Possible reason : UART, SPI or I2C occupy the same SCB channel\r\n");
       LQ_Debug_Printf("-->  LQ_UART.h / LQ_SPI.h / LQ_I2C.h 中的引脚定义\r\n");
       return;  // SCB已启用，直接返回避免重复初始化
    }

    uint32_t SPI_CLOCK_FREQ   = spi_rate * OVERSAMPLING;     // 波特率转换频率  波特率*过采样因子
    /* 获取GPIO端口以及引脚 */
    uint8_t CLK_port     = (uint8_t)SPI_GetModule(CLK);
    uint8_t CLK_pin      = (uint8_t)SPI_GetIndex(CLK);
    uint8_t MOSI_port    = (uint8_t)SPI_GetModule(MOSI);
    uint8_t MOSI_pin     = (uint8_t)SPI_GetIndex(MOSI);
    uint8_t MISO_port    = (uint8_t)SPI_GetModule(MISO);
    uint8_t MISO_pin     = (uint8_t)SPI_GetIndex(MISO);
    uint8_t SEL_port     = (uint8_t)SPI_GetModule(SEL);
    uint8_t SEL_pin      = (uint8_t)SPI_GetIndex(SEL);

    uint8_t spi_hsiom    = (uint8_t)SPI_GetHsiom(CLK);
    uint8_t Slave_Select = (uint8_t)SPI_GetSEL(SEL);
    uint16_t spi_pclk    = (uint16_t)PCLK_SCB0_CLOCK+(uint16_t)spi_chl;      /* 获取SCBx时钟 //11个时钟源？*/
    uint32_t divSetting  = (uint32_t)(((uint64_t)SOURCE_CLOCK_FRQ << 5ull) / SPI_CLOCK_FREQ);

    Cy_SysClk_HfClkEnable(CY_SYSCLK_HFCLK_2); //CLK_HF2 enable 用于TCPWM/SCB/CANFD/ADC
    /* 设置SCB的SPI外设时钟 */
    Cy_SysClk_PeriphAssignDivider((en_clk_dst_t)spi_pclk, SCB_DIVIDER_TYPE, SCBx_Clk[spi_chl]);  /* 参数：外设时钟，分频器类型，分频器号 */
    Cy_SysClk_PeriphSetFracDivider(
                                   Cy_SysClk_GetClockGroup((en_clk_dst_t)spi_pclk),
                                   SCB_DIVIDER_TYPE,
                                   SCBx_Clk[spi_chl],
                                   (((divSetting >> 5ul) & 0x00000FFFul) - 1ul),
                                   (divSetting & 0x0000001Ful)
                                  );

    Cy_SysClk_PeriphEnableDivider(Cy_SysClk_GetClockGroup((en_clk_dst_t)spi_pclk), SCB_DIVIDER_TYPE, SCBx_Clk[spi_chl]);

    /* SPI GPIO 初始化配置 */
  {
    spi_gpio_pin_cfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
    spi_gpio_pin_cfg.hsiom = (en_hsiom_sel_t)spi_hsiom;
    Cy_GPIO_Pin_Init((&GPIO->PRT[CLK_port]), CLK_pin, &spi_gpio_pin_cfg);

    spi_gpio_pin_cfg.hsiom = (en_hsiom_sel_t)spi_hsiom;
    Cy_GPIO_Pin_Init((&GPIO->PRT[MOSI_port]), MOSI_pin, &spi_gpio_pin_cfg);

    spi_gpio_pin_cfg.hsiom = (en_hsiom_sel_t)spi_hsiom;
    Cy_GPIO_Pin_Init((&GPIO->PRT[SEL_port]), SEL_pin, &spi_gpio_pin_cfg);

    spi_gpio_pin_cfg.driveMode = CY_GPIO_DM_HIGHZ;
    spi_gpio_pin_cfg.hsiom = (en_hsiom_sel_t)spi_hsiom;
    Cy_GPIO_Pin_Init((&GPIO->PRT[MISO_port]), MISO_pin, &spi_gpio_pin_cfg);
   }
    /** 配置SPI外设模式等  **/
    {
    switch (spi_mode)      /* SPI SCLk的模式选择 */
    {
      case SPI_MODE_0: scb_spi_cfg.sclkMode  = CY_SCB_SPI_CPHA0_CPOL0; break;
      case SPI_MODE_1: scb_spi_cfg.sclkMode  = CY_SCB_SPI_CPHA0_CPOL1; break;
      case SPI_MODE_2: scb_spi_cfg.sclkMode  = CY_SCB_SPI_CPHA1_CPOL0; break;
      case SPI_MODE_3: scb_spi_cfg.sclkMode  = CY_SCB_SPI_CPHA1_CPOL1; break;
    }
      scb_spi_cfg.spiMode                  = CY_SCB_SPI_MASTER;    /* 指定主从操作模式   */
      scb_spi_cfg.subMode                  = CY_SCB_SPI_MOTOROLA;  /* 指定SPI操作的子模式    */
      scb_spi_cfg.oversample               = OVERSAMPLING;         /* 过采样因子，主模式下 SPI_CLOCK除以OVERSAMPLATION为波特率 从模式由时钟速率确定  */
      scb_spi_cfg.rxDataWidth              = 8ul;                  /* RX数据的宽度（有效范围为4—16）。它必须与\ref txDataWidth相同，除了在National 模式中 */
      scb_spi_cfg.txDataWidth              = 8ul;                  /* TX数据的宽度（有效范围为4—16）。它必须与\ref rxDataWidth相同，National子模式中除外 */
      scb_spi_cfg.enableMsbFirst           = true;                 /* 使硬件能够先移出数据元素MSB，否则先移出LSB */
      scb_spi_cfg.enableMisoLateSample     = true;                 /* 使主机能够在半个时钟后对MISO线进行采样，以实现更好的定时 */
    }

    /*   关闭或清楚此前对应SCB外围器件的默认初始化    */
    Cy_SCB_SPI_DeInit(SCB_x[spi_chl]);

    /* SPI通信的SCB初始化 */
    Cy_SCB_SPI_Init(SCB_x[spi_chl], &scb_spi_cfg, NULL);
    Cy_SCB_SPI_SetActiveSlaveSelect(SCB_x[spi_chl], Slave_Select);  // 设置从设备选择,默认0

    Cy_SCB_SPI_Enable(SCB_x[spi_chl]);

}


/*************************************************************************
*  函数名称：LQ_SPI_WriteArray
*  功能说明：向SPI发送缓冲区写入数据
*  参数说明：spi_x：外设端口号
*            txBuf：发送数据缓冲区指针
*            len：要发送的数据长度
*  函数返回：实际写入的数据长度
*  修改时间：2026年03月18日
*  备    注：不等待发送完成，仅将数据写入TX FIFO
*************************************************************************/
uint32_t LQ_SPI_WriteArray(spi_t spi_x, void *txBuf, uint32_t len)
{
    /* Get free entries in TX FIFO */
    uint32_t numToCopy = Cy_SCB_GetFifoSize(SCB_x[spi_x]) - Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]);

    /* Adjust the data elements to write */
    if (numToCopy > len)
    {
        numToCopy = len;
    }

    Cy_SCB_WriteArrayNoCheck(SCB_x[spi_x], txBuf, numToCopy);

    return (numToCopy);
}

/*************************************************************************
*  函数名称：LQ_SPI_ReadArray
*  功能说明：从SPI接收缓冲区读取数据
*  参数说明：spi_x：外设端口号
*            rxBuf：接收数据缓冲区指针
*            len：要读取的数据长度
*  函数返回：实际读取的数据长度
*  修改时间：2026年03月18日
*  备    注：仅从RX FIFO中读取可用数据
*************************************************************************/
uint32_t LQ_SPI_ReadArray(spi_t spi_x, void *rxBuf, uint32_t len)
{
    /* Get available items in RX FIFO */
    uint32_t numToCopy = Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]);

    /* Adjust items which will be read */
    if (numToCopy > len)
    {
        numToCopy = len;
    }

    /* Get data available in RX FIFO */
    Cy_SCB_ReadArrayNoCheck(SCB_x[spi_x], rxBuf, numToCopy);

    return (numToCopy);
}

/*************************************************************************
*  函数名称：lq_spi_write_data
*  功能说明：SPI写入单字节数据
*  参数说明：spi_x：外设端口号
*           data：要发送的数据
*  函数返回：无
*  修改时间：2026年4月7日
*  备    注：阻塞发送，等待TX FIFO为空后写入
*************************************************************************/
void lq_spi_write_data(spi_t spi_x, uint8_t data)
{
    while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) != 0);    /* 等待TX FIFO为空 */
    Cy_SCB_SPI_Write(SCB_x[spi_x], data);                /* 写入数据 */
}

/*************************************************************************
*  函数名称：lq_spi_read_data
*  功能说明：SPI读取单字节数据
*  参数说明：spi_x：外设端口号
*           data：发送的假数据（用于产生时钟）
*  函数返回：读取到的数据
*  修改时间：2026年4月7日
*  备    注：阻塞读取，等待RX FIFO有数据
*************************************************************************/
uint8_t lq_spi_read_data(spi_t spi_x, uint8_t data)
{
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) == 0);    /* 等待TX FIFO为空 */
    return (uint8_t)Cy_SCB_SPI_Read(SCB_x[spi_x]);       /* 读取数据 */
}

/*************************************************************************
*  函数名称：void lq_spi_write_buff(spi_t spi_x, void *txBuf, void *rxBuf, uint32_t len)
*  功能说明：SPI写入数组
*  参数说明：spi_x：外设端口号
*            txBuf：发送数据缓冲区指针
*            rxBuf：接收数据缓冲区指针
*            len：数据长度
*  函数返回：无
*  修改时间：2026年03月20日
*************************************************************************/
void lq_spi_write_buff(spi_t spi_x, void *txBuf, void *rxBuf, uint32_t len)
{
    Cy_SCB_SPI_WriteArray(SCB_x[spi_x], txBuf, len);    /* 写入数据 */
//    while (Cy_SCB_GetTxFifoStatus(SCB_x[spi_x]) & CY_SCB_SPI_TX_INTR_FIFO_EMPTY);    /* 等待发送完成 */
}

/*************************************************************************
*  函数名称：lq_spi_read_buff
*  功能说明：SPI取数组
*  参数说明：spi_x：外设端口号
*            txBuf：发送数据缓冲区指针
*            rxBuf：接收数据缓冲区指针
*            len：数据长度
*  函数返回：无
*  修改时间：2026年03月20日
*************************************************************************/
void lq_spi_read_buff(spi_t spi_x, void *rxBuf, uint32_t len)
{
    Cy_SCB_SPI_ReadArray(SCB_x[spi_x], rxBuf, len);
}

/*************************************************************************
*  函数名称：LQ_SPI_Transfer
*  功能说明：SPI全双工传输（同时发送和接收数据）
*  参数说明：spi_x：外设端口号
*            txBuf：发送数据缓冲区指针（可为NULL，发送0xFF填充）
*            rxBuf：接收数据缓冲区指针（可为NULL，丢弃接收数据）
*            len：传输数据长度
*  函数返回：实际传输的数据长度
*  修改时间：2026年04月08日
*  备    注：阻塞式传输，等待传输完成后返回
*            SPI全双工特性：发送的同时接收数据
*************************************************************************/
uint32_t LQ_SPI_Transfer(spi_t spi_x, void *txBuf, void *rxBuf, uint32_t len)
{
    uint32_t txCount = 0;
    uint32_t rxCount = 0;
    uint8_t  dummyTx = 0xFF;              /* 发送假数据用于产生时钟 */
    uint8_t  dummyRx;                     /* 丢弃不需要的接收数据 */

    /* 清空RX FIFO，避免残留数据影响传输 */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) > 0)
    {
        Cy_SCB_SPI_Read(SCB_x[spi_x]);
    }

    /* 全双工传输：逐字节发送并接收 */
    while (txCount < len)
    {
        /* 等待TX FIFO有空间 */
        while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) >= Cy_SCB_GetFifoSize(SCB_x[spi_x]));

        /* 发送数据：有发送缓冲区则发送实际数据，否则发送假数据产生时钟 */
        if (txBuf != NULL)
        {
            Cy_SCB_SPI_Write(SCB_x[spi_x], ((uint8_t *)txBuf)[txCount]);
        }
        else
        {
            Cy_SCB_SPI_Write(SCB_x[spi_x], dummyTx);
        }
        txCount++;

        /* 等待RX FIFO有数据 */
        while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) == 0);

        /* 接收数据：有接收缓冲区则保存数据，否则丢弃 */
        if (rxBuf != NULL)
        {
            ((uint8_t *)rxBuf)[rxCount] = (uint8_t)Cy_SCB_SPI_Read(SCB_x[spi_x]);
        }
        else
        {
            dummyRx = (uint8_t)Cy_SCB_SPI_Read(SCB_x[spi_x]);
            (void)dummyRx;             /* 避免编译器警告 */
        }
        rxCount++;
    }

    /* 等待TX FIFO为空，确保所有数据发送完成 */
    while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) != 0);

    return rxCount;
}

/*************************************************************************
*  函数名称：LQ_SPI_TransferArray
*  功能说明：SPI全双工数组传输（基于Cy_SCB_SPI_WriteArray/ReadArray）
*  参数说明：spi_x：外设端口号
*            txBuf：发送数据缓冲区指针
*            rxBuf：接收数据缓冲区指针
*            len：传输数据长度
*  函数返回：实际传输的数据长度
*  修改时间：2026年04月08日
*  备    注：使用批量读写API，效率更高但需要足够FIFO空间
*************************************************************************/
uint32_t LQ_SPI_TransferArray(spi_t spi_x, void *txBuf, void *rxBuf, uint32_t len)
{
    uint32_t transferred = 0;
    uint32_t chunkSize;
    uint32_t fifoSize = Cy_SCB_GetFifoSize(SCB_x[spi_x]) / 2;  /* 使用FIFO一半大小避免溢出 */

    /* 清空RX FIFO */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) > 0)
    {
        Cy_SCB_SPI_Read(SCB_x[spi_x]);
    }

    while (transferred < len)
    {
        /* 计算本次传输的数据量 */
        chunkSize = (len - transferred) > fifoSize ? fifoSize : (len - transferred);

        /* 发送数据 */
        Cy_SCB_SPI_WriteArray(SCB_x[spi_x], (uint8_t *)txBuf + transferred, chunkSize);

        /* 等待传输完成 */
        while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) != 0);

        /* 等待接收完成并读取数据 */
        while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) < chunkSize);
        Cy_SCB_SPI_ReadArray(SCB_x[spi_x], (uint8_t *)rxBuf + transferred, chunkSize);

        transferred += chunkSize;
    }

    return transferred;
}

/*************************************************************************
*  函数名称：LQ_SPI_ReadWriteNbyte
*  功能说明：SPI全双工读写（同一缓冲区发送并接收数据）
*  参数说明：spi_x：外设端口号
*            buf：数据缓冲区指针（发送数据被接收数据覆盖）
*            len：数据长度
*  函数返回：无
*  修改时间：2026年04月08日
*  备    注：功能等同于Soft_SPI_ReadWriteNbyte
*            数据缓冲区中的数据被发送，同时接收的数据更新到同一缓冲区
*            注意：硬件SPI的CS由硬件自动控制，也可以软件操作
*************************************************************************/
void LQ_SPI_ReadWriteNbyte(spi_t spi_x, uint8_t *buf, uint8_t len)
{
    uint32_t i;

    /* 清空RX FIFO，避免残留数据影响传输 */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) > 0)
    {
        Cy_SCB_SPI_Read(SCB_x[spi_x]);
    }

    /* 发送数据到TX FIFO */
    for (i = 0; i < len; i++)
    {
        /* 等待TX FIFO有空间 */
        while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) >= Cy_SCB_GetFifoSize(SCB_x[spi_x]));
        Cy_SCB_SPI_Write(SCB_x[spi_x], buf[i]);
    }

    /* 等待所有数据发送完成 */
    while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) != 0);

    /* 等待接收完成并读取数据 */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) < len);
    Cy_SCB_SPI_ReadArray(SCB_x[spi_x], buf, len);
}

/*************************************************************************
*  函数名称：LQ_SPI_GetDataWidth
*  功能说明：获取SPI数据位宽
*  参数说明：spi_x：外设端口号
*  函数返回：当前SPI数据位宽（4-16）
*  修改时间：2026年04月12日
*  备    注：读取RX_CTRL寄存器的DATA_WIDTH字段并加1返回
*************************************************************************/
uint8_t LQ_SPI_GetDataWidth(spi_t spi_x)
{
    /* 获取SCB实例指针 */
    volatile stc_SCB_t *spi_base = SCB_x[spi_x];

    /* 检查SCB实例是否有效 */
    if (spi_base == NULL)
    {
        return 0;
    }

    /* 检查SPI是否已启用 */
    if (!spi_base->unCTRL.stcField.u1ENABLED)
    {
        return 0;
    }

    /* 读取RX_CTRL寄存器的DATA_WIDTH字段并加1返回 */
    un_SCB_RX_CTRL_t rxCtrl;
    rxCtrl.u32Register = spi_base->unRX_CTRL.u32Register;
    return (uint8_t)(rxCtrl.stcField.u5DATA_WIDTH + 1ul);
}

/*************************************************************************
*  函数名称：LQ_SPI_SetDataWidth
*  功能说明：修改SPI数据位宽
*  参数说明：spi_x：外设端口号
*            dataWidth：数据位宽（有效范围4-16）
*  函数返回：无
*  修改时间：2026年04月12日
*  备    注：修改SPI的RX和TX数据位宽，方便后续进行16位数据传输使用
*            注意：SPI必须已初始化，且数据位宽修改后会影响后续所有数据传输
*************************************************************************/
void LQ_SPI_SetDataWidth(spi_t spi_x, uint8_t dataWidth)
{
    /* 检查数据位宽是否在有效范围内 */
    if ((dataWidth < 4ul) || (dataWidth > 16ul)) { return; }

    /* 获取SCB实例指针 */
    volatile stc_SCB_t *spi_base = SCB_x[spi_x];

    /* 检查SCB实例是否有效 || 检查SPI是否已启用*/
    if (spi_base == NULL ||!spi_base->unCTRL.stcField.u1ENABLED) { return; }

    Cy_SCB_SPI_Disable(spi_base, NULL);  /* 禁用SPI以安全修改寄存器 */
    {   /* 修改RX数据位宽 */
        un_SCB_RX_CTRL_t rxCtrl;
        rxCtrl.u32Register = spi_base->unRX_CTRL.u32Register;
        rxCtrl.stcField.u5DATA_WIDTH = dataWidth - 1ul;
        spi_base->unRX_CTRL.u32Register = rxCtrl.u32Register;
    }

    {    /* 修改TX数据位宽 */
        un_SCB_TX_CTRL_t txCtrl;
        txCtrl.u32Register = spi_base->unTX_CTRL.u32Register;
        txCtrl.stcField.u5DATA_WIDTH = dataWidth - 1ul;
        spi_base->unTX_CTRL.u32Register = txCtrl.u32Register;
    }
    Cy_SCB_SPI_Enable(spi_base);    /* 重新启用SPI */
}



/*************************************************************************
*  函数名称：LQ_SPI_WriteReg8
*  功能说明：SPI写8位寄存器（8位寄存器地址 + 8位数据）
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(8位)
*            data：要写入的数据(8位)
*  函数返回：无
*  修改时间：2026年04月11日
*  备    注：时序：reg + data
*            需要在调用前手动控制CS
*************************************************************************/
void LQ_SPI_WriteReg8(spi_t spi_x, uint8_t reg, uint8_t data)
{
    uint8_t txBuf[2];
    txBuf[0] = reg;
    txBuf[1] = data;
    LQ_SPI_ReadWriteNbyte(spi_x, txBuf, 2);
}

/*************************************************************************
*  函数名称：LQ_SPI_ReadReg8
*  功能说明：SPI读8位寄存器（8位寄存器地址，返回8位数据）
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(8位)，最高位为读标志
*  函数返回：读取到的8位数据
*  修改时间：2026年04月11日
*  备    注：时序：reg | 0x80 + 0xFF
*            需要在调用前手动控制CS
*************************************************************************/
uint8_t LQ_SPI_ReadReg8(spi_t spi_x, uint8_t reg)
{
    uint8_t txBuf[2];
    txBuf[0] = reg | 0x80;  /* 读标志 */
    txBuf[1] = 0xFF;        /* 假数据产生时钟 */
    LQ_SPI_ReadWriteNbyte(spi_x, txBuf, 2);
    return txBuf[1];
}

/*************************************************************************
*  函数名称：LQ_SPI_WriteReg16
*  功能说明：SPI写16位数据到8位寄存器（8位寄存器地址 + 16位数据）
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(8位)
*            data：要写入的数据(16位)
*  函数返回：无
*  修改时间：2026年04月11日
*  备    注：时序：reg + data_H + data_L
*            大端模式：先发送高8位，再发送低8位
*************************************************************************/
void LQ_SPI_WriteReg16(spi_t spi_x, uint8_t reg, uint16_t data)
{
    uint8_t txBuf[3];
    txBuf[0] = reg;
    txBuf[1] = (uint8_t)(data >> 8);   /* 高8位 */
    txBuf[2] = (uint8_t)(data & 0xFF); /* 低8位 */
    LQ_SPI_ReadWriteNbyte(spi_x, txBuf, 3);
}

/*************************************************************************
*  函数名称：LQ_SPI_ReadReg16
*  功能说明：SPI从8位寄存器读取16位数据
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(8位)，最高位为读标志
*  函数返回：读取到的16位数据
*  修改时间：2026年04月11日
*  备    注：时序：reg | 0x80 + 0xFF + 0xFF
*            大端模式：先接收高8位，再接收低8位
*************************************************************************/
uint16_t LQ_SPI_ReadReg16(spi_t spi_x, uint8_t reg)
{
    uint8_t txBuf[3];
    txBuf[0] = reg | 0x80;  /* 读标志 */
    txBuf[1] = 0xFF;        /* 假数据产生时钟 */
    txBuf[2] = 0xFF;
    LQ_SPI_ReadWriteNbyte(spi_x, txBuf, 3);
    return ((uint16_t)txBuf[1] << 8) | txBuf[2];
}

/*************************************************************************
*  函数名称：LQ_SPI_WriteReg8_8
*  功能说明：SPI写8位数据到16位寄存器地址（16位寄存器地址 + 8位数据）
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(16位)
*            data：要写入的数据(8位)
*  函数返回：无
*  修改时间：2026年04月11日
*  备    注：时序：reg_H + reg_L + data
*************************************************************************/
void LQ_SPI_WriteReg8_8(spi_t spi_x, uint16_t reg, uint8_t data)
{
    uint8_t txBuf[3];
    txBuf[0] = (uint8_t)(reg >> 8);     /* 寄存器高8位 */
    txBuf[1] = (uint8_t)(reg & 0xFF);   /* 寄存器低8位 */
    txBuf[2] = data;
    LQ_SPI_ReadWriteNbyte(spi_x, txBuf, 3);
}

/*************************************************************************
*  函数名称：LQ_SPI_ReadReg8_8
*  功能说明：SPI从16位寄存器地址读取8位数据
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(16位)
*  函数返回：读取到的8位数据
*  修改时间：2026年04月11日
*  备    注：时序：reg_H + reg_L + 0xFF
*************************************************************************/
uint8_t LQ_SPI_ReadReg8_8(spi_t spi_x, uint16_t reg)
{
    uint8_t txBuf[3];
    txBuf[0] = (uint8_t)(reg >> 8);
    txBuf[1] = (uint8_t)(reg & 0xFF);
    txBuf[2] = 0xFF;
    LQ_SPI_ReadWriteNbyte(spi_x, txBuf, 3);
    return txBuf[2];
}

/*************************************************************************
*  函数名称：LQ_SPI_WriteReg16_16_8bit
*  功能说明：SPI写16位数据到16位寄存器地址（使用8位传输方式）
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(16位)
*            data：要写入的数据(16位)
*  函数返回：无
*  修改时间：2026年04月12日
*  备    注：使用8位数据位宽传输16位数据
*            时序：reg_H + reg_L + data_H + data_L
*************************************************************************/
void LQ_SPI_WriteReg16_16_8bit(spi_t spi_x, uint16_t reg, uint16_t data)
{
    uint8_t txBuf[4];
    txBuf[0] = (uint8_t)(reg >> 8);
    txBuf[1] = (uint8_t)(reg & 0xFF);
    txBuf[2] = (uint8_t)(data >> 8);
    txBuf[3] = (uint8_t)(data & 0xFF);
    LQ_SPI_ReadWriteNbyte(spi_x, txBuf, 4);
}

/*************************************************************************
*  函数名称：LQ_SPI_ReadReg16_16_8bit
*  功能说明：SPI从16位寄存器地址读取16位数据（使用8位传输方式）
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(16位)
*  函数返回：读取到的16位数据
*  修改时间：2026年04月12日
*  备    注：使用8位数据位宽传输16位数据
*            时序：reg_H + reg_L + 0xFF + 0xFF
*************************************************************************/
uint16_t LQ_SPI_ReadReg16_16_8bit(spi_t spi_x, uint16_t reg)
{
    uint8_t txBuf[4];
    txBuf[0] = (uint8_t)(reg >> 8);
    txBuf[1] = (uint8_t)(reg & 0xFF);
    txBuf[2] = 0xFF;
    txBuf[3] = 0xFF;
    LQ_SPI_ReadWriteNbyte(spi_x, txBuf, 4);
    return ((uint16_t)txBuf[2] << 8) | txBuf[3];
}

/*************************************************************************
*  函数名称：LQ_SPI_WriteReg16_16
*  功能说明：SPI写16位数据到16位寄存器地址
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(16位)
*            data：要写入的数据(16位)
*  函数返回：无
*  修改时间：2026年04月12日
*  备    注：优先使用16位数据位宽传输，如果当前不是16位则切换到16位传输后再恢复
*            可用于8位和16位混合传输
*            时序：reg + data (16位传输)
*************************************************************************/
void LQ_SPI_WriteReg16_16(spi_t spi_x, uint16_t reg, uint16_t data)
{
    /* 获取当前数据位宽 */
    uint8_t originalWidth = LQ_SPI_GetDataWidth(spi_x);
    uint8_t currentWidth = originalWidth;

    /* 如果当前不是16位，切换到16位 */
    if (currentWidth != 16)
    {
        LQ_SPI_SetDataWidth(spi_x, 16);
        currentWidth = 16;
    }

    /* 数据位宽为16位，直接传输16位数据 */
    uint16_t txBuf[2];
    txBuf[0] = reg;
    txBuf[1] = data;

    /* 清空RX FIFO */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) > 0)
    {
        Cy_SCB_SPI_Read(SCB_x[spi_x]);
    }

    /* 发送数据 */
    Cy_SCB_SPI_WriteArray(SCB_x[spi_x], txBuf, 2);

    /* 等待发送完成 */
    while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) != 0);

    /* 等待接收完成并丢弃接收数据 */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) < 2);
    // uint16_t dummy[2];
    // Cy_SCB_SPI_ReadArray(SCB_x[spi_x], dummy, 2);

    /* 如果原来不是16位，恢复原来的位宽，可用于8位和16位混合传输 */
    if (originalWidth != 16)
    {
        LQ_SPI_SetDataWidth(spi_x, originalWidth);
    }
}

/*************************************************************************
*  函数名称：LQ_SPI_ReadReg16_16
*  功能说明：SPI从16位寄存器地址读取16位数据
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(16位)
*  函数返回：读取到的16位数据
*  修改时间：2026年04月12日
*  备    注：优先使用16位数据位宽传输，如果当前不是16位则切换到16位传输后再恢复
*            可用于8位和16位混合传输
*            时序：reg + 0xFFFF (16位传输)
*************************************************************************/
uint16_t LQ_SPI_ReadReg16_16(spi_t spi_x, uint16_t reg)
{
    /* 获取当前数据位宽 */
    uint8_t originalWidth = LQ_SPI_GetDataWidth(spi_x);
    uint8_t currentWidth = originalWidth;

    /* 如果当前不是16位，切换到16位 */
    if (currentWidth != 16)
    {
        LQ_SPI_SetDataWidth(spi_x, 16);
        currentWidth = 16;
    }

    /* 数据位宽为16位，直接传输16位数据 */
    uint16_t txBuf[2];
    uint16_t rxBuf[2];
    txBuf[0] = reg;
    txBuf[1] = 0xFFFF;  /* 假数据产生时钟 */

    /* 清空RX FIFO */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) > 0)
    {
        Cy_SCB_SPI_Read(SCB_x[spi_x]);
    }

    /* 发送数据 */
    Cy_SCB_SPI_WriteArray(SCB_x[spi_x], txBuf, 2);

    /* 等待发送完成 */
    while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) != 0);

    /* 等待接收完成并读取数据 */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) < 2);
    Cy_SCB_SPI_ReadArray(SCB_x[spi_x], rxBuf, 2);

    /* 如果原来不是16位，恢复原来的位宽 */
    if (originalWidth != 16)
    {
        LQ_SPI_SetDataWidth(spi_x, originalWidth);
    }

    return rxBuf[1];  /* 返回接收到的数据 */
}

/*************************************************************************
*  函数名称：LQ_SPI_WriteReg16_16_Direct
*  功能说明：SPI写16位数据到16位寄存器地址（直接16位传输）
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(16位)
*            data：要写入的数据(16位)
*  函数返回：无
*  修改时间：2026年04月12日
*  备    注：假设当前数据位宽为16位，直接传输16位数据
*            不检查或切换数据位宽，确保初始胡数据位宽为16位，或者在调用前手动切换到16位
*************************************************************************/
void LQ_SPI_WriteReg16_16_Direct(spi_t spi_x, uint16_t reg, uint16_t data)
{
    /* 数据位宽为16位，直接传输16位数据 */
    uint16_t txBuf[2];
    txBuf[0] = reg;
    txBuf[1] = data;

    /* 清空RX FIFO */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) > 0)
    {
        Cy_SCB_SPI_Read(SCB_x[spi_x]);
    }

    /* 发送数据 */
    Cy_SCB_SPI_WriteArray(SCB_x[spi_x], txBuf, 2);

    /* 等待发送完成 */
    while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) != 0);

    /* 等待接收完成并丢弃接收数据 */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) < 2);
    // uint16_t dummy[2];
    // Cy_SCB_SPI_ReadArray(SCB_x[spi_x], dummy, 2);
}

/*************************************************************************
*  函数名称：LQ_SPI_ReadReg16_16_Direct
*  功能说明：SPI从16位寄存器地址读取16位数据（直接16位传输）
*  参数说明：spi_x：外设端口号
*            reg：寄存器地址(16位)
*  函数返回：读取到的16位数据
*  修改时间：2026年04月12日
*  备    注：假设当前数据位宽为16位，直接传输16位数据
*            不检查或切换数据位宽
*************************************************************************/
uint16_t LQ_SPI_ReadReg16_16_Direct(spi_t spi_x, uint16_t reg)
{
    /* 数据位宽为16位，直接传输16位数据 */
    uint16_t txBuf[2];
    uint16_t rxBuf[2];
    txBuf[0] = reg;
    txBuf[1] = 0xFFFF;  /* 假数据产生时钟 */

    /* 清空RX FIFO */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) > 0)
    {
        Cy_SCB_SPI_Read(SCB_x[spi_x]);
    }

    /* 发送数据 */
    Cy_SCB_SPI_WriteArray(SCB_x[spi_x], txBuf, 2);

    /* 等待发送完成 */
    while (Cy_SCB_GetNumInTxFifo(SCB_x[spi_x]) != 0);

    /* 等待接收完成并读取数据 */
    while (Cy_SCB_GetNumInRxFifo(SCB_x[spi_x]) < 2);
    Cy_SCB_SPI_ReadArray(SCB_x[spi_x], rxBuf, 2);

    return rxBuf[1];  /* 返回接收到的数据 */
}

