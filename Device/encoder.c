#include "encoder.h"
#include "Driver/timer.h"

void Encoder_Init(void)
{
    TIM_Encoder_Init(2, 0xFFFF);  /* Left */
    TIM_Encoder_Init(3, 0xFFFF);  /* Right */
}

int16_t Encoder_Read(uint8_t idx)
{
    return TIM_Encoder_Read(idx == 0 ? 2 : 3);
}

void Encoder_Reset(uint8_t idx)
{
    TIM_Encoder_Reset(idx == 0 ? 2 : 3);
}

float Encoder_CalcRPM(int16_t pulses, uint16_t ppr, uint16_t dt_ms)
{
    /* RPM = (pulses / ppr) / (dt_ms / 60000) */
    return (float)pulses * 60000.0f / (float)ppr / (float)dt_ms;
}
