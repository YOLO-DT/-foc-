/*******************************************************************************
 * @file                LQ_Soft_SPI.c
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

/*************************************************************************
 * @code    void soft_spi_init(Soft_SPI_cfg_t *cfg)
 * @brief   模拟SPI初始化.
 * @param   cfg : SPI配置参数.
 * @return  成功返回0, 失败返回1.
 * @date    2024-12-26.
 * @note    初始化时调用
 *************************************************************************/
void soft_spi_init(Soft_SPI_cfg_t *cfg)
{
    if (cfg == NULL) return;
    Soft_SPI_SCK_Out(cfg->sck);
    Soft_SPI_MISO_In(cfg->miso);
    Soft_SPI_MOSI_Out(cfg->mosi);
    Soft_SPI_CS_Out(cfg->cs);
}

/*************************************************************************
 * @code    void soft_spi_read_write_n_byte(Soft_SPI_cfg_t *cfg, uint8_t *lqbuff, uint16_t len)
 * @brief   模拟SPI读写数据及长度.
 * @param   cfg   : SPI配置参数.
 * @param   lqbuf : 数据指针.
 * @param   len   : 长度.
 * @return  none.
 * @date    2024-12-26.
 *************************************************************************/
void soft_spi_read_write_n_byte(Soft_SPI_cfg_t *cfg, uint8_t *lqbuff, uint16_t len)
{
    uint8_t i;
    if ((lqbuff == NULL) || (Soft_SPI_Mode_3 < cfg->mode))
        return;
    Soft_SPI_CS_L(cfg->cs);                     // 拉低片选
    if ((Soft_SPI_Mode_0 == cfg->mode) || (Soft_SPI_Mode_1 == cfg->mode))
        Soft_SPI_SCK_L(cfg->sck);               // 初始SCK设为低(CPOL=0)
    else
        Soft_SPI_SCK_H(cfg->sck);               // 初始SCK设为高(CPOL=1)
    do {
        for (i = 0; i < 8; i++)
        {
            if ((*lqbuff) >= 0x80) Soft_SPI_MOSI_H(cfg->mosi);
            else                   Soft_SPI_MOSI_L(cfg->mosi);
            if (Soft_SPI_Mode_0 == cfg->mode)
            {
                Soft_SPI_SCK_H(cfg->sck);   // 产生一个上升沿
                (*lqbuff) = (*lqbuff) << 1;
                (*lqbuff) |= Soft_SPI_MISO_READ(cfg->miso);   // 上升沿采样MISO(CPHA=0)
                Soft_SPI_SCK_L(cfg->sck);   // 产生一个下降沿
            } else if (Soft_SPI_Mode_1 == cfg->mode) {
                Soft_SPI_SCK_H(cfg->sck);   // 产生一个上升沿
                (*lqbuff) = (*lqbuff) << 1;
                Soft_SPI_SCK_L(cfg->sck);   // 产生一个下降沿
                (*lqbuff) |= Soft_SPI_MISO_READ(cfg->miso);   // 下降沿采样MISO(CPHA=1)
            } else if (Soft_SPI_Mode_2 == cfg->mode) {
                Soft_SPI_SCK_L(cfg->sck);   // 产生一个下降沿
                (*lqbuff) = (*lqbuff) << 1;
                (*lqbuff) |= Soft_SPI_MISO_READ(cfg->miso);   // 下降沿采样MISO(CPHA=0)
                Soft_SPI_SCK_H(cfg->sck);   // 产生一个上升沿
            } else {
                Soft_SPI_SCK_L(cfg->sck);   // 产生一个下降沿
                (*lqbuff) = (*lqbuff) << 1;
                Soft_SPI_SCK_H(cfg->sck);   // 产生一个上升沿
                (*lqbuff) |= Soft_SPI_MISO_READ(cfg->miso);   // 上升沿采样MISO(CPHA=1)
            }
        }
        lqbuff++;
    } while(--len);
    Soft_SPI_CS_H(cfg->cs);     // 拉高片选
}

/*************************************************************************
 * @code    uint8_t soft_spi_read_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg)
 * @brief   模拟SPI从设备读取一字节数据.
 * @param   cfg : SPI配置参数.
 * @param   reg : 设备起始地址.
 * @return  读取到的数据.
 * @date    2024-12-26.
 *************************************************************************/
uint8_t soft_spi_read_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg)
{
    uint8_t buff[2];
    if (Soft_SPI_Mode_3 < cfg->mode) return 0;
    buff[0] = reg | 0x80;
    soft_spi_read_write_n_byte(cfg, buff, 2);
    return buff[1];
}

/*************************************************************************
 * @code    void soft_spi_read_n_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg, uint8_t *buf, uint16_t len)
 * @brief   模拟SPI从设备读取 n 字节数据.
 * @param   cfg : SPI配置参数.
 * @param   reg : 设备起始地址.
 * @param   buf : 数据存放地址.
 * @param   len : 待写入的数据长度.
 * @return  none.
 * @date    2024-12-26.
 *************************************************************************/
void soft_spi_read_n_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t rx_buf[SOFT_SPI_MAX_TRANS_LEN] = {0}, i;
    if ((buf == NULL) || (len == 0) || (Soft_SPI_Mode_3 < cfg->mode))
        return;
    if (len > (SOFT_SPI_MAX_TRANS_LEN - 1)) // 防止数组越界
        len = SOFT_SPI_MAX_TRANS_LEN - 1;
    rx_buf[0] = reg | 0x80;
    soft_spi_read_write_n_byte(cfg, rx_buf, len + 1);
    for (i = 0; i < len; i++)
    {
        buf[i] = rx_buf[i + 1];
    }
}

