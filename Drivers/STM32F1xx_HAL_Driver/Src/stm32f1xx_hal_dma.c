#include "stm32f1xx_hal.h"

/* DMA not used, stubs for linker */
HAL_StatusTypeDef HAL_DMA_Init(DMA_HandleTypeDef *hdma)
{
    (void)hdma;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_DMA_Start(DMA_HandleTypeDef *hdma,
                                 uint32_t SrcAddress, uint32_t DstAddress,
                                 uint32_t DataLength)
{
    (void)hdma;
    (void)SrcAddress;
    (void)DstAddress;
    (void)DataLength;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_DMA_Abort(DMA_HandleTypeDef *hdma)
{
    (void)hdma;
    return HAL_OK;
}
