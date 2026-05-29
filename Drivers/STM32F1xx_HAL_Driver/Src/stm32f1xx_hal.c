#include "stm32f1xx_hal.h"

/* ------------------------------------------------------------------ */
/*  Tick handling (SysTick-based, called from stm32f1xx_it.c)          */
/* ------------------------------------------------------------------ */
static __IO uint32_t uwTick = 0;
static uint32_t      uwTickPrio = (1UL << __NVIC_PRIO_BITS);
static uint32_t      uwTickFreq = 1000;   /* 1ms */

void HAL_IncTick(void)
{
    uwTick++;
}

uint32_t HAL_GetTick(void)
{
    return uwTick;
}

void HAL_Delay(uint32_t Delay)
{
    uint32_t tickstart = HAL_GetTick();
    while ((HAL_GetTick() - tickstart) < Delay) { }
}

void HAL_SuspendTick(void)
{
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
}

void HAL_ResumeTick(void)
{
    SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
}

/* ------------------------------------------------------------------ */
/*  HAL_Init                                                          */
/* ------------------------------------------------------------------ */
HAL_StatusTypeDef HAL_Init(void)
{
    /* Set Interrupt Group Priority */
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

    /* Use SysTick as timebase with 1ms interrupt */
    HAL_SYSTICK_Config(SystemCoreClock / 1000U);
    HAL_SYSTICK_CLKSourceConfig(0);   /* SysTick_CLKSource_HCLK */

    /* SysTick_IRQn interrupt config */
    HAL_NVIC_SetPriority(SysTick_IRQn, uwTickPrio, 0U);

    return HAL_OK;
}

HAL_StatusTypeDef HAL_DeInit(void)
{
    /* Nothing to deinit in minimal HAL */
    return HAL_OK;
}

void HAL_MspInit(void) { }
void HAL_MspDeInit(void) { }
