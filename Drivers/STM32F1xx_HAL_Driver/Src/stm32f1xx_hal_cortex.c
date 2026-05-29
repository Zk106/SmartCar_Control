#include "stm32f1xx_hal.h"

/* ------------------------------------------------------------------ */
/*  NVIC operations — delegate directly to CMSIS                       */
/* ------------------------------------------------------------------ */
void HAL_NVIC_SetPriority(IRQn_Type IRQn, uint32_t PreemptPriority,
                          uint32_t SubPriority)
{
    uint32_t prioritygroup = NVIC_GetPriorityGrouping();
    NVIC_SetPriority(IRQn,
        NVIC_EncodePriority(prioritygroup, PreemptPriority, SubPriority));
}

void HAL_NVIC_EnableIRQ(IRQn_Type IRQn)
{
    NVIC_EnableIRQ(IRQn);
}

void HAL_NVIC_DisableIRQ(IRQn_Type IRQn)
{
    NVIC_DisableIRQ(IRQn);
}

void HAL_NVIC_SystemReset(void)
{
    NVIC_SystemReset();
}

/* ------------------------------------------------------------------ */
/*  SysTick                                                            */
/* ------------------------------------------------------------------ */
uint32_t HAL_SYSTICK_Config(uint32_t TicksNumb)
{
    return SysTick_Config(TicksNumb);
}

void HAL_SYSTICK_CLKSourceConfig(uint32_t CLKSource)
{
    (void)CLKSource;
    /* Default is HCLK/8 (= AHB/8) for Cortex-M3 SysTick.
       CLKSource=0 means AHB/8, CLKSource!=0 means AHB (no division). */
    if (CLKSource != 0)
        SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;
}

void HAL_SYSTICK_IRQHandler(void)
{
    HAL_IncTick();
}

void HAL_MPU_Disable(void)
{
    /* Cortex-M3 MPU disable (if present) */
    SCB->SHCSR &= ~SCB_SHCSR_MEMFAULTENA_Msk;
    __DSB();
    __ISB();
}
