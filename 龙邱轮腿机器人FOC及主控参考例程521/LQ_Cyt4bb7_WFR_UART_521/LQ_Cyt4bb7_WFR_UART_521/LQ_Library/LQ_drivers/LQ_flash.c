/*******************************************************************************
 * @file                LQ_flash.c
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
#include "LQ_flash.h"

// code flash : 4160KB  0x10000000-0x103F0000 32KB*126(LS)+8KB*16(SS) LS:大扇区 SS:小扇区
// work flash : 256KB   0x14000000-0x14030000 2KB*96(LS)+128B*512(SS) LS:大扇区 SS:小扇区
//       SRAM : 768KB
//        ROM : 64KB

//整个扇区会被擦除，验证，写入。擦除后全为1
/*************************************************************************
*  函数名称：void LQ_WorkFlash_WriteByte(uint32_t SectorAddr, uint8_t *data, uint32_t Size)
*  功能说明：flash写入8位数据
*  参数说明：SectorAddr：存放地址   data：数据地址   Size：数据量大小
*  函数返回：无
*  修改时间：2023年12月5日
*  备    注：
*************************************************************************/
void LQ_WorkFlash_WriteByte(uint32_t SectorAddr, uint8_t *data, uint32_t Size)
{
  //擦除扇区 阻塞模式
  Cy_FlashSectorErase(SectorAddr, CY_FLASH_DRIVER_BLOCKING);
  //验证扇区 阻塞模式
  Cy_WorkFlashBlankCheck(SectorAddr, CY_FLASH_DRIVER_BLOCKING);

  /** Programming **/
  for(uint32_t i_addr = SectorAddr, i_addrOffset = 0; i_addrOffset < Size&& i_addr < SectorAddr + CY_WORK_LES_SIZE_IN_BYTE; i_addr+=4, i_addrOffset+=4)
  {
      uint32_t i_dataPos = i_addrOffset % Size;

      // Flash
      Cy_FlashWriteWork(i_addr, (uint32_t*)&data[i_dataPos], CY_FLASH_DRIVER_BLOCKING);
  }
}

/*************************************************************************
*  函数名称：void LQ_WorkFlash_ReadByte(uint32_t SectorAddr, uint8_t *data, uint32_t Size)
*  功能说明：flash读取8位数据
*  参数说明：SectorAddr：存放地址   data：数据地址   Size：数据量大小
*  函数返回：无
*  修改时间：2023年12月5日
*  备    注：
*************************************************************************/
void LQ_WorkFlash_ReadByte(uint32_t SectorAddr, uint8_t *data, uint32_t Size)
{
  uint32_t* p_TestFlsTop = (uint32_t*)SectorAddr;
  uint32_t SectorSizeInWord = Size / 4ul+1;
  uint32_t data_word;

  for(uint32_t i_wordId = 0, sizeID = 0; sizeID < Size; i_wordId++)
  {
      uint32_t i_dataPos = i_wordId % SectorSizeInWord;
      data_word = p_TestFlsTop[i_dataPos];
      data[sizeID++] = data_word>>0 &0xFF;
      data[sizeID++] = data_word>>8 &0xFF;
      data[sizeID++] = data_word>>16&0xFF;
      data[sizeID++] = data_word>>24&0xFF;
  }
}

/*************************************************************************
*  函数名称：void LQ_WorkFlash_WriteWord(uint32_t SectorAddr, uint32_t *data, uint32_t Size)
*  功能说明：flash写入32位数据
*  参数说明：SectorAddr：存放地址   data：数据地址   Size：数据量大小
*  函数返回：无
*  修改时间：2023年12月5日
*  备    注：
*************************************************************************/
void LQ_WorkFlash_WriteWord(uint32_t SectorAddr, uint32_t *data, uint32_t Size)
{
  //擦除扇区 阻塞模式
  Cy_FlashSectorErase(SectorAddr, CY_FLASH_DRIVER_BLOCKING);
  //验证扇区 阻塞模式
  Cy_WorkFlashBlankCheck(SectorAddr, CY_FLASH_DRIVER_BLOCKING);

  /** Programming **/
  for(uint32_t i_addr = SectorAddr, i_addrOffset = 0; i_addrOffset < Size && i_addr < TEST_W_LS_ADDR + CY_WORK_LES_SIZE_IN_WORD; i_addr+=4, i_addrOffset++)
  {
      uint32_t i_dataPos = i_addrOffset % Size;

      // Flash
      Cy_FlashWriteWork(i_addr, (uint32_t*)&data[i_dataPos], CY_FLASH_DRIVER_BLOCKING);
  }
}

