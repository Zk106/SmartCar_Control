#ifndef __STM32F1xx_HAL_CORTEX_H
#define __STM32F1xx_HAL_CORTEX_H

#include "stm32f1xx_hal_def.h"

#define HAL_NVIC_PRIORITYGROUP_0      0x00000000U
#define HAL_NVIC_PRIORITYGROUP_1      0x00000100U
#define HAL_NVIC_PRIORITYGROUP_2      0x00000200U
#define HAL_NVIC_PRIORITYGROUP_3      0x00000300U
#define HAL_NVIC_PRIORITYGROUP_4      0x00000400U

void     HAL_NVIC_SetPriority(IRQn_Type IRQn, uint32_t PreemptPriority,
                              uint32_t SubPriority);
void     HAL_NVIC_EnableIRQ(IRQn_Type IRQn);
void     HAL_NVIC_DisableIRQ(IRQn_Type IRQn);
void     HAL_NVIC_SystemReset(void);
uint32_t HAL_SYSTICK_Config(uint32_t TicksNumb);
void     HAL_SYSTICK_CLKSourceConfig(uint32_t CLKSource);
void     HAL_SYSTICK_IRQHandler(void);
void     HAL_MPU_Disable(void);

#endif /* __STM32F1xx_HAL_CORTEX_H */