/*************************************************************************
 * @code    void soft_spi_write_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg, uint8_t value)
 * @brief   模拟SPI向设备写入一字节数据.
 * @param   reg   : 设备起始地址.
 * @param   reg   : 设备起始地址.
 * @param   value : 待写入的数据.
 * @return  none.
 * @date    2024-12-26.
 *************************************************************************/
void soft_spi_write_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg, uint8_t value)
{
    uint8_t buff[2];
    if (Soft_SPI_Mode_3 < cfg->mode) return;
    buff[0] = reg & 0x7f;   //先发送寄存器
    buff[1] = value;        //再发送数据
    soft_spi_read_write_n_byte(cfg, buff, 2);
}

/*************************************************************************
 * @code    void soft_spi_write_n_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg, uint8_t *buf, uint16_t len)
 * @brief   模拟SPI向设备写入 n 字节数据.
 * @param   cfg : SPI配置参数.
 * @param   reg : 设备起始地址.
 * @param   buf : 待写入的数据.
 * @param   len : 待写入的数据长度.
 * @return  none.
 * @date    2024-12-26.
 *************************************************************************/
void soft_spi_write_n_byte(Soft_SPI_cfg_t *cfg, const uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t tx_buf[SOFT_SPI_MAX_TRANS_LEN] = {0}, i;
    if ((buf == NULL) || (len == 0) || (Soft_SPI_Mode_3 < cfg->mode))
        return;
    if (len > (SOFT_SPI_MAX_TRANS_LEN - 1)) // 防止数组越界
        len = SOFT_SPI_MAX_TRANS_LEN - 1;
    tx_buf[0] = reg & 0x7f;
    for (i = 0; i < len; i++)
    {
        tx_buf[i + 1] = buf[i];
    }
    soft_spi_read_write_n_byte(cfg, tx_buf, len + 1);
}


/* ================================= 以下为固定接口软件SPI ======================================*/

/*************************************************************************
*  函数名称：Soft_SPI_Init
*  功能说明：模拟SPI初始化
*  参数说明：无
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：初始化SPI管脚（SCK、MISO、MOSI、CS），管脚定义在LQ_Soft_SPI.h中
*************************************************************************/
void Soft_SPI_Init(void)
{
    LQ_GPIO_Init_Config(Soft_SPI_SCK_PIN, GPIO_OUT_PP_UP);
    LQ_GPIO_Init_Config(Soft_SPI_MISO_PIN,GPIO_IN_DOWN);
    LQ_GPIO_Init_Config(Soft_SPI_MOSI_PIN, GPIO_OUT_PP_UP);
    LQ_GPIO_Init_Config(Soft_SPI_CS_PIN,GPIO_OUT_PP_UP);

    Soft_SPI_SCK_OUT_L;
    Soft_SPI_CS_OUT_H;
}
/*************************************************************************
*  函数名称：Soft_SPI_ReadWriteNbyte
*  功能说明：模拟SPI读写指定长度的数据
*  参数说明：lqbuff：数据缓冲区指针
*            len：数据长度
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：同时进行读写操作，数据缓冲区在函数执行后会被更新为接收到的数据
*************************************************************************/
void Soft_SPI_ReadWriteNbyte(uint8_t *lqbuff, uint8_t len)
{
  Soft_SPI_CS_OUT_L;
  while(len--)
  {
      int i=0;
      for(;i<8;i++)
      {
        if(lqbuff[0] >= 0x80)
        {
            Soft_SPI_MOSI_OUT_H;
        }else{
            Soft_SPI_MOSI_OUT_L;
        }
        lqbuff[0]<<=1;
        Soft_SPI_SCK_OUT_H;
        lqbuff[0]|=Soft_SPI_MISO_IN;
        for(int n=0;n<10;n++);
        Soft_SPI_SCK_OUT_L;
        for(int n=0;n<10;n++);  //延时
      }
      lqbuff++;
  }
  Soft_SPI_CS_OUT_H;
}

/*************************************************************************
*  函数名称：LQ_SPI_Read
*  功能说明：通过模拟SPI从设备读取数据
*  参数说明：reg：设备起始寄存器地址
*            len：待读取的数据长度
*            buf：数据存放地址缓冲区指针
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：调用示例：LQ_SPI_Read(reg, len, buf);
*************************************************************************/
void LQ_SPI_Read(unsigned char reg, unsigned short len, unsigned char* buf)
{
  unsigned short i;
  buf[0] = reg | 0x80;
  Soft_SPI_ReadWriteNbyte(buf, len + 1);
  for(i=0;i<len;i++)
    buf[i]=buf[i+1];
}

/*************************************************************************
*  函数名称：LQ_SPI_Write
*  功能说明：通过模拟SPI向设备写入数据
*  参数说明：reg：设备起始寄存器地址
*            value：要写入的数据值
*  函数返回：无
*  修改时间：2026年03月18日
*  备    注：该函数用于写入单个字节的数据
*************************************************************************/
void LQ_SPI_Write(unsigned char reg, unsigned char value)
{
    unsigned char buff[2];

    buff[0] = reg & 0x7f;          //先发送寄存器
    buff[1] = value;        //再发送数据
    Soft_SPI_ReadWriteNbyte(buff, 2);
}

