/*********************************************************************************************************************
 * main_cm0plus.c - 参考官方例程的简化版本
 ********************************************************************************************************************/
#include "cy_device_headers.h"
#include "cyt2bl8cae.h"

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
