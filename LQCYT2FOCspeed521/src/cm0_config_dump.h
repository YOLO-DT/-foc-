/*********************************************************************************************************************
 * cm0_config_dump.h - CM0+ 配置输出工具头文件
 ********************************************************************************************************************/

#ifndef _CM0_CONFIG_DUMP_H_
#define _CM0_CONFIG_DUMP_H_

/* 输出所有 CM0+ 配置 */
void dump_all_cm0_config(void);

/* 单独输出各类配置 */
void dump_clock_config(void);
void dump_flash_config(void);
void dump_ipc_config(void);
void dump_interrupt_config(void);
void dump_vector_table(void);
void dump_cpuss_config(void);

#endif /* _CM0_CONFIG_DUMP_H_ */
