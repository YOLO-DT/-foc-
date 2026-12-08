/*********************************************************************************************************************
 * main_cm0plus.c - 简化版（参考官方例程）
 ********************************************************************************************************************/
#include "allheader.h"

int main(void)
{
    SystemInit();
    
    __enable_irq(); /* Enable global interrupts. */
    
    /* Enable CM4 */
    Cy_SysEnableApplCore(CY_CORTEX_M4_APPL_ADDR);
    
    while(1)
    {
        __WFI();  /* 等待中断 */
    }
}