/*************************************************************************
*  函数名称：void LQ_WorkFlash_ReadWord(uint32_t SectorAddr, uint32_t *data, uint32_t Size)
*  功能说明：flash读取32位数据
*  参数说明：SectorAddr：存放地址   data：数据地址   Size：数据量大小
*  函数返回：无
*  修改时间：2023年12月5日
*  备    注：
*************************************************************************/
void LQ_WorkFlash_ReadWord(uint32_t SectorAddr, uint32_t *data, uint32_t Size)
{
  uint32_t* p_TestFlsTop = (uint32_t*)SectorAddr;
  uint32_t SectorSizeInWord = 0;

  for(uint32_t i_wordId = 0; i_wordId < Size; i_wordId++)
  {
    SectorSizeInWord = p_TestFlsTop[i_wordId];
      data[i_wordId] = SectorSizeInWord;
  }
}
/*************************************************************************
*  函数名称：void Test_EEPROM(void)
*  功能说明：测试flash读写功能，flash内存分布见“LQ_flash.h”文件
*  参数说明：无
*  函数返回：无
*  修改时间：2023年12月5日
*  备    注：通过拨码开关2切换读写数据大小 拨码开关2拨到ON 复位单片机 切换到32位读写
*                                        拨码开关2拨到OFF 复位单片机 切换到8位读写
            按键0：生成随机数据（假随机）
            按键1：存入数据
            按键2：读取数据
*************************************************************************/
void Test_EEPROM(void)
{
  char txt[32];
  uint8_t wirte_byte[10]={0};   //8位数据写入
  uint8_t read_byte[10]={0};    //8位数据读取
  uint32_t write_word[6]={0};   //32位数据写入
  uint32_t read_word[6]={0};    //32位数据读取

  GPIO_KEY_Init();
  LCD_Init(Screen_Dir0);                                            //LCD初始化  0:横屏  1：竖屏
  LCD_CLS(u16BLACK);
  // Initialization
#ifdef CY_CORE_CM7_0
  SCB_DisableDCache(); // Disables. Because cores share SRAM pointed by SROM scratch address
#endif
  Cy_FlashInit(false /*blocking*/);

  if(KEY_Read(DSW1) == 1)
  {
    while(1)
    {
      //按键0按下后更新数据
      if(KEY_Read(KEY0) == 0)
      {
        delay_ms(20);
        if(KEY_Read(KEY0) == 0)
        {
          while(KEY_Read(KEY0) == 0);
          for(int i = 0; i < 10; i++)
          {
            /*产生10个位于-127到127区间的随机数放入写入8bit的数组中*/
            wirte_byte[i]=rand()%254-127;
          }
          /*屏幕显示这些数据*/
          sprintf(txt, "W:%02X %02X %02X %02X %02X", wirte_byte[0], wirte_byte[1], wirte_byte[2], wirte_byte[3], wirte_byte[4]);
          LCD_ShowStr_16(0, 1, txt, u16RED,u16BLACK);
          sprintf(txt, "W:%02X %02X %02X %02X %02X", wirte_byte[5], wirte_byte[6], wirte_byte[7], wirte_byte[8], wirte_byte[9]);
          LCD_ShowStr_16(0, 2, txt, u16RED,u16BLACK);
        }
      }
      //按键1按下后存入数据
      if(KEY_Read(KEY1) == 0)
      {
        delay_ms(20);
        if(KEY_Read(KEY1) == 0)
        {
          while(KEY_Read(KEY1) == 0);

          LQ_WorkFlash_WriteByte(TEST_W_LS_ADDR, wirte_byte, 10);
        }
      }
      //按键2按下后读取数据
      if(KEY_Read(KEY2) == 0)
      {
        delay_ms(20);
        if(KEY_Read(KEY2) == 0)
        {
          while(KEY_Read(KEY2) == 0);

          LQ_WorkFlash_ReadByte(TEST_W_LS_ADDR, read_byte, 10);
          sprintf(txt, "R:%02X %02X %02X %02X %02X", read_byte[0], read_byte[1], read_byte[2], read_byte[3], read_byte[4]);
          LCD_ShowStr_16(0, 6, txt, u16RED,u16BLACK);
          sprintf(txt, "  %02X %02X %02X %02X %02X", read_byte[5], read_byte[6], read_byte[7], read_byte[8], read_byte[9]);
          LCD_ShowStr_16(0, 7, txt, u16RED,u16BLACK);
        }
      }
      LED_Ctrl(LED0, RVS);
      delay_ms(100);
    }
  }else
  {
    while(1)
    {
      //按键0按下后更新数据
      if(KEY_Read(KEY0) == 0)
      {
        delay_ms(20);
        if(KEY_Read(KEY0) == 0)
        {
          while(KEY_Read(KEY0) == 0);


          for(int i = 0; i < 10; i++)
          {
            /*产生10个随机数放入写入32bit的数组中*/
            write_word[i]=rand()%131070-65535;
          }
          /*屏幕显示这些数据*/
          sprintf(txt, "W:%08X %08X", write_word[0], write_word[1]);
          LCD_ShowStr_16(0, 1, txt, u16RED,u16BLACK);
          sprintf(txt, "  %08X %08X", write_word[2], write_word[3]);
          LCD_ShowStr_16(0, 2, txt, u16RED,u16BLACK);
          sprintf(txt, "  %08X %08X", write_word[4], write_word[5]);
          LCD_ShowStr_16(0, 3, txt, u16RED,u16BLACK);
        }
      }
      //按键1按下后存入数据
      if(KEY_Read(KEY1) == 0)
      {
        delay_ms(20);
        if(KEY_Read(KEY1) == 0)
        {
          while(KEY_Read(KEY1) == 0);
          LQ_WorkFlash_WriteWord(TEST_W_LS_ADDR, write_word, 6);
        }
      }
      //按键2按下后读取数据
      if(KEY_Read(KEY2) == 0)
      {
        delay_ms(20);
        if(KEY_Read(KEY2) == 0)
        {
          while(KEY_Read(KEY2) == 0);

          LQ_WorkFlash_ReadWord(TEST_W_LS_ADDR, read_word, 6);
          sprintf(txt, "R:%08X %08X", read_word[0], read_word[1]);
          LCD_ShowStr_16(0, 5, txt, u16RED,u16BLACK);
          sprintf(txt, "  %08X %08X", read_word[2], read_word[3]);
          LCD_ShowStr_16(0, 6, txt, u16RED,u16BLACK);
          sprintf(txt, "  %08X %08X", read_word[4], read_word[5]);
          LCD_ShowStr_16(0, 7, txt, u16RED,u16BLACK);
        }
      }
      LED_Ctrl(LED0, RVS);
      delay_ms(200);
    }
  }
}



