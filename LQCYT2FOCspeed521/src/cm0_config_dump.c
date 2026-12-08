/*********************************************************************************************************************
 * cm0_config_dump.c - CM0+ 配置输出工具（精简版）
 ********************************************************************************************************************/

#include "allheader.h"
#include "cm0_config_dump.h"

/*============================================================================
 * 输出所有关键配置（单行格式，避免缓冲区问题）
 *============================================================================*/
void dump_all_cm0_config(void)
{
    uint32_t *vtor = (uint32_t *)SCB->VTOR;
    
    lq_printf("\r\n# CFG_START");
    
    // 时钟和基本状态
    lq_printf("\r\nCLK=%lu", (unsigned long)SystemCoreClock);
    lq_printf(" PRMASK=%lu", (unsigned long)__get_PRIMASK());
    lq_printf(" ISER=%08lX", (unsigned long)NVIC->ISER[0]);
    
    // 向量表
    lq_printf(" VTOR=%08lX", (unsigned long)SCB->VTOR);
    lq_printf(" IRQ0=%08lX", (unsigned long)vtor[16]);
    lq_printf(" IRQ1=%08lX", (unsigned long)vtor[17]);
    
    // 系统中断映射（关键）
    lq_printf(" SINT0=%08lX", (unsigned long)CPUSS->unCM0_SYSTEM_INT_CTL[0].u32Register);
    lq_printf(" SINT1=%08lX", (unsigned long)CPUSS->unCM0_SYSTEM_INT_CTL[1].u32Register);
    lq_printf(" SINT2=%08lX", (unsigned long)CPUSS->unCM0_SYSTEM_INT_CTL[2].u32Register);
    lq_printf(" SINT3=%08lX", (unsigned long)CPUSS->unCM0_SYSTEM_INT_CTL[3].u32Register);
    
    // IPC 中断掩码
    lq_printf(" IPC0_MASK=%08lX", (unsigned long)IPC->INTR_STRUCT[0].unINTR_MASK.u32Register);
    lq_printf(" IPC1_MASK=%08lX", (unsigned long)IPC->INTR_STRUCT[1].unINTR_MASK.u32Register);
    
    // CPUSS 状态
    lq_printf(" CM0STS=%08lX", (unsigned long)CPUSS->unCM0_STATUS.u32Register);
    lq_printf(" CM4STS=%08lX", (unsigned long)CPUSS->unCM4_STATUS.u32Register);
    
    // Flash 控制
    lq_printf(" FLASHCTL=%08lX", (unsigned long)FLASHC->unFLASH_CTL.u32Register);
    
    // 中断优先级
    lq_printf(" P0=%d", (int)NVIC_GetPriority(CPUIntIdx0_IRQn));
    lq_printf(" P1=%d", (int)NVIC_GetPriority(CPUIntIdx1_IRQn));
    lq_printf(" P2=%d", (int)NVIC_GetPriority(CPUIntIdx2_IRQn));
    lq_printf(" P3=%d", (int)NVIC_GetPriority(CPUIntIdx3_IRQn));
    
    lq_printf("\r\n# CFG_END");
}
